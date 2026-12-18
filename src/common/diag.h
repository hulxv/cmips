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

/* A line that was changed before it was parsed (unfold puts in the value
 * of each %NAME constant). Until diag_unmap(), a message for this file and
 * line shows `orig` instead of the changed line, and its column is moved
 * back to `orig`: map[i] is the column in `orig` of column i + 1 of the
 * changed line, for i = 0..n (map[n] is the end of the line). The strings
 * and the map are not copied. */
void diag_map_line(const char *file, int line, const char *orig, const int *map, int n);
void diag_unmap(void);

/* The column in the file for column `col` of `file`:`line` (the same
 * column when that line is not mapped). */
int diag_column(const char *file, int line, int col);

/* -Werror turns warnings into errors, -w hides them. */
void diag_setup(int werror, int no_warn);

/* Errors printed since the start (warnings under -Werror count too). */
int diag_errors(void);

#endif
