/* SPDX-License-Identifier: BSD-3-Clause */
#include "dump_common.h"
#include "../../../lincp/src/pilot.c"
void dump_pilot(dump_emit_fn emit) {
  int ev_state[2];
  ev_state[0] = (int)Ev_State[0]; ev_state[1] = (int)Ev_State[1]; /* an enum: its width differs between compilers, so report the values */
  DUMP("pilot.c", ev_state);
}
