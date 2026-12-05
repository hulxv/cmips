#ifndef CISCIFY_PARSE_H
#define CISCIFY_PARSE_H

#include "common/common.h"

/* Call once before the first line of a file. `file` is used in error messages
 * and must stay valid until parse_end(). Resets the .inst block state. */
void parse_begin(const char *file);

/* Parse one line (a trailing newline is fine). Fills *out.
 *   LINE_CODE        instruction: label, op, op_col and ops are filled
 *   LINE_DIRECTIVE   directive, blank line, comment or label alone: copy raw
 *   LINE_INST_START  ".inst ..." line (the engine reads out->raw)
 *   LINE_INST_BODY   line inside a .inst block, raw text, no register check
 *   LINE_INST_END    ".end_inst"
 *   LINE_INCLUDE     .include "file": the file name is in out->ops[0].text,
 *                    ops[0].col is the column of the opening quote
 * Every column counts from 1 in the raw line.
 * Errors are printed as file:line:col: error: message and counted. */
LineType parse_line(const char *raw, int line_no, Line *out);

/* Call after the last line. Reports a file that ends inside a .inst block.
 * Returns the total number of errors since parse_begin() (0 = all good). */
int parse_end(void);

/* Errors since parse_begin(), so the caller can skip a line that had one. */
int parse_errors(void);

/* Fill *op from one operand text. `col` is the column (from 1) where `text`
 * starts in the source line; errors point at the bad part.
 * Returns 0, or -1 after printing an error. */
int classify_operand(const char *text, Operand *op, int line_no, int col);

#endif
