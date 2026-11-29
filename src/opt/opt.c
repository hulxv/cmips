
#include "opt.h"

#include "blocks.h"
#include "forward.h"

int optimize_memory(Inst *list)
{
    if (!list)
        return 0;

    split_blocks(list);

    int total_forwarded = 0;

    for (Inst *start = list; start;)
    {
        Inst *end = start;

        while (end->next && !end->next->block_start)
            end = end->next;

        total_forwarded += forward_memory(start, end);

        start = end->next;
    }

    return total_forwarded;
}
