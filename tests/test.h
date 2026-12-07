#ifndef CMIPS_TEST_H
#define CMIPS_TEST_H

/* Small helpers for the C tests: one line per check, a list of checks
 * that are expected to fail for now, and a summary at the end.
 *
 *     PASS   the check passed
 *     FAIL   the check failed
 *     XFAIL  the check failed, and it is in the known failures list
 *     XPASS  the check passed, but it is still in the list (a failure, so
 *            the list is kept up to date)
 *     SKIP   the check could not run (no MARS)
 *
 * Include it in one .c file per test program. */

#include <stdio.h>
#include <string.h>

enum { T_PASS, T_FAIL, T_XFAIL, T_XPASS, T_SKIP, T_COUNT };

static const char *t_names[T_COUNT] = { "PASS", "FAIL", "XFAIL", "XPASS", "SKIP" };
static int t_counts[T_COUNT];
static char t_known[256][128];
static int t_nknown;

/* Read the known failures: one check id per line, '#' starts a comment.
 * A missing file is an empty list. */
static void test_load_known(const char *path)
{
    char line[256];
    FILE *f = fopen(path, "r");

    if (!f)
        return;
    while (fgets(line, sizeof line, f) && t_nknown < 256) {
        char *p = line, *end;

        if ((end = strchr(p, '#')))
            *end = '\0';
        while (*p == ' ' || *p == '\t')
            p++;
        end = p + strlen(p);
        while (end > p && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\n' ||
                           end[-1] == '\r'))
            *--end = '\0';
        if (*p)
            snprintf(t_known[t_nknown++], sizeof t_known[0], "%.127s", p);
    }
    fclose(f);
}

static int test_known(const char *id)
{
    int i;

    for (i = 0; i < t_nknown; i++)
        if (strcmp(t_known[i], id) == 0)
            return 1;
    return 0;
}

static void test_print(int status, const char *id)
{
    t_counts[status]++;
    printf("  %-5s  %s\n", t_names[status], id);
}

/* Report one check. Returns 1 when it counts as a failure (FAIL or
 * XPASS), so the caller can print the details under it. */
static int test_result(const char *id, int ok)
{
    int status;

    if (test_known(id))
        status = ok ? T_XPASS : T_XFAIL;
    else
        status = ok ? T_PASS : T_FAIL;
    test_print(status, id);
    return status == T_FAIL || status == T_XPASS;
}

static void test_skip(const char *id)
{
    test_print(T_SKIP, id);
}

/* Print the totals. Returns the exit code: 1 if any check failed. */
static int test_summary(void)
{
    printf("\n%d passed, %d failed, %d known failures, "
           "%d known failures now passing, %d skipped\n",
           t_counts[T_PASS], t_counts[T_FAIL], t_counts[T_XFAIL],
           t_counts[T_XPASS], t_counts[T_SKIP]);
    return (t_counts[T_FAIL] || t_counts[T_XPASS]) ? 1 : 0;
}

#endif
