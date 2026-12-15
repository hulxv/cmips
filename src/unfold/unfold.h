#ifndef CISCIFY_UNFOLD_H
#define CISCIFY_UNFOLD_H

#include <stdio.h>

#include "common/common.h"

/* Unfold one .cm program into plain MIPS.
 *   pass 1: load the template folders (o->include_dirs, last to first, so
 *           an earlier folder wins), then the program's .include files and
 *           .inst blocks
 *   pass 2: parse every line (after putting in its %NAME constants) and
 *           write it to `out`, then the helpers
 * `out` must be a file ftell works on (the listing keeps offsets into it;
 * write it with write_listing() from unfold/codegen.h). Stops after pass 1
 * when pass 1 has errors. Returns the number of errors (0 = all good). */
int unfold_file(const char *path, const Options *o, FILE *out);

#endif
