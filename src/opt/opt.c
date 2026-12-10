#include "opt.h"

#include "blocks.h"
#include "forward.h"
#include "rules.h"
#include "common/diag.h"

/* Same order as the Rule enum in common/common.h. */
const char *const rule_names[RULE_COUNT] = {
    "forward", "reload", "push-pop", "stack-merge", "fold",
    "no-op", "dead-scratch", "jump-next", "jump-chain",
};

int optimize_memory(Inst *list)
{
    if (!list)
        return 0;

    split_blocks(list);

    int total_forwarded = 0;
    Inst *current = list;

    while (current)
    {
        /* Skip non-instruction source lines. */
        if (current->type != REC_INSTRUCTION)
        {
            current = current->next;
            continue;
        }

        Inst *start = current;
        Inst *end = current;

        while (end->next)
        {
            Inst *next = end->next;

            if (next->type == REC_DIRECTIVE)
                break;

            if (next->type == REC_INSTRUCTION && next->block_start)
                break;

            end = next;
        }

        total_forwarded += forward_memory(start, end);

        current = end->next;
    }

    return total_forwarded;
}

int optimize_stream(FILE *in, FILE *out, const Options *o, const char *name,
                    void (*count)(long offset, const char *text))
{
    Inst *list;

    /* forward and reload live in forward.c, the rest in rules.c. */
    forward_set_enabled(o->rules[RULE_FORWARD], o->rules[RULE_RELOAD]);

    for (int r = RULE_PUSH_POP; r < RULE_COUNT; r++)
        rules_set_enabled(rule_names[r], o->rules[r]);

    rewind(in);
    list = read_mips_file(in, name);

    if (!list)
    {
        if (ferror(in))
        {
            diag_error(name, 0, 0, NULL, "cannot read the MIPS to optimize");
            return 1;
        }

        return 0; /* empty input: empty output */
    }

    optimize_all(&list, NULL);
    write_mips(list, out);

    for (const Inst *i = list; count && i; i = i->next)
        if (i->type == REC_INSTRUCTION && !i->eliminated)
            count(i->offset, i->raw);

    free_instructions(list);

    if (ferror(out))
    {
        diag_error(name, 0, 0, NULL, "cannot write the optimized MIPS");
        return 1;
    }

    return 0;
}
