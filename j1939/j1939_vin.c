/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* See j1939_vin.h. */
#include "config.h"
#include "j1939_codec.h"
#include "j1939_net.h"
#include "j1939_vin.h"
#include "lincp_vehicle.h"

#define VIN_TIME 5000U            /* ms; the longest a session waits */
#define VIN_GAP 1000U             /* ms; from the last request of one session to the first one of the next */
#define VIN_CHARACTERS 17U
#define VIN_SHORTEST 8U
#if J1939_VIN == J1939_VIN_FULL
#define PASSED_ON VIN_CHARACTERS
#else
#define PASSED_ON VIN_SHORTEST
#endif

enum { IDLE, REQUESTING, WAITING, DONE };

static struct {
  uint8_t  state;
  uint32_t since;                 /* the session began to want the VIN */
  uint16_t asked;                 /* ms; the last request of an earlier session. 0: it is longer ago than VIN_GAP, or there was none */
} vin[J1939_INLETS];

static void end_request(uint8_t ch) {
  uint32_t when;
  if (j1939_net_request_time(ch, J1939_PGN_VIN, &when)) {
    vin[ch].asked = (uint16_t)when;
    if (vin[ch].asked == 0U) vin[ch].asked = 0xFFFFU;        /* 1 ms earlier */
  }
  j1939_net_request_end(ch, J1939_PGN_VIN);
}

/* the session has its result; a session that wants one afterwards is a new one */
static void done(uint8_t ch) {
  end_request(ch);
  vin[ch].state = lincp_ev_vin_wanted(ch) ? DONE : IDLE;
}

static void unavailable(uint8_t ch) {
  lincp_ev_vin_unavailable(ch);
  done(ch);
}

void j1939_vin_init(void) {
  uint8_t ch;
  for (ch = 0; ch < J1939_INLETS; ch++) {
    vin[ch].state = IDLE;
    vin[ch].asked = 0;
  }
}

void j1939_vin_step(uint32_t now) {
  uint8_t ch;
  for (ch = 0; ch < J1939_INLETS; ch++) {
    if (vin[ch].asked != 0U && (uint16_t)((uint16_t)now - vin[ch].asked) > VIN_GAP) vin[ch].asked = 0;
    if (!lincp_ev_vin_wanted(ch)) {
      if (vin[ch].state == REQUESTING || vin[ch].state == WAITING) end_request(ch);   /* the session has ended */
      vin[ch].state = IDLE;
      continue;
    }
    if (vin[ch].state == IDLE) {
#if J1939_VIN == J1939_VIN_NONE
      unavailable(ch);
      continue;
#else
      vin[ch].state = REQUESTING;
      vin[ch].since = now;
      if (!j1939_net_sending()) j1939_net_start(now);
#endif
    }
    if (vin[ch].state == DONE) continue;
    if (vin[ch].state == REQUESTING && vin[ch].asked == 0U && j1939_net_request(ch, J1939_PGN_VIN, J1939_TO_ALL)) vin[ch].state = WAITING;
    if ((uint32_t)(now - vin[ch].since) >= VIN_TIME ||
        (vin[ch].state == WAITING && j1939_net_request_state(ch, J1939_PGN_VIN) == J1939_REQUEST_NO_ANSWER)) unavailable(ch);   /* at once: nothing more is to come */
  }
}

/* the end of the VIN's text, an unused byte, or padding */
static bool ends_vin(uint8_t c) { return (bool)(c == (uint8_t)'*' || c == 0xFFU || c == 0x20U || c == 0U); }

/* The first 8 characters are digits or capital letters and not all the same. A unit that was never programmed sends zeros, a row of X or a text. */
static bool is_vin(const char *text) {
  uint8_t n;
  bool differ = false;
  for (n = 0; n < VIN_SHORTEST; n++) {
    if (!((text[n] >= '0' && text[n] <= '9') || (text[n] >= 'A' && text[n] <= 'Z'))) return false;
    if (text[n] != text[0]) differ = true;
  }
  return differ;
}

bool j1939_vin_received(uint8_t ch, const uint8_t *data, uint8_t len) {
  char text[VIN_CHARACTERS + 1U];
  uint8_t n;
  if (vin[ch].state != REQUESTING && vin[ch].state != WAITING) return false;
  for (n = 0; n < len && n < VIN_CHARACTERS && !ends_vin(data[n]); n++) {
    if (data[n] < 0x21U || data[n] > 0x7EU) return false;
    text[n] = (char)data[n];
  }
  if (n < VIN_SHORTEST || !is_vin(text)) return false;
  text[(n < PASSED_ON) ? n : PASSED_ON] = '\0';
  if (lincp_ev_vin_set(ch, text)) done(ch);
  else unavailable(ch);
  return true;
}
