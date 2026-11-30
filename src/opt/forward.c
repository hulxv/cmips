#include "forward.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct MemoryMap
{
    char addr[64];
    char reg[8];
    struct MemoryMap *next;
} MemoryMap;

static const char *find_mapping(
    const MemoryMap *maps,
    const char *addr)
{
    for (const MemoryMap *current = maps;
         current;
         current = current->next)
    {
        if (strcmp(current->addr, addr) == 0)
            return current->reg;
    }

    return NULL;
}

static void invalidate_register(
    MemoryMap **maps,
    const char *reg)
{
    MemoryMap **current = maps;

    while (*current)
    {
        if (same_register((*current)->reg, reg))
        {
            MemoryMap *removed = *current;
            *current = removed->next;
            free(removed);
        }
        else
        {
            current = &(*current)->next;
        }
    }
}

static void invalidate_address(
    MemoryMap **maps,
    const char *addr)
{
    MemoryMap **current = maps;

    while (*current)
    {
        if (strcmp((*current)->addr, addr) == 0)
        {
            MemoryMap *removed = *current;
            *current = removed->next;
            free(removed);
        }
        else
        {
            current = &(*current)->next;
        }
    }
}

static void add_mapping(
    MemoryMap **maps,
    const char *addr,
    const char *reg)
{
    invalidate_address(maps, addr);

    MemoryMap *entry = malloc(sizeof(*entry));

    if (!entry)
        return;

    snprintf(entry->addr, sizeof(entry->addr), "%s", addr);
    snprintf(entry->reg, sizeof(entry->reg), "%s", reg);

    entry->next = *maps;
    *maps = entry;
}

static void clear_mappings(MemoryMap **maps)
{
    while (*maps)
    {
        MemoryMap *removed = *maps;
        *maps = removed->next;
        free(removed);
    }
}

int forward_memory(Inst *block_start, Inst *block_end)
{
    if (!block_start || !block_end)
        return 0;

    MemoryMap *maps = NULL;
    int forwarded = 0;

    for (Inst *current = block_start;
         current;
         current = current->next)
    {
        if (current->type != LINE_INSTRUCTION)
        {
            if (current->type == LINE_DIRECTIVE)
                clear_mappings(&maps);

            if (current == block_end)
                break;

            continue;
        }

        if (current->ctrl == CTRL_CALL ||
            current->ctrl == CTRL_RETURN ||
            current->ctrl == CTRL_SYSCALL)
        {
            clear_mappings(&maps);
        }
        else if (current->mem == MEM_STORE)
        {
            if (strcmp(current->op, "sw") == 0 &&
                current->addr[0] &&
                !strchr(current->addr, '(') &&
                current->uses[0][0])
            {
                add_mapping(&maps, current->addr, current->uses[0]);
            }
            else
            {
                clear_mappings(&maps);
            }
        }
        else if (current->mem == MEM_LOAD)
        {
            const char *source =
                strcmp(current->op, "lw") == 0
                    ? find_mapping(maps, current->addr)
                    : NULL;

            if (source)
            {
                if (same_register(source, current->dest))
                {
                    current->eliminated = 1;
                    forwarded++;
                }
                else
                {
                    char source_reg[8];
                    char original_addr[64];

                    snprintf(source_reg, sizeof(source_reg),
                             "%s", source);

                    snprintf(original_addr, sizeof(original_addr),
                             "%s", current->addr);

                    invalidate_register(&maps, current->dest);

                    snprintf(current->op, sizeof(current->op),
                             "move");

                    snprintf(current->operands[1],
                             sizeof(current->operands[1]),
                             "%s", source_reg);

                    current->operand_count = 2;
                    current->operands[2][0] = '\0';
                    current->operands[3][0] = '\0';

                    current->mem = MEM_NONE;
                    current->addr[0] = '\0';

                    memset(current->uses, 0,
                           sizeof(current->uses));

                    snprintf(current->uses[0],
                             sizeof(current->uses[0]),
                             "%s", source_reg);

                    current->ctrl = CTRL_NORMAL;
                    current->target[0] = '\0';

                    snprintf(current->raw, sizeof(current->raw),
                             "move %s, %s",
                             current->dest, source_reg);

                    add_mapping(&maps, original_addr,
                                current->dest);

                    forwarded++;
                }
            }
            else if (current->dest[0])
            {
                invalidate_register(&maps, current->dest);

                if (strcmp(current->op, "lw") == 0 &&
                    current->addr[0] &&
                    !strchr(current->addr, '('))
                {
                    add_mapping(&maps, current->addr, current->dest);
                }
            }
        }
        else if (current->dest[0])
        {
            invalidate_register(&maps, current->dest);
        }

        if (current == block_end)
            break;
    }

    clear_mappings(&maps);

    return forwarded;
}
