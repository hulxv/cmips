/* Run the cmips tests.
 *
 * usage: run_tests [-c path/to/cmips] [group...]
 *   group: programs/<name>, errors/<name>, cli, or programs / errors for
 *   all of that kind. No group runs everything. CMake adds one ctest test
 *   per group.
 *   MARS=/path/to/Mars4_5.jar   (default: Mars4_5.jar in the repo root)
 *   REQUIRE_MARS=1              fail instead of skip when MARS is missing
 *
 * tests/programs/<name>/  program.cm, expected.s, expected.txt, program.s
 * tests/errors/<name>.cm  with <name>.err: the first line cmips must print
 * tests/known_failures    checks that are expected to fail for now
 *
 * Check ids: <name>/unfold, <name>/opt-stable, <name>/size, <name>/size-O1,
 * <name>/run-O0, <name>/run-O1, <name>/run-hand, <name>/run-hand-O1,
 * errors/<name>, cli/<name>. */

#define _XOPEN_SOURCE 700

#include <dirent.h>
#include <stdarg.h>
#include <fcntl.h>
#include <ftw.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "test.h"

/* CMake sets both; the defaults work from the repo root. */
#ifndef TESTS_DIR
#define TESTS_DIR "tests"
#endif
#ifndef CMIPS_PATH
#define CMIPS_PATH "build/cmips"
#endif

#define PATH_LEN 4096

static char cmips[PATH_LEN];
static char mars[PATH_LEN];
static char tmp[PATH_LEN];
static int have_mars;

/* snprintf for paths and ids. A text that does not fit is cut, and the
 * check that uses it then fails. */
static void format(char *buf, size_t n, const char *fmt, ...)
    __attribute__((format(printf, 3, 4)));

static void format(char *buf, size_t n, const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(buf, n, fmt, ap);
    va_end(ap);
}

/* ---- files ----------------------------------------------------------- */

static int exists(const char *path)
{
    struct stat st;

    return stat(path, &st) == 0;
}

/* The whole file, or NULL. The caller frees it. */
static char *read_file(const char *path)
{
    FILE *f = fopen(path, "rb");
    char *buf = NULL;
    size_t len = 0, got;
    char chunk[4096];

    if (!f)
        return NULL;
    while ((got = fread(chunk, 1, sizeof chunk, f)) > 0) {
        char *bigger = realloc(buf, len + got + 1);

        if (!bigger) {
            free(buf);
            fclose(f);
            return NULL;
        }
        buf = bigger;
        memcpy(buf + len, chunk, got);
        len += got;
    }
    fclose(f);
    if (!buf && !(buf = malloc(1)))
        return NULL;
    buf[len] = '\0';
    return buf;
}

static void write_file(const char *path, const char *text)
{
    FILE *f = fopen(path, "w");

    if (f) {
        fputs(text, f);
        fclose(f);
    }
}

/* First line of a file without the newline; "" when empty or missing. */
static void first_line(const char *path, char *buf, size_t n)
{
    FILE *f = fopen(path, "r");

    buf[0] = '\0';
    if (!f)
        return;
    if (fgets(buf, (int)n, f))
        buf[strcspn(buf, "\r\n")] = '\0';
    fclose(f);
}

static int count_lines(const char *path)
{
    char *text = read_file(path);
    int n = 0;
    char *p;

    if (!text)
        return -1;
    for (p = text; *p; p++)
        if (*p == '\n')
            n++;
    if (p > text && p[-1] != '\n')
        n++;
    free(text);
    return n;
}

/* Print the first lines of a file, indented, under a failed check. */
static void show_file(const char *path, int max)
{
    char line[512];
    FILE *f = fopen(path, "r");

    if (!f)
        return;
    while (max-- > 0 && fgets(line, sizeof line, f))
        printf("        %s%s", line, strchr(line, '\n') ? "" : "\n");
    fclose(f);
}

static int remove_one(const char *path, const struct stat *st, int flag, struct FTW *ftw)
{
    (void)st;
    (void)flag;
    (void)ftw;
    return remove(path);
}

/* ---- running programs ------------------------------------------------- */

static void redirect(int fd, const char *path)
{
    int f = open(path ? path : "/dev/null", O_WRONLY | O_CREAT | O_TRUNC, 0644);

    if (f >= 0) {
        dup2(f, fd);
        close(f);
    }
}

/* Run argv in folder `dir` (NULL = here), with stdout and stderr going to
 * the files `out` and `err` (NULL = thrown away). Use absolute paths for
 * them. Returns the exit code, or -1 when it could not run or crashed. */
static int run(const char *dir, char *const argv[], const char *out, const char *err)
{
    pid_t pid;
    int status;

    fflush(stdout);
    pid = fork();
    if (pid < 0)
        return -1;
    if (pid == 0) {
        if (dir && chdir(dir) != 0)
            _exit(126);
        redirect(1, out);
        redirect(2, err);
        execvp(argv[0], argv);
        _exit(127);
    }
    if (waitpid(pid, &status, 0) < 0)
        return -1;
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

/* Run a MIPS file in MARS, its output into `out`. At most a million
 * steps, so a program that loops forever stops; an assembly or runtime
 * error gives a non-zero exit code. */
static int run_mars(const char *file, const char *out)
{
    char *argv[] = { "java", "-jar", mars, "nc", "ae2", "se3", "1000000", (char *)file, NULL };

    return run(NULL, argv, out, NULL);
}

/* Number of machine instructions MARS assembles from a MIPS file, or -1. */
static int mars_size(const char *file)
{
    char hex[PATH_LEN];
    char *argv[] = { "java", "-jar", mars, "nc", "ae2", "a", "dump", ".text", "HexText",
                     hex, (char *)file, NULL };

    format(hex, sizeof hex, "%s/dump.hex", tmp);
    remove(hex);
    if (run(NULL, argv, NULL, NULL) != 0)
        return -1;
    return count_lines(hex);
}

/* ---- comparing -------------------------------------------------------- */

/* Copy the next non-blank line of *p into buf with runs of spaces made
 * into one and no spaces at the ends. Returns 0 at the end of the text. */
static int next_mips_line(const char **p, char *buf, size_t n)
{
    while (**p) {
        size_t k = 0;
        int space = 0;

        for (; **p && **p != '\n'; (*p)++) {
            char c = **p;

            if (c == ' ' || c == '\t' || c == '\r') {
                space = k > 0;
                continue;
            }
            if (space && k + 1 < n)
                buf[k++] = ' ';
            space = 0;
            if (k + 1 < n)
                buf[k++] = c;
        }
        if (**p == '\n')
            (*p)++;
        buf[k] = '\0';
        if (k > 0)
            return 1;
    }
    return 0;
}

/* Compare two MIPS files, ignoring spacing and blank lines. On a
 * difference, `why` gets the first one, ready to print. */
static int same_mips(const char *got_path, const char *want_path, char *why, size_t n)
{
    char *got = read_file(got_path), *want = read_file(want_path);
    const char *g = got, *w = want;
    char gl[512], wl[512];
    int same = 0, more_g, more_w, line = 0;

    why[0] = '\0';
    if (!got || !want) {
        snprintf(why, n, "        cannot read %s\n", got ? want_path : got_path);
        goto done;
    }
    for (;;) {
        more_g = next_mips_line(&g, gl, sizeof gl);
        more_w = next_mips_line(&w, wl, sizeof wl);
        line++;
        if (!more_g && !more_w) {
            same = 1;
            break;
        }
        if (!more_g || !more_w || strcmp(gl, wl) != 0) {
            snprintf(why, n,
                     "        first difference at code line %d\n"
                     "        want: %s\n"
                     "        got:  %s\n",
                     line, more_w ? wl : "(end of file)", more_g ? gl : "(end of file)");
            break;
        }
    }
done:
    free(got);
    free(want);
    return same;
}

/* Compare MARS output with expected.txt, ignoring blank lines at the end. */
static int same_output(const char *got_path, const char *want_path)
{
    char *got = read_file(got_path), *want = read_file(want_path);
    size_t ng, nw;
    int same = 0;

    if (got && want) {
        ng = strlen(got);
        nw = strlen(want);
        while (ng > 0 && (got[ng - 1] == '\n' || got[ng - 1] == '\r'))
            ng--;
        while (nw > 0 && (want[nw - 1] == '\n' || want[nw - 1] == '\r'))
            nw--;
        same = ng == nw && memcmp(got, want, ng) == 0;
    }
    free(got);
    free(want);
    return same;
}

/* The "MIPS instructions" total in a listing, or -1. */
static int listing_total(const char *path)
{
    char line[256];
    int total = -1;
    FILE *f = fopen(path, "r");

    if (!f)
        return -1;
    while (fgets(line, sizeof line, f))
        if (strstr(line, "MIPS instructions") && strchr(line, ':'))
            total = atoi(strchr(line, ':') + 1);
    fclose(f);
    return total;
}

/* ---- the tests -------------------------------------------------------- */

static void program_test(const char *name)
{
    char dir[PATH_LEN], want[PATH_LEN], out[PATH_LEN], lst[PATH_LEN], log[PATH_LEN];
    char lst_opt[PATH_LEN + 16], lst1[PATH_LEN], lst1_opt[PATH_LEN + 16], id[256];
    char opt[PATH_LEN], opt2[PATH_LEN], hand[PATH_LEN], hand_opt[PATH_LEN], txt[PATH_LEN];
    const char *runs[4][2];
    int i, ok, got, size;

    printf("%s\n", name);
    format(dir, sizeof dir, "%s/programs/%s", TESTS_DIR, name);
    format(out, sizeof out, "%s/%s.s", tmp, name);
    format(lst, sizeof lst, "%s/%s.lst", tmp, name);
    format(log, sizeof log, "%s/%s.log", tmp, name);
    format(lst_opt, sizeof lst_opt, "--listing=%s", lst);
    format(lst1, sizeof lst1, "%s/%s.O1.lst", tmp, name);
    format(lst1_opt, sizeof lst1_opt, "--listing=%s", lst1);

    /* cmips program.cm must produce expected.s */
    {
        char *argv[] = { cmips, "program.cm", "-o", out, lst_opt, NULL };
        char why[2048] = "";

        format(id, sizeof id, "%s/unfold", name);
        format(want, sizeof want, "%s/expected.s", dir);
        ok = run(dir, argv, NULL, log) == 0;
        if (ok)
            ok = same_mips(out, want, why, sizeof why);
        if (test_result(id, ok)) {
            show_file(log, 10);
            fputs(why, stdout);
        }
    }

    /* optimizing the -O1 output again must change nothing */
    format(opt, sizeof opt, "%s/%s.opt.s", tmp, name);
    format(opt2, sizeof opt2, "%s/%s.opt2.s", tmp, name);
    {
        char *a1[] = { cmips, "-w", "-O1", "program.cm", "-o", opt, lst1_opt, NULL };
        char *a2[] = { cmips, "-w", "-O1", opt, "-o", opt2, NULL };
        char *first, *second;

        format(id, sizeof id, "%s/opt-stable", name);
        ok = run(dir, a1, NULL, log) == 0 && run(dir, a2, NULL, log) == 0;
        first = ok ? read_file(opt) : NULL;
        second = ok ? read_file(opt2) : NULL;
        ok = first && second && strcmp(first, second) == 0;
        if (test_result(id, ok))
            show_file(log, 10);
        free(first);
        free(second);
    }

    if (!have_mars) {
        const char *ids[] = { "size", "size-O1", "run-O0", "run-O1", "run-hand", "run-hand-O1" };

        for (i = 0; i < 6; i++) {
            format(id, sizeof id, "%s/%s", name, ids[i]);
            test_skip(id);
        }
        return;
    }

    /* the listing must count the same instructions MARS assembles */
    format(id, sizeof id, "%s/size", name);
    size = mars_size(out);
    got = listing_total(lst);
    if (test_result(id, size >= 0 && size == got))
        printf("        listing: %d, MARS: %d\n", got, size);

    /* and with -O1 it must count what is left after optimizing */
    format(id, sizeof id, "%s/size-O1", name);
    size = mars_size(opt);
    got = listing_total(lst1);
    if (test_result(id, size >= 0 && size == got))
        printf("        listing: %d, MARS: %d\n", got, size);

    /* every version must print expected.txt (the -O1 one is made above) */
    format(hand, sizeof hand, "%s/program.s", dir);
    format(hand_opt, sizeof hand_opt, "%s/%s.hand.opt.s", tmp, name);
    {
        char *a2[] = { cmips, "-w", "-O1", "program.s", "-o", hand_opt, NULL };

        run(dir, a2, NULL, NULL);
    }
    runs[0][0] = out;      runs[0][1] = "run-O0";
    runs[1][0] = opt;      runs[1][1] = "run-O1";
    runs[2][0] = hand;     runs[2][1] = "run-hand";
    runs[3][0] = hand_opt; runs[3][1] = "run-hand-O1";
    format(want, sizeof want, "%s/expected.txt", dir);
    for (i = 0; i < 4; i++) {
        format(id, sizeof id, "%s/%s", name, runs[i][1]);
        format(txt, sizeof txt, "%s/%s.%s.txt", tmp, name, runs[i][1]);
        ok = exists(runs[i][0]) && run_mars(runs[i][0], txt) == 0 && same_output(txt, want);
        if (test_result(id, ok))
            show_file(txt, 10);
    }
}

static void error_test(const char *dir, const char *src)
{
    char name[256], id[300], out[PATH_LEN], err[PATH_LEN], want_path[PATH_LEN];
    char got[512], want[512];
    char *argv[] = { cmips, (char *)src, "-o", out, NULL };
    int code;

    format(name, sizeof name, "%.*s", (int)(strlen(src) - 3), src);
    format(id, sizeof id, "errors/%s", name);
    format(out, sizeof out, "%s/%s.s", tmp, name);
    format(err, sizeof err, "%s/%s.err", tmp, name);
    format(want_path, sizeof want_path, "%s/%s.err", dir, name);

    code = run(dir, argv, NULL, err);
    first_line(err, got, sizeof got);
    first_line(want_path, want, sizeof want);
    if (test_result(id, code == 1 && strcmp(got, want) == 0 && !exists(out))) {
        printf("        want (exit 1): %s\n", want);
        printf("        got  (exit %d): %s%s\n", code, got,
               exists(out) ? "  (and it wrote an output file)" : "");
    }
}

/* One command line case: run cmips with argv in the cli folder, check the
 * exit code and the first line on stderr. */
static void cli(const char *dir, const char *name, int want_code, const char *want,
                char *argv[])
{
    char id[256], err[PATH_LEN], got[512];
    int code;

    format(id, sizeof id, "cli/%s", name);
    format(err, sizeof err, "%s/cli.err", tmp);
    code = run(dir, argv, NULL, err);
    first_line(err, got, sizeof got);
    if (test_result(id, code == want_code && strcmp(got, want) == 0)) {
        printf("        want (exit %d): %s\n", want_code, want);
        printf("        got  (exit %d): %s\n", code, got);
    }
}

static void cli_tests(void)
{
    char dir[PATH_LEN], path[PATH_LEN], out[PATH_LEN];
    char ok_s[PATH_LEN], ok_lst[PATH_LEN], bad_s[PATH_LEN], w_s[PATH_LEN];
    int code;

    printf("cli\n");
    format(dir, sizeof dir, "%s/cli", tmp);
    mkdir(dir, 0755);
    format(path, sizeof path, "%s/ok.cm", dir);
    write_file(path, "        .text\nmain:   li $v0, 10\n        syscall\n");
    format(path, sizeof path, "%s/bad.cm", dir);
    write_file(path, "        .text\nmain:   li $t9, 1\n");
    format(path, sizeof path, "%s/warn.cm", dir);   /* replaces mov RR: a warning */
    write_file(path, ".include \"data.cmh\"\n.inst mov RR\n    move %0, %1\n.end_inst\n"
               "        .text\nmain:   li $v0, 10\n        syscall\n");

    cli(dir, "no-input", 1, "cmips: error: no input files", (char *[]){ cmips, NULL });
    cli(dir, "unknown-option", 1, "cmips: error: unknown option '-x'",
        (char *[]){ cmips, "-x", "ok.cm", NULL });
    cli(dir, "unknown-rule", 1, "cmips: error: unknown rule 'nope' in '-fnope'",
        (char *[]){ cmips, "-fnope", "ok.cm", NULL });
    cli(dir, "missing-arg", 1, "cmips: error: missing argument after '-o'",
        (char *[]){ cmips, "ok.cm", "-o", NULL });
    cli(dir, "o-two-inputs", 1, "cmips: error: cannot use -o with more than one input file",
        (char *[]){ cmips, "-o", "x.s", "ok.cm", "ok.cm", NULL });
    cli(dir, "not-cm", 1, "x.c: error: not a .cm or .s file", (char *[]){ cmips, "x.c", NULL });
    cli(dir, "no-file", 1, "nope.cm: error: cannot open: No such file or directory",
        (char *[]){ cmips, "nope.cm", NULL });
    cli(dir, "help", 0, "", (char *[]){ cmips, "--help", NULL });
    cli(dir, "version", 0, "", (char *[]){ cmips, "--version", NULL });

    /* ok.cm --listing writes ok.s and ok.lst in the current folder */
    format(ok_s, sizeof ok_s, "%s/ok.s", dir);
    format(ok_lst, sizeof ok_lst, "%s/ok.lst", dir);
    code = run(dir, (char *[]){ cmips, "ok.cm", "--listing", NULL }, NULL, NULL);
    test_result("cli/default-names", code == 0 && exists(ok_s) && exists(ok_lst));

    /* -o - writes to stdout */
    {
        char line[256];

        format(out, sizeof out, "%s/stdout.txt", tmp);
        run(dir, (char *[]){ cmips, "ok.cm", "-o", "-", NULL }, out, NULL);
        first_line(out, line, sizeof line);
        test_result("cli/stdout", strcmp(line, "# Generated by ciscify from ok.cm") == 0);
    }

    /* a failed run writes no output file */
    format(bad_s, sizeof bad_s, "%s/bad.s", dir);
    code = run(dir, (char *[]){ cmips, "bad.cm", NULL }, NULL, NULL);
    test_result("cli/no-output-on-error", code == 1 && !exists(bad_s));

    /* a warning is an error under -Werror: no output either */
    format(w_s, sizeof w_s, "%s/w.s", dir);
    code = run(dir, (char *[]){ cmips, "-O1", "-Werror", "warn.cm", "-o", "w.s", NULL }, NULL,
               NULL);
    test_result("cli/werror-no-output", code == 1 && !exists(w_s));
}

/* ---- choosing groups ------------------------------------------------- */

static char **groups;
static int ngroups;
static int *group_used;

/* 1 if the group "kind/name" (or "cli") was asked for. */
static int wanted(const char *kind, const char *name)
{
    char full[512];
    int i, yes = ngroups == 0;

    if (name)
        format(full, sizeof full, "%s/%s", kind, name);
    else
        format(full, sizeof full, "%s", kind);
    for (i = 0; i < ngroups; i++)
        if (strcmp(groups[i], kind) == 0 || strcmp(groups[i], full) == 0)
            yes = group_used[i] = 1;
    return yes;
}

/* ---- main ------------------------------------------------------------- */

static int is_dir_entry(const struct dirent *e)
{
    return e->d_name[0] != '.';
}

static int ends_with(const char *s, const char *end)
{
    size_t n = strlen(s), m = strlen(end);

    return n >= m && strcmp(s + n - m, end) == 0;
}

int main(int argc, char **argv)
{
    struct dirent **list;
    char path[PATH_LEN], dir[PATH_LEN];
    const char *env, *cmips_arg = CMIPS_PATH;
    int i, n, code, printed = 0;

    groups = calloc((size_t)argc, sizeof *groups);
    group_used = calloc((size_t)argc, sizeof *group_used);
    if (!groups || !group_used)
        return 1;
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-c") == 0 && i + 1 < argc)
            cmips_arg = argv[++i];
        else if (argv[i][0] == '-') {
            printf("usage: run_tests [-c path/to/cmips] [group...]\n");
            return 1;
        } else
            groups[ngroups++] = argv[i];
    }
    if (!realpath(cmips_arg, cmips) || access(cmips, X_OK) != 0) {
        printf("cmips not found: %s (build it first, or pass -c <path>)\n", cmips_arg);
        return 1;
    }
    env = getenv("MARS");
    format(path, sizeof path, "%s", env && *env ? env : TESTS_DIR "/../Mars4_5.jar");
    if (!realpath(path, mars))
        format(mars, sizeof mars, "%s", path);
    have_mars = exists(mars) &&
                run(NULL, (char *[]){ "java", "-version", NULL }, NULL, NULL) == 0;
    if (!have_mars) {
        env = getenv("REQUIRE_MARS");
        if (env && strcmp(env, "1") == 0) {
            printf("MARS not found: %s (or java is missing)\n", mars);
            return 1;
        }
        printf("MARS not found: %s; the MARS checks are skipped\n", mars);
    }

    format(tmp, sizeof tmp, "/tmp/cmips-tests-XXXXXX");
    if (!mkdtemp(tmp)) {
        perror("mkdtemp");
        return 1;
    }
    test_load_known(TESTS_DIR "/known_failures");

    format(dir, sizeof dir, "%s/programs", TESTS_DIR);
    n = scandir(dir, &list, is_dir_entry, alphasort);
    for (i = 0; i < n; i++) {
        struct stat st;

        format(path, sizeof path, "%s/%s", dir, list[i]->d_name);
        if (stat(path, &st) == 0 && S_ISDIR(st.st_mode) &&
            wanted("programs", list[i]->d_name))
            program_test(list[i]->d_name);
        free(list[i]);
    }
    if (n > 0)
        free(list);

    format(dir, sizeof dir, "%s/errors", TESTS_DIR);
    n = scandir(dir, &list, is_dir_entry, alphasort);
    for (i = 0; i < n; i++) {
        char name[256];

        format(name, sizeof name, "%s", list[i]->d_name);
        if (ends_with(name, ".cm")) {
            name[strlen(name) - 3] = '\0';
            if (wanted("errors", name)) {
                if (!printed++)
                    printf("errors\n");
                error_test(dir, list[i]->d_name);
            }
        }
        free(list[i]);
    }
    if (n > 0)
        free(list);

    if (wanted("cli", NULL))
        cli_tests();

    code = test_summary();
    for (i = 0; i < ngroups; i++) {
        if (!group_used[i]) {
            printf("no test group '%s'\n", groups[i]);
            code = 1;
        }
    }
    nftw(tmp, remove_one, 16, FTW_DEPTH | FTW_PHYS);
    return code;
}
