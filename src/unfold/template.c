#include "unfold/template.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common/diag.h"
#include "common/strutil.h"

/* ---- the table -------------------------------------------------------- */

static Template *table;
static int ntable, table_cap;

static char **loaded;           /* real paths of files already loaded */
static int nloaded, loaded_cap;

/* ---- the target and the constants ------------------------------------- */

static char cur_target[32] = "mars";

typedef struct {
    char name[32], value[32];
    char targets[TPL_TARGETS_LEN];      /* "" = every target */
    char file[256];                     /* where it was defined */
    int  line;
} Const;

static Const *consts;
static int nconsts, consts_cap;

static struct {                         /* -D NAME=value */
    char name[32], value[32];
} defines[MAX_DEFS];
static int ndefines;

/* 1 if `name` is one of the comma-separated names in `list`. */
static int list_has(const char *list, const char *name)
{
    size_t n = strlen(name);
    const char *p = list;

    while (*p) {
        const char *e = strchr(p, ',');
        size_t len = e ? (size_t)(e - p) : strlen(p);

        if (len == n && strncmp(p, name, n) == 0)
            return 1;
        if (!e)
            break;
        p = e + 1;
    }
    return 0;
}

/* 1 if two comma lists share a name. */
static int lists_overlap(const char *a, const char *b)
{
    char one[TPL_TARGETS_LEN];
    const char *p = a;

    while (*p) {
        const char *e = strchr(p, ',');
        size_t len = e ? (size_t)(e - p) : strlen(p);

        if (len >= sizeof one)
            len = sizeof one - 1;
        memcpy(one, p, len);
        one[len] = '\0';
        if (list_has(b, one))
            return 1;
        if (!e)
            break;
        p = e + 1;
    }
    return 0;
}

static const char *kinds_text(const char *kinds)
{
    return kinds[0] ? kinds : "-";
}

void templates_clear(void)
{
    int i;

    free(table);
    table = NULL;
    ntable = table_cap = 0;
    for (i = 0; i < nloaded; i++)
        free(loaded[i]);
    free(loaded);
    loaded = NULL;
    nloaded = loaded_cap = 0;
    free(consts);
    consts = NULL;
    nconsts = consts_cap = 0;
    ndefines = 0;
}

/* 1 if this file was loaded before; otherwise remember it and return 0. */
static int already_loaded(const char *path)
{
    char real[PATH_MAX];
    int i;

    if (!realpath(path, real))
        return 0;
    for (i = 0; i < nloaded; i++)
        if (strcmp(loaded[i], real) == 0)
            return 1;
    if (nloaded == loaded_cap) {
        int cap = loaded_cap ? loaded_cap * 2 : 8;
        char **grown = realloc(loaded, (size_t)cap * sizeof *grown);
        if (!grown)
            return 0;
        loaded = grown;
        loaded_cap = cap;
    }
    loaded[nloaded] = malloc(strlen(real) + 1);
    if (loaded[nloaded])
        strcpy(loaded[nloaded++], real);
    return 0;
}

/* ---- checks on a body ------------------------------------------------- */

static int is_name_char(char c)
{
    return isalnum((unsigned char)c) || c == '_' || c == '%';
}

/* Skip a "label:" at the start of a body line, if there is one. */
static const char *skip_label(const char *s)
{
    const char *p = s;

    while (is_name_char(*p))
        p++;
    if (p > s && *p == ':')
        return p + 1;
    return s;
}

/* Does this body line write $t8? Looks at the first operand, except for
 * instructions whose first operand is only read. */
static int line_writes_t8(const char *line)
{
    static const char *const reads_first[] = {
        "sw", "sh", "sb", "swc1", "sdc1", "sc", "swl", "swr",
        "j", "jr", "jal", "mtc1", "mthi", "mtlo", "mtc0", "teq", "tne",
        NULL
    };
    char op[16], first[16];
    const char *p = skip_label(line);
    size_t n;
    int i;

    while (isspace((unsigned char)*p)) p++;
    for (n = 0; *p && !isspace((unsigned char)*p) && n < sizeof op - 1; p++)
        op[n++] = *p;
    op[n] = '\0';
    while (isspace((unsigned char)*p)) p++;
    for (n = 0; *p && *p != ',' && !isspace((unsigned char)*p) && n < sizeof first - 1; p++)
        first[n++] = *p;
    first[n] = '\0';

    if (strcmp(first, "$t8") != 0 && strcmp(first, "$24") != 0)
        return 0;
    if (op[0] == 'b')                       /* every branch only reads */
        return 0;
    for (i = 0; reads_first[i]; i++)
        if (strcmp(op, reads_first[i]) == 0)
            return 0;
    return 1;
}

/* %0..%3 must be below the number of kinds; only %u and %% otherwise. */
static int check_placeholders(const char *name, const char *kinds,
                              char body[][TPL_LINE_LEN], int nlines,
                              const char *file, int line)
{
    int nk = (int)strlen(kinds);
    int i, bad = 0;

    for (i = 0; i < nlines; i++) {
        const char *p;
        for (p = body[i]; *p; p++) {
            if (*p != '%')
                continue;
            p++;
            if (*p == 'u' || *p == '%')
                continue;
            if (isupper((unsigned char)*p)) {           /* %NAME: a constant */
                while (isupper((unsigned char)p[1]) || isdigit((unsigned char)p[1]) || p[1] == '_')
                    p++;
                continue;
            }
            if (isdigit((unsigned char)*p) && *p - '0' < nk)
                continue;
            if (isdigit((unsigned char)*p))
                diag_error(file, line, 0, NULL,
                           "'%%%c' is used, but '%s %s' has %d operand%s",
                           *p, name, kinds_text(kinds), nk, nk == 1 ? "" : "s");
            else
                diag_error(file, line, 0, NULL,
                           "unknown placeholder '%%%c' in '%s' (use %%0-%%3, %%u, %%NAME or %%%%)",
                           *p ? *p : ' ', name);
            bad = 1;
            if (!*p)
                break;
        }
    }
    return bad ? -1 : 0;
}

/* "print_str M target=linux" */
static void template_label(char *buf, size_t n, const char *name, const char *kinds,
                           const char *targets)
{
    snprintf(buf, n, "%s %s%s%s", name, kinds_text(kinds), targets[0] ? " target=" : "",
             targets);
}

int add_template(const char *name, const char *kinds, const char *helper,
                 const char *targets, char body[][TPL_LINE_LEN], int nlines,
                 const char *file, int line)
{
    Template *t = NULL;
    char label[128];
    int i, overlap_warned = 0;

    targets = targets ? targets : "";
    if (check_placeholders(name, kinds, body, nlines, file, line) < 0)
        return -1;
    template_label(label, sizeof label, name, kinds, targets);

    for (i = 0; i < ntable; i++) {
        Template *old = &table[i];
        if (strcmp(old->name, name) != 0 || strcmp(old->kinds, kinds) != 0)
            continue;
        if (strcmp(old->targets, targets) == 0) {
            if (strcmp(old->file, file) == 0) {
                diag_error(file, line, 0, NULL,
                           "'%s' is already defined at line %d of this file",
                           label, old->line);
                return -1;
            }
            diag_warning(file, line, 0, NULL, "'%s' replaces the version in %s",
                         label, old->file);
            t = old;
            break;
        }
        if (targets[0] && old->targets[0] && !overlap_warned &&
            lists_overlap(old->targets, targets)) {
            diag_warning(file, line, 0, NULL,
                         "'%s' replaces the version in %s for the targets they share",
                         label, old->file);
            overlap_warned = 1;
        }
    }

    if (!t) {
        if (ntable == table_cap) {
            int cap = table_cap ? table_cap * 2 : 32;
            Template *grown = realloc(table, (size_t)cap * sizeof *grown);
            if (!grown) {
                diag_error(file, line, 0, NULL, "out of memory");
                return -1;
            }
            table = grown;
            table_cap = cap;
        }
        t = &table[ntable++];
    }

    memset(t, 0, sizeof *t);
    snprintf(t->name, sizeof t->name, "%s", name);
    snprintf(t->kinds, sizeof t->kinds, "%s", kinds);
    snprintf(t->helper, sizeof t->helper, "%s", helper ? helper : "");
    snprintf(t->targets, sizeof t->targets, "%s", targets);
    snprintf(t->file, sizeof t->file, "%s", file);
    t->line = line;
    for (i = 0; i < nlines; i++) {
        memcpy(t->body[i], body[i], TPL_LINE_LEN);
        if (line_writes_t8(body[i]))
            t->writes_t8 = 1;
    }
    t->nlines = nlines;
    return 0;
}

/* ---- matching --------------------------------------------------------- */

static int kind_ok(char k, const Operand *op)
{
    switch (op->kind) {
    case K_REG:  return k == 'R';
    case K_IMM:  return k == 'I';
    case K_MEM:  return k == 'M';
    case K_NAME: return k == 'M' || k == 'L';
    case K_FREG: return k == 'F';
    }
    return 0;
}

static int matches(const Template *t, const Line *l)
{
    int j;

    if (strcmp(t->name, l->op) != 0 || (int)strlen(t->kinds) != l->nops)
        return 0;
    for (j = 0; j < l->nops; j++)
        if (!kind_ok(t->kinds[j], &l->ops[j]))
            return 0;
    return 1;
}

const Template *find_template(const Line *l)
{
    const Template *generic = NULL, *specific = NULL;
    int i;

    for (i = 0; i < ntable; i++) {
        const Template *t = &table[i];

        if (!matches(t, l))
            continue;
        if (!t->targets[0])
            generic = t;
        else if (list_has(t->targets, cur_target))
            specific = t;
    }
    return specific ? specific : generic;
}

const Template *find_template_elsewhere(const Line *l, char *targets, size_t n)
{
    const Template *first = NULL;
    char seen[256] = "";
    int i;

    if (n > 0)
        targets[0] = '\0';
    for (i = 0; i < ntable; i++) {
        const Template *t = &table[i];
        const char *p;

        if (!matches(t, l) || !t->targets[0] || list_has(t->targets, cur_target))
            continue;
        if (!first)
            first = t;
        for (p = t->targets; *p; ) {
            const char *e = strchr(p, ',');
            char one[32];
            size_t len = e ? (size_t)(e - p) : strlen(p);

            if (len >= sizeof one)
                len = sizeof one - 1;
            memcpy(one, p, len);
            one[len] = '\0';
            if (!list_has(seen, one) && strlen(seen) + len + 2 < sizeof seen) {
                if (seen[0])
                    strcat(seen, ",");
                strcat(seen, one);
            }
            if (!e)
                break;
            p = e + 1;
        }
    }
    if (n > 0) {                        /* "mars,spim" -> "mars, spim" */
        size_t used = 0;
        const char *p;

        for (p = seen; *p && used + 2 < n; p++) {
            targets[used++] = *p;
            if (*p == ',')
                targets[used++] = ' ';
        }
        targets[used] = '\0';
    }
    return first;
}

int template_name_known(const char *name)
{
    int i;

    for (i = 0; i < ntable; i++)
        if (strcmp(table[i].name, name) == 0)
            return 1;
    return 0;
}

void template_kinds_of(const char *name, char *buf, size_t n)
{
    size_t used = 0;
    int i;

    if (n == 0)
        return;
    buf[0] = '\0';
    for (i = 0; i < ntable; i++) {
        int w, j, dup = 0;
        if (strcmp(table[i].name, name) != 0)
            continue;
        for (j = 0; j < i; j++)         /* the same kinds for another target */
            if (strcmp(table[j].name, name) == 0 && strcmp(table[j].kinds, table[i].kinds) == 0)
                dup = 1;
        if (dup)
            continue;
        w = snprintf(buf + used, n - used, "%s%s", used ? ", " : "",
                     kinds_text(table[i].kinds));
        if (w < 0 || (size_t)w >= n - used)
            return;
        used += (size_t)w;
    }
}

/* ---- targets ---------------------------------------------------------- */

void templates_set_target(const char *target)
{
    snprintf(cur_target, sizeof cur_target, "%s", target && *target ? target : "mars");
}

const char *templates_target(void)
{
    return cur_target;
}

int valid_target_name(const char *name)
{
    size_t n = strlen(name), i;

    if (n == 0 || n > 31)
        return 0;
    for (i = 0; i < n; i++)
        if (!isalnum((unsigned char)name[i]) && name[i] != '_' && name[i] != '-')
            return 0;
    return 1;
}

int target_mentioned(const char *target)
{
    int i;

    for (i = 0; i < ntable; i++)
        if (list_has(table[i].targets, target))
            return 1;
    for (i = 0; i < nconsts; i++)
        if (list_has(consts[i].targets, target))
            return 1;
    return 0;
}

/* ---- constants -------------------------------------------------------- */

int const_name_ok(const char *name)
{
    size_t n = strlen(name), i;

    if (n == 0 || n > 31 || !isupper((unsigned char)name[0]))
        return 0;
    for (i = 1; i < n; i++)
        if (!isupper((unsigned char)name[i]) && !isdigit((unsigned char)name[i]) && name[i] != '_')
            return 0;
    return 1;
}

int add_const(const char *name, const char *value, const char *targets,
              const char *file, int line)
{
    Const *c = NULL;
    int i;

    targets = targets ? targets : "";
    for (i = 0; i < nconsts; i++) {
        if (strcmp(consts[i].name, name) != 0 || strcmp(consts[i].targets, targets) != 0)
            continue;
        if (strcmp(consts[i].file, file) == 0) {
            diag_error(file, line, 0, NULL,
                       "constant '%s'%s%s is already defined at line %d of this file",
                       name, targets[0] ? " for target " : "", targets, consts[i].line);
            return -1;
        }
        diag_warning(file, line, 0, NULL, "constant '%s'%s%s replaces the one in %s",
                     name, targets[0] ? " for target " : "", targets, consts[i].file);
        c = &consts[i];
        break;
    }
    if (!c) {
        if (nconsts == consts_cap) {
            int cap = consts_cap ? consts_cap * 2 : 16;
            Const *grown = realloc(consts, (size_t)cap * sizeof *grown);

            if (!grown) {
                diag_error(file, line, 0, NULL, "out of memory");
                return -1;
            }
            consts = grown;
            consts_cap = cap;
        }
        c = &consts[nconsts++];
    }
    memset(c, 0, sizeof *c);
    snprintf(c->name, sizeof c->name, "%s", name);
    snprintf(c->value, sizeof c->value, "%s", value);
    snprintf(c->targets, sizeof c->targets, "%s", targets);
    snprintf(c->file, sizeof c->file, "%s", file);
    c->line = line;
    return 0;
}

void define_const(const char *name, const char *value)
{
    int i;

    for (i = 0; i < ndefines; i++)
        if (strcmp(defines[i].name, name) == 0)
            break;
    if (i == ndefines) {
        if (ndefines == MAX_DEFS)
            return;
        ndefines++;
    }
    snprintf(defines[i].name, sizeof defines[i].name, "%s", name);
    snprintf(defines[i].value, sizeof defines[i].value, "%s", value);
}

const char *const_value(const char *name)
{
    const char *generic = NULL, *specific = NULL;
    int i;

    for (i = 0; i < ndefines; i++)
        if (strcmp(defines[i].name, name) == 0)
            return defines[i].value;
    for (i = 0; i < nconsts; i++) {
        if (strcmp(consts[i].name, name) != 0)
            continue;
        if (!consts[i].targets[0])
            generic = consts[i].value;
        else if (list_has(consts[i].targets, cur_target))
            specific = consts[i].value;
    }
    return specific ? specific : generic;
}

/* ---- reading .inst blocks --------------------------------------------- */

typedef struct {
    char name[16], kinds[5], helper[32], targets[TPL_TARGETS_LEN];
    char body[TPL_MAX_LINES][TPL_LINE_LEN];
    int  nlines;
    int  line;
    int  bad;                   /* header or body had an error */
} Pending;

typedef struct {
    char name[256];
    int  line, col;
    char src[1024];
} Include;

static int starts_word(const char *p, const char *w)
{
    size_t n = strlen(w);
    return strncmp(p, w, n) == 0 && (p[n] == '\0' || isspace((unsigned char)p[n]));
}

/* Next word of a header line; *col gets its column. */
static char *next_word(char **cursor, const char *base, int *col)
{
    char *s = *cursor, *start;

    while (isspace((unsigned char)*s)) s++;
    if (!*s) {
        *cursor = s;
        return NULL;
    }
    start = s;
    while (*s && !isspace((unsigned char)*s)) s++;
    if (*s)
        *s++ = '\0';
    *cursor = s;
    *col = (int)(start - base) + 1;
    return start;
}

/* Check a target list like "linux,spim" and copy it to out. `col` is where
 * the list starts. Returns 0, or -1 after printing an error. */
static int check_target_list(const char *file, int line_no, int col, const char *raw,
                             const char *list, char *out, size_t n)
{
    const char *p = list;

    if (!*list) {
        diag_error(file, line_no, col, raw, "'target=' needs a name, like target=linux");
        return -1;
    }
    for (;;) {
        const char *e = strchr(p, ',');
        size_t len = e ? (size_t)(e - p) : strlen(p);
        char one[32];

        if (len >= sizeof one)
            len = sizeof one - 1;
        memcpy(one, p, len);
        one[len] = '\0';
        if (!valid_target_name(one)) {
            diag_error(file, line_no, col + (int)(p - list), raw,
                       "bad target name '%s' (letters, digits, '_' and '-')", one);
            return -1;
        }
        if (!e)
            break;
        p = e + 1;
    }
    if (strlen(list) >= n) {
        diag_error(file, line_no, col, raw, "too many targets (the list can be %d characters)",
                   (int)n - 1);
        return -1;
    }
    strcpy(out, list);
    return 0;
}

/* ".const <NAME> <number> [target=<list>]". Like parse_header: `work` is
 * the line without its comment, `p` points at ".const". */
static int parse_const(const char *file, int line_no, const char *raw,
                       char *work, char *p, Const *c)
{
    char *cursor = p + strlen(".const");
    char *word;
    int col = (int)(p - work) + 1;
    long long v;

    memset(c, 0, sizeof *c);
    c->line = line_no;

    word = next_word(&cursor, work, &col);
    if (!word) {
        diag_error(file, line_no, col, raw,
                   "'.const' needs a name and a number, like '.const SYS_EXIT 10'");
        return -1;
    }
    if (!const_name_ok(word)) {
        diag_error(file, line_no, col, raw,
                   "bad constant name '%s' (A-Z, 0-9 and '_', starting with a letter)", word);
        return -1;
    }
    strcpy(c->name, word);

    word = next_word(&cursor, work, &col);
    if (!word) {
        diag_error(file, line_no, col, raw,
                   "'.const %s' needs a number, like '.const %s 10'", c->name, c->name);
        return -1;
    }
    if (!is_number(word, &v) || strlen(word) >= sizeof c->value) {
        diag_error(file, line_no, col, raw, "'%s' is not a number (or it is too long)", word);
        return -1;
    }
    strcpy(c->value, word);

    word = next_word(&cursor, work, &col);
    if (word) {
        if (strncmp(word, "target=", 7) != 0) {
            diag_error(file, line_no, col, raw,
                       "unexpected '%s' after the number (use target=<list>)", word);
            return -1;
        }
        if (check_target_list(file, line_no, col + 7, raw, word + 7,
                              c->targets, sizeof c->targets) < 0)
            return -1;
        word = next_word(&cursor, work, &col);
        if (word) {
            diag_error(file, line_no, col, raw, "unexpected '%s' after target=", word);
            return -1;
        }
    }
    return 0;
}

/* ".inst <name> <kinds> [helper=<name>] [target=<list>]". `work` is the line
 * without its comment, at the same offsets as `raw`; `p` points at ".inst". */
static int parse_header(const char *file, int line_no, const char *raw,
                        char *work, char *p, Pending *t)
{
    char *cursor = p + strlen(".inst");
    char *word;
    int col = (int)(p - work) + 1;
    const char *k;

    memset(t, 0, sizeof *t);
    t->line = line_no;

    word = next_word(&cursor, work, &col);
    if (!word) {
        diag_error(file, line_no, col, raw,
                   "'.inst' needs a name and operand kinds, like '.inst max RR'");
        return -1;
    }
    if (!is_name(word) || !isalpha((unsigned char)word[0]) || strlen(word) >= sizeof t->name) {
        diag_error(file, line_no, col, raw, "bad instruction name '%s'", word);
        return -1;
    }
    strcpy(t->name, word);

    word = next_word(&cursor, work, &col);
    if (!word) {
        diag_error(file, line_no, col, raw,
                   "'.inst %s' needs operand kinds (R, I, M, L, F, or - for none)", t->name);
        return -1;
    }
    if (strcmp(word, "-") != 0) {
        if (strlen(word) > 4) {
            diag_error(file, line_no, col, raw,
                       "'%s' has %d operands; the most is 4", t->name, (int)strlen(word));
            return -1;
        }
        for (k = word; *k; k++)
            if (!strchr("RIMLF", *k)) {
                diag_error(file, line_no, col + (int)(k - word), raw,
                           "unknown operand kind '%c' (use R, I, M, L, F, or - for none)", *k);
                return -1;
            }
        strcpy(t->kinds, word);
    }

    while ((word = next_word(&cursor, work, &col))) {
        if (strncmp(word, "helper=", 7) == 0) {
            const char *h = word + 7;

            if (t->helper[0]) {
                diag_error(file, line_no, col, raw, "'helper=' is given twice");
                return -1;
            }
            if (!is_name(h) || strlen(h) >= sizeof t->helper) {
                diag_error(file, line_no, col, raw, "bad helper name '%s'", h);
                return -1;
            }
            strcpy(t->helper, h);
        } else if (strncmp(word, "target=", 7) == 0) {
            if (t->targets[0]) {
                diag_error(file, line_no, col, raw, "'target=' is given twice");
                return -1;
            }
            if (check_target_list(file, line_no, col + 7, raw, word + 7,
                                  t->targets, sizeof t->targets) < 0)
                return -1;
        } else {
            diag_error(file, line_no, col, raw,
                       "unexpected '%s' after the operand kinds "
                       "(use helper=<name> or target=<list>)", word);
            return -1;
        }
    }
    return 0;
}

/* Add one body line (comment already cut) to t. Blank lines are dropped.
 * Returns -1 after printing an error. */
static int add_body_line(const char *file, int line_no, const char *raw,
                         char *text, Pending *t)
{
    char *s = trim(text);

    if (*s == '\0' || t->bad)
        return 0;
    if (strlen(s) >= TPL_LINE_LEN) {
        diag_error(file, line_no, 0, raw,
                   "template line is too long (max %d characters)", TPL_LINE_LEN - 1);
        t->bad = 1;
        return -1;
    }
    if (t->nlines == TPL_MAX_LINES) {
        diag_error(file, t->line, 0, NULL,
                   "'%s' is too long (max %d lines)", t->name, TPL_MAX_LINES);
        t->bad = 1;
        return -1;
    }
    strcpy(t->body[t->nlines++], s);
    return 0;
}

/* Read a .cmh file (is_program = 0) or a program (is_program = 1).
 * A library's blocks and .const lines go straight into the table. A
 * program's blocks, .const lines and .include lines are handed back, and
 * other lines are skipped: pass 2 parses them and reports block mistakes.
 * Returns the number of errors. */
static int scan_file(const char *path, int is_program,
                     Pending **blocks, int *nblocks,
                     Include **incs, int *nincs,
                     Const **cs, int *ncs)
{
    FILE *f = fopen(path, "r");
    char raw[1024], work[1024];
    Pending *cur = NULL;
    int cur_cap = 0, line_no = 0, errors = 0, in_block = 0;
    Pending lib_block;

    if (!f) {
        diag_error(path, 0, 0, NULL, "cannot open: %s", strerror(errno));
        return 1;
    }

    while (fgets(raw, sizeof raw, f)) {
        char *p;
        size_t n = strlen(raw);

        line_no++;
        while (n > 0 && (raw[n - 1] == '\n' || raw[n - 1] == '\r'))
            raw[--n] = '\0';
        strcpy(work, raw);
        strip_comment(work);
        p = trim(work);

        if (in_block) {
            if (starts_word(p, ".end_inst")) {
                in_block = 0;
                if (cur->bad) {
                    /* already reported */
                } else if (!is_program) {
                    if (add_template(cur->name, cur->kinds, cur->helper, cur->targets,
                                     cur->body, cur->nlines, path, cur->line) < 0)
                        errors++;
                } else {
                    (*nblocks)++;
                }
                continue;
            }
            if (starts_word(p, ".inst")) {
                if (!is_program) {
                    diag_error(path, line_no, (int)(p - work) + 1, raw,
                               "'.inst' inside another '.inst' block (started at line %d)",
                               cur->line);
                    errors++;
                }
                cur->bad = 1;           /* in a program, pass 2 reports it */
                continue;
            }
            if (add_body_line(path, line_no, raw, p, cur) < 0)
                errors++;
            continue;
        }

        if (*p == '\0')
            continue;

        if (starts_word(p, ".inst")) {
            if (is_program) {
                if (*nblocks == cur_cap) {
                    int cap = cur_cap ? cur_cap * 2 : 8;
                    Pending *grown = realloc(*blocks, (size_t)cap * sizeof *grown);
                    if (!grown) {
                        diag_error(path, line_no, 0, NULL, "out of memory");
                        errors++;
                        break;
                    }
                    *blocks = grown;
                    cur_cap = cap;
                }
                cur = &(*blocks)[*nblocks];
            } else {
                cur = &lib_block;
            }
            in_block = 1;
            if (parse_header(path, line_no, raw, work, p, cur) < 0) {
                cur->bad = 1;
                cur->line = line_no;
                errors++;
            }
            continue;
        }

        if (starts_word(p, ".const")) {
            Const c;

            if (parse_const(path, line_no, raw, work, p, &c) < 0) {
                errors++;
            } else if (!is_program) {
                if (add_const(c.name, c.value, c.targets, path, line_no) < 0)
                    errors++;
            } else {
                Const *grown = realloc(*cs, (size_t)(*ncs + 1) * sizeof *grown);

                if (!grown) {
                    diag_error(path, line_no, 0, NULL, "out of memory");
                    errors++;
                    break;
                }
                *cs = grown;
                (*cs)[(*ncs)++] = c;
            }
            continue;
        }

        if (is_program) {
            if (starts_word(p, ".include")) {
                char *q = trim(p + strlen(".include"));
                size_t len = strlen(q);
                Include *inc;

                if (len < 3 || q[0] != '"' || q[len - 1] != '"')
                    continue;           /* the parser reports this one */
                inc = realloc(*incs, (size_t)(*nincs + 1) * sizeof *inc);
                if (!inc) {
                    errors++;
                    break;
                }
                *incs = inc;
                inc = &(*incs)[(*nincs)++];
                q[len - 1] = '\0';
                snprintf(inc->name, sizeof inc->name, "%s", q + 1);
                inc->line = line_no;
                inc->col = (int)(q - work) + 1;
                snprintf(inc->src, sizeof inc->src, "%s", raw);
            }
            continue;
        }

        diag_error(path, line_no, (int)(p - work) + 1, raw,
                   "only .inst blocks, .const lines and comments can be in a .cmh file");
        errors++;
    }

    if (in_block && !is_program) {
        diag_error(path, cur->line, 1, NULL, "'.inst' block has no '.end_inst'");
        errors++;
    }
    fclose(f);
    return errors;
}

int load_template_file(const char *path)
{
    if (already_loaded(path))
        return 0;
    return scan_file(path, 0, NULL, NULL, NULL, NULL, NULL, NULL);
}

static int by_name(const void *a, const void *b)
{
    return strcmp(*(char *const *)a, *(char *const *)b);
}

/* dir/name, or just name when dir is "" or ".". */
static void join_path(char *out, size_t n, const char *dir, const char *name)
{
    if (name[0] == '/' || !dir[0] || strcmp(dir, ".") == 0)
        snprintf(out, n, "%s", name);
    else
        snprintf(out, n, "%s/%s", dir, name);
}

int load_template_dir(const char *dir)
{
    DIR *d = opendir(dir);
    struct dirent *e;
    char **names = NULL;
    int n = 0, i, errors = 0;

    if (!d)
        return 0;
    while ((e = readdir(d))) {
        size_t len = strlen(e->d_name);
        char **grown;
        if (len < 5 || strcmp(e->d_name + len - 4, ".cmh") != 0)
            continue;
        grown = realloc(names, (size_t)(n + 1) * sizeof *grown);
        if (!grown)
            break;
        names = grown;
        names[n] = malloc(len + 1);
        if (!names[n])
            break;
        strcpy(names[n++], e->d_name);
    }
    closedir(d);

    qsort(names, (size_t)n, sizeof *names, by_name);
    for (i = 0; i < n; i++) {
        char path[PATH_MAX];
        join_path(path, sizeof path, dir, names[i]);
        errors += load_template_file(path);
        free(names[i]);
    }
    free(names);
    return errors;
}

/* Find an .include file: the program's folder, then each -I folder. */
static int find_include(const char *name, const char *prog_dir, const Options *o,
                        char *out, size_t n)
{
    int i;
    FILE *f;

    join_path(out, n, prog_dir, name);
    if ((f = fopen(out, "r"))) {
        fclose(f);
        return 1;
    }
    if (name[0] == '/')
        return 0;
    for (i = 0; o && i < o->ninclude; i++) {
        join_path(out, n, o->include_dirs[i], name);
        if ((f = fopen(out, "r"))) {
            fclose(f);
            return 1;
        }
    }
    return 0;
}

int collect_inline_templates(const char *src_path, const Options *o)
{
    Pending *blocks = NULL;
    Include *incs = NULL;
    Const *cs = NULL;
    int nblocks = 0, nincs = 0, ncs = 0, errors, i;
    char prog_dir[PATH_MAX];
    const char *slash = strrchr(src_path, '/');

    if (slash)
        snprintf(prog_dir, sizeof prog_dir, "%.*s", (int)(slash - src_path), src_path);
    else
        strcpy(prog_dir, ".");
    if (!prog_dir[0])
        strcpy(prog_dir, "/");

    errors = scan_file(src_path, 1, &blocks, &nblocks, &incs, &nincs, &cs, &ncs);

    for (i = 0; i < nincs; i++) {
        char path[PATH_MAX];
        if (find_include(incs[i].name, prog_dir, o, path, sizeof path)) {
            errors += load_template_file(path);
            continue;
        }
        diag_error(src_path, incs[i].line, incs[i].col, incs[i].src,
                   "cannot find '%s'", incs[i].name);
        {
            char dirs[1024];
            int j;
            snprintf(dirs, sizeof dirs, "%.*s", (int)sizeof dirs - 1, prog_dir);
            for (j = 0; o && j < o->ninclude; j++) {
                size_t used = strlen(dirs);
                snprintf(dirs + used, sizeof dirs - used, ", %s", o->include_dirs[j]);
            }
            diag_note(NULL, 0, 0, NULL, "looked in: %s", dirs);
        }
        errors++;
    }

    for (i = 0; i < nblocks; i++) {
        if (blocks[i].bad)
            continue;
        if (add_template(blocks[i].name, blocks[i].kinds, blocks[i].helper, blocks[i].targets,
                         blocks[i].body, blocks[i].nlines, src_path, blocks[i].line) < 0)
            errors++;
    }

    for (i = 0; i < ncs; i++)           /* after the libraries: the program's wins */
        if (add_const(cs[i].name, cs[i].value, cs[i].targets, src_path, cs[i].line) < 0)
            errors++;

    free(blocks);
    free(incs);
    free(cs);
    return errors;
}
