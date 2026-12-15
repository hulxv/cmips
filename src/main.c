/* cmips driver: reads the command line and runs unfold and the optimizer
 * on every input file. */

#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "common/common.h"
#include "common/diag.h"
#include "common/strutil.h"
#include "opt/opt.h"
#include "unfold/codegen.h"
#include "unfold/template.h"
#include "unfold/unfold.h"

#ifndef CISCIFY_VERSION
#define CISCIFY_VERSION "dev"
#endif

/* Where the built-in templates/ and rt/ folders are. CMake sets it to the
 * source folder. */
#ifndef CISCIFY_ROOT
#define CISCIFY_ROOT "."
#endif

#define MAX_INPUTS 64

static void usage(FILE *f)
{
    fputs("usage: cmips [options] file...\n"
          "\n"
          "  file.cm            unfold into plain MIPS, written to file.s\n"
          "  file.s             optimize plain MIPS, written to file.opt.s\n"
          "\n"
          "options:\n"
          "  -o <file>          write the output to <file> ('-' = stdout)\n"
          "  -O0                no optimization (default)\n"
          "  -O1, -O            run the optimizer\n"
          "  -f<rule>           turn one rule on\n"
          "  -fno-<rule>        turn one rule off\n"
          "  -I <dir>           add a template folder (searched before the\n"
          "                     built-in one)\n"
          "  -L <dir>           helper routine folder (default: built-in rt/)\n"
          "  -target=<name>     build for this system: mars (default), linux\n"
          "                     (Linux MIPS, run with qemu-mipsel), or a name\n"
          "                     that your own templates use with target=\n"
          "  -D <NAME>=<n>      set the constant %NAME to a number; it wins\n"
          "                     over a .const line\n"
          "  -save-temps        keep the unfolded MIPS in file.unfold.s\n"
          "  --listing[=file]   write a listing with code sizes (default\n"
          "                     file.lst)\n"
          "  -Wall              more warnings\n"
          "  -Werror            treat warnings as errors\n"
          "  -w                 no warnings\n"
          "  -v, --version      print the version\n"
          "  --help             print this help\n"
          "\n"
          "rules: forward, reload, push-pop, stack-merge, fold, no-op,\n"
          "       dead-scratch, jump-next, jump-chain\n",
          f);
}

static int find_rule(const char *name)
{
    int i;

    for (i = 0; i < RULE_COUNT; i++)
        if (strcmp(rule_names[i], name) == 0)
            return i;
    return -1;
}

/* The value of an option that takes one: "-Idir" or "-I dir". Moves *i
 * past it. NULL (after an error) when it is missing. */
static const char *option_value(int argc, char **argv, int *i)
{
    const char *opt = argv[*i];

    if (opt[2])
        return opt + 2;
    if (*i + 1 >= argc) {
        diag_error("cmips", 0, 0, NULL, "missing argument after '%s'", opt);
        return NULL;
    }
    return argv[++*i];
}

/* Fill *o and inputs[] from the command line. Returns 0 to go on, 1 to
 * stop with exit code 0 (--help, --version), -1 after errors. */
static int parse_args(int argc, char **argv, Options *o,
                      const char **inputs, int *ninputs)
{
    int i, r, user_dirs = 0;
    const char *dirs[MAX_DIRS];
    const char *v;

    memset(o, 0, sizeof *o);
    o->rt_dir = CISCIFY_ROOT "/rt";
    o->target = "mars";
    for (r = 0; r < RULE_COUNT; r++)
        o->rules[r] = -1;
    *ninputs = 0;

    for (i = 1; i < argc; i++) {
        const char *a = argv[i];

        if (strcmp(a, "--help") == 0) {
            usage(stdout);
            return 1;
        } else if (strcmp(a, "-v") == 0 || strcmp(a, "--version") == 0) {
            printf("cmips %s\n", CISCIFY_VERSION);
            return 1;
        } else if (a[0] != '-') {
            if (*ninputs == MAX_INPUTS) {
                diag_error("cmips", 0, 0, NULL, "too many input files (max %d)", MAX_INPUTS);
                return -1;
            }
            inputs[(*ninputs)++] = a;
        } else if (strncmp(a, "-o", 2) == 0) {
            if (!(v = option_value(argc, argv, &i)))
                return -1;
            o->output = v;
        } else if (strncmp(a, "-I", 2) == 0) {
            if (!(v = option_value(argc, argv, &i)))
                return -1;
            if (user_dirs == MAX_DIRS - 1) {
                diag_error("cmips", 0, 0, NULL, "too many -I folders (max %d)", MAX_DIRS - 1);
                return -1;
            }
            dirs[user_dirs++] = v;
        } else if (strncmp(a, "-L", 2) == 0) {
            if (!(v = option_value(argc, argv, &i)))
                return -1;
            o->rt_dir = v;
        } else if (strncmp(a, "-target=", 8) == 0) {
            if (!valid_target_name(a + 8)) {
                diag_error("cmips", 0, 0, NULL, "bad target name '%s'", a + 8);
                diag_note(NULL, 0, 0, NULL, "use letters, digits, '_' and '-' (at most 31)");
                return -1;
            }
            o->target = a + 8;
        } else if (strncmp(a, "-D", 2) == 0) {
            const char *eq;
            long long num;

            if (!(v = option_value(argc, argv, &i)))
                return -1;
            eq = strchr(v, '=');
            if (!eq) {
                diag_error("cmips", 0, 0, NULL, "'-D %s' needs a value, like -D NAME=10", v);
                return -1;
            }
            if (o->ndefs == MAX_DEFS) {
                diag_error("cmips", 0, 0, NULL, "too many -D options (max %d)", MAX_DEFS);
                return -1;
            }
            if ((size_t)(eq - v) >= sizeof o->def_name[0])
                o->def_name[o->ndefs][0] = '\0';
            else
                snprintf(o->def_name[o->ndefs], sizeof o->def_name[0], "%.*s", (int)(eq - v), v);
            if (!const_name_ok(o->def_name[o->ndefs])) {
                diag_error("cmips", 0, 0, NULL,
                           "bad constant name in '-D %s' (A-Z, 0-9 and '_', starting with a letter)", v);
                return -1;
            }
            if (!is_number(eq + 1, &num) || strlen(eq + 1) >= sizeof o->def_value[0]) {
                diag_error("cmips", 0, 0, NULL, "'-D %s': '%s' is not a number", v, eq + 1);
                return -1;
            }
            snprintf(o->def_value[o->ndefs], sizeof o->def_value[0], "%s", eq + 1);
            o->ndefs++;
        } else if (strcmp(a, "-O0") == 0) {
            o->opt_level = 0;
        } else if (strcmp(a, "-O") == 0 || strcmp(a, "-O1") == 0) {
            o->opt_level = 1;
        } else if (strncmp(a, "-fno-", 5) == 0 || strncmp(a, "-f", 2) == 0) {
            int on = strncmp(a, "-fno-", 5) != 0;
            const char *name = a + (on ? 2 : 5);

            if ((r = find_rule(name)) < 0) {
                diag_error("cmips", 0, 0, NULL, "unknown rule '%s' in '%s'", name, a);
                diag_note(NULL, 0, 0, NULL, "rules: forward, reload, push-pop, stack-merge, "
                          "fold, no-op, dead-scratch, jump-next, jump-chain");
                return -1;
            }
            o->rules[r] = on;
        } else if (strcmp(a, "-save-temps") == 0) {
            o->save_temps = 1;
        } else if (strcmp(a, "--listing") == 0) {
            o->listing = 1;
        } else if (strncmp(a, "--listing=", 10) == 0 && a[10]) {
            o->listing = 1;
            o->listing_file = a + 10;
        } else if (strcmp(a, "-Wall") == 0) {
            o->wall = 1;
        } else if (strcmp(a, "-Werror") == 0) {
            o->werror = 1;
        } else if (strcmp(a, "-w") == 0) {
            o->no_warn = 1;
        } else {
            diag_error("cmips", 0, 0, NULL, "unknown option '%s'", a);
            diag_note(NULL, 0, 0, NULL, "see 'cmips --help'");
            return -1;
        }
    }

    /* -I folders are searched first, then the built-in one. */
    for (i = 0; i < user_dirs; i++)
        o->include_dirs[i] = dirs[i];
    o->include_dirs[user_dirs] = CISCIFY_ROOT "/templates";
    o->ninclude = user_dirs + 1;

    /* A rule not named by -f/-fno- follows the -O level. */
    for (r = 0; r < RULE_COUNT; r++)
        if (o->rules[r] < 0)
            o->rules[r] = o->opt_level >= 1;

    if (*ninputs == 0) {
        diag_error("cmips", 0, 0, NULL, "no input files");
        return -1;
    }
    if (*ninputs > 1 && o->output) {
        diag_error("cmips", 0, 0, NULL, "cannot use -o with more than one input file");
        return -1;
    }
    if (*ninputs > 1 && o->listing_file) {
        diag_error("cmips", 0, 0, NULL,
                   "cannot use --listing=<file> with more than one input file");
        return -1;
    }
    return 0;
}

static int ends_with(const char *s, const char *end)
{
    size_t n = strlen(s), m = strlen(end);

    return n >= m && strcmp(s + n - m, end) == 0;
}

/* "dir/prog.cm" + ".s" -> "prog.s": like gcc -S, the file goes in the
 * current folder. */
static void out_name(char *buf, size_t n, const char *input, const char *ext)
{
    const char *base = strrchr(input, '/');
    const char *dot;

    base = base ? base + 1 : input;
    dot = strrchr(base, '.');
    if (!dot || dot == base)
        dot = base + strlen(base);
    snprintf(buf, n, "%.*s%s", (int)(dot - base), base, ext);
}

/* Copy everything in tmp (from the start) to path, or to stdout for "-".
 * Returns 0, or 1 after an error. */
static int save(FILE *tmp, const char *path)
{
    char buf[4096];
    size_t got;
    FILE *f;
    int bad;

    if (strcmp(path, "-") == 0) {
        f = stdout;
    } else if (!(f = fopen(path, "w"))) {
        diag_error("cmips", 0, 0, NULL, "cannot write '%s': %s", path, strerror(errno));
        return 1;
    }
    rewind(tmp);
    while ((got = fread(buf, 1, sizeof buf, tmp)) > 0)
        fwrite(buf, 1, got, f);
    bad = ferror(tmp) || ferror(f);
    if (f == stdout)
        bad |= fflush(f) != 0;
    else
        bad |= fclose(f) != 0;
    if (bad)
        diag_error("cmips", 0, 0, NULL, "cannot write '%s'", path);
    return bad;
}

/* Copy a whole file into tmp. Returns 0, or 1 after an error. */
static int copy_in(const char *path, FILE *tmp)
{
    char buf[4096];
    size_t got;
    FILE *f = fopen(path, "r");

    if (!f) {
        diag_error(path, 0, 0, NULL, "cannot open: %s", strerror(errno));
        return 1;
    }
    while ((got = fread(buf, 1, sizeof buf, f)) > 0)
        fwrite(buf, 1, got, tmp);
    fclose(f);
    return 0;
}

/* optimize_stream calls this for each instruction left, so the listing
 * shows the sizes after -O1. */
static void count_inst(long offset, const char *text)
{
    listing_count(offset, mips_cost(text));
}

static int optimizing(const Options *o)
{
    int r;

    for (r = 0; r < RULE_COUNT; r++)
        if (o->rules[r])
            return 1;
    return 0;
}

/* Run one input file. The output is built in a temporary file and only
 * saved when there are no errors, so a failed run leaves no half-written
 * output. Returns the number of errors. */
static int run_file(const char *input, const Options *o)
{
    char out_path[1024], lst_path[1024], tmp_path[1024];
    int is_cm = ends_with(input, ".cm");
    FILE *out = NULL, *lst = NULL;
    int errors = 0;

    if (!is_cm && !ends_with(input, ".s")) {
        diag_error(input, 0, 0, NULL, "not a .cm or .s file");
        return 1;
    }
    out_name(out_path, sizeof out_path, input, is_cm ? ".s" : ".opt.s");
    if (o->output)
        snprintf(out_path, sizeof out_path, "%s", o->output);

    out = tmpfile();
    if (o->listing && is_cm)
        lst = tmpfile();
    if (!out || (o->listing && is_cm && !lst)) {
        diag_error("cmips", 0, 0, NULL, "cannot make a temporary file");
        errors = 1;
        goto done;
    }

    if (is_cm)
        errors = unfold_file(input, o, out);
    else
        errors = copy_in(input, out);
    if (errors)
        goto done;

    if (is_cm && o->save_temps) {
        out_name(tmp_path, sizeof tmp_path, input, ".unfold.s");
        errors += save(out, tmp_path);
    }
    if (optimizing(o)) {
        FILE *opt = tmpfile();

        if (!opt) {
            diag_error("cmips", 0, 0, NULL, "cannot make a temporary file");
            errors = 1;
            goto done;
        }
        if (lst)
            listing_recount_begin();
        errors = optimize_stream(out, opt, o, input, lst ? count_inst : NULL);
        fclose(out);
        out = opt;
        if (errors)
            goto done;
    }

    if (lst) {
        write_listing(lst);
        if (o->listing_file)
            snprintf(lst_path, sizeof lst_path, "%s", o->listing_file);
        else
            out_name(lst_path, sizeof lst_path, input, ".lst");
        errors += save(lst, lst_path);
    }
    errors += save(out, out_path);

done:
    if (out)
        fclose(out);
    if (lst)
        fclose(lst);
    return errors;
}

int main(int argc, char **argv)
{
    const char *inputs[MAX_INPUTS];
    int ninputs, i, errors = 0, r;
    Options o;

    r = parse_args(argc, argv, &o, inputs, &ninputs);
    if (r != 0)
        return r < 0 ? 1 : 0;
    diag_setup(o.werror, o.no_warn);

    for (i = 0; i < ninputs; i++)
        errors += run_file(inputs[i], &o);
    return errors || diag_errors() ? 1 : 0;
}
