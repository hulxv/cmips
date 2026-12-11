#ifndef CISCIFY_INST_H
#define CISCIFY_INST_H

#include <stdio.h>

typedef enum
{
    MEM_NONE,
    MEM_LOAD,
    MEM_STORE
} MemType;

typedef enum
{
    CTRL_NORMAL,
    CTRL_BRANCH,
    CTRL_JUMP,
    CTRL_CALL,
    CTRL_RETURN,
    CTRL_SYSCALL
} CtrlType;

typedef struct Label
{
    char name[64];
    struct Label *next;
} Label;

typedef enum
{
    REC_INSTRUCTION,
    REC_DIRECTIVE,
    REC_COMMENT,
    REC_BLANK,
    REC_LABEL
} RecType;

typedef struct Inst
{
    RecType type;
    int block_start;
    int eliminated;

    char label[64];
    Label *labels;
    char op[16];

    char operands[4][64];
    int operand_count;

    char dest[8];
    char uses[3][8];

    MemType mem;
    char addr[64];

    CtrlType ctrl;
    char target[64];

    char source[1024];
    char raw[512];
    long offset;        /* where the line started in the input (ftell) */

    struct Inst *prev;
    struct Inst *next;
} Inst;

Inst *read_mips(const char *path);
Inst *read_mips_file(FILE *file, const char *name);
void write_mips(const Inst *list, FILE *out);

int same_register(const char *a, const char *b);

void free_labels(Label *labels);

void classify_instruction(Inst *inst);

void free_instructions(Inst *list);

#endif
