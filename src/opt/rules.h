#ifndef CISCIFY_RULES_H
#define CISCIFY_RULES_H

#include "inst.h"

typedef struct
{
    const char *name;
    int (*match)(Inst *at);
    void (*rewrite)(Inst *at);
    int enabled;
} Rule;

int rules_set_enabled(const char *name, int enabled);

void rules_set_all(int enabled);

int rules_is_enabled(const char *name);

Inst *next_live(Inst *at);
Inst *prev_live(Inst *at);

void delete_inst(Inst *at);

int is_safe(Inst *from, Inst *to);

int apply_rules(Inst *list, Rule *table);

int run_rules(Inst *list);

int sweep_eliminated(Inst **list);

int optimize_all(Inst **list, int *passes);

#endif