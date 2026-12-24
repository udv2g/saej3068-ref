/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* The CRC page (page 251) of the paged exchanges: SeID and EvID (J3068/1 7.3.1, 7.4.1, both stages), SeJ3072 and EvJ3072 (J3068/2 8.2.2, 8.3.2,
   the certification stage). One paged_crc_t per channel and exchange holds the CRC of the cycle being sent, the CRC of the cycle being
   received, and what the last received cycle's check gave. */
#ifndef PAGED_CRC_H
#define PAGED_CRC_H

#include "lincp_platform.h"

#define CRC_PAGE 251U

/* EvCrcStatus, SeCrcStatus (J3068/1 6.1.10, 6.1.63) and their J3072 counterparts (J3068/2 7.3.9, 7.3.38): the high nibble says whether this device sends
   a CRC, the low nibble what it found in the other device's last cycle */
#define CRC_STATUS_SENT         0x10U
#define CRC_STATUS_NOT_CHECKED  0x00U   /* the other device sends no CRC, so there is nothing to check */
#define CRC_STATUS_MATCH        0x01U
#define CRC_STATUS_MISMATCH     0x0EU
#define CRC_STATUS_NO_CYCLE     0x0FU   /* no complete cycle from the other device in this stage yet */

typedef struct {
  uint8_t  tx[4];         /* CRC register over the pages sent since the control page, least significant byte first */
  uint8_t  rx[4];         /* ... over the pages received since the control page */
  uint8_t  rx_status;     /* the low nibble of the status this device sends */
  uint8_t  rx_stage;      /* the status byte's stage in the last control page received: 1 for the second stage (DATA, SUNSPEC), 0 for the first, 255 before any */
  uint8_t  rx_last_page;  /* the page received last in this cycle, the CRC page aside */
  bool     peer_sends;    /* the other device's control page says it sends a CRC */
} paged_crc_t;

/* the exchange begins (a control sequence starts or restarts) */
void paged_crc_init(paged_crc_t *p);
/* the CrcStatus byte for this device's control page; `id_status` is the status byte of that page. The low nibble speaks of the stage this device is in
   (J3068/1 6.1.10, 6.1.63): what was found in the stage before does not count, so the device that enters the second stage first says "no cycle yet" */
uint8_t paged_crc_status(const paged_crc_t *p, uint8_t id_status);
/* account for a page this device writes to its frame; the control page starts a new cycle */
void paged_crc_sent(paged_crc_t *p, uint8_t page, const uint8_t *bytes);
/* the 7 data bytes of the CRC page that closes the cycle being sent */
void paged_crc_fill_page(const paged_crc_t *p, uint8_t *bytes);
/* account for a page received from the other device, in any order and stage; call it once per received page */
void paged_crc_received(paged_crc_t *p, uint8_t page, const uint8_t *bytes);
/* TRUE when the page just received completes a cycle: pgs_read pages came after the control page (this one included), to_read and last_page are what the control
   page announced. A device that sends a CRC completes its cycle with a CRC page that matches, any other with its last page. */
bool paged_crc_cycle_complete(const paged_crc_t *p, uint8_t page, uint8_t pgs_read, uint8_t to_read, uint8_t last_page);

#endif
