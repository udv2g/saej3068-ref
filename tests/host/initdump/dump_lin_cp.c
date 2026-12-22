/* SPDX-License-Identifier: BSD-3-Clause */
#include "dump_common.h"
#include "../../../lincp/src/lin-cp.c"
void dump_lin_cp(dump_emit_fn emit) {
  DUMP("lin-cp.c", SeCommVer); DUMP("lin-cp.c", EvCommVer);
  DUMP("lin-cp.c", EvStatusVer); DUMP("lin-cp.c", EvStatusInit); DUMP("lin-cp.c", EvStatusOp);
  DUMP("lin-cp.c", EvMinVoltsLL); DUMP("lin-cp.c", EvMinVoltsLN);
  DUMP("lin-cp.c", SeMaxAmpsL1); DUMP("lin-cp.c", SeMaxAmpsL2); DUMP("lin-cp.c", SeMaxAmpsL3); DUMP("lin-cp.c", SeMaxAmpsN);
#ifdef SE_CONFIG
  DUMP("lin-cp.c", EvSelectedVer); /* unused (dropped) in the EV role */
#endif
}
