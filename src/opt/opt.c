#include "opt.h"

#include "blocks.h"
#include "forward.h"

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
        if (current->type != LINE_INSTRUCTION)
        {
            current = current->next;
            continue;
        }

        Inst *start = current;
        Inst *end = current;

        while (end->next)
        {
            Inst *next = end->next;

            if (next->type == LINE_DIRECTIVE)
                break;

            if (next->type == LINE_INSTRUCTION && next->block_start)
                break;

            end = next;
        }

        total_forwarded += forward_memory(start, end);

        current = end->next;
    }

    return total_forwarded;
}
