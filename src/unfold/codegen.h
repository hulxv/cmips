#ifndef CISCIFY_CODEGEN_H
#define CISCIFY_CODEGEN_H

#include <stdio.h>

#include "common/common.h"

/* Call once per program before the first expand_line. `src_file` is used
 * in error messages. When `lst` is not NULL the listing header is
 * written to it. */
void codegen_begin(const char *src_file, FILE *lst);

/* Pass 2 for one line. Call it for LINE_CODE and LINE_DIRECTIVE lines
 * only (.inst blocks and .include lines are left out of the output).
 *   - not an instruction (directive, label alone, blank, comment):
 *     copied unchanged
 *   - CISC instruction: label on its own line, "# line N: ...", the
 *     scaled-index line, the filled template, the post-increment line
 *   - real MIPS (no template with that name, or no template with these
 *     kinds and every operand is a register or a number): copied unchanged
 * Errors go through diag. `lst` may be NULL. */
void expand_line(const Line *l, FILE *out, FILE *lst);

/* Append every helper used so far, in order of first use, after a
 * "# ---- helpers ----" line. Each one is <rt_dir>/<name>.s. */
void append_helpers(FILE *out, const char *rt_dir);

/* The totals at the end of the listing. Call after append_helpers. */
void write_listing_totals(FILE *lst);

/* Number of real instructions MARS makes from one MIPS line, measured with
 * MARS's "dump .text":
 *   la label = 2, la label(reg) = 3
 *   lw/sw label = 2, lw/sw label(reg) = 3
 *   li outside 16 bits = 2
 *   "op a, b, <number>": table in codegen.c (subi = 2, addi with a number
 *   outside 16 bits = 3, ...)
 *   everything else 1
 * Labels, directives, comments and blank lines are 0. */
int mips_cost(const char *mips_line);

#endif
