#ifndef OP_SPAWN_H
#define OP_SPAWN_H

#include "labrctl_ctl.h"
#include "ops/op_store.h"

#define MAX_ARGV (BREG_REG_BYTES / 2 + 1)
#define MAX_ENVP (BREG_REG_BYTES / 2 + 1)

void op_spawn(struct labrctl_ctl* ctl, __u64* bufferpage);

#endif // OP_SPAWN_H
