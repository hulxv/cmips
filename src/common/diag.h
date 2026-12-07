#ifndef CISCIFY_DIAG_H
#define CISCIFY_DIAG_H

/* gcc-style messages on stderr:
 *
 *     file:line:col: error: message
 *      <source line>
 *          ^
 *
 * `file` may be NULL (no location), `line` and `col` may be 0 (left out),
 * and `src` (the source line, used for the ^) may be NULL. */

void diag_error(const char *file, int line, int col, const char *src,
                const char *fmt, ...);
void diag_warning(const char *file, int line, int col, const char *src,
                  const char *fmt, ...);
void diag_note(const char *file, int line, int col, const char *src,
               const char *fmt, ...);

/* -Werror turns warnings into errors, -w hides them. */
void diag_setup(int werror, int no_warn);

/* Errors printed since the start (warnings under -Werror count too). */
int diag_errors(void);

#endif
