#ifndef CISCIFY_TEMPLATE_H
#define CISCIFY_TEMPLATE_H

#include <stddef.h>

#include "common/common.h"

#define TPL_MAX_LINES 64
#define TPL_LINE_LEN  96

/* One `.inst <name> <kinds> [helper=<name>]` block. */
typedef struct {
    char name[16];
    char kinds[5];                          /* "RM"; "" for none ("-")  */
    char helper[32];                        /* "" when there is none    */
    char body[TPL_MAX_LINES][TPL_LINE_LEN]; /* comments, blanks removed */
    int  nlines;
    int  writes_t8;                         /* body changes $t8         */
    char file[256];                         /* where it was defined     */
    int  line;
} Template;

/* Add one template to the table. Every loader goes through here, so the
 * checks and messages are the same everywhere:
 *   - same name and kinds already in the table from another file:
 *     replaced, with a warning
 *   - same name and kinds twice in one file: error
 *   - %N past the number of kinds, or an unknown %x: error
 * Returns 0, or -1 after printing an error. */
int add_template(const char *name, const char *kinds, const char *helper,
                 char body[][TPL_LINE_LEN], int nlines,
                 const char *file, int line);

/* Load one .cmh file (only .inst blocks and comments). A file that was
 * already loaded is skipped. Returns the number of errors. */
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
 * A plain name matches both M and L. */
const Template *find_template(const Line *l);

/* 1 if some template has this name (with any kinds). */
int template_name_known(const char *name);

/* The kinds accepted by `name`, like "RM, MR, MI" ("-" for none). */
void template_kinds_of(const char *name, char *buf, size_t n);

/* Empty the table and forget which files were loaded. */
void templates_clear(void);

#endif
