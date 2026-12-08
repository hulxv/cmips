#include "forward.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

typedef struct MemoryMap
{
    char addr[64];
    char reg[8];
    int from_load; /* 0: learned from a store, 1: from a load */
    struct MemoryMap *next;
} MemoryMap;

/* -fforward: a load after a store of the same address.
 * -freload: a load after a load of the same address. */
static int forward_on = 1;
static int reload_on = 1;

void forward_set_enabled(int forward, int reload)
{
    forward_on = forward != 0;
    reload_on = reload != 0;
}

/* The register that holds the value at addr, if the rule that learned it
 * is on. */
static const char *find_mapping(
    const MemoryMap *maps,
    const char *addr)
{
    for (const MemoryMap *current = maps;
         current;
         current = current->next)
    {
        if (strcmp(current->addr, addr) == 0)
        {
            int on = current->from_load ? reload_on : forward_on;

            return on ? current->reg : NULL;
        }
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
    const char *reg,
    int from_load)
{
    invalidate_address(maps, addr);

    MemoryMap *entry = malloc(sizeof(*entry));

    if (!entry)
        return;

    snprintf(entry->addr, sizeof(entry->addr), "%s", addr);
    snprintf(entry->reg, sizeof(entry->reg), "%s", reg);
    entry->from_load = from_load;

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

static int is_simple_label(const char *addr)
{
    if (!addr || !addr[0])
        return 0;

    if (!isalpha((unsigned char)addr[0]) && addr[0] != '_')
        return 0;

    for (const char *current = addr + 1; *current; current++)
    {
        if (!isalnum((unsigned char)*current) && *current != '_')
            return 0;
    }

    return 1;
}

static int is_ambiguous_label(
    const Inst *list,
    const char *label)
{
    for (const Inst *current = list; current; current = current->next)
    {
        if (current->type != REC_DIRECTIVE)
            continue;

        if (!current->labels || !current->labels->next)
            continue;

        for (const Label *current_label = current->labels;
             current_label;
             current_label = current_label->next)
        {
            if (strcmp(current_label->name, label) == 0)
                return 1;
        }
    }

    return 0;
}

int forward_memory(Inst *block_start, Inst *block_end)
{
    if (!block_start || !block_end)
        return 0;

    Inst *list_head = block_start;

    while (list_head->prev)
        list_head = list_head->prev;

    MemoryMap *maps = NULL;
    int forwarded = 0;

    for (Inst *current = block_start;
         current;
         current = current->next)
    {
        if (current->type != REC_INSTRUCTION)
        {
            if (current->type == REC_DIRECTIVE)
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
                is_simple_label(current->addr) &&
                !is_ambiguous_label(list_head, current->addr) &&
                current->uses[0][0])
            {
                if (forward_on)
                    add_mapping(&maps, current->addr, current->uses[0], 0);
                else
                    invalidate_address(&maps, current->addr);
            }
            else
            {
                clear_mappings(&maps);
            }
        }
        else if (current->mem == MEM_LOAD)
        {
            int trackable_addr =
                is_simple_label(current->addr) &&
                !is_ambiguous_label(list_head, current->addr);

            if (!trackable_addr)
                clear_mappings(&maps);

            const char *source =
                strcmp(current->op, "lw") == 0 && trackable_addr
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

                    if (reload_on)
                        add_mapping(&maps, original_addr,
                                    current->dest, 1);

                    forwarded++;
                }
            }
            else if (current->dest[0])
            {
                invalidate_register(&maps, current->dest);

                if (strcmp(current->op, "lw") == 0 && trackable_addr &&
                    reload_on)
                {
                    add_mapping(&maps, current->addr, current->dest, 1);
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
