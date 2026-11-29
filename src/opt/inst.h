#ifndef CISCIFY_INST_H
#define CISCIFY_INST_H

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

typedef struct Inst
{
    int block_start;

    char label[64];
    char op[16];

    char operands[4][64];
    int operand_count;

    char dest[8];
    char uses[3][8];

    MemType mem;
    char addr[64];

    CtrlType ctrl;
    char target[64];

    char raw[512];

    struct Inst *prev;
    struct Inst *next;
} Inst;

Inst *read_mips(const char *path);

void classify_instruction(Inst *inst);

#endif
