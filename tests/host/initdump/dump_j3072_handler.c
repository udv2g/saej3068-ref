/* SPDX-License-Identifier: BSD-3-Clause */
#include "dump_common.h"
#include "../../../lincp/src/j3072_handler.c"
void dump_j3072_handler(dump_emit_fn emit) {
  DUMP("j3072_handler.c", cert_xmit_buff_1_A); DUMP("j3072_handler.c", cert_xmit_buff_2_A);
  DUMP("j3072_handler.c", cert_xmit_buff_1_B); DUMP("j3072_handler.c", cert_xmit_buff_2_B);
  DUMP("j3072_handler.c", cert_pages_to_send);
}
