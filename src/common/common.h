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

/* Optimizer rules, switched with -f<name> / -fno-<name>. The names are in
 * the same order in main.c. */
typedef enum {
    RULE_FORWARD, RULE_RELOAD, RULE_PUSH_POP, RULE_STACK_MERGE, RULE_FOLD,
    RULE_NO_OP, RULE_DEAD_SCRATCH, RULE_JUMP_NEXT, RULE_JUMP_CHAIN,
    RULE_COUNT
} Rule;

/* "forward", "reload", ...: the names for -f<name>, in Rule order
 * (src/opt/opt.c). */
extern const char *const rule_names[RULE_COUNT];

/* Command line options shared by unfold and opt. */
#define MAX_DIRS 16
#define MAX_DEFS 32

typedef struct {
    const char *include_dirs[MAX_DIRS];   /* -I in order, then the
                                             built-in templates folder */
    int         ninclude;
    const char *rt_dir;                   /* -L, default <root>/rt */
    int         werror;                   /* -Werror               */
    int         no_warn;                  /* -w                    */
    int         wall;                     /* -Wall                 */
    const char *output;                   /* -o; NULL = default name,
                                             "-" = stdout          */
    int         opt_level;                /* -O0 / -O1             */
    int         rules[RULE_COUNT];        /* 1 = rule runs (set by
                                             -O1 and -f/-fno-)     */
    int         save_temps;               /* -save-temps           */
    int         listing;                  /* --listing given       */
    const char *listing_file;             /* --listing=<file>;
                                             NULL = default name   */
    const char *target;                   /* -target=<name>, default
                                             "mars"                */
    int         ndefs;                    /* -D NAME=number        */
    char        def_name[MAX_DEFS][32];
    char        def_value[MAX_DEFS][32];
} Options;

#endif
