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

/* Remove comments beginning with '#'. */
static void remove_comment(char *line)
{
    char *comment = strchr(line, '#');

    if (comment)
        *comment = '\0';
}

static int is_directive(const char *line)
{
    return line[0] == '.';
}

static int extract_label(char *line, char *label, size_t label_size)
{
    char *colon = strchr(line, ':');

    if (!colon)
        return 0;

    *colon = '\0';

    char *name = trim(line);

    if (*name == '\0')
        return 0;

    snprintf(label, label_size, "%s", name);

    char *remaining = trim(colon + 1);

    memmove(line, remaining, strlen(remaining) + 1);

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
        "beqz", "bnez",
        "blez", "bgtz", "bltz", "bgez",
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

    if (strcmp(op, "li") == 0 || strcmp(op, "la") == 0)
    {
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
        strcmp(op, "sh") == 0)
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

    if (strcmp(op, "syscall") == 0)
    {
        inst->ctrl = CTRL_SYSCALL;
        return;
    }
}

Inst *read_mips(const char *path)
{
    FILE *file = fopen(path, "r");

    if (!file)
    {
        perror(path);
        return NULL;
    }

    Inst *head = NULL;
    Inst *tail = NULL;

    char line[1024];
    char pending_label[64] = "";

    while (fgets(line, sizeof(line), file))
    {
        size_t len = strlen(line);

        if (len == sizeof(line) - 1 && line[len - 1] != '\n')
        {
            fprintf(stderr, "Error: line too long in %s\n", path);
            fclose(file);

            while (head)
            {
                Inst *next = head->next;
                free(head);
                head = next;
            }

            return NULL;
        }

        remove_comment(line);

        char *current = trim(line);

        if (*current == '\0')
            continue;

        char label[64] = "";

        if (extract_label(current, label, sizeof(label)))
        {
            snprintf(
                pending_label,
                sizeof(pending_label),
                "%s",
                label);

            current = trim(current);
        }

        if (*current == '\0')
            continue;

        if (is_directive(current))
        {
            pending_label[0] = '\0';
            continue;
        }

        Inst *inst = calloc(1, sizeof(*inst));

        if (!inst)
        {
            perror("calloc");
            fclose(file);

            while (head)
            {
                Inst *next = head->next;
                free(head);
                head = next;
            }

            return NULL;
        }

        snprintf(
            inst->label,
            sizeof(inst->label),
            "%s",
            pending_label);

        snprintf(
            inst->raw,
            sizeof(inst->raw),
            "%s",
            current);

        classify_instruction(inst);

        pending_label[0] = '\0';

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
        fclose(file);

        while (head)
        {
            Inst *next = head->next;
            free(head);
            head = next;
        }

        return NULL;
    }

    fclose(file);

    return head;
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
