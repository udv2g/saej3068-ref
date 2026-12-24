/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* The CRC page of the paged exchanges (paged_crc.h). The CRC is CRC-32/ISO-HDLC (J3068/1 6.1.9, 6.1.62): polynomial 04C11DB7, reflected, initial value and final
   exclusive-or FFFFFFFF. It covers the page number and the seven data bytes of every page of the cycle in the order sent, the control page and the CRC page
   itself left out (J3068/1 7.3.1.1, 7.4.1.1; J3068/2 8.2.2.1, 8.3.2.1). */
#include "lincp_defs.h"
#include "paged_crc.h"

#define CRC_START 0xFFFFFFFFUL
#define FIRST_STAGE 0U
#define SECOND_STAGE 1U
#define STAGE_UNKNOWN 255U
#define STATUS_SECOND_STAGE 3U   /* DATA (J3068/1 6.1.30) and SUNSPEC (J3068/2) have the same number */

/* the CRC of the 16 values of a nibble (polynomial EDB88320, the reflected form) */
static const uint32_t crc_nibble[16] = {
  0x00000000UL, 0x1DB71064UL, 0x3B6E20C8UL, 0x26D930ACUL, 0x76DC4190UL, 0x6B6B51F4UL, 0x4DB26158UL, 0x5005713CUL,
  0xEDB88320UL, 0xF00F9344UL, 0xD6D6A3E8UL, 0xCB61B38CUL, 0x9B64C2B0UL, 0x86D3D2D4UL, 0xA00AE278UL, 0xBDBDF21CUL
};

static uint8_t stage_of(uint8_t id_status) { return (id_status == STATUS_SECOND_STAGE) ? SECOND_STAGE : FIRST_STAGE; }

static uint32_t crc_byte(uint32_t crc, uint8_t b) {
  crc = (crc >> 4) ^ crc_nibble[(uint8_t)((uint8_t)crc ^ b) & 0x0FU];
  crc = (crc >> 4) ^ crc_nibble[(uint8_t)((uint8_t)crc ^ (uint8_t)(b >> 4)) & 0x0FU];
  return crc;
}

static uint32_t crc_page(uint32_t crc, uint8_t page, const uint8_t *bytes) {
  uint8_t i;
  crc = crc_byte(crc, page);
  for (i = 0; i < 7U; i++) crc = crc_byte(crc, bytes[i]);
  return crc;
}

void paged_crc_init(paged_crc_t *p) {
  p->tx = CRC_START;
  p->rx = CRC_START;
  p->rx_status = CRC_STATUS_NO_CYCLE;
  p->rx_stage = STAGE_UNKNOWN;
  p->rx_last_page = 0;
  p->peer_sends = FALSE;
}

uint8_t paged_crc_status(const paged_crc_t *p, uint8_t id_status) {
  uint8_t found = p->rx_status;
  if (p->peer_sends && p->rx_stage != stage_of(id_status)) found = CRC_STATUS_NO_CYCLE;
#ifdef SEND_CRC_PAGES
  return (uint8_t)(CRC_STATUS_SENT | found);
#else
  return found;
#endif
}

void paged_crc_sent(paged_crc_t *p, uint8_t page, const uint8_t *bytes) {
  if (page == 0) {
    p->tx = CRC_START;
  } else if (page != CRC_PAGE) {
    p->tx = crc_page(p->tx, page, bytes);
  }
}

void paged_crc_fill_page(const paged_crc_t *p, uint8_t *bytes) {
  uint32_t crc = p->tx ^ CRC_START;
  uint8_t i;
  for (i = 0; i < 4U; i++) {   /* byte A is the least significant (J3068/1 6.2) */
    bytes[i] = (uint8_t)crc;
    crc >>= 8;
  }
  for (i = 4U; i < 7U; i++) bytes[i] = 0xFF;   /* not defined in this page (J3068/1 7.5.1.3, 7.5.2.3) */
}

void paged_crc_received(paged_crc_t *p, uint8_t page, const uint8_t *bytes) {
  if (page == 0) {
    uint8_t stage = stage_of(bytes[0]);
    p->peer_sends = (bytes[4] & 0xF0U) == CRC_STATUS_SENT;   /* any other high nibble, FF (Not Available) included, is not a CRC sent */
    if (!p->peer_sends) {
      p->rx_status = CRC_STATUS_NOT_CHECKED;
    } else if (stage != p->rx_stage || p->rx_status == CRC_STATUS_NOT_CHECKED) {
      p->rx_status = CRC_STATUS_NO_CYCLE;
    }
    p->rx_stage = stage;
    p->rx = CRC_START;
    p->rx_last_page = 0;
  } else if (page != CRC_PAGE) {
    p->rx = crc_page(p->rx, page, bytes);
    p->rx_last_page = page;
  } else if (p->peer_sends) {
    uint32_t crc = ((uint32_t)bytes[3] << 24) | ((uint32_t)bytes[2] << 16) | ((uint32_t)bytes[1] << 8) | (uint32_t)bytes[0];
    p->rx_status = (crc == (p->rx ^ CRC_START)) ? CRC_STATUS_MATCH : CRC_STATUS_MISMATCH;
  }
}

bool paged_crc_cycle_complete(const paged_crc_t *p, uint8_t page, uint8_t pgs_read, uint8_t to_read, uint8_t last_page) {
  if (!p->peer_sends) return (bool)(pgs_read == to_read && page == last_page);
  return (bool)(page == CRC_PAGE && p->rx_status == CRC_STATUS_MATCH &&
                (uint8_t)(pgs_read - 1U) == to_read && p->rx_last_page == last_page);   /* the CRC page is not one of the announced pages (J3068/1 7.2.2.7, 7.2.3.1) */
}
