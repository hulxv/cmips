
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
        if (current->type != LINE_INSTRUCTION)
            continue;

        if (current->ctrl != CTRL_BRANCH &&
            current->ctrl != CTRL_JUMP &&
            current->ctrl != CTRL_CALL)
            continue;

        if (strcmp(current->target, label) == 0)
            return 1;
    }

    return 0;
}

static Inst *next_instruction(Inst *inst)
{
    while (inst && inst->type != LINE_INSTRUCTION)
        inst = inst->next;

    return inst;
}

static int has_targeted_label(const Inst *list, const Inst *inst)
{
    for (const Label *label = inst->labels; label; label = label->next)
    {
        if (is_targeted_label(list, label->name))
            return 1;
    }

    return 0;
}
/* Mark the beginning of each basic block. */
void split_blocks(Inst *list)
{
    if (!list)
        return;

    /* Pass 1: Clear previous block markers. */
    Inst *first = NULL;

    for (Inst *current = list; current; current = current->next)
    {
        current->block_start = 0;

        if (!first && current->type == LINE_INSTRUCTION)
            first = current;
    }

    if (!first)
        return;

    /* The first instruction always starts a block. */
    first->block_start = 1;

    /* Pass 2: Mark block boundaries. */
    for (Inst *current = list; current; current = current->next)
    {
        if (current->type != LINE_INSTRUCTION)
            continue;

        if (has_targeted_label(list, current))
            current->block_start = 1;

        if (is_control_transfer(current))
        {
            Inst *next = next_instruction(current->next);

            if (next)
                next->block_start = 1;
        }
    }
}
