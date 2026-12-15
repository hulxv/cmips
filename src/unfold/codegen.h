#ifndef CISCIFY_CODEGEN_H
#define CISCIFY_CODEGEN_H

#include <stdio.h>

#include "common/common.h"

/* Call once per program before the first expand_line. `src_file` is used
 * in error messages. */
void codegen_begin(const char *src_file);

/* Pass 2 for one line. Call it for LINE_CODE and LINE_DIRECTIVE lines
 * only (.inst blocks and .include lines are left out of the output).
 *   - not an instruction (directive, label alone, blank, comment):
 *     copied unchanged
 *   - CISC instruction: label on its own line, "# line N: ...", the
 *     scaled-index line, the filled template, the post-increment line
 *   - real MIPS (no template with that name, or no template with these
 *     kinds and every operand is a register or a number): copied unchanged
 * Every instruction line becomes a listing row. Errors go through diag. */
void expand_line(const Line *l, FILE *out);

/* Append every helper used so far, in order of first use, after a
 * "# ---- helpers ----" line. Each one is <rt_dir>/<target>/<name>.s when
 * that file exists (a helper written for one target), otherwise
 * <rt_dir>/<name>.s. */
void append_helpers(FILE *out, const char *rt_dir, const char *target);

/* The listing: one row per instruction line (source line, CISC bytes, MIPS
 * instructions), then the totals. Call after append_helpers. */
void write_listing(FILE *lst);

/* After -O1, count the MIPS instructions again: listing_recount_begin()
 * sets every count to 0, then listing_count() is called once per
 * instruction left, with the offset where its line was in the unfolded
 * output. The cost goes to the row that wrote that line, or to the
 * helpers. */
void listing_recount_begin(void);
void listing_count(long offset, int cost);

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
