/* SPDX-License-Identifier: BSD-3-Clause */
#include "dump_common.h"
#include "../../../lincp/src/info_code_handler.c"
void dump_info_code_handler(dump_emit_fn emit) {
  DUMP("info_code_handler.c", info_codes_rcv_buff); DUMP("info_code_handler.c", info_codes_xmit_buff_1); DUMP("info_code_handler.c", info_codes_xmit_buff_2);
}
