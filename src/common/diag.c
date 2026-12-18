#include "common/diag.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static int n_errors = 0;
static int werror = 0;
static int no_warn = 0;

void diag_setup(int werror_flag, int no_warn_flag)
{
    werror = werror_flag;
    no_warn = no_warn_flag;
}

int diag_errors(void)
{
    return n_errors;
}

/* The line set by diag_map_line, if any. */
static const char *map_file = NULL;
static int map_line = 0;
static const char *map_orig = NULL;
static const int *map_cols = NULL;
static int map_n = 0;

void diag_map_line(const char *file, int line, const char *orig, const int *map, int n)
{
    map_file = file;
    map_line = line;
    map_orig = orig;
    map_cols = map;
    map_n = n;
}

void diag_unmap(void)
{
    map_file = NULL;
}

static int mapped(const char *file, int line)
{
    return map_file && file && line == map_line && strcmp(file, map_file) == 0;
}

int diag_column(const char *file, int line, int col)
{
    if (!mapped(file, line) || col <= 0)
        return col;
    return col - 1 <= map_n ? map_cols[col - 1] : map_cols[map_n] + (col - 1 - map_n);
}

/* Print the source line, then a ^ under `col`. Tabs before the column are
 * copied so the ^ lines up the same way the line does. */
static void show_source(const char *src, int col)
{
    int i;

    if (!src)
        return;
    fputc(' ', stderr);
    for (i = 0; src[i] && src[i] != '\n' && src[i] != '\r'; i++)
        fputc(src[i], stderr);
    fputc('\n', stderr);
    if (col <= 0)
        return;
    fputc(' ', stderr);
    for (i = 0; i < col - 1 && src[i]; i++)
        fputc(src[i] == '\t' ? '\t' : ' ', stderr);
    fputs("^\n", stderr);
}

static void report(const char *kind, const char *file, int line, int col,
                   const char *src, const char *fmt, va_list ap)
{
    if (mapped(file, line)) {           /* show the line as it is in the file */
        col = diag_column(file, line, col);
        if (src)
            src = map_orig;
    }
    if (file) {
        fprintf(stderr, "%s:", file);
        if (line > 0) {
            fprintf(stderr, "%d:", line);
            if (col > 0)
                fprintf(stderr, "%d:", col);
        }
        fputc(' ', stderr);
    }
    fprintf(stderr, "%s: ", kind);
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
    show_source(src, col);
}

void diag_error(const char *file, int line, int col, const char *src,
                const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    report("error", file, line, col, src, fmt, ap);
    va_end(ap);
    n_errors++;
}

void diag_warning(const char *file, int line, int col, const char *src,
                  const char *fmt, ...)
{
    va_list ap;

    if (no_warn && !werror)
        return;
    va_start(ap, fmt);
    report(werror ? "error" : "warning", file, line, col, src, fmt, ap);
    va_end(ap);
    if (werror)
        n_errors++;
}

void diag_note(const char *file, int line, int col, const char *src,
               const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    report("note", file, line, col, src, fmt, ap);
    va_end(ap);
}
