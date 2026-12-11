#include "inst.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void tokenize_operands(Inst *inst);

static char *trim(char *str)
{
    while (isspace((unsigned char)*str))
        str++;

    if (*str == '\0')
        return str;

    char *end = str + strlen(str) - 1;

    while (end > str && isspace((unsigned char)*end))
        end--;

    end[1] = '\0';

    return str;
}

static int is_blank_line(const char *line)
{
    while (*line)
    {
        if (!isspace((unsigned char)*line))
            return 0;

        line++;
    }

    return 1;
}

void free_labels(Label *labels)
{
    while (labels)
    {
        Label *next = labels->next;
        free(labels);
        labels = next;
    }
}

void free_instructions(Inst *list)
{
    while (list)
    {
        Inst *next = list->next;
        free_labels(list->labels);
        free(list);
        list = next;
    }
}

static int append_label(Label **labels, const char *name)
{
    Label *label = calloc(1, sizeof(*label));

    if (!label)
        return 0;

    snprintf(label->name, sizeof(label->name), "%s", name);

    Label **tail = labels;

    while (*tail)
        tail = &(*tail)->next;

    *tail = label;

    return 1;
}

/* Remove comments beginning with '#' outside quoted strings. */
static void remove_comment(char *line)
{
    int in_string = 0;
    int escaped = 0;

    for (char *current = line; *current; current++)
    {
        if (escaped)
        {
            escaped = 0;
            continue;
        }

        if (in_string && *current == '\\')
        {
            escaped = 1;
            continue;
        }

        if (*current == '"')
        {
            in_string = !in_string;
            continue;
        }

        if (*current == '#' && !in_string)
        {
            *current = '\0';
            return;
        }
    }
}

/* Check whether a line is an assembly directive. */
static int is_directive(const char *line)
{
    return line[0] == '.';
}

/* Extract a label only when the colon follows the first token. */
static int extract_label(char *line, char *label, size_t label_size)
{
    char *start = line;

    while (isspace((unsigned char)*start))
        start++;

    char *colon = strchr(start, ':');

    if (!colon || colon == start)
        return 0;

    /* A label cannot contain whitespace before its colon. */
    for (char *current = start; current < colon; current++)
    {
        if (isspace((unsigned char)*current))
            return 0;
    }

    size_t length = (size_t)(colon - start);

    if (length >= label_size)
        return 0;

    memcpy(label, start, length);
    label[length] = '\0';

    memmove(line, colon + 1, strlen(colon + 1) + 1);

    return 1;
}

/* Check whether an operand represents a register. */
static int is_register(const char *operand)
{
    if (!operand || operand[0] != '$' || operand[1] == '\0')
        return 0;

    for (int i = 1; operand[i]; i++)
    {
        if (!isalnum((unsigned char)operand[i]))
            return 0;
    }

    return 1;
}

/* Convert a general-purpose register name to its register number. */
static int register_number(const char *reg)
{
    if (!is_register(reg))
        return -1;

    const char *name = reg + 1;

    static const char *aliases[] = {
        "zero", "at", "v0", "v1",
        "a0", "a1", "a2", "a3",
        "t0", "t1", "t2", "t3", "t4", "t5", "t6", "t7",
        "s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7",
        "t8", "t9", "k0", "k1", "gp", "sp", "fp", "ra"};

    for (int i = 0; i < 32; i++)
    {
        if (strcmp(name, aliases[i]) == 0)
            return i;
    }

    if (strcmp(name, "s8") == 0)
        return 30;

    char *end;
    long number = strtol(name, &end, 10);

    if (*name != '\0' && *end == '\0' && number >= 0 && number <= 31)
        return (int)number;

    return -1;
}

/* Compare registers by their architectural register number. */
int same_register(const char *a, const char *b)
{
    if (!a || !b)
        return a == b;

    int reg_a = register_number(a);
    int reg_b = register_number(b);

    if (reg_a >= 0 && reg_b >= 0)
        return reg_a == reg_b;

    return strcmp(a, b) == 0;
}

/* Set the destination register. */
static void set_dest(Inst *inst, const char *operand)
{
    if (is_register(operand))
        snprintf(inst->dest, sizeof(inst->dest), "%s", operand);
}

/* Add a source register, avoiding non-register operands. */
static void add_use(Inst *inst, const char *operand)
{
    if (!is_register(operand))
        return;

    for (int i = 0; i < 3; i++)
    {
        if (inst->uses[i][0] == '\0')
        {
            snprintf(inst->uses[i], sizeof(inst->uses[i]), "%s", operand);
            return;
        }
    }
}

/* Extract the base register from an address such as 8($sp). */
static void add_base_register(Inst *inst, const char *address)
{
    const char *start = strchr(address, '(');
    const char *end = strchr(address, ')');

    if (!start || !end || end <= start + 1)
        return;

    char base[8] = {0};
    size_t len = (size_t)(end - start - 1);

    if (len >= sizeof(base))
        return;

    memcpy(base, start + 1, len);
    add_use(inst, base);
}

static int is_branch(const char *op)
{
    const char *branches[] = {
        "b", "beq", "bne",
        "ble", "blt", "bge", "bgt",
        "bleu", "bltu", "bgeu", "bgtu",
        "beqz", "bnez",
        "blez", "bgtz", "bltz", "bgez",
        "bc1t", "bc1f",
        NULL};

    for (int i = 0; branches[i]; i++)
    {
        if (strcmp(op, branches[i]) == 0)
            return 1;
    }

    return 0;
}

void classify_instruction(Inst *inst)
{
    if (!inst)
        return;

    sscanf(inst->raw, "%15s", inst->op);
    tokenize_operands(inst);

    const char *op = inst->op;

    /* R-type arithmetic and logical instructions. */
    const char *r_type[] = {
        "add", "addu", "sub", "subu",
        "and", "or", "xor", "nor",
        "slt", "sltu", "mul",
        "sll", "srl", "sra",
        NULL};

    for (int i = 0; r_type[i]; i++)
    {
        if (strcmp(op, r_type[i]) == 0)
        {
            if (inst->operand_count >= 3)
            {
                set_dest(inst, inst->operands[0]);
                add_use(inst, inst->operands[1]);
                add_use(inst, inst->operands[2]);
            }
            return;
        }
    }

    /* Immediate arithmetic instructions. */
    const char *immediate[] = {
        "addi", "addiu", "subi",
        "andi", "ori", "xori",
        "slti", "sltiu",
        NULL};

    for (int i = 0; immediate[i]; i++)
    {
        if (strcmp(op, immediate[i]) == 0)
        {
            if (inst->operand_count >= 2)
            {
                set_dest(inst, inst->operands[0]);
                add_use(inst, inst->operands[1]);
            }
            return;
        }
    }

    /* Move, load-immediate and load-address. */
    if (strcmp(op, "move") == 0)
    {
        set_dest(inst, inst->operands[0]);
        add_use(inst, inst->operands[1]);
        return;
    }

    if (strcmp(op, "li") == 0)
    {
        if (inst->operand_count >= 2)
            set_dest(inst, inst->operands[0]);

        return;
    }

    if (strcmp(op, "la") == 0)
    {
        if (inst->operand_count >= 2)
        {
            set_dest(inst, inst->operands[0]);
            add_base_register(inst, inst->operands[1]);
        }

        return;
    }

    /* Instructions that write to a GPR destination. */
    if (strcmp(op, "lui") == 0)
    {
        if (inst->operand_count >= 2)
            set_dest(inst, inst->operands[0]);

        return;
    }

    if (strcmp(op, "mfhi") == 0 || strcmp(op, "mflo") == 0)
    {
        if (inst->operand_count >= 1)
            set_dest(inst, inst->operands[0]);

        return;
    }

    /* Memory loads. */
    if (strcmp(op, "lw") == 0 ||
        strcmp(op, "lb") == 0 ||
        strcmp(op, "lh") == 0 ||
        strcmp(op, "lbu") == 0 ||
        strcmp(op, "lhu") == 0)
    {
        if (inst->operand_count >= 2)
        {
            inst->mem = MEM_LOAD;
            set_dest(inst, inst->operands[0]);

            snprintf(inst->addr, sizeof(inst->addr),
                     "%s", inst->operands[1]);

            add_base_register(inst, inst->operands[1]);
        }
        return;
    }

    /* Memory stores. */
    if (strcmp(op, "sw") == 0 ||
        strcmp(op, "sb") == 0 ||
        strcmp(op, "sh") == 0 ||
        strcmp(op, "swc1") == 0 ||
        strcmp(op, "sdc1") == 0)
    {
        if (inst->operand_count >= 2)
        {
            inst->mem = MEM_STORE;
            add_use(inst, inst->operands[0]);

            snprintf(inst->addr, sizeof(inst->addr),
                     "%s", inst->operands[1]);

            add_base_register(inst, inst->operands[1]);
        }
        return;
    }

    /* Conditional branches. The final operand is the target. */
    if (is_branch(op))
    {
        inst->ctrl = CTRL_BRANCH;

        if (inst->operand_count > 0)
        {
            snprintf(inst->target, sizeof(inst->target),
                     "%s", inst->operands[inst->operand_count - 1]);

            for (int i = 0; i < inst->operand_count - 1; i++)
                add_use(inst, inst->operands[i]);
        }
        return;
    }

    if (strcmp(op, "j") == 0)
    {
        inst->ctrl = CTRL_JUMP;
        snprintf(inst->target, sizeof(inst->target),
                 "%s", inst->operands[0]);
        return;
    }

    if (strcmp(op, "jal") == 0)
    {
        inst->ctrl = CTRL_CALL;
        set_dest(inst, "$ra");

        snprintf(inst->target, sizeof(inst->target),
                 "%s", inst->operands[0]);
        return;
    }

    if (strcmp(op, "jr") == 0)
    {
        inst->ctrl = CTRL_RETURN;
        add_use(inst, inst->operands[0]);
        return;
    }

    if (strcmp(op, "jalr") == 0)
    {
        inst->ctrl = CTRL_CALL;

        if (inst->operand_count == 1)
        {
            set_dest(inst, "$ra");
            add_use(inst, inst->operands[0]);
        }
        else if (inst->operand_count >= 2)
        {
            set_dest(inst, inst->operands[0]);
            add_use(inst, inst->operands[1]);
        }

        return;
    }

    if (strcmp(op, "syscall") == 0)
    {
        inst->ctrl = CTRL_SYSCALL;
        return;
    }

    /* Conservative fallback for unknown instructions. */
    if (inst->operand_count >= 1)
        set_dest(inst, inst->operands[0]);
}

static int append_source_line(
    Inst **head,
    Inst **tail,
    RecType type,
    const char *source)
{
    Inst *inst = calloc(1, sizeof(*inst));

    if (!inst)
    {
        perror("calloc");
        return 0;
    }

    inst->type = type;
    inst->block_start = 0;

    snprintf(
        inst->source,
        sizeof(inst->source),
        "%s",
        source);

    inst->prev = *tail;

    if (*tail)
        (*tail)->next = inst;
    else
        *head = inst;

    *tail = inst;

    return 1;
}
Inst *read_mips(const char *path)
{
    FILE *file = fopen(path, "r");

    if (!file)
    {
        perror(path);
        return NULL;
    }

    Inst *list = read_mips_file(file, path);

    fclose(file);
    return list;
}

Inst *read_mips_file(FILE *file, const char *path)
{
    Inst *head = NULL;
    Inst *tail = NULL;

    char line[1024];
    Label *pending_labels = NULL;

    for (;;)
    {
        long offset = ftell(file);

        if (!fgets(line, sizeof(line), file))
            break;

        char original[1024];
        snprintf(original, sizeof(original), "%s", line);

        size_t len = strlen(line);

        if (len == sizeof(line) - 1 && line[len - 1] != '\n')
        {
            fprintf(stderr, "Error: line too long in %s\n", path);
            goto allocation_error;
        }

        remove_comment(line);
        char *current = trim(line);

        /* Preserve blank lines and comments. */
        if (*current == '\0')
        {
            RecType type = is_blank_line(original)
                                ? REC_BLANK
                                : REC_COMMENT;

            if (!append_source_line(&head, &tail, type, original))
                goto allocation_error;

            tail->offset = offset;
            continue;
        }

        /* Extract labels before checking for directives. */
        char label[64] = "";

        if (extract_label(current, label, sizeof(label)))
        {
            if (!append_label(&pending_labels, label))
                goto allocation_error;

            current = trim(current);

            /* Preserve label-only lines. */
            if (*current == '\0')
            {
                if (!append_source_line(
                        &head, &tail, REC_LABEL, original))
                    goto allocation_error;

                tail->offset = offset;
                continue;
            }
        }

        /* Preserve directives, including lines containing labels. */
        if (is_directive(current))
        {
            if (!append_source_line(
                    &head, &tail, REC_DIRECTIVE, original))
                goto allocation_error;

            tail->offset = offset;
            tail->labels = pending_labels;

            if (pending_labels)
            {
                snprintf(tail->label, sizeof(tail->label),
                         "%s", pending_labels->name);
            }

            pending_labels = NULL;
            continue;
        }

        /* Create an instruction node. */
        Inst *inst = calloc(1, sizeof(*inst));

        if (!inst)
        {
            perror("calloc");
            goto allocation_error;
        }

        inst->type = REC_INSTRUCTION;
        inst->offset = offset;

        snprintf(inst->source, sizeof(inst->source), "%s", original);
        snprintf(inst->raw, sizeof(inst->raw), "%s", current);

        /* Attach all pending labels to this instruction. */
        inst->labels = pending_labels;
        pending_labels = NULL;

        if (inst->labels)
        {
            snprintf(inst->label, sizeof(inst->label),
                     "%s", inst->labels->name);
        }

        classify_instruction(inst);

        inst->prev = tail;

        if (tail)
            tail->next = inst;
        else
            head = inst;

        tail = inst;
    }

    if (ferror(file))
    {
        perror("Error reading file");
        goto allocation_error;
    }

    free_labels(pending_labels);

    return head;

allocation_error:
    free_instructions(head);
    free_labels(pending_labels);
    return NULL;
}
static void tokenize_operands(Inst *inst)
{
    char buffer[512];

    snprintf(buffer, sizeof(buffer), "%s", inst->raw);

    /* Skip the opcode. */
    char *cursor = buffer;

    while (*cursor && !isspace((unsigned char)*cursor))
        cursor++;

    while (isspace((unsigned char)*cursor))
        cursor++;

    if (*cursor == '\0')
        return;

    char *token = strtok(cursor, ",");

    while (token && inst->operand_count < 4)
    {
        token = trim(token);

        snprintf(
            inst->operands[inst->operand_count],
            sizeof(inst->operands[0]),
            "%s",
            token);

        inst->operand_count++;

        token = strtok(NULL, ",");
    }
}

/* ---- Writer ----------------------------------------------------------- */

#define MAX_LINE_LABELS 8

/* The labels a source line starts with ("a: b: lw ..."), and in rest the
 * text after them without the comment, as read_mips() stores it in raw. */
static int line_labels(const char *source, char names[][64], char *rest,
                       size_t rest_size)
{
    char buffer[1024];
    int count = 0;

    snprintf(buffer, sizeof(buffer), "%s", source);
    remove_comment(buffer);

    while (count < MAX_LINE_LABELS &&
           extract_label(buffer, names[count], 64))
        count++;

    snprintf(rest, rest_size, "%s", trim(buffer));
    return count;
}

static int was_printed(const Label *printed, const char *name)
{
    for (; printed; printed = printed->next)
    {
        if (strcmp(printed->name, name) == 0)
            return 1;
    }

    return 0;
}

/* Print "name:" unless it was printed before. */
static void print_label(FILE *out, Label **printed, const char *name)
{
    if (was_printed(*printed, name))
        return;

    fprintf(out, "%s:\n", name);
    append_label(printed, name);
}

/* Print a source line as it was read, with a newline at the end. */
static void print_source(FILE *out, const char *source)
{
    size_t len = strlen(source);

    fputs(source, out);

    if (len == 0 || source[len - 1] != '\n')
        fputc('\n', out);
}

/* The screen column after the first n characters of s (tabs every 8). */
static int column_of(const char *s, size_t n)
{
    int col = 0;

    for (size_t i = 0; i < n && s[i]; i++)
        col = s[i] == '\t' ? (col / 8 + 1) * 8 : col + 1;

    return col;
}

static void pad_to(FILE *out, int *col, int want)
{
    if (want <= *col)
        want = *col + 1;

    for (; *col < want; (*col)++)
        fputc(' ', out);
}

/* Print `text` (an instruction or directive, without labels) laid out like
 * the source line it replaces: the same indent, the operands and the
 * comment at the same columns, the comment kept. The first `nlabels`
 * labels of the source line are kept when keep_labels is 1, else they
 * become spaces (they were printed on their own lines). */
static void print_like(FILE *out, const char *source, int nlabels,
                       int keep_labels, const char *text)
{
    char line[1024], code[1024];
    size_t end, start = 0, op_end, args;
    const char *comment, *text_args;
    int col;

    snprintf(line, sizeof(line), "%s", source);
    line[strcspn(line, "\r\n")] = '\0';
    snprintf(code, sizeof(code), "%s", line);
    remove_comment(code);
    end = strlen(code);
    comment = line[end] == '#' ? line + end : NULL;

    /* skip the labels, then the old instruction's name */
    for (int i = 0; i < nlabels; i++)
    {
        char *colon;

        while (isspace((unsigned char)code[start]))
            start++;
        colon = strchr(code + start, ':');
        if (!colon)
            break;
        start = (size_t)(colon - code) + 1;
    }
    while (isspace((unsigned char)code[start]))
        start++;
    op_end = start;
    while (code[op_end] && !isspace((unsigned char)code[op_end]))
        op_end++;
    args = op_end;
    while (isspace((unsigned char)code[args]))
        args++;

    for (size_t i = 0; i < start; i++)
        fputc(keep_labels || isspace((unsigned char)line[i]) ? line[i] : ' ', out);
    col = column_of(line, start);

    /* the new name, then its operands where the old ones started */
    text_args = text + strcspn(text, " \t");
    fprintf(out, "%.*s", (int)(text_args - text), text);
    col += (int)(text_args - text);
    while (isspace((unsigned char)*text_args))
        text_args++;
    if (*text_args)
    {
        pad_to(out, &col, code[args] ? column_of(line, args) : 0);
        fputs(text_args, out);
        col += (int)strlen(text_args);
    }

    if (comment)
    {
        pad_to(out, &col, column_of(line, end));
        fputs(comment, out);
    }
    fputc('\n', out);
}

/* Write the list back as MIPS text. A line that no rule changed comes out
 * exactly as it was read (spacing and comment included); a changed line is
 * written from raw, laid out like the line it replaces (print_like). Every label is written once: a label of
 * a deleted instruction moves to the next one (sweep_eliminated), so it can
 * show up again in a later labels list. */
void write_mips(const Inst *list, FILE *out)
{
    Label *printed = NULL;

    for (const Inst *node = list; node; node = node->next)
    {
        char names[MAX_LINE_LABELS][64];
        char rest[1024];
        int count, fresh = 1;

        if (node->type == REC_BLANK || node->type == REC_COMMENT)
        {
            print_source(out, node->source);
            continue;
        }

        count = line_labels(node->source, names, rest, sizeof(rest));

        for (int i = 0; i < count; i++)
        {
            if (was_printed(printed, names[i]))
                fresh = 0;
        }

        if (node->type == REC_INSTRUCTION)
        {
            if (node->eliminated)
            {
                /* Not swept: the instruction goes, its labels stay. */
                for (int i = 0; i < count; i++)
                    print_label(out, &printed, names[i]);

                for (const Label *l = node->labels; l; l = l->next)
                    print_label(out, &printed, l->name);

                continue;
            }

            /* Labels inherited from a deleted instruction. */
            for (const Label *l = node->labels; l; l = l->next)
            {
                int on_this_line = 0;

                for (int i = 0; i < count; i++)
                {
                    if (strcmp(names[i], l->name) == 0)
                        on_this_line = 1;
                }

                if (!on_this_line)
                    print_label(out, &printed, l->name);
            }

            if (fresh)
            {
                if (strcmp(rest, node->raw) == 0)
                    print_source(out, node->source);
                else
                    print_like(out, node->source, count, 1, node->raw);

                for (int i = 0; i < count; i++)
                    append_label(&printed, names[i]);
            }
            else
            {
                for (int i = 0; i < count; i++)
                    print_label(out, &printed, names[i]);

                print_like(out, node->source, count, 0, node->raw);
            }

            continue;
        }

        /* REC_LABEL and REC_DIRECTIVE */
        if (fresh)
        {
            print_source(out, node->source);

            for (int i = 0; i < count; i++)
                append_label(&printed, names[i]);
        }
        else
        {
            for (int i = 0; i < count; i++)
                print_label(out, &printed, names[i]);

            if (rest[0])
                print_like(out, node->source, count, 0, rest);
        }
    }

    free_labels(printed);
}
