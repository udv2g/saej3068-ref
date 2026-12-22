/* SPDX-License-Identifier: BSD-3-Clause */
#include "dump_common.h"
#include "../../../lincp/src/ids_handler.c"
void dump_ids_handler(dump_emit_fn emit) {
  DUMP("ids_handler.c", ids_xmit_buff_1_A); DUMP("ids_handler.c", ids_xmit_buff_2_A);
  DUMP("ids_handler.c", ids_xmit_buff_1_B); DUMP("ids_handler.c", ids_xmit_buff_2_B);
  DUMP("ids_handler.c", id_pages_to_send); DUMP("ids_handler.c", data_pages_to_send);
}
