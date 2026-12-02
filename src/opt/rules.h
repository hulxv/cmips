#ifndef CISCIFY_RULES_H
#define CISCIFY_RULES_H

#include "inst.h"

/*
 * A peephole rule.
 *
 * match()   returns 1 when the rule applies at `at`.
 * rewrite() transforms the code at `at`. To delete an instruction a rule
 *           calls delete_inst(); it never unlinks nodes itself.
 * enabled   per-rule switch (-f<rule> / -fno-<rule>).
 */
typedef struct
{
    const char *name;
    int (*match)(Inst *at);
    void (*rewrite)(Inst *at);
    int enabled;
} Rule;

/* ---- Rule switches ---------------------------------------------------- */

/* Enable or disable one rule by name. Returns 0 if the name is unknown. */
int rules_set_enabled(const char *name, int enabled);

/* Enable or disable every rule. */
void rules_set_all(int enabled);

/* Returns 1 or 0 for a known rule, -1 for an unknown name. */
int rules_is_enabled(const char *name);

/* ---- Helpers for rules ------------------------------------------------ */

/* Next/previous live instruction (skips comments, blanks, label-only lines
 * and deleted instructions). Returns NULL at a directive or at the list end,
 * so a rule never looks across a section boundary. */
Inst *next_live(Inst *at);
Inst *prev_live(Inst *at);

/* Mark an instruction as deleted. The node is unlinked later by
 * sweep_eliminated(), so the list stays valid while rules are scanning. */
void delete_inst(Inst *at);

/* Returns 1 when code can be combined or moved from `from` to `to` (inclusive
 * of `to`, exclusive of `from`) without crossing a used label, a function
 * call, return, syscall, a directive or a store through a pointer.
 * Requires up-to-date block_start flags (see split_blocks). */
int is_safe(Inst *from, Inst *to);

/* ---- Engine ----------------------------------------------------------- */

/* One pass over `list` with the given NULL-terminated rule table.
 * Returns the number of rewrites performed. */
int apply_rules(Inst *list, Rule *table);

/* One pass with the built-in rule table. Returns the number of rewrites. */
int run_rules(Inst *list);

/* Unlink every deleted instruction. Labels on a deleted instruction are never
 * lost: they move to the next live instruction, or, when there is none, the
 * node stays as a label-only line. May change the list head. Returns how
 * many instructions were deleted.
 *
 * Printing convention: a label name is printed once, at its first
 * occurrence (a label-only line, or the labels list of an instruction), and
 * an instruction is printed from `raw`, not `source`. */
int sweep_eliminated(Inst **list);

/* Memory forwarding + peephole rules, repeated until a full pass changes
 * nothing. `passes` (optional) receives the number of passes executed.
 * Returns the total number of changes. */
int optimize_all(Inst **list, int *passes);

#endif