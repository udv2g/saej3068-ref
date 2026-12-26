/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* Ported from the reference implementation (udv2g/saej3068-ref, commit 83b9ff0): Project/Sources/j3072_handler.c, mechanically (rewrites R1-R6 of tools/port_slice.py), then edited by hand. */
#include "lin-cp.h"
#include "globals.h"
#include "ids_handler.h"
#include "j3072_handler.h"
#include "paged_crc.h"
#include "utils.h"
#include "hal.h"

#ifdef __HIWARE__
#pragma MESSAGE DISABLE C2705 //possible loss of data
#endif

///>Declarations

typedef struct  {
  uint16_t EvPwrCtrlModesSpt;
  uint16_t EvSupGridCode1;
  uint16_t EvVRefL1N;
  uint16_t EvVRefLL;
  uint16_t EvWMaxRtg;
  uint16_t EvVAMaxRtg;
  uint16_t EvIvarMaxRtg;
  uint16_t EvAvarMaxRtg;
  uint16_t EvChaWMaxRtg;
  uint16_t EvChaVAMaxRtg;
} ev_cert_vars_t;

typedef struct  {
  uint8_t EvInverterSMN[33];
} ev_cert_strings_t;

/* J3068/2 7.3.2, 7.3.16, 7.3.49: 56-bit numbers (seconds since 1 January 1970), least significant byte first, as on the wire; all FF is Not Available */
typedef struct  {
  uint8_t EvCertificationDate[HAL_CERT_TIME_BYTES];
  uint8_t EvUpdateTime[HAL_CERT_TIME_BYTES];
} ev_cert_times_t;

typedef struct  {
  uint16_t SePwrCtrlModesSpt;
  uint16_t SeWMaxEVSE;
  uint16_t SeChaWMaxEVSE;
  uint16_t SeIvarMaxEVSE;
  uint16_t SeAvarMaxEVSE;
  uint8_t SeFreqOver1FreqA;
  uint16_t SeFreqOver1TimeA;
  uint8_t SeFreqOver2FreqA;
  uint16_t SeFreqOver2TimeA;
  uint8_t SeFreqUnder1FreqA;
  uint16_t SeFreqUnder1TimeA;
  uint8_t SeFreqUnder2FreqA;
  uint16_t SeFreqUnder2TimeA;
  uint16_t SeLV3hLV2lLNA;
  uint16_t SeLV3TimeA;
  uint16_t SeLV2hLV1lLNA;
  uint16_t SeLV2TimeA;
  uint16_t SeLV1hLNA;
  uint16_t SeLV1TimeA;
  uint16_t SeHV1lLNA;
  uint16_t SeHV1TimeA;
  uint16_t SeHV1hHV2lLNA;
  uint16_t SeHV2TimeA;
} se_cert_vars_t;

typedef struct  {
  uint8_t SeUpdateTimeEVSE[HAL_CERT_TIME_BYTES];
} se_cert_times_t;

typedef struct  {
  ev_cert_strings_t  s;
  ev_cert_times_t    t;
  ev_cert_vars_t     v;
} ev_cert_t;

typedef struct  {
  se_cert_times_t    t;
  se_cert_vars_t     v;
} se_cert_t;

#ifdef EV_CONFIG
  ev_cert_t cert_xmit_buff_1_A, cert_xmit_buff_2_A, cert_xmit_buff_1_B, cert_xmit_buff_2_B;
  se_cert_t cert_rcv_buff_1_A, cert_rcv_buff_2_A, cert_rcv_buff_1_B, cert_rcv_buff_2_B;
  ev_cert_t *act_cert_xmit[2], *inact_cert_xmit[2];
  se_cert_t *act_cert_rcv[2], *inact_cert_rcv[2];
#else
  se_cert_t cert_xmit_buff_1_A, cert_xmit_buff_2_A, cert_xmit_buff_1_B, cert_xmit_buff_2_B;
  ev_cert_t cert_rcv_buff_1_A, cert_rcv_buff_2_A, cert_rcv_buff_1_B, cert_rcv_buff_2_B;
  se_cert_t *act_cert_xmit[2], *inact_cert_xmit[2];
  ev_cert_t *act_cert_rcv[2], *inact_cert_rcv[2];
#endif

///<Declarations

///>pgs_to_send
/* J3068/1 6.1.45, 7.2.2.4, 7.2.3.1, J3068/2 7.3.12 (project decision, 2026-11-29): the page count of a control page leaves the control page out, and a receiver
   completes a cycle only on exactly that many pages after the control page (strict: a cycle with a page missing, or a peer that counts the control page, does not complete) */
#define CONTROL_PAGE_COUNTED 0U

#ifdef EV_CONFIG
#define NUM_CERT_PGS2SND 12
const uint8_t cert_pages_to_send[NUM_CERT_PGS2SND] = { 0, 1, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, };
#else
#define NUM_CERT_PGS2SND 10
const uint8_t cert_pages_to_send[NUM_CERT_PGS2SND] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, };
#endif
///<pgs_to_send

static bool first_data[2] = {FALSE, FALSE};
static paged_crc_t cert_crc[2];   /* the CRC page of SeJ3072 and EvJ3072 (certification stage only), set up by j3072_init() */
#ifdef SEND_CRC_PAGES
#define CRC_PGS2SND 1U            /* the CRC page follows the last page of a cycle (J3068/1 7.2.2.7, by J3068/2 8.1.1.1) */
#else
#define CRC_PGS2SND 0U
#endif
/* The page pointer of the stream this device sends (the certification stage). A restart (j3072_init) sets it back to the control page, so the first cycle
   after a restart sends the pages its control page announces, from the first (J3068/1 7.2.2.4, 7.2.2.6; J3068 9.4.1.2, 9.4.1.3). */
static uint8_t xmit_pgs_indx[2] = {0, 0};

/* the page counts of the exchange in progress: 255 until the first control page arrives (set by j3072_data_init()) */
static uint8_t cert_pgs_to_read[2], cert_last_pg[2];

/* The start-up clears RAM and has no copy-down (ports/s12g96/src/s12g96_reset.c): what the reference port gave these objects as
   initialisers is set here, once, by lincp_data_init(). The inverter's text is the port's (hal_identity_string()), followed by
   zeros, or FF in every byte without one (J3068/2 7.3.6: all zeros would be an error); the times are the port's numbers (hal_certification_time()). */
static bool cert_untouched[2];   /* nothing has touched the certification buffers and pages since they were cleared: a restart after a restart, as at a wake-up, has nothing to do here (docs/TIMING.md) */

void j3072_data_init(void) {
  uint8_t ch;
  for (ch = 0; ch < 2; ch++) {
    cert_untouched[ch] = FALSE;
    cert_pgs_to_read[ch] = 255;
    cert_last_pg[ch]     = 255;
  }
#ifdef EV_CONFIG
  mem_fill_string(cert_xmit_buff_1_A.s.EvInverterSMN, (uint8_t)sizeof(cert_xmit_buff_1_A.s.EvInverterSMN), hal_identity_string(HAL_CERT_EV_INVERTER_SMN), ids_rest_of_text(hal_identity_string(HAL_CERT_EV_INVERTER_SMN)));
  hal_certification_time(HAL_TIME_EV_CERTIFICATION, cert_xmit_buff_1_A.t.EvCertificationDate);
  hal_certification_time(HAL_TIME_EV_UPDATE, cert_xmit_buff_1_A.t.EvUpdateTime);
#else
  hal_certification_time(HAL_TIME_SE_UPDATE, cert_xmit_buff_1_A.t.SeUpdateTimeEVSE);
#endif
  mem_copy(&cert_xmit_buff_1_A, &cert_xmit_buff_2_A, (uint16_t)sizeof(cert_xmit_buff_1_A));
  mem_copy(&cert_xmit_buff_1_A, &cert_xmit_buff_1_B, (uint16_t)sizeof(cert_xmit_buff_1_A));
  mem_copy(&cert_xmit_buff_1_A, &cert_xmit_buff_2_B, (uint16_t)sizeof(cert_xmit_buff_1_A));
}

///>j3072_init()

#ifdef EV_CONFIG
void clear_cert_xmit_buff(ev_cert_t *cert_xmit_buff)  {
  mem_init(&(cert_xmit_buff->v), (uint16_t)sizeof(ev_cert_vars_t), 0xFF);
}
void clear_cert_rcv_buff(se_cert_t *cert_rcv_buff)  {
  mem_init(&(cert_rcv_buff->v), (uint16_t)sizeof(se_cert_vars_t), 0xFF);
  mem_init(&(cert_rcv_buff->t), (uint16_t)sizeof(se_cert_times_t), 0xFF);
}
#else
void clear_cert_xmit_buff(se_cert_t *cert_xmit_buff)  {
  mem_init(&(cert_xmit_buff->v), (uint16_t)sizeof(se_cert_vars_t), 0xFF);
}
void clear_cert_rcv_buff(ev_cert_t *cert_rcv_buff)  {
  mem_init(&(cert_rcv_buff->v), (uint16_t)sizeof(ev_cert_vars_t), 0xFF);
  mem_init(&(cert_rcv_buff->s), (uint16_t)sizeof(ev_cert_strings_t), 0x00);
  mem_init(&(cert_rcv_buff->t), (uint16_t)sizeof(ev_cert_times_t), 0xFF);
}
#endif


static volatile uint8_t cert_to_tell[2];

/* from the main loop */
void tell_certification(void) {
  uint8_t ch;
  for (ch = 0; ch < 2U; ch++) {
    if (!cert_to_tell[ch]) continue;
    cert_to_tell[ch] = FALSE;
    PrintConsoleString("====CERT COMPLETE!!!!===\r\n", 0);
    return;
  }
}

void j3072_init(uint8_t ch) {
  if (cert_untouched[ch]) return;
  cert_untouched[ch] = TRUE;
  cert_to_tell[ch] = FALSE;
  se_j3072_status[ch] = CERT_INCOMPLETE;
  ev_j3072_status[ch] = CERT_INCOMPLETE;
  first_data[ch]= FALSE;
  xmit_pgs_indx[ch] = 0;   /* the control page preloaded below is page index 0 */

  act_cert_xmit[ch] = ch ? &cert_xmit_buff_1_B : &cert_xmit_buff_1_A;
  inact_cert_xmit[ch] = ch ? &cert_xmit_buff_2_B : &cert_xmit_buff_2_A;
  act_cert_rcv[ch] = ch ? &cert_rcv_buff_1_B : &cert_rcv_buff_1_A;
  inact_cert_rcv[ch] = ch ? &cert_rcv_buff_2_B : &cert_rcv_buff_2_A;

  clear_cert_xmit_buff(act_cert_xmit[ch]);
  clear_cert_xmit_buff(inact_cert_xmit[ch]);
  clear_cert_rcv_buff(act_cert_rcv[ch]);
  clear_cert_rcv_buff(inact_cert_rcv[ch]);
  paged_crc_init(&cert_crc[ch]);
  cert_xmit(ch, 0); //preload the control page

///<j3072_init()

#ifdef EV_CONFIG

#define LC_J3072_STATUS(ch)        ev_j3072_status[ch]
#define RM_J3072_STATUS(ch)        se_j3072_status[ch]
#define READ_LC_PAGE_NUMBER(ch)    LR(ch, l_u8, EvJ3072Page)
#define READ_RM_PAGE_NUMBER(ch)    LR(ch, l_u8, SeJ3072Page)

#else

#define LC_J3072_STATUS(ch)        se_j3072_status[ch]
#define RM_J3072_STATUS(ch)        ev_j3072_status[ch]
#define READ_LC_PAGE_NUMBER(ch)    LR(ch, l_u8, SeJ3072Page)
#define READ_RM_PAGE_NUMBER(ch)    LR(ch, l_u8, EvJ3072Page)

#endif
}

static void read_rm_page(uint8_t ch, uint8_t *bytes) {   /* the seven data bytes of the page the other device sent last */
#ifdef EV_CONFIG
  bytes[0] = LR(ch, l_u8, SeJ3072ByteA);
  bytes[1] = LR(ch, l_u8, SeJ3072ByteB);
  bytes[2] = LR(ch, l_u8, SeJ3072ByteC);
  bytes[3] = LR(ch, l_u8, SeJ3072ByteD);
  bytes[4] = LR(ch, l_u8, SeJ3072ByteE);
  bytes[5] = LR(ch, l_u8, SeJ3072ByteF);
  bytes[6] = LR(ch, l_u8, SeJ3072ByteG);
#else
  bytes[0] = LR(ch, l_u8, EvJ3072ByteA);
  bytes[1] = LR(ch, l_u8, EvJ3072ByteB);
  bytes[2] = LR(ch, l_u8, EvJ3072ByteC);
  bytes[3] = LR(ch, l_u8, EvJ3072ByteD);
  bytes[4] = LR(ch, l_u8, EvJ3072ByteE);
  bytes[5] = LR(ch, l_u8, EvJ3072ByteF);
  bytes[6] = LR(ch, l_u8, EvJ3072ByteG);
#endif
}

void on_j3072_frame_receipt(uint8_t ch)  {
  uint8_t bytes[7];

  cert_untouched[ch] = FALSE;
  read_rm_page(ch, bytes);
  if (READ_RM_PAGE_NUMBER(ch) == 0)  {   //make sure we are always reading the status
    RM_J3072_STATUS(ch) = bytes[0];
  }
  paged_crc_received(&cert_crc[ch], READ_RM_PAGE_NUMBER(ch), bytes);

  if (LC_J3072_STATUS(ch) == CERT_INCOMPLETE && cert_parse(ch)) {
    LC_J3072_STATUS(ch) = CERT_COMPLETE;

#ifdef EV_CONFIG

#else

#endif
  }

  /* J3068/2 8.1.1.1 with J3068/1 7.2.3.1, 7.2.3.2 (both roles: LC_ is this device, RM_ the other), as in ids_handler.c: the certification-complete
     status may be skipped on the wire when the other already shows complete or the SunSpec stage (the move happens in the same pass); never
     before the other shows one of the two. As a receiver this device accepts the SunSpec status in place of complete. */
  if (LC_J3072_STATUS(ch) == CERT_COMPLETE && (RM_J3072_STATUS(ch) == CERT_COMPLETE || RM_J3072_STATUS(ch) == SUNSPEC))  {
    cert_to_tell[ch] = TRUE;   /* the main loop prints it */
    LC_J3072_STATUS(ch) = SUNSPEC;
    first_data[ch] = TRUE;
  }

  if (LC_J3072_STATUS(ch) == SUNSPEC ) {
    if (RM_J3072_STATUS(ch) == SUNSPEC)  {
      //SunSpec not implemented at this time
    }
  }
}

void on_j3072_frame_xmit(uint8_t ch) {
  void* temp_ptr;

  cert_untouched[ch] = FALSE;
  if (LC_J3072_STATUS(ch) == CERT_INCOMPLETE || LC_J3072_STATUS(ch) == CERT_COMPLETE) {
    if (xmit_pgs_indx[ch] == NUM_CERT_PGS2SND-1U+CRC_PGS2SND)  {
      xmit_pgs_indx[ch] = 0;
      temp_ptr = inact_cert_xmit[ch];            //swap cert xmit buffers
      inact_cert_xmit[ch] = act_cert_xmit[ch];
      act_cert_xmit[ch] = temp_ptr;
      //don't clear cert xmit buffers as info is static
    } else  {
      xmit_pgs_indx[ch]++;
    }
    cert_xmit(ch, (xmit_pgs_indx[ch] == NUM_CERT_PGS2SND) ? CRC_PAGE : cert_pages_to_send[xmit_pgs_indx[ch]]);
  }

  if (LC_J3072_STATUS(ch) == SUNSPEC ) {
    //SunSpec not implemented at this time
#ifdef EV_CONFIG
    LW(ch, l_u8, EvJ3072Page, 0);
    LW(ch, l_u8, EvJ3072ByteA, ev_j3072_status[ch]);   //status
    LW(ch, l_u8, EvJ3072ByteB, 0);                     //number of pages
    LW(ch, l_u8, EvJ3072ByteC, 0xFF);                  //first page
    LW(ch, l_u8, EvJ3072ByteD, 0xFF);                  //last page
    LW(ch, l_u8, EvJ3072ByteE, 0x00);                  //CRC status: no CRC page in the SunSpec stage (J3068/2 7.3.9, 7.3.38)
    LW(ch, l_u8, EvJ3072ByteF, 0xFF);                  //unused
    LW(ch, l_u8, EvJ3072ByteG, 0xFF);                  //unused
#else
    LW(ch, l_u8, SeJ3072Page, 0);
    LW(ch, l_u8, SeJ3072ByteA, se_j3072_status[ch]);   //status
    LW(ch, l_u8, SeJ3072ByteB, 0);                     //number of pages
    LW(ch, l_u8, SeJ3072ByteC, 0xFF);                  //first page
    LW(ch, l_u8, SeJ3072ByteD, 0xFF);                  //last page
    LW(ch, l_u8, SeJ3072ByteE, 0x00);                  //CRC status: no CRC page in the SunSpec stage (J3068/2 7.3.9, 7.3.38)
    LW(ch, l_u8, SeJ3072ByteF, 0xFF);                  //unused
    LW(ch, l_u8, SeJ3072ByteG, 0xFF);                  //unused
#endif
  }
}

#ifdef EV_CONFIG

bool cert_parse(uint8_t ch) {
  static uint8_t buffer[7];
  static uint8_t pgs_read[2] = {0, 0};

  uint8_t copy_size = 7;
  uint8_t * source_ptr = buffer;
  uint8_t * dest_ptr = NULL;
  bool is_string = TRUE;

  void * temp_ptr;

  buffer[0] = LR(ch, l_u8, SeJ3072ByteA);
  buffer[1] = LR(ch, l_u8, SeJ3072ByteB);
  buffer[2] = LR(ch, l_u8, SeJ3072ByteC);
  buffer[3] = LR(ch, l_u8, SeJ3072ByteD);
  buffer[4] = LR(ch, l_u8, SeJ3072ByteE);
  buffer[5] = LR(ch, l_u8, SeJ3072ByteF);
  buffer[6] = LR(ch, l_u8, SeJ3072ByteG);

  //printf("-->%c%c\n", buffer[0], buffer[1]);
  //printf("page:%d\n", l_u8_rd_LI0_EvJ3072Page());

  pgs_read[ch]++;

  ///>ev_cert_parse
  switch(LR(ch, l_u8, SeJ3072Page)) {
    case 0:
      cert_pgs_to_read[ch] = buffer[1];
      se_j3072_status[ch] = buffer[0];
      cert_last_pg[ch] = buffer[3];
      pgs_read[ch] = CONTROL_PAGE_COUNTED;
        clear_cert_rcv_buff(act_cert_rcv[ch]);  //clear rcv buffer on control page to remove data from corrupted cycle
      break;
    case 1:
      (act_cert_rcv[ch]->v).SePwrCtrlModesSpt = ((uint16_t)buffer[1] << 8) | ((uint16_t)buffer[0]);
      //printf("SePwrCtrlModesSpt 0x%02X \n", ((act_cert_rcv[ch]->v).SePwrCtrlModesSpt));
      (act_cert_rcv[ch]->v).SeWMaxEVSE = ((uint16_t)buffer[3] << 8) | ((uint16_t)buffer[2]);
      //printf("SeWMaxEVSE %d W\n", ((act_cert_rcv[ch]->v).SeWMaxEVSE * 16) - 500000);
      (act_cert_rcv[ch]->v).SeChaWMaxEVSE = ((uint16_t)buffer[5] << 8) | ((uint16_t)buffer[4]);
      //printf("SeChaWMaxEVSE %d W\n", ((act_cert_rcv[ch]->v).SeChaWMaxEVSE * 16) - 500000);
      break;
    case 2:
      (act_cert_rcv[ch]->v).SeIvarMaxEVSE = ((uint16_t)buffer[1] << 8) | ((uint16_t)buffer[0]);
      //printf("SeIvarMaxEVSE %d VA\n", ((act_cert_rcv[ch]->v).SeIvarMaxEVSE * 16) - 500000);
      (act_cert_rcv[ch]->v).SeAvarMaxEVSE = ((uint16_t)buffer[3] << 8) | ((uint16_t)buffer[2]);
      //printf("SeAvarMaxEVSE %d VA\n", ((act_cert_rcv[ch]->v).SeAvarMaxEVSE * 16) - 500000);
      break;
    case 3:
      dest_ptr = (act_cert_rcv[ch]->t).SeUpdateTimeEVSE;
      is_string = FALSE;
      break;
    case 4:
      (act_cert_rcv[ch]->v).SeFreqOver1FreqA = ((uint8_t)buffer[0]);
      //printf("SeFreqOver1FreqA %.3lf Hz\n", ((double)(act_cert_rcv[ch]->v).SeFreqOver1FreqA * 0.100000) - -42.500000);
      (act_cert_rcv[ch]->v).SeFreqOver1TimeA = ((uint16_t)buffer[2] << 8) | ((uint16_t)buffer[1]);
      //printf("SeFreqOver1TimeA %.3lf seconds\n", ((double)(act_cert_rcv[ch]->v).SeFreqOver1TimeA * 0.010000));
      (act_cert_rcv[ch]->v).SeFreqOver2FreqA = ((uint8_t)buffer[3]);
      //printf("SeFreqOver2FreqA %.3lf Hz\n", ((double)(act_cert_rcv[ch]->v).SeFreqOver2FreqA * 0.100000) - -42.500000);
      (act_cert_rcv[ch]->v).SeFreqOver2TimeA = ((uint16_t)buffer[5] << 8) | ((uint16_t)buffer[4]);
      //printf("SeFreqOver2TimeA %.3lf seconds\n", ((double)(act_cert_rcv[ch]->v).SeFreqOver2TimeA * 0.010000));
      break;
    case 5:
      (act_cert_rcv[ch]->v).SeFreqUnder1FreqA = ((uint8_t)buffer[0]);
      //printf("SeFreqUnder1FreqA %.3lf Hz\n", ((double)(act_cert_rcv[ch]->v).SeFreqUnder1FreqA * 0.100000) - -42.500000);
      (act_cert_rcv[ch]->v).SeFreqUnder1TimeA = ((uint16_t)buffer[2] << 8) | ((uint16_t)buffer[1]);
      //printf("SeFreqUnder1TimeA %.3lf seconds\n", ((double)(act_cert_rcv[ch]->v).SeFreqUnder1TimeA * 0.010000));
      (act_cert_rcv[ch]->v).SeFreqUnder2FreqA = ((uint8_t)buffer[3]);
      //printf("SeFreqUnder2FreqA %.3lf Hz\n", ((double)(act_cert_rcv[ch]->v).SeFreqUnder2FreqA * 0.100000) - -42.500000);
      (act_cert_rcv[ch]->v).SeFreqUnder2TimeA = ((uint16_t)buffer[5] << 8) | ((uint16_t)buffer[4]);
      //printf("SeFreqUnder2TimeA %.3lf seconds\n", ((double)(act_cert_rcv[ch]->v).SeFreqUnder2TimeA * 0.010000));
      break;
    case 6:
      (act_cert_rcv[ch]->v).SeLV3hLV2lLNA = ((uint16_t)buffer[1] << 8) | ((uint16_t)buffer[0]);
      //printf("SeLV3hLV2lLNA %.3lf Volts\n", ((double)(act_cert_rcv[ch]->v).SeLV3hLV2lLNA * 0.050000));
      (act_cert_rcv[ch]->v).SeLV3TimeA = ((uint16_t)buffer[3] << 8) | ((uint16_t)buffer[2]);
      //printf("SeLV3TimeA %.3lf seconds\n", ((double)(act_cert_rcv[ch]->v).SeLV3TimeA * 0.010000));
      (act_cert_rcv[ch]->v).SeLV2hLV1lLNA = ((uint16_t)buffer[5] << 8) | ((uint16_t)buffer[4]);
      //printf("SeLV2hLV1lLNA %.3lf Volts\n", ((double)(act_cert_rcv[ch]->v).SeLV2hLV1lLNA * 0.050000));
      break;
    case 7:
      (act_cert_rcv[ch]->v).SeLV2TimeA = ((uint16_t)buffer[1] << 8) | ((uint16_t)buffer[0]);
      //printf("SeLV2TimeA %.3lf seconds\n", ((double)(act_cert_rcv[ch]->v).SeLV2TimeA * 0.010000));
      (act_cert_rcv[ch]->v).SeLV1hLNA = ((uint16_t)buffer[3] << 8) | ((uint16_t)buffer[2]);
      //printf("SeLV1hLNA %.3lf Volts\n", ((double)(act_cert_rcv[ch]->v).SeLV1hLNA * 0.050000));
      (act_cert_rcv[ch]->v).SeLV1TimeA = ((uint16_t)buffer[5] << 8) | ((uint16_t)buffer[4]);
      //printf("SeLV1TimeA %.3lf seconds\n", ((double)(act_cert_rcv[ch]->v).SeLV1TimeA * 0.010000));
      break;
    case 8:
      (act_cert_rcv[ch]->v).SeHV1lLNA = ((uint16_t)buffer[1] << 8) | ((uint16_t)buffer[0]);
      //printf("SeHV1lLNA %.3lf Volts\n", ((double)(act_cert_rcv[ch]->v).SeHV1lLNA * 0.050000));
      (act_cert_rcv[ch]->v).SeHV1TimeA = ((uint16_t)buffer[3] << 8) | ((uint16_t)buffer[2]);
      //printf("SeHV1TimeA %.3lf seconds\n", ((double)(act_cert_rcv[ch]->v).SeHV1TimeA * 0.010000));
      break;
    case 9:
      (act_cert_rcv[ch]->v).SeHV1hHV2lLNA = ((uint16_t)buffer[1] << 8) | ((uint16_t)buffer[0]);
      //printf("SeHV1hHV2lLNA %.3lf Volts\n", ((double)(act_cert_rcv[ch]->v).SeHV1hHV2lLNA * 0.050000));
      (act_cert_rcv[ch]->v).SeHV2TimeA = ((uint16_t)buffer[3] << 8) | ((uint16_t)buffer[2]);
      //printf("SeHV2TimeA %.3lf seconds\n", ((double)(act_cert_rcv[ch]->v).SeHV2TimeA * 0.010000));
      break;
  }
  ///<ev_cert_parse

  //printf("pointer:%p\n",dest_ptr);

  //fflush(stdout);

  if (dest_ptr != NULL) {
    copy_buffer_data(source_ptr, dest_ptr, copy_size, is_string);
  }

  if (paged_crc_cycle_complete(&cert_crc[ch], LR(ch, l_u8, SeJ3072Page), pgs_read[ch], cert_pgs_to_read[ch], cert_last_pg[ch]))  {
    temp_ptr = inact_cert_rcv[ch];            //swap cert rcv buffers
    inact_cert_rcv[ch] = act_cert_rcv[ch];
    act_cert_rcv[ch] = temp_ptr;
    clear_cert_rcv_buff(act_cert_rcv[ch]);    //clear new buffer
    return TRUE;
  } else  {
    return FALSE;
  }
}

void cert_xmit(uint8_t ch, uint8_t page){
  static uint8_t buffer[7];
  uint8_t mask = 0;

  uint8_t copy_size = 7;
  uint8_t * dest_ptr = buffer;
  uint8_t * source_ptr = NULL;

  ///>ev_cert_xmit
  switch(page) {
    case 0:
      buffer[0] = ev_j3072_status[ch];
      buffer[1] = NUM_CERT_PGS2SND - 1U + CONTROL_PAGE_COUNTED;   //pages to be sent after the control page
      buffer[2] =  1; //first (non zero) page
      buffer[3] = 14; //last page
      buffer[4] = paged_crc_status(&cert_crc[ch], buffer[0]);
      mask = 0b0000011;
      break;
    case 1:
      buffer[0] = ((act_cert_xmit[ch]->v).EvPwrCtrlModesSpt) & 0xFF;
      buffer[1] = ((act_cert_xmit[ch]->v).EvPwrCtrlModesSpt >> 8) & 0xFF;
      buffer[2] = ((act_cert_xmit[ch]->v).EvSupGridCode1) & 0xFF;
      buffer[3] = ((act_cert_xmit[ch]->v).EvSupGridCode1 >> 8) & 0xFF;
      mask = 0b0000111;
      break;
    case 5:
      buffer[0] = ((act_cert_xmit[ch]->v).EvVRefL1N) & 0xFF;
      buffer[1] = ((act_cert_xmit[ch]->v).EvVRefL1N >> 8) & 0xFF;
      buffer[2] = ((act_cert_xmit[ch]->v).EvVRefLL) & 0xFF;
      buffer[3] = ((act_cert_xmit[ch]->v).EvVRefLL >> 8) & 0xFF;
      mask = 0b0000111;
      break;
    case 6:
      buffer[0] = ((act_cert_xmit[ch]->v).EvWMaxRtg) & 0xFF;
      buffer[1] = ((act_cert_xmit[ch]->v).EvWMaxRtg >> 8) & 0xFF;
      buffer[2] = ((act_cert_xmit[ch]->v).EvVAMaxRtg) & 0xFF;
      buffer[3] = ((act_cert_xmit[ch]->v).EvVAMaxRtg >> 8) & 0xFF;
      buffer[4] = ((act_cert_xmit[ch]->v).EvIvarMaxRtg) & 0xFF;
      buffer[5] = ((act_cert_xmit[ch]->v).EvIvarMaxRtg >> 8) & 0xFF;
      mask = 0b0000001;
      break;
    case 7:
      buffer[0] = ((act_cert_xmit[ch]->v).EvAvarMaxRtg) & 0xFF;
      buffer[1] = ((act_cert_xmit[ch]->v).EvAvarMaxRtg >> 8) & 0xFF;
      buffer[2] = ((act_cert_xmit[ch]->v).EvChaWMaxRtg) & 0xFF;
      buffer[3] = ((act_cert_xmit[ch]->v).EvChaWMaxRtg >> 8) & 0xFF;
      buffer[4] = ((act_cert_xmit[ch]->v).EvChaVAMaxRtg) & 0xFF;
      buffer[5] = ((act_cert_xmit[ch]->v).EvChaVAMaxRtg >> 8) & 0xFF;
      mask = 0b0000001;
      break;
    case 8:
      source_ptr = (uint8_t *) (act_cert_xmit[ch]->s).EvInverterSMN;
      break;
    case 9:
      source_ptr = (uint8_t *) (act_cert_xmit[ch]->s).EvInverterSMN + 7;
      break;
    case 10:
      source_ptr = (uint8_t *) (act_cert_xmit[ch]->s).EvInverterSMN + 14;
      break;
    case 11:
      source_ptr = (uint8_t *) (act_cert_xmit[ch]->s).EvInverterSMN + 21;
      break;
    case 12:
      source_ptr = (uint8_t *) (act_cert_xmit[ch]->s).EvInverterSMN + 28;
      copy_size = 4;
      mask = 0b0000111;
      break;
    case 13:
      source_ptr = (act_cert_xmit[ch]->t).EvCertificationDate;
      break;
    case 14:
      source_ptr = (act_cert_xmit[ch]->t).EvUpdateTime;
      break;
    case CRC_PAGE:
      paged_crc_fill_page(&cert_crc[ch], buffer);
      break;
  }
  ///<ev_cert_xmit


  if (source_ptr != NULL) {
    copy_buffer_data(source_ptr, dest_ptr, copy_size, FALSE);
  }

  invalidate_bytes_page(buffer, mask);
  paged_crc_sent(&cert_crc[ch], page, buffer);

  LW(ch, l_u8, EvJ3072Page, page);
  LW(ch, l_u8, EvJ3072ByteA, buffer[0]);
  LW(ch, l_u8, EvJ3072ByteB, buffer[1]);
  LW(ch, l_u8, EvJ3072ByteC, buffer[2]);
  LW(ch, l_u8, EvJ3072ByteD, buffer[3]);
  LW(ch, l_u8, EvJ3072ByteE, buffer[4]);
  LW(ch, l_u8, EvJ3072ByteF, buffer[5]);
  LW(ch, l_u8, EvJ3072ByteG, buffer[6]);
}


#else
bool cert_parse(uint8_t ch) {
  static uint8_t buffer[7];
  static uint8_t pgs_read[2] = {0, };

  uint8_t copy_size = 7;
  uint8_t * source_ptr = buffer;
  uint8_t * dest_ptr = NULL;
  bool is_string = TRUE;

  void* temp_ptr;

  buffer[0] = LR(ch, l_u8, EvJ3072ByteA);
  buffer[1] = LR(ch, l_u8, EvJ3072ByteB);
  buffer[2] = LR(ch, l_u8, EvJ3072ByteC);
  buffer[3] = LR(ch, l_u8, EvJ3072ByteD);
  buffer[4] = LR(ch, l_u8, EvJ3072ByteE);
  buffer[5] = LR(ch, l_u8, EvJ3072ByteF);
  buffer[6] = LR(ch, l_u8, EvJ3072ByteG);

  //printf("-->%c%c\n", buffer[0], buffer[1]);
  //printf("page:%d\n", l_u8_rd_LI0_EvJ3072Page());

  pgs_read[ch]++;

  ///>se_cert_parse
  switch(LR(ch, l_u8, EvJ3072Page)) {
    case 0:
      cert_pgs_to_read[ch] = buffer[1];
      ev_j3072_status[ch] = buffer[0];
      cert_last_pg[ch] = buffer[3];
      pgs_read[ch] = CONTROL_PAGE_COUNTED;
        clear_cert_rcv_buff(act_cert_rcv[ch]);  //clear rcv buffer on control page to remove data from corrupted cycle
      break;
    case 1:
      (act_cert_rcv[ch]->v).EvPwrCtrlModesSpt = ((uint16_t)buffer[1] << 8) | ((uint16_t)buffer[0]);
      //printf("EvPwrCtrlModesSpt 0x%02X \n", ((act_cert_rcv[ch]->v).EvPwrCtrlModesSpt));
      (act_cert_rcv[ch]->v).EvSupGridCode1 = ((uint16_t)buffer[3] << 8) | ((uint16_t)buffer[2]);
      //printf("EvSupGridCode1 0x%02X \n", ((act_cert_rcv[ch]->v).EvSupGridCode1));
      break;
    case 5:
      (act_cert_rcv[ch]->v).EvVRefL1N = ((uint16_t)buffer[1] << 8) | ((uint16_t)buffer[0]);
      //printf("EvVRefL1N %.3lf Volts\n", ((double)(act_cert_rcv[ch]->v).EvVRefL1N * 0.050000));
      (act_cert_rcv[ch]->v).EvVRefLL = ((uint16_t)buffer[3] << 8) | ((uint16_t)buffer[2]);
      //printf("EvVRefLL %.3lf Volts\n", ((double)(act_cert_rcv[ch]->v).EvVRefLL * 0.050000));
      break;
    case 6:
      (act_cert_rcv[ch]->v).EvWMaxRtg = ((uint16_t)buffer[1] << 8) | ((uint16_t)buffer[0]);
      //printf("EvWMaxRtg %d W\n", ((act_cert_rcv[ch]->v).EvWMaxRtg * 16) - 500000);
      (act_cert_rcv[ch]->v).EvVAMaxRtg = ((uint16_t)buffer[3] << 8) | ((uint16_t)buffer[2]);
      //printf("EvVAMaxRtg %d VA\n", ((act_cert_rcv[ch]->v).EvVAMaxRtg * 16) - 500000);
      (act_cert_rcv[ch]->v).EvIvarMaxRtg = ((uint16_t)buffer[5] << 8) | ((uint16_t)buffer[4]);
      //printf("EvIvarMaxRtg %d VA\n", ((act_cert_rcv[ch]->v).EvIvarMaxRtg * 16) - 500000);
      break;
    case 7:
      (act_cert_rcv[ch]->v).EvAvarMaxRtg = ((uint16_t)buffer[1] << 8) | ((uint16_t)buffer[0]);
      //printf("EvAvarMaxRtg %d VA\n", ((act_cert_rcv[ch]->v).EvAvarMaxRtg * 16) - 500000);
      (act_cert_rcv[ch]->v).EvChaWMaxRtg = ((uint16_t)buffer[3] << 8) | ((uint16_t)buffer[2]);
      //printf("EvChaWMaxRtg %d W\n", ((act_cert_rcv[ch]->v).EvChaWMaxRtg * 16) - 500000);
      (act_cert_rcv[ch]->v).EvChaVAMaxRtg = ((uint16_t)buffer[5] << 8) | ((uint16_t)buffer[4]);
      //printf("EvChaVAMaxRtg %d VA\n", ((act_cert_rcv[ch]->v).EvChaVAMaxRtg * 16) - 500000);
      break;
    case 8:
      dest_ptr = (uint8_t *) (act_cert_rcv[ch]->s).EvInverterSMN;
      break;
    case 9:
      dest_ptr = (uint8_t *) (act_cert_rcv[ch]->s).EvInverterSMN + 7;
      break;
    case 10:
      dest_ptr = (uint8_t *) (act_cert_rcv[ch]->s).EvInverterSMN + 14;
      break;
    case 11:
      dest_ptr = (uint8_t *) (act_cert_rcv[ch]->s).EvInverterSMN + 21;
      break;
    case 12:
      dest_ptr = (uint8_t *) (act_cert_rcv[ch]->s).EvInverterSMN + 28;
      copy_size = 4;
      break;
    case 13:
      dest_ptr = (act_cert_rcv[ch]->t).EvCertificationDate;
      is_string = FALSE;
      break;
    case 14:
      dest_ptr = (act_cert_rcv[ch]->t).EvUpdateTime;
      is_string = FALSE;
      break;
  }
  ///<se_cert_parse

  ////printf("pointer:%p\n",dest_ptr);

  //fflush(stdout);

  if (dest_ptr != NULL) {
    copy_buffer_data(source_ptr, dest_ptr, copy_size, is_string);
  }

  if (paged_crc_cycle_complete(&cert_crc[ch], LR(ch, l_u8, EvJ3072Page), pgs_read[ch], cert_pgs_to_read[ch], cert_last_pg[ch]))  {
    temp_ptr = inact_cert_rcv[ch];            //swapcert rcv buffers
    inact_cert_rcv[ch] = act_cert_rcv[ch];
    act_cert_rcv[ch] = temp_ptr;
    clear_cert_rcv_buff(act_cert_rcv[ch]);    //clear new buffer
    return TRUE;
  } else  {
    return FALSE;
  }
}

void cert_xmit(uint8_t ch, uint8_t page){
  static uint8_t buffer[7];
  uint8_t mask = 0;

  uint8_t copy_size = 7;
  uint8_t * dest_ptr = buffer;
  uint8_t * source_ptr = NULL;
  bool is_string = TRUE;

  ///>se_cert_xmit
  switch(page) {
    case 0:
      buffer[0] = se_j3072_status[ch];
      buffer[1] = NUM_CERT_PGS2SND - 1U + CONTROL_PAGE_COUNTED;   //pages to be sent after the control page
      buffer[2] =  1; //first (non zero) page
      buffer[3] =  9; //last page
      buffer[4] = paged_crc_status(&cert_crc[ch], buffer[0]);
      mask = 0b0000011;
      break;
    case 1:
      buffer[0] = ((act_cert_xmit[ch]->v).SePwrCtrlModesSpt) & 0xFF;
      buffer[1] = ((act_cert_xmit[ch]->v).SePwrCtrlModesSpt >> 8) & 0xFF;
      buffer[2] = ((act_cert_xmit[ch]->v).SeWMaxEVSE) & 0xFF;
      buffer[3] = ((act_cert_xmit[ch]->v).SeWMaxEVSE >> 8) & 0xFF;
      buffer[4] = ((act_cert_xmit[ch]->v).SeChaWMaxEVSE) & 0xFF;
      buffer[5] = ((act_cert_xmit[ch]->v).SeChaWMaxEVSE >> 8) & 0xFF;
      mask = 0b0000001;
      break;
    case 2:
      buffer[0] = ((act_cert_xmit[ch]->v).SeIvarMaxEVSE) & 0xFF;
      buffer[1] = ((act_cert_xmit[ch]->v).SeIvarMaxEVSE >> 8) & 0xFF;
      buffer[2] = ((act_cert_xmit[ch]->v).SeAvarMaxEVSE) & 0xFF;
      buffer[3] = ((act_cert_xmit[ch]->v).SeAvarMaxEVSE >> 8) & 0xFF;
      mask = 0b0000111;
      break;
    case 3:
      source_ptr = (act_cert_xmit[ch]->t).SeUpdateTimeEVSE;
      is_string = FALSE;
      break;
    case 4:
      buffer[0] = ((act_cert_xmit[ch]->v).SeFreqOver1FreqA) & 0xFF;
      buffer[1] = ((act_cert_xmit[ch]->v).SeFreqOver1TimeA) & 0xFF;
      buffer[2] = ((act_cert_xmit[ch]->v).SeFreqOver1TimeA >> 8) & 0xFF;
      buffer[3] = ((act_cert_xmit[ch]->v).SeFreqOver2FreqA) & 0xFF;
      buffer[4] = ((act_cert_xmit[ch]->v).SeFreqOver2TimeA) & 0xFF;
      buffer[5] = ((act_cert_xmit[ch]->v).SeFreqOver2TimeA >> 8) & 0xFF;
      mask = 0b0000001;
      break;
    case 5:
      buffer[0] = ((act_cert_xmit[ch]->v).SeFreqUnder1FreqA) & 0xFF;
      buffer[1] = ((act_cert_xmit[ch]->v).SeFreqUnder1TimeA) & 0xFF;
      buffer[2] = ((act_cert_xmit[ch]->v).SeFreqUnder1TimeA >> 8) & 0xFF;
      buffer[3] = ((act_cert_xmit[ch]->v).SeFreqUnder2FreqA) & 0xFF;
      buffer[4] = ((act_cert_xmit[ch]->v).SeFreqUnder2TimeA) & 0xFF;
      buffer[5] = ((act_cert_xmit[ch]->v).SeFreqUnder2TimeA >> 8) & 0xFF;
      mask = 0b0000001;
      break;
    case 6:
      buffer[0] = ((act_cert_xmit[ch]->v).SeLV3hLV2lLNA) & 0xFF;
      buffer[1] = ((act_cert_xmit[ch]->v).SeLV3hLV2lLNA >> 8) & 0xFF;
      buffer[2] = ((act_cert_xmit[ch]->v).SeLV3TimeA) & 0xFF;
      buffer[3] = ((act_cert_xmit[ch]->v).SeLV3TimeA >> 8) & 0xFF;
      buffer[4] = ((act_cert_xmit[ch]->v).SeLV2hLV1lLNA) & 0xFF;
      buffer[5] = ((act_cert_xmit[ch]->v).SeLV2hLV1lLNA >> 8) & 0xFF;
      mask = 0b0000001;
      break;
    case 7:
      buffer[0] = ((act_cert_xmit[ch]->v).SeLV2TimeA) & 0xFF;
      buffer[1] = ((act_cert_xmit[ch]->v).SeLV2TimeA >> 8) & 0xFF;
      buffer[2] = ((act_cert_xmit[ch]->v).SeLV1hLNA) & 0xFF;
      buffer[3] = ((act_cert_xmit[ch]->v).SeLV1hLNA >> 8) & 0xFF;
      buffer[4] = ((act_cert_xmit[ch]->v).SeLV1TimeA) & 0xFF;
      buffer[5] = ((act_cert_xmit[ch]->v).SeLV1TimeA >> 8) & 0xFF;
      mask = 0b0000001;
      break;
    case 8:
      buffer[0] = ((act_cert_xmit[ch]->v).SeHV1lLNA) & 0xFF;
      buffer[1] = ((act_cert_xmit[ch]->v).SeHV1lLNA >> 8) & 0xFF;
      buffer[2] = ((act_cert_xmit[ch]->v).SeHV1TimeA) & 0xFF;
      buffer[3] = ((act_cert_xmit[ch]->v).SeHV1TimeA >> 8) & 0xFF;
      mask = 0b0000111;
      break;
    case 9:
      buffer[0] = ((act_cert_xmit[ch]->v).SeHV1hHV2lLNA) & 0xFF;
      buffer[1] = ((act_cert_xmit[ch]->v).SeHV1hHV2lLNA >> 8) & 0xFF;
      buffer[2] = ((act_cert_xmit[ch]->v).SeHV2TimeA) & 0xFF;
      buffer[3] = ((act_cert_xmit[ch]->v).SeHV2TimeA >> 8) & 0xFF;
      mask = 0b0000111;
      break;
    case CRC_PAGE:
      paged_crc_fill_page(&cert_crc[ch], buffer);
      break;
  }
  ///<se_cert_xmit


  if (source_ptr != NULL) {
    copy_buffer_data(source_ptr, dest_ptr, copy_size, is_string);
  }

  invalidate_bytes_page(buffer, mask);
  paged_crc_sent(&cert_crc[ch], page, buffer);

  LW(ch, l_u8, SeJ3072Page, page);
  LW(ch, l_u8, SeJ3072ByteA, buffer[0]);
  LW(ch, l_u8, SeJ3072ByteB, buffer[1]);
  LW(ch, l_u8, SeJ3072ByteC, buffer[2]);
  LW(ch, l_u8, SeJ3072ByteD, buffer[3]);
  LW(ch, l_u8, SeJ3072ByteE, buffer[4]);
  LW(ch, l_u8, SeJ3072ByteF, buffer[5]);
  LW(ch, l_u8, SeJ3072ByteG, buffer[6]);
}


#endif
