/* SPDX-License-Identifier: BSD-3-Clause */
#include "dump_common.h"
#include "../../../lincp/src/protocol_version_handler.c"
void dump_protocol_version_handler(dump_emit_fn emit) {
  DUMP("protocol_version_handler.c", pversions_list);
}
