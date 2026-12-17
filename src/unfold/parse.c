#include "unfold/parse.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common/strutil.h"

static const char *cur_file = "<input>";
static int in_inst = 0;
static int inst_line = 0;
static int inst_col = 0;
static int n_errors = 0;

/* file:line:col: error: message (like gcc). col counts from 1. */
static void error(int line_no, int col, const char *fmt, ...)
{
    va_list ap;
    fprintf(stderr, "%s:%d:%d: error: ", cur_file, line_no, col);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    n_errors++;
}

void parse_begin(const char *file)
{
    cur_file = file ? file : "<input>";
    in_inst = 0;
    inst_line = 0;
    inst_col = 0;
    n_errors = 0;
}

int parse_end(void)
{
    if (in_inst) {
        error(inst_line, inst_col, "'.inst' block has no '.end_inst'");
        in_inst = 0;
    }
    return n_errors;
}

int parse_errors(void)
{
    return n_errors;
}

/* ---- small helpers ---------------------------------------------------- */

static int copy_to(char *dst, size_t n, const char *src)
{
    size_t len = strlen(src);
    if (len >= n) return 0;
    memcpy(dst, src, len + 1);
    return 1;
}

static void trim_in_place(char *s)
{
    char *t = trim(s);
    if (t != s) memmove(s, t, strlen(t) + 1);
}

static int starts_word(const char *p, const char *w)
{
    size_t n = strlen(w);
    return strncmp(p, w, n) == 0 && (p[n] == '\0' || isspace((unsigned char)p[n]));
}

/* name+N or name-N, like arr+4 */
static int is_name_offset(const char *s)
{
    char name[64];
    const char *sign = strpbrk(s, "+-");
    long long v;
    size_t n;

    if (!sign || sign == s) return 0;
    n = (size_t)(sign - s);
    if (n >= sizeof name) return 0;
    memcpy(name, s, n);
    name[n] = '\0';
    return is_name(name) && is_number(sign, &v);
}

/* Registers that belong to the tool: user code must not touch them. */
static int check_user_reg(const char *r, int line_no, int col)
{
    static const char *const reserved[] = { "$t8", "$t9", "$at", "$f30" };
    size_t i;
    int bad = 0;

    for (i = 0; i < sizeof reserved / sizeof reserved[0]; i++)
        if (strcmp(r, reserved[i]) == 0) bad = 1;

    if (isdigit((unsigned char)r[1])) {           /* $1 = $at, $24 = $t8, $25 = $t9 */
        int num = atoi(r + 1);
        if (num == 1 || num == 24 || num == 25) bad = 1;
    }
    if (bad) {
        error(line_no, col, "%s is reserved for ciscify; use another register", r);
        return 0;
    }
    return 1;
}

/* ---- operands --------------------------------------------------------- */

/* Memory operand: off(reg), off(reg*N), (reg)+.  col = column of s[0]. */
static int classify_mem(const char *s, Operand *op, int line_no, int col)
{
    const char *open = strchr(s, '(');
    const char *close = strrchr(s, ')');
    const char *tail, *ip, *ostar;
    char off[48], inner[48], reg[8];
    char *star;
    size_t n;
    int off_bytes = 0, post = 0, reg_col;
    long long v;

    if (!open || !close || close < open) {
        error(line_no, col, "missing ')' in memory operand '%s'", s);
        return -1;
    }

    n = (size_t)(open - s);
    if (n >= sizeof off) { error(line_no, col, "offset too long in '%s'", s); return -1; }
    memcpy(off, s, n);
    off[n] = '\0';
    trim_in_place(off);

    n = (size_t)(close - open - 1);
    if (n >= sizeof inner) { error(line_no, col + (int)(open - s) + 1, "register part too long in '%s'", s); return -1; }
    memcpy(inner, open + 1, n);
    inner[n] = '\0';
    trim_in_place(inner);

    ip = open + 1;                                /* first character of the register */
    while (isspace((unsigned char)*ip)) ip++;
    reg_col = col + (int)(ip - s);

    tail = close + 1;
    while (isspace((unsigned char)*tail)) tail++;
    if (*tail == '+') {
        post = 1;
        tail++;
        while (isspace((unsigned char)*tail)) tail++;
    }
    if (*tail) {
        error(line_no, col + (int)(tail - s), "unexpected '%s' after ')' in '%s'", tail, s);
        return -1;
    }

    if (off[0] == '\0') off_bytes = 0;
    else if (is_number(off, &v)) off_bytes = (v == 0) ? 0 : (fits16(v) ? 2 : 4);
    else if (is_name(off) || is_name_offset(off)) off_bytes = 4;      /* arr, arr+4 */
    else { error(line_no, col, "bad offset '%s' in '%s'", off, s); return -1; }

    if (post && off[0] != '\0') {
        error(line_no, col, "post-increment must look like ($reg)+, got '%s'", s);
        return -1;
    }

    star = strchr(inner, '*');
    if (star) {                                   /* arr($t0*4) */
        char scale_txt[16];
        const char *sp;
        int shift, scale_col;

        ostar = strchr(open, '*');                /* same '*' in the original text */
        sp = ostar + 1;
        while (isspace((unsigned char)*sp)) sp++;
        scale_col = col + (int)(sp - s);

        if (post) { error(line_no, col + (int)(ostar - s), "cannot combine '*' and '+' in '%s'", s); return -1; }
        *star = '\0';
        if (strlen(star + 1) >= sizeof scale_txt) { error(line_no, scale_col, "bad scale in '%s'", s); return -1; }
        strcpy(scale_txt, star + 1);
        trim_in_place(scale_txt);
        trim_in_place(inner);

        if (!is_number(scale_txt, &v) || !(v == 1 || v == 2 || v == 4 || v == 8)) {
            error(line_no, col, "scale must be 1, 2, 4 or 8 in '%s'", s);
            return -1;
        }
        shift = (v == 1) ? 0 : (v == 2) ? 1 : (v == 4) ? 2 : 3;

        if (!is_register(inner)) { error(line_no, reg_col, "bad index register '%s' in '%s'", inner, s); return -1; }
        if (!check_user_reg(inner, line_no, reg_col)) return -1;
        copy_to(reg, sizeof reg, inner);

        snprintf(op->text, sizeof op->text, "%s($t8)", off);
        if (shift == 0) snprintf(op->prefix, sizeof op->prefix, "move $t8, %s", reg);
        else            snprintf(op->prefix, sizeof op->prefix, "sll $t8, %s, %d", reg, shift);
        op->cisc_bytes = 5;
    } else {                                      /* off(reg) or (reg)+ */
        if (!is_register(inner)) { error(line_no, reg_col, "bad base register '%s' in '%s'", inner, s); return -1; }
        if (!check_user_reg(inner, line_no, reg_col)) return -1;
        copy_to(reg, sizeof reg, inner);

        if (post) {
            snprintf(op->text, sizeof op->text, "0(%s)", reg);
            snprintf(op->suffix, sizeof op->suffix, "addiu %s, %s, 4", reg, reg);
            op->cisc_bytes = 1;
            op->post_inc = 1;
            copy_to(op->post_reg, sizeof op->post_reg, reg);
        } else {
            snprintf(op->text, sizeof op->text, "%s(%s)", off, reg);
            op->cisc_bytes = 1 + off_bytes;
        }
    }
    op->kind = K_MEM;
    return 0;
}

int classify_operand(const char *text, Operand *op, int line_no, int col)
{
    char buf[128];
    char *s;
    long long v;

    memset(op, 0, sizeof *op);
    op->col = col;
    if (strlen(text) >= sizeof buf) { error(line_no, col, "operand too long"); return -1; }
    strcpy(buf, text);
    s = trim(buf);
    col += (int)(s - buf);                        /* skip leading spaces */
    op->col = col;

    if (*s == '\0') { error(line_no, col, "empty operand"); return -1; }
    if (strlen(s) >= sizeof op->text) { error(line_no, col, "operand '%s' is too long", s); return -1; }

    if (s[0] == '$') {                            /* register */
        int is_f = is_freg(s);
        if (!is_f && !is_register(s)) { error(line_no, col, "unknown register '%s'", s); return -1; }
        if (!check_user_reg(s, line_no, col)) return -1;
        strcpy(op->text, s);
        op->kind = is_f ? K_FREG : K_REG;
        op->cisc_bytes = 1;
        return 0;
    }
    if (is_number(s, &v)) {                       /* immediate */
        strcpy(op->text, s);
        op->kind = K_IMM;
        op->cisc_bytes = fits16(v) ? 2 : 4;
        return 0;
    }
    if (strchr(s, '(') || strchr(s, ')'))         /* memory with a register */
        return classify_mem(s, op, line_no, col);
    if (is_name(s) || is_name_offset(s)) {        /* sum, arr+4 */
        strcpy(op->text, s);
        op->kind = K_NAME;
        op->cisc_bytes = 4;
        return 0;
    }
    error(line_no, col, "cannot understand operand '%s'", s);
    return -1;
}

/* ---- lines ------------------------------------------------------------ */

LineType parse_line(const char *raw, int line_no, Line *out)
{
    char work[512];
    char *p, *q, *rest;
    char *parts[5];
    size_t n;
    int np, depth, i;

    memset(out, 0, sizeof *out);
    out->src_line = line_no;

    if (!copy_to(out->raw, sizeof out->raw, raw)) {
        error(line_no, 1, "line is too long (max %d characters)", (int)sizeof out->raw - 1);
        return in_inst ? LINE_INST_BODY : LINE_DIRECTIVE;
    }
    n = strlen(out->raw);
    while (n > 0 && (out->raw[n - 1] == '\n' || out->raw[n - 1] == '\r')) out->raw[--n] = '\0';

    /* strip_comment and trim cut in place, so a pointer into `work` has the
     * same offset as in the raw line: column = (int)(ptr - work) + 1 */
    strcpy(work, out->raw);
    strip_comment(work);
    p = trim(work);

    if (in_inst) {                                /* template body: raw text */
        if (starts_word(p, ".end_inst")) { in_inst = 0; return LINE_INST_END; }
        if (starts_word(p, ".inst"))
            error(line_no, (int)(p - work) + 1, "'.inst' inside another '.inst' block (started at line %d)", inst_line);
        return LINE_INST_BODY;
    }

    if (*p == '\0') return LINE_DIRECTIVE;

    q = p;                                        /* optional label */
    if (isalpha((unsigned char)*q) || *q == '_') {
        while (isalnum((unsigned char)*q) || *q == '_') q++;
        if (*q == ':') {
            if ((size_t)(q - p) >= sizeof out->label) {
                error(line_no, (int)(p - work) + 1, "label too long");
                return LINE_DIRECTIVE;
            }
            memcpy(out->label, p, (size_t)(q - p));
            out->label[q - p] = '\0';
            p = trim(q + 1);
        }
    }
    if (*p == '\0') return LINE_DIRECTIVE;        /* label alone */
    out->op_col = (int)(p - work) + 1;

    if (*p == '.') {                              /* directive */
        q = p;
        while (*q && !isspace((unsigned char)*q)) q++;
        n = (size_t)(q - p);
        if (n < sizeof out->op) { memcpy(out->op, p, n); out->op[n] = '\0'; }

        if (starts_word(p, ".inst")) {
            in_inst = 1;
            inst_line = line_no;
            inst_col = out->op_col;
            return LINE_INST_START;
        }
        if (starts_word(p, ".end_inst")) {
            error(line_no, out->op_col, "'.end_inst' without '.inst'");
            return LINE_DIRECTIVE;
        }
        if (starts_word(p, ".include")) {
            int quote_col;
            rest = trim(q);
            quote_col = (int)(rest - work) + 1;   /* column of the opening " */
            n = strlen(rest);
            if (n < 3 || rest[0] != '"' || rest[n - 1] != '"') {
                error(line_no, quote_col, ".include needs a file name in quotes, like .include \"mylib.cmh\"");
                return LINE_DIRECTIVE;
            }
            rest[n - 1] = '\0';
            rest++;
            if (!copy_to(out->ops[0].text, sizeof out->ops[0].text, rest)) {
                error(line_no, quote_col, "file name in .include is too long");
                return LINE_DIRECTIVE;
            }
            out->ops[0].kind = K_NAME;
            out->ops[0].col = quote_col;
            out->nops = 1;
            return LINE_INCLUDE;
        }
        return LINE_DIRECTIVE;
    }

    q = p;                                        /* instruction */
    while (*q && !isspace((unsigned char)*q)) q++;
    n = (size_t)(q - p);
    if (!isalpha((unsigned char)*p) || n >= sizeof out->op) {
        error(line_no, out->op_col, "bad instruction name");
        return LINE_CODE;
    }
    memcpy(out->op, p, n);
    out->op[n] = '\0';
    rest = trim(q);
    if (*rest == '\0') return LINE_CODE;          /* no operands */

    np = 0;                                       /* split on commas outside ( ) */
    parts[np++] = rest;
    depth = 0;
    for (q = rest; *q; q++) {
        if (*q == '(') depth++;
        else if (*q == ')') depth--;
        else if (*q == ',' && depth == 0) {
            if (np == 5) break;
            *q = '\0';
            parts[np++] = q + 1;
        }
    }
    for (i = 0; i < np; i++)                      /* point at the first real character */
        while (isspace((unsigned char)*parts[i])) parts[i]++;
    if (np > 4) {
        error(line_no, (int)(parts[4] - work) + 1, "too many operands (max 4)");
        np = 4;
    }
    out->nops = np;
    for (i = 0; i < np; i++)
        classify_operand(parts[i], &out->ops[i], line_no, (int)(parts[i] - work) + 1);
    for (i = 0; i < out->nops; i++) {
        int j;
        if (!out->ops[i].post_inc) continue;
        for (j = i + 1; j < out->nops; j++) {
            if (out->ops[j].post_inc && strcmp(out->ops[i].post_reg, out->ops[j].post_reg) == 0) {
                error(line_no, out->ops[j].col,
                      "register '%s' cannot be post-incremented more than once in an instruction",
                      out->ops[j].post_reg);
            }
        }
    }
    return LINE_CODE;
}
