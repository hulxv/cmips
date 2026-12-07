#include "common/diag.h"

#include <stdarg.h>
#include <stdio.h>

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
