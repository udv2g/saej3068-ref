/* SPDX-License-Identifier: BSD-3-Clause */
#include "dump_common.h"
#include "../../../lincp/src/globals.c"
void dump_globals(dump_emit_fn emit) {
  DUMP("globals.c", EvFrequencies); DUMP("globals.c", SeFrequency); DUMP("globals.c", SeNomVoltsLL); DUMP("globals.c", SeNomVoltsLN);
  DUMP("globals.c", SeStatusInit); DUMP("globals.c", SeStatusOp); DUMP("globals.c", SeStatusVer);
  DUMP("globals.c", ev_id_status); DUMP("globals.c", se_id_status); DUMP("globals.c", ev_j3072_status); DUMP("globals.c", se_j3072_status);
}
