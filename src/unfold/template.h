#ifndef CISCIFY_TEMPLATE_H
#define CISCIFY_TEMPLATE_H

#include <stddef.h>

#include "common/common.h"

#define TPL_MAX_LINES 64
#define TPL_LINE_LEN  96
#define TPL_TARGETS_LEN 64                  /* "linux,spim" */

/* One `.inst <name> <kinds> [helper=<name>] [target=<list>]` block. */
typedef struct {
    char name[16];
    char kinds[5];                          /* "RM"; "" for none ("-")  */
    char helper[32];                        /* "" when there is none    */
    char targets[TPL_TARGETS_LEN];          /* "linux,spim"; "" = every
                                               target                   */
    char body[TPL_MAX_LINES][TPL_LINE_LEN]; /* comments, blanks removed */
    int  nlines;
    int  writes_t8;                         /* body changes $t8         */
    char file[256];                         /* where it was defined     */
    int  line;
} Template;

/* Add one template to the table. Every loader goes through here, so the
 * checks and messages are the same everywhere:
 *   - same name, kinds and targets already in the table from another
 *     file: replaced, with a warning
 *   - same name, kinds and targets twice in one file: error
 *   - two target lists that share a target: both stay, the later one is
 *     used for that target, with a warning
 *   - %N past the number of kinds, or an unknown %x: error (%NAME, with
 *     capital letters, is a constant and is checked when it is used)
 * `targets` is a comma list like "linux,spim", or "" for every target.
 * Returns 0, or -1 after printing an error. */
int add_template(const char *name, const char *kinds, const char *helper,
                 const char *targets, char body[][TPL_LINE_LEN], int nlines,
                 const char *file, int line);

/* Load one .cmh file (only .inst blocks, .const lines and comments). A
 * file that was already loaded is skipped. Returns the number of errors. */
int load_template_file(const char *path);

/* Load every .cmh in a folder, in name order. A folder that does not
 * exist is skipped. Returns the number of errors. */
int load_template_dir(const char *dir);

/* Pass 1 over a program: collect its .inst blocks and load the files
 * named by .include (the program's folder first, then each -I folder).
 * Included files load before the program's own blocks, so the program's
 * version of an instruction wins. Block mistakes (.inst without
 * .end_inst, ...) are left to the parser in pass 2. Returns the number
 * of errors. */
int collect_inline_templates(const char *src_path, const Options *o);

/* The template for this line, matched by name and operand kinds, or NULL.
 * A plain name matches both M and L. A template that names the current
 * target (templates_set_target) wins over one with no target=; of two
 * that match equally, the one defined later wins. */
const Template *find_template(const Line *l);

/* When find_template found nothing: a template with this name and these
 * operand kinds that only exists for other targets (NULL if there is
 * none). `targets` gets the targets that have it, like "mars, spim". */
const Template *find_template_elsewhere(const Line *l, char *targets, size_t n);

/* 1 if some template has this name (with any kinds). */
int template_name_known(const char *name);

/* The kinds accepted by `name`, like "RM, MR, MI" ("-" for none). */
void template_kinds_of(const char *name, char *buf, size_t n);

/* Empty the table (templates and constants) and forget which files were
 * loaded. The target stays. */
void templates_clear(void);

/* ---- targets ---------------------------------------------------------- */

/* The target the program is built for (default "mars"). The name is
 * copied. */
void templates_set_target(const char *target);
const char *templates_target(void);

/* 1 if the name is allowed: letters, digits, '_' and '-', 1 to 31 long. */
int valid_target_name(const char *name);

/* 1 if some template or constant lists this target. */
int target_mentioned(const char *target);

/* ---- constants (.const and -D) ---------------------------------------- */

/* 1 if the name is allowed: A-Z, 0-9 and '_', starting with a letter,
 * 1 to 31 long. */
int const_name_ok(const char *name);

/* `.const NAME value [target=<list>]`. Same rules as add_template: the
 * same name and targets from another file is replaced with a warning, in
 * the same file it is an error. Returns 0, or -1 after printing an error. */
int add_const(const char *name, const char *value, const char *targets,
              const char *file, int line);

/* -D NAME=value: wins over every .const. */
void define_const(const char *name, const char *value);

/* The value of a constant for the current target: -D first, then a .const
 * that lists the target, then a .const with no target. NULL if unknown. */
const char *const_value(const char *name);

#endif
