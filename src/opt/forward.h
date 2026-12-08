#ifndef CISCIFY_FORWARD_H
#define CISCIFY_FORWARD_H

#include "inst.h"

int forward_memory(Inst *block_start, Inst *block_end);

/* Turn the two forwarding rules on or off (both on by default). */
void forward_set_enabled(int forward, int reload);

#endif
