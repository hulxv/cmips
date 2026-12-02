#include "rules.h"

#include "blocks.h"
#include "opt.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PASSES 100

static int match_push_pop(Inst *at);
static void rewrite_push_pop(Inst *at);

static int match_stack_merge(Inst *at);
static void rewrite_stack_merge(Inst *at);

static int match_fold(Inst *at);
static void rewrite_fold(Inst *at);

static int match_noop(Inst *at);
static void rewrite_noop(Inst *at);

static int match_dead_scratch(Inst *at);
static void rewrite_dead_scratch(Inst *at);

static int match_jump_next(Inst *at);
static void rewrite_jump_next(Inst *at);

static int match_jump_chain(Inst *at);
static void rewrite_jump_chain(Inst *at);


static Rule builtin_rules[] = {
    {"push-pop", match_push_pop, rewrite_push_pop, 1},
    {"stack-merge", match_stack_merge, rewrite_stack_merge, 1},
    {"fold", match_fold, rewrite_fold, 1},
    {"no-op", match_noop, rewrite_noop, 1},
    {"dead-scratch", match_dead_scratch, rewrite_dead_scratch, 1},
    {"jump-next", match_jump_next, rewrite_jump_next, 1},
    {"jump-chain", match_jump_chain, rewrite_jump_chain, 1},
    {NULL, NULL, NULL, 0}};

/* ---- Rule switches ---------------------------------------------------- */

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

/* ---- Helpers ---------------------------------------------------------- */

static int is_live_instruction(const Inst *inst)
{
    return inst && inst->type == REC_INSTRUCTION && !inst->eliminated;
}

static Inst *get_list_head(Inst *node)
{
    while (node && node->prev)
        node = node->prev;

    return node;
}

static int is_reg_operand(const char *op)
{
    return op && op[0] == '$' && op[1] != '\0';
}

static int is_scratch_reg(const char *reg)
{
    return same_register(reg, "$t8") || same_register(reg, "$t9");
}

/* Parse a signed 16-bit integer immediate (decimal or 0x hex). */
static int parse_imm16(const char *text, long *out)
{
    if (!text || !text[0] || !out)
        return 0;

    char *end = NULL;
    long val = strtol(text, &end, 0);

    if (end == text || *end != '\0')
        return 0;

    if (val < -32768L || val > 32767L)
        return 0;

    *out = val;
    return 1;
}

static int fits_imm16(long val)
{
    return val >= -32768L && val <= 32767L;
}

/* Check whether `addr` refers to 0($sp) (or ($sp) / 0($29)). */
static int is_zero_sp(const char *addr)
{
    if (!addr || !addr[0])
        return 0;

    const char *open = strchr(addr, '(');
    const char *close = open ? strchr(open, ')') : NULL;

    if (!open || !close || close[1] != '\0')
        return 0;

    if (open > addr)
    {
        size_t prefix_len = (size_t)(open - addr);
        char prefix[32];

        if (prefix_len >= sizeof(prefix))
            return 0;

        memcpy(prefix, addr, prefix_len);
        prefix[prefix_len] = '\0';

        long offset = 0;
        if (!parse_imm16(prefix, &offset) || offset != 0)
            return 0;
    }

    char base[16];
    size_t base_len = (size_t)(close - open - 1);

    if (base_len == 0 || base_len >= sizeof(base))
        return 0;

    memcpy(base, open + 1, base_len);
    base[base_len] = '\0';

    return same_register(base, "$sp");
}

/* Update `inst->raw` and re-classify all IR metadata cleanly so subsequent
 * passes see accurate operands, destination, uses, memory, and control info. */
static void rewrite_inst(Inst *inst, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(inst->raw, sizeof(inst->raw), fmt, args);
    va_end(args);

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

static int label_list_contains(const Label *labels, const char *name)
{
    for (const Label *lbl = labels; lbl; lbl = lbl->next)
    {
        if (strcmp(lbl->name, name) == 0)
            return 1;
    }

    return 0;
}

/* Check whether a REC_LABEL node defines `name` (handles multi-line label
 * nodes produced when a deleted instruction carried several labels). */
static int label_node_contains(const Inst *node, const char *name)
{
    if (!node || node->type != REC_LABEL || !name || !name[0])
        return 0;

    const char *cursor = node->source;

    while (*cursor)
    {
        while (*cursor && isspace((unsigned char)*cursor))
            cursor++;

        char parsed[64];
        size_t len = 0;

        while (cursor[len] && cursor[len] != ':' &&
               cursor[len] != '\n' && len + 1 < sizeof(parsed))
        {
            parsed[len] = cursor[len];
            len++;
        }

        parsed[len] = '\0';

        if (cursor[len] == ':' && strcmp(parsed, name) == 0)
            return 1;

        const char *eol = strchr(cursor, '\n');
        if (!eol)
            break;

        cursor = eol + 1;
    }

    return 0;
}

static int is_label_targeted(const Inst *list_head, const char *name)
{
    for (const Inst *cur = list_head; cur; cur = cur->next)
    {
        if (!is_live_instruction(cur))
            continue;

        if (cur->ctrl != CTRL_BRANCH &&
            cur->ctrl != CTRL_JUMP &&
            cur->ctrl != CTRL_CALL)
            continue;

        if (strcmp(cur->target, name) == 0)
            return 1;
    }

    return 0;
}

/* Check whether a REC_LABEL node carries any label referenced by a branch,
 * jump, or call anywhere in the program. */
static int has_any_targeted_label_in_node(const Inst *list_head,
                                          const Inst *label_node)
{
    if (!label_node || label_node->type != REC_LABEL)
        return 0;

    const char *cursor = label_node->source;

    while (*cursor)
    {
        while (*cursor && isspace((unsigned char)*cursor))
            cursor++;

        char parsed[64];
        size_t len = 0;

        while (cursor[len] && cursor[len] != ':' &&
               cursor[len] != '\n' && len + 1 < sizeof(parsed))
        {
            parsed[len] = cursor[len];
            len++;
        }

        parsed[len] = '\0';

        if (cursor[len] == ':' && parsed[0] &&
            is_label_targeted(list_head, parsed))
            return 1;

        const char *eol = strchr(cursor, '\n');
        if (!eol)
            break;

        cursor = eol + 1;
    }

    return 0;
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

    const char *open = strchr(inst->addr, '(');

    if (!open)
        return 0; /* plain label: a known variable */

    char base[8];
    const char *close = strchr(open, ')');
    size_t len = close ? (size_t)(close - open - 1) : 0;

    if (len == 0 || len >= sizeof(base))
        return 1;

    memcpy(base, open + 1, len);
    base[len] = '\0';

    return !same_register(base, "$sp");
}

int is_safe(Inst *from, Inst *to)
{
    if (!from || !to)
        return 0;

    if (from == to)
        return 1;

    const Inst *list_head = get_list_head(from);

    for (Inst *current = from->next; current; current = current->next)
    {
        if (current->type == REC_DIRECTIVE)
            return 0;

        if (current->type == REC_LABEL &&
            has_any_targeted_label_in_node(list_head, current))
            return 0;

        if (is_live_instruction(current))
        {
            /* A label that something jumps to (or the start of a block). */
            if (current->block_start)
                return 0;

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

        if (current == to)
            return 1;
    }

    return 0; /* `to` is not after `from` */
}

/* ---- Peephole Rules (Issue #5) ---------------------------------------- */

/*
 * Rule: push-pop
 * Pattern:
 *   addiu $sp, $sp, -4
 *   sw    R, 0($sp)
 *   lw    S, 0($sp)
 *   addiu $sp, $sp, 4
 * Rewrites to:
 *   move  S, R
 */
static int match_push_pop_seq(Inst *i1, Inst **out_i2, Inst **out_i3,
                              Inst **out_i4)
{
    if (!is_live_instruction(i1) || strcmp(i1->op, "addiu") != 0 ||
        i1->operand_count != 3)
        return 0;

    long imm1 = 0;
    if (!same_register(i1->operands[0], "$sp") ||
        !same_register(i1->operands[1], "$sp") ||
        !parse_imm16(i1->operands[2], &imm1) || imm1 != -4)
        return 0;

    Inst *i2 = next_live(i1);
    if (!i2 || !is_safe(i1, i2) || strcmp(i2->op, "sw") != 0 ||
        i2->operand_count != 2)
        return 0;

    if (!is_reg_operand(i2->operands[0]) ||
        same_register(i2->operands[0], "$sp") ||
        !is_zero_sp(i2->operands[1]))
        return 0;

    Inst *i3 = next_live(i2);
    if (!i3 || !is_safe(i2, i3) || strcmp(i3->op, "lw") != 0 ||
        i3->operand_count != 2)
        return 0;

    if (!is_reg_operand(i3->operands[0]) ||
        same_register(i3->operands[0], "$sp") ||
        !is_zero_sp(i3->operands[1]))
        return 0;

    Inst *i4 = next_live(i3);
    if (!i4 || !is_safe(i3, i4) || strcmp(i4->op, "addiu") != 0 ||
        i4->operand_count != 3)
        return 0;

    long imm4 = 0;
    if (!same_register(i4->operands[0], "$sp") ||
        !same_register(i4->operands[1], "$sp") ||
        !parse_imm16(i4->operands[2], &imm4) || imm4 != 4)
        return 0;

    if (out_i2)
        *out_i2 = i2;
    if (out_i3)
        *out_i3 = i3;
    if (out_i4)
        *out_i4 = i4;

    return 1;
}

static int match_push_pop(Inst *at)
{
    return match_push_pop_seq(at, NULL, NULL, NULL);
}

static void rewrite_push_pop(Inst *at)
{
    Inst *i2 = NULL;
    Inst *i3 = NULL;
    Inst *i4 = NULL;

    if (!match_push_pop_seq(at, &i2, &i3, &i4))
        return;

    char reg_r[64];
    char reg_s[64];

    snprintf(reg_r, sizeof(reg_r), "%s", i2->operands[0]);
    snprintf(reg_s, sizeof(reg_s), "%s", i3->operands[0]);

    rewrite_inst(at, "move %s, %s", reg_s, reg_r);
    delete_inst(i2);
    delete_inst(i3);
    delete_inst(i4);
}

/*
 * Rule: stack-merge
 * Pattern:
 *   addiu $sp, $sp, A
 *   addiu $sp, $sp, B
 * Rewrites to:
 *   addiu $sp, $sp, A+B   (when A+B fits in signed 16-bit immediate)
 */
static int match_stack_merge_pair(Inst *i1, Inst **out_i2, long *out_sum)
{
    if (!is_live_instruction(i1) || strcmp(i1->op, "addiu") != 0 ||
        i1->operand_count != 3)
        return 0;

    long a = 0;
    if (!same_register(i1->operands[0], "$sp") ||
        !same_register(i1->operands[1], "$sp") ||
        !parse_imm16(i1->operands[2], &a))
        return 0;

    Inst *i2 = next_live(i1);
    if (!i2 || !is_safe(i1, i2) || strcmp(i2->op, "addiu") != 0 ||
        i2->operand_count != 3)
        return 0;

    long b = 0;
    if (!same_register(i2->operands[0], "$sp") ||
        !same_register(i2->operands[1], "$sp") ||
        !parse_imm16(i2->operands[2], &b))
        return 0;

    long sum = a + b;
    if (!fits_imm16(sum))
        return 0;

    if (out_i2)
        *out_i2 = i2;
    if (out_sum)
        *out_sum = sum;

    return 1;
}

static int match_stack_merge(Inst *at)
{
    return match_stack_merge_pair(at, NULL, NULL);
}

static void rewrite_stack_merge(Inst *at)
{
    Inst *i2 = NULL;
    long sum = 0;

    if (!match_stack_merge_pair(at, &i2, &sum))
        return;

    rewrite_inst(at, "addiu $sp, $sp, %ld", sum);
    delete_inst(i2);
}

/*
 * Rule: fold
 * Pattern:
 *   addiu R, R, A
 *   addiu R, R, B
 * Rewrites to:
 *   addiu R, R, A+B   (for non-$sp registers when A+B fits in 16 bits)
 */
static int match_fold_pair(Inst *i1, Inst **out_i2, long *out_sum)
{
    if (!is_live_instruction(i1) || strcmp(i1->op, "addiu") != 0 ||
        i1->operand_count != 3)
        return 0;

    if (!is_reg_operand(i1->operands[0]) ||
        !same_register(i1->operands[0], i1->operands[1]) ||
        same_register(i1->operands[0], "$sp") ||
        same_register(i1->operands[0], "$zero"))
        return 0;

    long a = 0;
    if (!parse_imm16(i1->operands[2], &a))
        return 0;

    Inst *i2 = next_live(i1);
    if (!i2 || !is_safe(i1, i2) || strcmp(i2->op, "addiu") != 0 ||
        i2->operand_count != 3)
        return 0;

    if (!same_register(i2->operands[0], i1->operands[0]) ||
        !same_register(i2->operands[1], i1->operands[0]))
        return 0;

    long b = 0;
    if (!parse_imm16(i2->operands[2], &b))
        return 0;

    long sum = a + b;
    if (!fits_imm16(sum))
        return 0;

    if (out_i2)
        *out_i2 = i2;
    if (out_sum)
        *out_sum = sum;

    return 1;
}

static int match_fold(Inst *at)
{
    return match_fold_pair(at, NULL, NULL);
}

static void rewrite_fold(Inst *at)
{
    Inst *i2 = NULL;
    long sum = 0;

    if (!match_fold_pair(at, &i2, &sum))
        return;

    char reg[64];
    snprintf(reg, sizeof(reg), "%s", at->operands[0]);

    rewrite_inst(at, "addiu %s, %s, %ld", reg, reg, sum);
    delete_inst(i2);
}

/*
 * Rule: no-op
 * Pattern:
 *   move R, R
 *   addiu R, R, 0   (also addi / subi R, R, 0)
 * Rewrites to:
 *   (deleted)
 */
static int match_noop(Inst *at)
{
    if (!is_live_instruction(at))
        return 0;

    if (strcmp(at->op, "move") == 0 && at->operand_count == 2)
    {
        return is_reg_operand(at->operands[0]) &&
               same_register(at->operands[0], at->operands[1]);
    }

    if ((strcmp(at->op, "addiu") == 0 ||
         strcmp(at->op, "addi") == 0 ||
         strcmp(at->op, "subi") == 0) &&
        at->operand_count == 3)
    {
        long imm = 0;
        return is_reg_operand(at->operands[0]) &&
               same_register(at->operands[0], at->operands[1]) &&
               parse_imm16(at->operands[2], &imm) && imm == 0;
    }

    return 0;
}

static void rewrite_noop(Inst *at)
{
    delete_inst(at);
}

/*
 * Rule: dead-scratch
 * Pattern:
 *   $t8 or $t9 written twice in the same basic block before any read.
 * Rewrites to:
 *   first write deleted
 */
static int inst_reads_register(const Inst *inst, const char *reg)
{
    for (int i = 0; i < 3; i++)
    {
        if (inst->uses[i][0] && same_register(inst->uses[i], reg))
            return 1;
    }

    /* Conservative check on operands in case of fallback classification. */
    for (int i = 0; i < inst->operand_count; i++)
    {
        if (i == 0 && inst->dest[0] &&
            same_register(inst->operands[0], inst->dest))
            continue;

        if (is_reg_operand(inst->operands[i]) &&
            same_register(inst->operands[i], reg))
            return 1;
    }

    return 0;
}

static int match_dead_scratch(Inst *at)
{
    if (!is_live_instruction(at))
        return 0;

    if (!at->dest[0] || !is_scratch_reg(at->dest))
        return 0;

    if (at->ctrl != CTRL_NORMAL || at->mem == MEM_STORE)
        return 0;

    for (Inst *cur = next_live(at); cur; cur = next_live(cur))
    {
        if (!is_safe(at, cur))
            return 0;

        /* If the scratch register is read first, the write is live. */
        if (inst_reads_register(cur, at->dest))
            return 0;

        /* If overwritten without being read, the first write is dead. */
        if (cur->dest[0] && same_register(cur->dest, at->dest))
            return 1;

        /* Do not scan across any control-flow transfer. */
        if (cur->ctrl != CTRL_NORMAL)
            return 0;
    }

    return 0;
}

static void rewrite_dead_scratch(Inst *at)
{
    delete_inst(at);
}

/*
 * Rule: jump-next
 * Pattern:
 *   j L
 *   L:
 * Rewrites to:
 *   (j L deleted; label L preserved)
 */
static int match_jump_next(Inst *at)
{
    if (!is_live_instruction(at) || strcmp(at->op, "j") != 0 ||
        at->ctrl != CTRL_JUMP || !at->target[0])
        return 0;

    for (Inst *cur = at->next; cur; cur = cur->next)
    {
        if (cur->type == REC_COMMENT || cur->type == REC_BLANK)
            continue;

        if (cur->type == REC_LABEL)
        {
            if (label_node_contains(cur, at->target))
                return 1;
            continue;
        }

        if (cur->type == REC_INSTRUCTION)
        {
            if (label_list_contains(cur->labels, at->target))
                return 1;

            if (cur->eliminated)
                continue;

            /* Reached a live instruction before finding `L:`. */
            return 0;
        }

        if (cur->type == REC_DIRECTIVE)
            return 0;
    }

    return 0;
}

static void rewrite_jump_next(Inst *at)
{
    delete_inst(at);
}

/*
 * Rule: jump-chain
 * Pattern:
 *   branch/jump to L1, where L1: j L2
 * Rewrites to:
 *   branch/jump to L2
 */
static Inst *find_instruction_at_label(Inst *list_head, const char *label)
{
    if (!list_head || !label || !label[0])
        return NULL;

    for (Inst *cur = list_head; cur; cur = cur->next)
    {
        int found = 0;

        if (cur->type == REC_LABEL && label_node_contains(cur, label))
            found = 1;
        else if ((cur->type == REC_INSTRUCTION || cur->type == REC_DIRECTIVE) &&
                 label_list_contains(cur->labels, label))
            found = 1;

        if (!found)
            continue;

        if (cur->type == REC_DIRECTIVE)
            return NULL;

        if (is_live_instruction(cur))
            return cur;

        for (Inst *scan = cur->next; scan; scan = scan->next)
        {
            if (scan->type == REC_DIRECTIVE)
                return NULL;

            if (is_live_instruction(scan))
                return scan;
        }

        return NULL;
    }

    return NULL;
}

static int resolve_jump_chain(Inst *at, char *final_target, size_t size)
{
    if (!is_live_instruction(at))
        return 0;

    if (at->ctrl != CTRL_BRANCH && at->ctrl != CTRL_JUMP)
        return 0;

    if (!at->target[0] || at->operand_count < 1)
        return 0;

    Inst *list_head = get_list_head(at);
    char visited[32][64];
    int visited_count = 0;

    snprintf(visited[visited_count++], 64, "%s", at->target);

    const char *current_label = at->target;
    const char *resolved = NULL;

    while (visited_count < 32)
    {
        Inst *target_inst = find_instruction_at_label(list_head, current_label);

        if (!target_inst || strcmp(target_inst->op, "j") != 0 ||
            target_inst->ctrl != CTRL_JUMP || !target_inst->target[0])
            break;

        const char *next_label = target_inst->target;

        /* Stop if this would form a self-loop or revisit an already-seen label. */
        if (label_list_contains(at->labels, next_label))
            break;

        int seen = 0;
        for (int i = 0; i < visited_count; i++)
        {
            if (strcmp(visited[i], next_label) == 0)
            {
                seen = 1;
                break;
            }
        }

        if (seen)
            break;

        snprintf(visited[visited_count++], 64, "%s", next_label);
        resolved = next_label;
        current_label = next_label;
    }

    if (!resolved || strcmp(resolved, at->target) == 0)
        return 0;

    if (final_target && size > 0)
        snprintf(final_target, size, "%s", resolved);

    return 1;
}

static int match_jump_chain(Inst *at)
{
    return resolve_jump_chain(at, NULL, 0);
}

static void rewrite_jump_chain(Inst *at)
{
    char new_target[64];

    if (!resolve_jump_chain(at, new_target, sizeof(new_target)))
        return;

    if (at->operand_count == 1)
    {
        rewrite_inst(at, "%s %s", at->op, new_target);
    }
    else if (at->operand_count == 2)
    {
        rewrite_inst(at, "%s %s, %s", at->op, at->operands[0], new_target);
    }
    else if (at->operand_count >= 3)
    {
        rewrite_inst(at, "%s %s, %s, %s",
                     at->op, at->operands[0], at->operands[1], new_target);
    }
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