#include "unfold/codegen.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "common/diag.h"
#include "common/strutil.h"
#include "unfold/template.h"

#define MAX_HELPERS 32

typedef struct {
    char name[32];
    char file[256];             /* template that asked for it, for errors */
    int  line;
} Helper;

/* One listing row: an instruction line of the program. start and end are
 * where its MIPS lines are in the output (ftell offsets), so the optimizer
 * can count them again after -O1. */
typedef struct {
    int  src_line, cisc, mips;
    long start, end;
    char src[512];
} Row;

static const char *cur_file = "<input>";
static Helper helpers[MAX_HELPERS];
static int nhelpers;
static Row *rows;
static int nrows, rows_cap;
static long cisc_total, mips_total, helper_total;
static long helpers_start = -1;         /* offset of the helpers, -1 = none */

void codegen_begin(const char *src_file)
{
    cur_file = src_file ? src_file : "<input>";
    nhelpers = 0;
    nrows = 0;
    cisc_total = mips_total = helper_total = 0;
    helpers_start = -1;
}

/* ---- small helpers ---------------------------------------------------- */

/* Length of a "label:" at the start of s (including the colon), or 0. */
static size_t label_len(const char *s)
{
    const char *p = s;

    while (isalnum((unsigned char)*p) || *p == '_' || *p == '%')
        p++;
    return (p > s && *p == ':') ? (size_t)(p - s) + 1 : 0;
}

/* The instruction part of a source line: no label, no comment, runs of
 * spaces made into one. */
static void collapse(const Line *l, char *out, size_t n)
{
    char work[512];
    char *p, *o = out;
    int space = 0;

    snprintf(work, sizeof work, "%s", l->raw);
    strip_comment(work);
    p = trim(work);
    if (l->label[0])
        p = trim(p + label_len(p));
    for (; *p && (size_t)(o - out) < n - 1; p++) {
        if (isspace((unsigned char)*p)) {
            space = 1;
            continue;
        }
        if (space && o > out && (size_t)(o - out) < n - 2)
            *o++ = ' ';
        space = 0;
        *o++ = *p;
    }
    *o = '\0';
}

/* Operand i as the user wrote it, e.g. "arr($t1*4)" (op->text has
 * already been changed to "arr($t8)"). */
static void operand_source(const Line *l, int i, char *out, size_t n)
{
    const char *p = l->raw + l->ops[i].col - 1;
    size_t k = 0;
    int depth = 0;

    if (l->ops[i].col <= 0 || (size_t)l->ops[i].col > strlen(l->raw)) {
        snprintf(out, n, "%s", l->ops[i].text);
        return;
    }
    for (; *p && *p != '#' && k < n - 1; p++) {
        if (*p == '(') depth++;
        else if (*p == ')') depth--;
        else if (*p == ',' && depth == 0) break;
        out[k++] = *p;
    }
    while (k > 0 && isspace((unsigned char)out[k - 1]))
        k--;
    out[k] = '\0';
}

static char kind_letter(Kind k)
{
    switch (k) {
    case K_REG:  return 'R';
    case K_IMM:  return 'I';
    case K_MEM:  return 'M';
    case K_NAME: return 'M';
    case K_FREG: return 'F';
    }
    return '?';
}

/* Fill %0..%3, %u, %% and %NAME (a constant) in one body line. An unknown
 * constant is an error. Returns 0, or -1 after printing it. */
static int fill(const char *body, const Template *t, const Line *l, char *out, size_t n)
{
    size_t k = 0;
    const char *p;
    int bad = 0;

    for (p = body; *p && k < n - 1; p++) {
        const char *put = NULL;
        char num[16];

        if (*p != '%' || !p[1]) {
            out[k++] = *p;
            continue;
        }
        p++;
        if (isdigit((unsigned char)*p) && *p - '0' < l->nops) {
            put = l->ops[*p - '0'].text;
        } else if (*p == 'u') {
            snprintf(num, sizeof num, "%d", l->src_line);
            put = num;
        } else if (isupper((unsigned char)*p)) {
            char name[32];
            size_t m = 0;

            while ((isupper((unsigned char)p[m]) || isdigit((unsigned char)p[m]) || p[m] == '_') &&
                   m < sizeof name - 1) {
                name[m] = p[m];
                m++;
            }
            name[m] = '\0';
            put = const_value(name);
            if (!put) {
                diag_error(cur_file, l->src_line, l->op_col, l->raw,
                           "unknown constant '%s'", name);
                diag_note(t->file, t->line, 0, NULL, "used by '%s %s', defined here",
                          t->name, t->kinds[0] ? t->kinds : "-");
                put = "0";
                bad = 1;
            }
            p += m - 1;
        } else {
            out[k++] = *p;              /* "%%" and anything left over */
            continue;
        }
        while (*put && k < n - 1)
            out[k++] = *put++;
    }
    out[k] = '\0';
    return bad ? -1 : 0;
}

static void use_helper(const Template *t)
{
    int i;

    if (!t->helper[0])
        return;
    for (i = 0; i < nhelpers; i++)
        if (strcmp(helpers[i].name, t->helper) == 0)
            return;
    if (nhelpers == MAX_HELPERS) {
        diag_error(t->file, t->line, 0, NULL, "too many helpers (max %d)", MAX_HELPERS);
        return;
    }
    snprintf(helpers[nhelpers].name, sizeof helpers[0].name, "%s", t->helper);
    snprintf(helpers[nhelpers].file, sizeof helpers[0].file, "%s", t->file);
    helpers[nhelpers].line = t->line;
    nhelpers++;
}

static int cisc_size(const Line *l)
{
    int i, bytes = 1;                   /* opcode */

    for (i = 0; i < l->nops; i++)
        bytes += l->ops[i].cisc_bytes;
    return bytes;
}

static void listing_row(const Line *l, int cisc, int mips, const char *src,
                        long start, long end)
{
    Row *r;

    cisc_total += cisc;
    mips_total += mips;
    if (nrows == rows_cap) {
        int cap = rows_cap ? rows_cap * 2 : 64;
        Row *bigger = realloc(rows, (size_t)cap * sizeof *rows);

        if (!bigger) {
            diag_error(cur_file, l->src_line, 0, NULL, "out of memory");
            return;
        }
        rows = bigger;
        rows_cap = cap;
    }
    r = &rows[nrows++];
    r->src_line = l->src_line;
    r->cisc = cisc;
    r->mips = mips;
    r->start = start;
    r->end = end;
    snprintf(r->src, sizeof r->src, "%s", src);
}

static void emit(FILE *out, const char *line, int *mips)
{
    if (label_len(line))
        fprintf(out, "%s\n", line);     /* labels start at column 0 */
    else
        fprintf(out, "        %s\n", line);
    *mips += mips_cost(line);
}

/* 1 if the operands are all registers and numbers, like the real MIPS
 * `add $t0, $t1, $t2`. Such a line is copied even when a template has the
 * same name (add, sub, ...) but other kinds. No operands, or any memory
 * operand, is not plain MIPS: `push` and `add x, y` stay errors. */
static int plain_mips(const Line *l)
{
    int i;

    if (l->nops == 0)
        return 0;
    for (i = 0; i < l->nops; i++)
        if (l->ops[i].kind != K_REG && l->ops[i].kind != K_IMM && l->ops[i].kind != K_FREG)
            return 0;
    return 1;
}

/* ---- pass 2 ----------------------------------------------------------- */

void expand_line(const Line *l, FILE *out)
{
    const Template *t;
    char src[512], buf[256];
    int i, mips = 0, nscaled = 0, first_scaled = -1, bad = 0;
    long start = ftell(out);

    if (l->op[0] == '\0' || l->op[0] == '.') {
        fprintf(out, "%s\n", l->raw);
        return;
    }

    collapse(l, src, sizeof src);
    t = find_template(l);

    if (!t) {                           /* there, but only for other targets? */
        char others[128];
        const Template *ot = find_template_elsewhere(l, others, sizeof others);

        if (ot) {
            diag_error(cur_file, l->src_line, l->op_col, l->raw,
                       "'%s %s' has no template for target '%s'", ot->name,
                       ot->kinds[0] ? ot->kinds : "-", templates_target());
            diag_note(ot->file, ot->line, 1, NULL, "it has templates for: %s", others);
            return;
        }
    }

    if (!t && template_name_known(l->op) && !plain_mips(l)) {
        char got[32] = "", ok[128];
        size_t k = 0;

        for (i = 0; i < l->nops; i++)
            k += (size_t)snprintf(got + k, sizeof got - k, "%s%c",
                                  i ? ", " : "", kind_letter(l->ops[i].kind));
        diag_error(cur_file, l->src_line, l->nops ? l->ops[0].col : l->op_col, l->raw,
                   "'%s' does not accept operands (%s)", l->op, l->nops ? got : "none");
        template_kinds_of(l->op, ok, sizeof ok);
        diag_note(NULL, 0, 0, NULL, "'%s' accepts: %s", l->op, ok);
        return;
    }

    if (!t) {                           /* real MIPS: copy it */
        for (i = 0; i < l->nops; i++) {
            if (!l->ops[i].prefix[0] && !l->ops[i].suffix[0])
                continue;
            operand_source(l, i, buf, sizeof buf);
            diag_error(cur_file, l->src_line, l->ops[i].col, l->raw,
                       "'%s' has no template, so '%s' cannot be used here", l->op, buf);
            bad = 1;
        }
        if (bad)
            return;
        fprintf(out, "%s\n", l->raw);
        listing_row(l, cisc_size(l), mips_cost(src), src, start, ftell(out));
        return;
    }

    for (i = 0; i < l->nops; i++) {
        if (!l->ops[i].prefix[0])
            continue;
        if (++nscaled == 1) {
            first_scaled = i;
        } else {
            diag_error(cur_file, l->src_line, l->ops[i].col, l->raw,
                       "only one scaled-index operand is allowed per instruction");
            bad = 1;
        }
    }
    if (t->writes_t8 && first_scaled >= 0) {
        diag_error(cur_file, l->src_line, l->ops[first_scaled].col, l->raw,
                   "'%s' writes $t8, so it cannot take a scaled-index operand", l->op);
        diag_note(t->file, t->line, 0, NULL, "'%s %s' is defined here", t->name, t->kinds);
        bad = 1;
    }
    if (bad)
        return;

    if (l->label[0])
        fprintf(out, "%s:\n", l->label);
    fprintf(out, "# line %d: %s\n", l->src_line, src);
    for (i = 0; i < l->nops; i++)
        if (l->ops[i].prefix[0])
            emit(out, l->ops[i].prefix, &mips);
    for (i = 0; i < t->nlines; i++) {
        fill(t->body[i], t, l, buf, sizeof buf);
        emit(out, buf, &mips);
    }
    for (i = 0; i < l->nops; i++)
        if (l->ops[i].suffix[0])
            emit(out, l->ops[i].suffix, &mips);

    use_helper(t);
    listing_row(l, cisc_size(l), mips, src, start, ftell(out));
}

void append_helpers(FILE *out, const char *rt_dir, const char *target)
{
    int i;

    if (nhelpers == 0)
        return;
    helpers_start = ftell(out);
    fprintf(out, "\n# ---- helpers ----\n");
    for (i = 0; i < nhelpers; i++) {
        char path[PATH_MAX], line[1024];
        FILE *f;

        snprintf(path, sizeof path, "%s/%s/%s.s", rt_dir ? rt_dir : "rt",
                 target ? target : "", helpers[i].name);
        f = target && *target ? fopen(path, "r") : NULL;
        if (!f) {                       /* not written for this target: the shared one */
            snprintf(path, sizeof path, "%s/%s.s", rt_dir ? rt_dir : "rt", helpers[i].name);
            f = fopen(path, "r");
        }
        if (!f) {
            diag_error(helpers[i].file, helpers[i].line, 0, NULL,
                       "cannot open helper '%s': %s", path, strerror(errno));
            continue;
        }
        if (i > 0)
            fputc('\n', out);
        while (fgets(line, sizeof line, f)) {
            fputs(line, out);
            if (!strchr(line, '\n'))
                fputc('\n', out);
            helper_total += mips_cost(line);
        }
        fclose(f);
    }
}

void listing_recount_begin(void)
{
    int i;

    for (i = 0; i < nrows; i++)
        rows[i].mips = 0;
    mips_total = helper_total = 0;
}

void listing_count(long offset, int cost)
{
    int lo = 0, hi = nrows - 1;

    if (helpers_start >= 0 && offset >= helpers_start) {
        helper_total += cost;
        return;
    }
    mips_total += cost;
    while (lo <= hi) {                  /* rows are in output order */
        int mid = (lo + hi) / 2;

        if (offset < rows[mid].start)
            hi = mid - 1;
        else if (offset >= rows[mid].end)
            lo = mid + 1;
        else {
            rows[mid].mips += cost;
            return;
        }
    }
    /* not inside a row (cannot happen with unfold output): only the total */
}

void write_listing(FILE *lst)
{
    long all = mips_total + helper_total;
    int i;

    fprintf(lst, " LINE   CISC   MIPS   SOURCE\n");
    for (i = 0; i < nrows; i++)
        fprintf(lst, "%5d%7d%7d   %s\n", rows[i].src_line, rows[i].cisc, rows[i].mips,
                rows[i].src);
    fprintf(lst, "\nTotals\n");
    fprintf(lst, "  CISC program size          : %ld bytes\n", cisc_total);
    if (helper_total)
        fprintf(lst, "  MIPS instructions          : %ld (program %ld, helpers %ld)\n",
                all, mips_total, helper_total);
    else
        fprintf(lst, "  MIPS instructions          : %ld\n", all);
    fprintf(lst, "  MIPS program size          : %ld bytes\n", all * 4);
}

/* ---- size model ------------------------------------------------------- */

static int is_load_store(const char *op)
{
    static const char *const ops[] = {
        "lw", "lh", "lhu", "lb", "lbu", "sw", "sh", "sb",
        "lwc1", "swc1", "ldc1", "sdc1", "l.s", "s.s", "l.d", "s.d",
        "ll", "sc", "ulw", "usw", "ulh", "ulhu", "ush",
        NULL
    };
    int i;

    for (i = 0; ops[i]; i++)
        if (strcmp(op, ops[i]) == 0)
            return 1;
    return 0;
}

static int fits_offset(long long v)
{
    return v >= -32768 && v <= 32767;
}

/* Cost of the address operand of a load or store. */
static int address_cost(char *addr)
{
    char *open = strchr(addr, '(');
    long long v;

    if (open) {
        *open = '\0';
        addr = trim(addr);
        if (addr[0] == '\0')
            return 1;                               /* ($s0)        */
        if (is_number(addr, &v))
            return fits_offset(v) ? 1 : 3;          /* 8($s0)       */
        return 3;                                   /* label($t0)   */
    }
    if (is_number(addr, &v))
        return fits_offset(v) ? 1 : 2;              /* absolute     */
    return 2;                                       /* label        */
}

/* Cost of "la $r, <addr>", measured in MARS: ($s0) = 1, label = 2,
 * label($t0) = 3, n($s0) = 2 when n is 0..65535 and 3 otherwise. */
static int la_cost(char *addr)
{
    char *open = strchr(addr, '(');
    long long v;

    if (!open)
        return (is_number(addr, &v) && fits16(v)) ? 1 : 2;
    *open = '\0';
    addr = trim(addr);
    if (addr[0] == '\0')
        return 1;
    if (is_number(addr, &v))
        return (v >= 0 && v <= 65535) ? 2 : 3;
    return 3;
}

/* MARS sizes for "op $rd, $rs, imm", measured with
 * java -jar Mars4_5.jar nc a dump .text HexText. `fits` is the range the
 * number must be in for the short form: 'S' signed 16 bits, 'U' unsigned
 * 16 bits. Outside it MARS loads the number into $at first. */
static const struct {
    const char *op;
    char        fits;
    int         in, out;
} imm_forms[] = {
    { "addi",  'S', 1, 3 }, { "addiu", 'S', 1, 3 }, { "add",   'S', 1, 3 },
    { "subi",  'S', 2, 3 }, { "sub",   'S', 2, 3 }, { "mul",   'S', 2, 3 },
    { "subiu", 'S', 3, 3 }, { "addu",  'S', 3, 3 }, { "subu",  'S', 3, 3 },
    { "andi",  'U', 1, 3 }, { "ori",   'U', 1, 3 }, { "xori",  'U', 1, 3 },
    { "and",   'U', 1, 3 }, { "or",    'U', 1, 3 }, { "xor",   'U', 1, 3 },
};

/* Cost of "op a, b, <number>", or 0 when op is not in imm_forms. */
static int imm_cost(const char *op, long long v)
{
    size_t i;
    int fits;

    for (i = 0; i < sizeof imm_forms / sizeof imm_forms[0]; i++) {
        if (strcmp(imm_forms[i].op, op) != 0)
            continue;
        if (imm_forms[i].fits == 'S')
            fits = v >= -32768 && v <= 32767;
        else
            fits = v >= 0 && v <= 65535;
        return fits ? imm_forms[i].in : imm_forms[i].out;
    }
    return 0;
}

int mips_cost(const char *mips_line)
{
    char work[1024];
    char *p, *q, *second = NULL, *third = NULL;
    char op[16];
    size_t n;
    long long v;
    int c;

    snprintf(work, sizeof work, "%s", mips_line);
    strip_comment(work);
    p = trim(work);
    p = trim(p + label_len(p));
    if (*p == '\0' || *p == '.')
        return 0;

    for (n = 0; *p && !isspace((unsigned char)*p) && n < sizeof op - 1; p++)
        op[n++] = *p;
    op[n] = '\0';

    q = strchr(p, ',');                         /* second operand */
    if (q)
        second = trim(q + 1);
    if (second && (q = strchr(second, ','))) {
        *q = '\0';
        third = trim(q + 1);
    }

    if (strcmp(op, "la") == 0)
        return second ? la_cost(second) : 2;
    if (strcmp(op, "li") == 0)
        return (second && is_number(second, &v) && !fits16(v)) ? 2 : 1;
    if (is_load_store(op) && second)
        return address_cost(second);
    if (third && is_number(third, &v) && (c = imm_cost(op, v)))
        return c;
    return 1;
}
