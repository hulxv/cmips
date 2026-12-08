#ifndef CISCIFY_RULES_H
#define CISCIFY_RULES_H

#include "inst.h"

typedef struct
{
    const char *name;
    int (*match)(Inst *at);
    void (*rewrite)(Inst *at);
    int enabled;
} PeepholeRule;

/* ---- PeepholeRule switches ---------------------------------------------------- */

int rules_set_enabled(const char *name, int enabled);
void rules_set_all(int enabled);
int rules_is_enabled(const char *name);

/* ---- Helpers for rules ------------------------------------------------ */

Inst *next_live(Inst *at);
Inst *prev_live(Inst *at);
void delete_inst(Inst *at);
int is_safe(Inst *from, Inst *to);

/* ---- Engine ----------------------------------------------------------- */

int apply_rules(Inst *list, PeepholeRule *table);
int run_rules(Inst *list);
int sweep_eliminated(Inst **list);
int optimize_all(Inst **list, int *passes);

#endif