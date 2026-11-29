
#include "blocks.h"

#include <string.h>

/* Check whether an instruction ends a basic block. */
static int is_control_transfer(const Inst *inst)
{
    return inst->ctrl != CTRL_NORMAL;
}

/* Check whether a label is targeted by a control transfer. */
static int is_targeted_label(const Inst *list, const char *label)
{
    for (const Inst *current = list; current; current = current->next)
    {
        if ((current->ctrl == CTRL_BRANCH ||
             current->ctrl == CTRL_JUMP ||
             current->ctrl == CTRL_CALL) &&
            strcmp(current->target, label) == 0)
        {
            return 1;
        }
    }

    return 0;
}

/* Mark the beginning of each basic block. */
void split_blocks(Inst *list)
{
    if (!list)
        return;

    /* Pass 1: Clear previous block markers. */
    for (Inst *current = list; current; current = current->next)
        current->block_start = 0;

    /* The first instruction always starts a block. */
    list->block_start = 1;

    /* Pass 2: Mark block boundaries. */
    for (Inst *current = list; current; current = current->next)
    {
        if (current->label[0] &&
            is_targeted_label(list, current->label))
        {
            current->block_start = 1;
        }

        if (is_control_transfer(current) && current->next)
            current->next->block_start = 1;
    }
}
