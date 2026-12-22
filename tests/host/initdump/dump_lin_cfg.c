/* SPDX-License-Identifier: BSD-3-Clause */
#include "dump_common.h"
#include "lin_cfg.c"
void dump_lin_cfg(dump_emit_fn emit) {
  DUMP("lin_cfg.c", g_lin_frame_data_buffer);
}
