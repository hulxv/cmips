#include "rules.h"

#include "blocks.h"
#include "opt.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Safety net against a rule set that never reaches a fixed point. */
#define MAX_PASSES 100

/* Longest chain of "L1: j L2" jumps jump-chain follows before giving up.
 * Reaching it means the jumps form a cycle. */
#define MAX_CHAIN 64

/* ---- Helpers shared by the rules -------------------------------------- */

static int is_reg(const char *text)
{
    return text && text[0] == '$' && text[1] != '\0';
}

static int is_sp(const char *reg)
{
    return is_reg(reg) && same_register(reg, "$sp");
}

static int in_list(const char *op, const char *const *list)
{
    for (; *list; list++)
    {
        if (strcmp(op, *list) == 0)
            return 1;
    }

    return 0;
}

/* Does the instruction read `reg`? Only meaningful for instructions the
 * classifier fills `uses` for completely (see pure_ops and store_ops). */
static int reads_reg(const Inst *inst, const char *reg)
{
    for (int i = 0; i < 3; i++)
    {
        if (inst->uses[i][0] && same_register(inst->uses[i], reg))
            return 1;
    }

    return 0;
}

static int has_label(const Inst *inst, const char *name)
{
    for (const Label *label = inst->labels; label; label = label->next)
    {
        if (strcmp(label->name, name) == 0)
            return 1;
    }

    return 0;
}

/* Parse a decimal or 0x-prefixed integer. Anything else is rejected,
 * including "010", which could be octal or decimal depending on the
 * assembler. */
static int parse_imm(const char *text, long long *value)
{
    const char *p = text;
    int negative = 0;
    int base = 10;
    long long result = 0;

    if (!p || !*p)
        return 0;

    if (*p == '-' || *p == '+')
    {
        negative = (*p == '-');
        p++;
    }

    if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X'))
    {
        base = 16;
        p += 2;
    }
    else if (p[0] == '0' && p[1] != '\0')
    {
        return 0;
    }

    if (!*p)
        return 0;

    for (; *p; p++)
    {
        int digit;

        if (*p >= '0' && *p <= '9')
            digit = *p - '0';
        else if (base == 16 && tolower((unsigned char)*p) >= 'a' &&
                 tolower((unsigned char)*p) <= 'f')
            digit = tolower((unsigned char)*p) - 'a' + 10;
        else
            return 0;

        result = result * base + digit;

        if (result > 0xFFFFFFFFLL)
            return 0;
    }

    *value = negative ? -result : result;
    return 1;
}

static int fits_imm16(long long value)
{
    return value >= -32768 && value <= 32767;
}

/* Parse "off(base)" or "(base)". Labels and "label+off" are rejected. */
static int parse_mem(const char *text, long long *offset,
                     char *base, size_t base_size)
{
    const char *open = strchr(text, '(');
    const char *close = strchr(text, ')');
    char prefix[64];
    size_t prefix_len;
    size_t base_len;

    if (!open || !close || close < open || close[1] != '\0')
        return 0;

    prefix_len = (size_t)(open - text);
    base_len = (size_t)(close - open - 1);

    if (prefix_len >= sizeof(prefix) || base_len == 0 ||
        base_len >= base_size)
        return 0;

    memcpy(prefix, text, prefix_len);
    prefix[prefix_len] = '\0';

    if (prefix_len == 0)
        *offset = 0;
    else if (!parse_imm(prefix, offset))
        return 0;

    memcpy(base, open + 1, base_len);
    base[base_len] = '\0';

    return is_reg(base);
}

/* Replace the text of an instruction and refresh every field derived from
 * it (op, operands, dest, uses, mem, addr, ctrl, target) by running the
 * project's own classifier again. Labels and block_start are kept. */
static void rewrite_inst(Inst *inst, const char *text)
{
    snprintf(inst->raw, sizeof(inst->raw), "%s", text);

    inst->op[0] = '\0';
    inst->operand_count = 0;
    memset(inst->operands, 0, sizeof(inst->operands));
    memset(inst->dest, 0, sizeof(inst->dest));
    memset(inst->uses, 0, sizeof(inst->uses));
    inst->mem = MEM_NONE;
    inst->addr[0] = '\0';
    inst->ctrl = CTRL_NORMAL;
    inst->target[0] = '\0';

    classify_instruction(inst);
}

/* addiu R,R,imm with a register-to-itself form and a 16-bit immediate. */
static int is_self_addiu(const Inst *inst, long long *imm)
{
    if (strcmp(inst->op, "addiu") != 0 || inst->operand_count != 3)
        return 0;

    if (!is_reg(inst->operands[0]) || !is_reg(inst->operands[1]) ||
        !same_register(inst->operands[0], inst->operands[1]))
        return 0;

    return parse_imm(inst->operands[2], imm) && fits_imm16(*imm);
}

/* ---- Labels that are used in ways split_blocks() does not see --------- */

static int is_ident_char(char c)
{
    return isalnum((unsigned char)c) || c == '_' || c == '.' || c == '$';
}

/* Is `name` present in `text` as a whole identifier? */
static int mentions(const char *text, const char *name)
{
    size_t len = strlen(name);

    if (len == 0)
        return 0;

    for (const char *p = strstr(text, name); p; p = strstr(p + 1, name))
    {
        int before = (p == text) || !is_ident_char(p[-1]);
        int after = !is_ident_char(p[len]);

        if (before && after)
            return 1;
    }

    return 0;
}

/* Is the label named anywhere other than its own definition: as an operand
 * (la, lw, branch, jump, ...) or inside a directive (.word, .globl, ...)?
 * split_blocks() only counts branch, jump and call targets, so a label taken
 * with "la" and reached later through "jr" would look unused to it. */
static int label_referenced(const Inst *head, const char *name)
{
    for (const Inst *node = head; node; node = node->next)
    {
        if (node->type == REC_INSTRUCTION)
        {
            for (int i = 0; i < node->operand_count; i++)
            {
                if (mentions(node->operands[i], name))
                    return 1;
            }
        }
        else if (node->type == REC_DIRECTIVE)
        {
            const char *body = node->source;
            const char *colon = strchr(body, ':');
            const char *dot = strchr(body, '.');

            /* Skip the label this directive line defines. */
            if (colon && dot && colon < dot)
                body = colon + 1;

            if (mentions(body, name))
                return 1;
        }
    }

    return 0;
}

/* Can another path enter the code at `inst`? */
static int is_entry_point(const Inst *head, const Inst *inst)
{
    if (inst->block_start)
        return 1;

    for (const Label *label = inst->labels; label; label = label->next)
    {
        if (label_referenced(head, label->name))
            return 1;
    }

    return 0;
}

/* ---- Rule switches ---------------------------------------------------- */

static int match_push_pop(Inst *at);
static void rewrite_push_pop(Inst *at);
static int match_stack_merge(Inst *at);
static int match_fold(Inst *at);
static void rewrite_addiu_pair(Inst *at);
static int match_no_op(Inst *at);
static int match_dead_scratch(Inst *at);
static void rewrite_delete_self(Inst *at);
static int match_jump_next(Inst *at);
static int match_jump_chain(Inst *at);
static void rewrite_jump_chain(Inst *at);

/*
 * Built-in rule table, terminated by an entry with a NULL name.
 * Rules are tried in this order on every instruction; the first one that
 * matches rewrites it.
 */
static Rule builtin_rules[] = {
    {"push-pop", match_push_pop, rewrite_push_pop, 1},
    {"stack-merge", match_stack_merge, rewrite_addiu_pair, 1},
    {"fold", match_fold, rewrite_addiu_pair, 1},
    {"no-op", match_no_op, rewrite_delete_self, 1},
    {"dead-scratch", match_dead_scratch, rewrite_delete_self, 1},
    {"jump-next", match_jump_next, rewrite_delete_self, 1},
    {"jump-chain", match_jump_chain, rewrite_jump_chain, 1},
    {NULL, NULL, NULL, 0}};

static Rule *find_rule(const char *name)
{
    if (!name)
        return NULL;

    for (Rule *rule = builtin_rules; rule->name; rule++)
    {
        if (strcmp(rule->name, name) == 0)
            return rule;
    }

    return NULL;
}

int rules_set_enabled(const char *name, int enabled)
{
    Rule *rule = find_rule(name);

    if (!rule)
        return 0;

    rule->enabled = enabled ? 1 : 0;
    return 1;
}

void rules_set_all(int enabled)
{
    for (Rule *rule = builtin_rules; rule->name; rule++)
        rule->enabled = enabled ? 1 : 0;
}

int rules_is_enabled(const char *name)
{
    Rule *rule = find_rule(name);

    return rule ? rule->enabled : -1;
}

/* ---- List helpers ----------------------------------------------------- */

static int is_live_instruction(const Inst *inst)
{
    return inst->type == REC_INSTRUCTION && !inst->eliminated;
}

Inst *next_live(Inst *at)
{
    if (!at)
        return NULL;

    for (Inst *current = at->next; current; current = current->next)
    {
        if (current->type == REC_DIRECTIVE)
            return NULL;

        if (is_live_instruction(current))
            return current;
    }

    return NULL;
}

Inst *prev_live(Inst *at)
{
    if (!at)
        return NULL;

    for (Inst *current = at->prev; current; current = current->prev)
    {
        if (current->type == REC_DIRECTIVE)
            return NULL;

        if (is_live_instruction(current))
            return current;
    }

    return NULL;
}

void delete_inst(Inst *at)
{
    if (at && at->type == REC_INSTRUCTION)
        at->eliminated = 1;
}

/* A store whose address depends on a register other than $sp (or whose
 * address we could not parse) may write to any variable. */
static int is_pointer_store(const Inst *inst)
{
    if (inst->mem != MEM_STORE)
        return 0;

    if (!inst->addr[0])
        return 1;

    if (!strchr(inst->addr, '('))
        return 0; /* plain label: a known variable */

    long long offset;
    char base[8];

    if (!parse_mem(inst->addr, &offset, base, sizeof(base)))
        return 1;

    return !is_sp(base);
}

int is_safe(Inst *from, Inst *to)
{
    const Inst *head = from;

    if (!from || !to)
        return 0;

    if (from == to)
        return 1;

    while (head->prev)
        head = head->prev;

    for (Inst *current = from->next; current; current = current->next)
    {
        if (current->type == REC_DIRECTIVE)
            return 0;

        if (current->type == REC_INSTRUCTION)
        {
            /* Another path can arrive here. Deleted instructions count
             * too: their labels have not moved to a live one yet. */
            if (is_entry_point(head, current))
                return 0;

            if (is_live_instruction(current))
            {
                if (current->ctrl == CTRL_CALL ||
                    current->ctrl == CTRL_RETURN ||
                    current->ctrl == CTRL_SYSCALL)
                    return 0;

                if (is_pointer_store(current))
                    return 0;

                /* A branch or jump before `to` ends the block. */
                if (current != to && current->ctrl != CTRL_NORMAL)
                    return 0;
            }
        }

        if (current == to)
            return 1;
    }

    return 0; /* `to` is not after `from` */
}

/* ---- Rules ------------------------------------------------------------ */

/* Deleting rules share one rewrite: the matched instruction just goes. */
static void rewrite_delete_self(Inst *at)
{
    delete_inst(at);
}

/*
 * stack-merge / fold
 *
 *   addiu $sp, $sp, -4        addiu $sp, $sp, -8
 *   addiu $sp, $sp, -4   ->
 *
 * Two consecutive "addiu R,R,imm" on the same register become one. The sum
 * must fit in 16 bits, otherwise the merged instruction cannot be encoded.
 * addiu never traps and wraps modulo 2^32, so (R + A) + B == R + (A + B).
 * stack-merge handles R == $sp and fold every other register, so the two
 * switches stay independent.
 */
static int match_addiu_pair(Inst *at, int want_sp)
{
    long long a;
    long long b;
    Inst *next;

    if (!is_self_addiu(at, &a) || is_sp(at->operands[0]) != want_sp)
        return 0;

    next = next_live(at);

    if (!next || !is_self_addiu(next, &b))
        return 0;

    if (!same_register(at->operands[0], next->operands[0]))
        return 0;

    if (!is_safe(at, next))
        return 0;

    return fits_imm16(a + b);
}

static int match_stack_merge(Inst *at)
{
    return match_addiu_pair(at, 1);
}

static int match_fold(Inst *at)
{
    return match_addiu_pair(at, 0);
}

static void rewrite_addiu_pair(Inst *at)
{
    long long a;
    long long b;
    char text[512];
    Inst *next = next_live(at);

    if (!next || !is_self_addiu(at, &a) || !is_self_addiu(next, &b))
        return;

    snprintf(text, sizeof(text), "addiu %s, %s, %lld",
             at->operands[0], at->operands[1], a + b);

    rewrite_inst(at, text);
    delete_inst(next);
}

/*
 * no-op
 *
 *   move $t0, $t0        (deleted)
 *   addiu $t0, $t0, 0    (deleted)
 */
static int match_no_op(Inst *at)
{
    long long imm;

    if (strcmp(at->op, "move") == 0)
    {
        return at->operand_count == 2 &&
               is_reg(at->operands[0]) && is_reg(at->operands[1]) &&
               same_register(at->operands[0], at->operands[1]);
    }

    return is_self_addiu(at, &imm) && imm == 0;
}

/*
 * push-pop
 *
 *   addiu $sp, $sp, -4
 *   sw    $s0, 0($sp)          move $s1, $s0
 *   lw    $s1, 0($sp)     ->
 *   addiu $sp, $sp, 4
 *
 * The four instructions must be consecutive, with no used label inside
 * (is_safe). Neither register may be $sp: the store writes the already
 * lowered $sp, so "sw $sp, 0($sp)" stores $sp-4 and a move would copy $sp.
 *
 * Assumption: the program never reads the slot below $sp after the pop and
 * the original push would not have faulted (misaligned or unmapped $sp).
 * The MIPS o32 ABI has no red zone, so correct programs do not read below
 * $sp, but a program that relied on a faulting push is not preserved.
 */
static int is_stack_slot(const Inst *inst, const char *op)
{
    long long offset;
    char base[8];

    if (strcmp(inst->op, op) != 0 || inst->operand_count != 2 ||
        !is_reg(inst->operands[0]))
        return 0;

    return parse_mem(inst->operands[1], &offset, base, sizeof(base)) &&
           offset == 0 && is_sp(base);
}

static int match_push_pop(Inst *at)
{
    long long amount;
    Inst *store = next_live(at);
    Inst *load = store ? next_live(store) : NULL;
    Inst *pop = load ? next_live(load) : NULL;

    if (!is_self_addiu(at, &amount) || amount != -4 ||
        !is_sp(at->operands[0]))
        return 0;

    if (!pop || !is_stack_slot(store, "sw") || !is_stack_slot(load, "lw"))
        return 0;

    if (!is_self_addiu(pop, &amount) || amount != 4 ||
        !is_sp(pop->operands[0]))
        return 0;

    if (is_sp(store->operands[0]) || is_sp(load->operands[0]))
        return 0;

    return is_safe(at, pop);
}

static void rewrite_push_pop(Inst *at)
{
    char text[512];
    Inst *store = next_live(at);
    Inst *load = store ? next_live(store) : NULL;
    Inst *pop = load ? next_live(load) : NULL;

    if (!pop)
        return;

    snprintf(text, sizeof(text), "move %s, %s",
             load->operands[0], store->operands[0]);

    rewrite_inst(at, text);
    delete_inst(store);
    delete_inst(load);
    delete_inst(pop);
}

/*
 * dead-scratch
 *
 *   li $t9, 1            (deleted: $t9 is rewritten before anyone reads it)
 *   li $t9, 2
 *
 * Only $t8 and $t9, the registers the tool reserves for itself. The scan
 * runs forward inside one block (is_safe) and stops, keeping the write, at
 * the first instruction it cannot reason about: a branch, call, syscall,
 * pointer store, used label, or any opcode the classifier does not fully
 * describe.
 *
 * The deleted instruction must be a plain register write that cannot trap
 * and cannot fault. Loads are never deleted: a load from a bad address
 * raises an exception, and deleting it would hide that. A load that
 * memory forwarding already turned into a move is deleted normally.
 */
static const char *const pure_ops[] = {
    "move", "li", "la", "lui",
    "addu", "addiu", "subu",
    "and", "or", "xor", "nor",
    "andi", "ori", "xori",
    "sll", "srl", "sra",
    "slt", "sltu", "slti", "sltiu",
    NULL};

static const char *const load_ops[] = {"lw", "lb", "lbu", "lh", "lhu", NULL};

static const char *const store_ops[] = {"sw", "sb", "sh", NULL};

static int is_scratch(const char *reg)
{
    return is_reg(reg) &&
           (same_register(reg, "$t8") || same_register(reg, "$t9"));
}

static int match_dead_scratch(Inst *at)
{
    if (!in_list(at->op, pure_ops) || !is_scratch(at->dest))
        return 0;

    for (Inst *next = next_live(at); next; next = next_live(next))
    {
        if (!is_safe(at, next))
            return 0;

        if (in_list(next->op, pure_ops) || in_list(next->op, load_ops))
        {
            if (reads_reg(next, at->dest))
                return 0;

            if (same_register(next->dest, at->dest))
                return 1;
        }
        else if (in_list(next->op, store_ops))
        {
            if (reads_reg(next, at->dest))
                return 0;
        }
        else
        {
            return 0;
        }
    }

    return 0;
}

/*
 * jump-next
 *
 *   j L          (deleted)
 *   L: ...
 *
 * Only an unconditional "j". Comments, blank lines, other label-only lines
 * and deleted instructions between the jump and the label do not matter;
 * a directive does (next_live stops there). The label stays where it is.
 */
static int match_jump_next(Inst *at)
{
    Inst *next;

    if (strcmp(at->op, "j") != 0 || at->operand_count != 1 ||
        !at->target[0])
        return 0;

    next = next_live(at);

    return next && has_label(next, at->target);
}

/*
 * jump-chain
 *
 *   beq $t0, $t1, L1          beq $t0, $t1, L2
 *   ...                  ->   ...
 *   L1: j L2                  L1: j L2
 *
 * Applies to conditional branches and to "j". The label must sit on an
 * instruction that is itself "j X" (nothing else runs at L1), so jumping to
 * L1 and jumping to X are the same. Chains are followed to their end in one
 * step. A cycle (L1: j L2, L2: j L1), a self-loop, or a label whose
 * instruction has been deleted this pass is never redirected.
 */
static Inst *find_label_owner(Inst *at, const char *name)
{
    Inst *head = at;

    while (head->prev)
        head = head->prev;

    for (Inst *node = head; node; node = node->next)
    {
        if (node->type == REC_INSTRUCTION && has_label(node, name))
            return node;
    }

    return NULL;
}

static int is_plain_jump(const Inst *inst)
{
    return !inst->eliminated && strcmp(inst->op, "j") == 0 &&
           inst->operand_count == 1 && inst->target[0];
}

/* Follow the chain that starts at at->target. Returns 1 and the final
 * label in `out` when it ends somewhere else than where it started. */
static int resolve_chain(Inst *at, char *out, size_t out_size)
{
    char current[64];
    int hops = 0;

    snprintf(current, sizeof(current), "%s", at->target);

    for (;;)
    {
        Inst *owner = find_label_owner(at, current);

        if (!owner || !is_plain_jump(owner))
            break;

        if (strcmp(owner->target, current) == 0)
            break; /* self-loop */

        if (++hops > MAX_CHAIN)
            return 0; /* cycle */

        snprintf(current, sizeof(current), "%s", owner->target);
    }

    if (hops == 0)
        return 0;

    snprintf(out, out_size, "%s", current);
    return 1;
}

static int match_jump_chain(Inst *at)
{
    char final[64];

    if (!at->target[0] || at->operand_count < 1)
        return 0;

    if (at->ctrl != CTRL_BRANCH && !is_plain_jump(at))
        return 0;

    /* The target is the last operand, which is what we will replace. */
    if (strcmp(at->operands[at->operand_count - 1], at->target) != 0)
        return 0;

    return resolve_chain(at, final, sizeof(final));
}

static void rewrite_jump_chain(Inst *at)
{
    char final[64];
    char text[512];
    size_t used;

    if (!resolve_chain(at, final, sizeof(final)))
        return;

    used = (size_t)snprintf(text, sizeof(text), "%s", at->op);

    for (int i = 0; i < at->operand_count && used < sizeof(text); i++)
    {
        const char *operand =
            (i == at->operand_count - 1) ? final : at->operands[i];

        used += (size_t)snprintf(text + used, sizeof(text) - used,
                                 "%s%s", i == 0 ? " " : ", ", operand);
    }

    rewrite_inst(at, text);
}

/* ---- Engine ----------------------------------------------------------- */

int apply_rules(Inst *list, Rule *table)
{
    if (!list || !table)
        return 0;

    int changes = 0;

    for (Inst *current = list; current; current = current->next)
    {
        if (!is_live_instruction(current))
            continue;

        for (Rule *rule = table; rule->name; rule++)
        {
            if (!rule->enabled)
                continue;

            if (!rule->match(current))
                continue;

            rule->rewrite(current);
            changes++;
            break;
        }
    }

    return changes;
}

int run_rules(Inst *list)
{
    if (!list)
        return 0;

    /* block_start flags must describe the current list. */
    split_blocks(list);

    return apply_rules(list, builtin_rules);
}

/* Move every label of `from` to the end of `to`'s label list. */
static void move_labels(Inst *to, Label **from)
{
    Label **tail = &to->labels;

    while (*tail)
        tail = &(*tail)->next;

    *tail = *from;
    *from = NULL;

    if (!to->label[0] && to->labels)
        snprintf(to->label, sizeof(to->label), "%s", to->labels->name);
}

static void free_label_list(Label *labels)
{
    while (labels)
    {
        Label *next = labels->next;
        free(labels);
        labels = next;
    }
}

/* Turn a deleted instruction that carries labels into label-only lines. */
static void keep_labels_only(Inst *inst)
{
    char text[sizeof(inst->source)] = "";
    size_t used = 0;

    for (const Label *label = inst->labels; label; label = label->next)
    {
        int written = snprintf(text + used, sizeof(text) - used,
                               "%s:\n", label->name);

        if (written < 0 || (size_t)written >= sizeof(text) - used)
            break;

        used += (size_t)written;
    }

    free_label_list(inst->labels);

    inst->labels = NULL;
    inst->type = REC_LABEL;
    inst->block_start = 0;
    inst->eliminated = 0;
    inst->op[0] = '\0';
    inst->operand_count = 0;
    memset(inst->operands, 0, sizeof(inst->operands));
    memset(inst->dest, 0, sizeof(inst->dest));
    memset(inst->uses, 0, sizeof(inst->uses));
    inst->mem = MEM_NONE;
    inst->addr[0] = '\0';
    inst->ctrl = CTRL_NORMAL;
    inst->target[0] = '\0';
    inst->raw[0] = '\0';
    snprintf(inst->source, sizeof(inst->source), "%s", text);
}

int sweep_eliminated(Inst **list)
{
    if (!list || !*list)
        return 0;

    int removed = 0;
    Inst *current = *list;

    while (current)
    {
        Inst *next = current->next;

        if (current->type != REC_INSTRUCTION || !current->eliminated)
        {
            current = next;
            continue;
        }

        removed++;

        if (current->labels)
        {
            /* Block analysis looks at labels on instructions, so a live
             * instruction after the deleted one inherits them (same
             * address, same meaning). */
            Inst *heir = next_live(current);

            if (heir)
            {
                move_labels(heir, &current->labels);
            }
            else
            {
                /* Nothing to inherit them: keep them as label-only text. */
                keep_labels_only(current);
                current = next;
                continue;
            }
        }

        if (current->prev)
            current->prev->next = current->next;
        else
            *list = current->next;

        if (current->next)
            current->next->prev = current->prev;

        free(current);
        current = next;
    }

    return removed;
}

int optimize_all(Inst **list, int *passes)
{
    int total = 0;
    int pass = 0;
    int converged = 0;

    if (passes)
        *passes = 0;

    if (!list || !*list)
        return 0;

    while (pass < MAX_PASSES)
    {
        pass++;

        /* Memory forwarding (issue #4); it may mark loads as deleted. */
        int changes = optimize_memory(*list);
        sweep_eliminated(list);

        /* Peephole rules (issue #5). */
        changes += run_rules(*list);
        sweep_eliminated(list);

        total += changes;

        if (changes == 0)
        {
            converged = 1;
            break;
        }
    }

    if (!converged)
        fprintf(stderr, "warning: optimizer did not reach a fixed point "
                        "after %d passes\n", MAX_PASSES);

    if (passes)
        *passes = pass;

    return total;
}