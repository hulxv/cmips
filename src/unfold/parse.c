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
static int n_errors = 0;

static void error(int line_no, const char *fmt, ...)
{
    va_list ap;
    fprintf(stderr, "%s:%d: error: ", cur_file, line_no);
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
    n_errors = 0;
}

int parse_end(void)
{
    if (in_inst) {
        error(inst_line, "file ends inside '.inst' block (missing '.end_inst')");
        in_inst = 0;
    }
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

/* Registers that belong to the tool: user code must not touch them. */
static int check_user_reg(const char *r, int line_no)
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
        error(line_no, "register %s is reserved for the tool", r);
        return 0;
    }
    return 1;
}

/* ---- operands --------------------------------------------------------- */

/* Memory operand: off(reg), off(reg*N), (reg)+ */
static int classify_mem(const char *s, Operand *op, int line_no)
{
    const char *open = strchr(s, '(');
    const char *close = strrchr(s, ')');
    const char *tail;
    char off[48], inner[48], reg[8];
    char *star;
    size_t n;
    int off_bytes = 0, post = 0;
    long long v;

    if (!open || !close || close < open) {
        error(line_no, "missing ')' in memory operand '%s'", s);
        return -1;
    }

    n = (size_t)(open - s);
    if (n >= sizeof off) { error(line_no, "offset too long in '%s'", s); return -1; }
    memcpy(off, s, n);
    off[n] = '\0';
    trim_in_place(off);

    n = (size_t)(close - open - 1);
    if (n >= sizeof inner) { error(line_no, "register part too long in '%s'", s); return -1; }
    memcpy(inner, open + 1, n);
    inner[n] = '\0';
    trim_in_place(inner);

    tail = close + 1;
    while (isspace((unsigned char)*tail)) tail++;
    if (*tail == '+') {
        post = 1;
        tail++;
        while (isspace((unsigned char)*tail)) tail++;
    }
    if (*tail) {
        error(line_no, "unexpected '%s' after ')' in '%s'", tail, s);
        return -1;
    }

    if (off[0] == '\0') off_bytes = 0;
    else if (is_number(off, &v)) off_bytes = (v == 0) ? 0 : (fits16(v) ? 2 : 4);
    else if (is_name(off)) off_bytes = 4;
    else { error(line_no, "bad offset '%s' in '%s'", off, s); return -1; }

    if (post && off[0] != '\0') {
        error(line_no, "post-increment must look like ($reg)+, got '%s'", s);
        return -1;
    }

    star = strchr(inner, '*');
    if (star) {                                   /* arr($t0*4) */
        char scale_txt[16];
        int shift;

        if (post) { error(line_no, "cannot combine '*' and '+' in '%s'", s); return -1; }
        *star = '\0';
        if (strlen(star + 1) >= sizeof scale_txt) { error(line_no, "bad scale in '%s'", s); return -1; }
        strcpy(scale_txt, star + 1);
        trim_in_place(scale_txt);
        trim_in_place(inner);

        if (!is_number(scale_txt, &v) || !(v == 1 || v == 2 || v == 4 || v == 8)) {
            error(line_no, "scale must be 1, 2, 4 or 8 in '%s'", s);
            return -1;
        }
        shift = (v == 1) ? 0 : (v == 2) ? 1 : (v == 4) ? 2 : 3;

        if (!is_register(inner)) { error(line_no, "bad index register '%s' in '%s'", inner, s); return -1; }
        if (!check_user_reg(inner, line_no)) return -1;
        copy_to(reg, sizeof reg, inner);

        snprintf(op->text, sizeof op->text, "%s($t8)", off);
        if (shift == 0) snprintf(op->prefix, sizeof op->prefix, "move $t8, %s", reg);
        else            snprintf(op->prefix, sizeof op->prefix, "sll $t8, %s, %d", reg, shift);
        op->cisc_bytes = 5;
    } else {                                      /* off(reg) or (reg)+ */
        if (!is_register(inner)) { error(line_no, "bad base register '%s' in '%s'", inner, s); return -1; }
        if (!check_user_reg(inner, line_no)) return -1;
        copy_to(reg, sizeof reg, inner);

        if (post) {
            snprintf(op->text, sizeof op->text, "0(%s)", reg);
            snprintf(op->suffix, sizeof op->suffix, "addiu %s, %s, 4", reg, reg);
            op->cisc_bytes = 1;
        } else {
            snprintf(op->text, sizeof op->text, "%s(%s)", off, reg);
            op->cisc_bytes = 1 + off_bytes;
        }
    }
    op->kind = K_MEM;
    return 0;
}

int classify_operand(const char *text, Operand *op, int line_no)
{
    char buf[128];
    char *s;
    long long v;

    memset(op, 0, sizeof *op);
    if (strlen(text) >= sizeof buf) { error(line_no, "operand too long"); return -1; }
    strcpy(buf, text);
    s = trim(buf);

    if (*s == '\0') { error(line_no, "empty operand"); return -1; }
    if (strlen(s) >= sizeof op->text) { error(line_no, "operand '%s' is too long", s); return -1; }

    if (s[0] == '$') {                            /* register */
        int is_f = is_freg(s);
        if (!is_f && !is_register(s)) { error(line_no, "unknown register '%s'", s); return -1; }
        if (!check_user_reg(s, line_no)) return -1;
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
        return classify_mem(s, op, line_no);
    if (is_name(s)) {                             /* plain name */
        strcpy(op->text, s);
        op->kind = K_NAME;
        op->cisc_bytes = 4;
        return 0;
    }
    error(line_no, "cannot understand operand '%s'", s);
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
        error(line_no, "line is too long (max %d characters)", (int)sizeof out->raw - 1);
        return in_inst ? LINE_INST_BODY : LINE_DIRECTIVE;
    }
    n = strlen(out->raw);
    while (n > 0 && (out->raw[n - 1] == '\n' || out->raw[n - 1] == '\r')) out->raw[--n] = '\0';

    strcpy(work, out->raw);
    strip_comment(work);
    p = trim(work);

    if (in_inst) {                                /* template body: raw text */
        if (starts_word(p, ".end_inst")) { in_inst = 0; return LINE_INST_END; }
        if (starts_word(p, ".inst")) error(line_no, "'.inst' inside another '.inst' block (started at line %d)", inst_line);
        return LINE_INST_BODY;
    }

    if (*p == '\0') return LINE_DIRECTIVE;

    q = p;                                        /* optional label */
    if (isalpha((unsigned char)*q) || *q == '_') {
        while (isalnum((unsigned char)*q) || *q == '_') q++;
        if (*q == ':') {
            if ((size_t)(q - p) >= sizeof out->label) {
                error(line_no, "label too long");
                return LINE_DIRECTIVE;
            }
            memcpy(out->label, p, (size_t)(q - p));
            out->label[q - p] = '\0';
            p = trim(q + 1);
        }
    }
    if (*p == '\0') return LINE_DIRECTIVE;        /* label alone */

    if (*p == '.') {                              /* directive */
        q = p;
        while (*q && !isspace((unsigned char)*q)) q++;
        n = (size_t)(q - p);
        if (n < sizeof out->op) { memcpy(out->op, p, n); out->op[n] = '\0'; }

        if (starts_word(p, ".inst")) {
            in_inst = 1;
            inst_line = line_no;
            return LINE_INST_START;
        }
        if (starts_word(p, ".end_inst")) {
            error(line_no, "'.end_inst' without '.inst'");
            return LINE_DIRECTIVE;
        }
        if (starts_word(p, ".include")) {
            rest = trim(q);
            n = strlen(rest);
            if (n < 3 || rest[0] != '"' || rest[n - 1] != '"') {
                error(line_no, ".include needs a file name in quotes, like .include \"mylib.cmh\"");
                return LINE_DIRECTIVE;
            }
            rest[n - 1] = '\0';
            rest++;
            if (!copy_to(out->ops[0].text, sizeof out->ops[0].text, rest)) {
                error(line_no, "file name in .include is too long");
                return LINE_DIRECTIVE;
            }
            out->ops[0].kind = K_NAME;
            out->nops = 1;
            return LINE_INCLUDE;
        }
        return LINE_DIRECTIVE;
    }

    q = p;                                        /* instruction */
    while (*q && !isspace((unsigned char)*q)) q++;
    n = (size_t)(q - p);
    if (!isalpha((unsigned char)*p) || n >= sizeof out->op) {
        error(line_no, "bad instruction name");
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
    if (np > 4) {
        error(line_no, "too many operands (max 4)");
        np = 4;
    }
    out->nops = np;
    for (i = 0; i < np; i++)
        classify_operand(parts[i], &out->ops[i], line_no);
    return LINE_CODE;
}
