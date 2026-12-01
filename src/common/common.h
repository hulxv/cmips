#ifndef CISCIFY_COMMON_H
#define CISCIFY_COMMON_H

/* Shared types for the unfold step (parser, template engine, code-size model).
 * Owned by issue #1: agree on any change with the owners of #2 and the listing. */

typedef enum { K_REG, K_IMM, K_MEM, K_NAME, K_FREG } Kind;

typedef struct {
    char text[64];      /* operand as it goes into MIPS: "0($s0)"   */
    Kind kind;
    char prefix[64];    /* line before, e.g. "sll $t8, $t0, 2"      */
    char suffix[64];    /* line after,  e.g. "addiu $s0, $s0, 4"    */
    int  cisc_bytes;
    int  col;           /* column in the source line, from 1        */
} Operand;

typedef struct {
    int     src_line;
    char    raw[512];
    char    label[64];
    char    op[16];
    int     op_col;     /* column of the mnemonic, from 1           */
    int     nops;
    Operand ops[4];
} Line;

typedef enum { LINE_CODE, LINE_DIRECTIVE, LINE_INST_START,
               LINE_INST_BODY, LINE_INST_END, LINE_INCLUDE } LineType;

/* Command line options shared by unfold and opt. Only the fields the
 * template engine needs so far; the driver adds the rest. */
#define MAX_DIRS 16

typedef struct {
    const char *include_dirs[MAX_DIRS];   /* -I, in order          */
    int         ninclude;
    const char *rt_dir;                   /* -L, default "rt"      */
    int         werror;                   /* -Werror               */
    int         no_warn;                  /* -w                    */
} Options;

#endif
