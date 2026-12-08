#ifndef CISCIFY_OPT_H
#define CISCIFY_OPT_H

#include <stdio.h>

#include "common/common.h"
#include "inst.h"

int optimize_memory(Inst *list);

/* Optimize the MIPS text in `in` (read from the start) into `out`, with
 * the rules that are on in o->rules. `name` is for messages. Returns 0, or
 * 1 after an error. */
int optimize_stream(FILE *in, FILE *out, const Options *o, const char *name);

#endif
