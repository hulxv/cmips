#ifndef CISCIFY_STRUTIL_H
#define CISCIFY_STRUTIL_H

/* Remove leading and trailing white space. Returns a pointer INTO s
 * (it may not be s itself); the trailing part is cut in place. */
char *trim(char *s);

/* Cut the string at the first '#' that is not inside "double quotes". */
void strip_comment(char *s);

/* Decimal or 0x hex number with an optional sign. Stores the value in *value
 * and returns 1; returns 0 if s is not a number (or does not fit 32 bits). */
int is_number(const char *s, long long *value);

/* 1 if v fits in one MIPS immediate (-32768 .. 65535). */
int fits16(long long v);

/* "$t0", "$sp", "$zero", "$4", ... (integer registers only). */
int is_register(const char *s);

/* "$f0" .. "$f31". */
int is_freg(const char *s);

/* Label / symbol name: letter or '_', then letters, digits and '_'. */
int is_name(const char *s);

#endif
