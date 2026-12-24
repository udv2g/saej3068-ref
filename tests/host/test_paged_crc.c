/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* Driver of tests/test_paged_crc.py: reads pages from standard input, 16 hexadecimal digits a line (page number and seven data bytes), feeds them to lincp/src/paged_crc.c as
   sent and, with the CRC page it then builds, as received. A line "end" closes the cycle: prints the CRC page and the status byte the receiver would send. */
#include <stdio.h>
#include <string.h>
#include "paged_crc.h"

int main(void) {
  paged_crc_t p;
  char line[64];
  uint8_t control[7] = { 1, 0, 0, 0, 0x1F, 0xFF, 0xFF }, crc[7];
  unsigned v[8], i;
  paged_crc_init(&p);
  if (paged_crc_status(&p, 1) != 0x1FU) { printf("start status %02X\n", paged_crc_status(&p, 1)); return 1; }
  paged_crc_sent(&p, 0, control);
  paged_crc_received(&p, 0, control);
  while (fgets(line, sizeof line, stdin)) {
    if (strncmp(line, "end", 3) == 0) {
      paged_crc_fill_page(&p, crc);
      paged_crc_received(&p, CRC_PAGE, crc);
      for (i = 0; i < 7; i++) printf("%02X", crc[i]);
      printf(" %02X\n", paged_crc_status(&p, 1));
      if (paged_crc_status(&p, 3) != 0x1FU) { printf("the first stage's result in the second stage: %02X\n", paged_crc_status(&p, 3)); return 1; }
      paged_crc_sent(&p, 0, control);
      paged_crc_received(&p, 0, control);
    } else if (sscanf(line, "%2x%2x%2x%2x%2x%2x%2x%2x", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7]) == 8) {
      uint8_t b[7];
      for (i = 0; i < 7; i++) b[i] = (uint8_t)v[i + 1];
      paged_crc_sent(&p, (uint8_t)v[0], b);
      paged_crc_received(&p, (uint8_t)v[0], b);
    } else {
      printf("bad line: %s", line);
      return 1;
    }
  }
  return 0;
}
