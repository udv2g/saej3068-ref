/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* See j1939_codec.h. Every shift that can leave 16 bits is done in uint32_t, and every result is cast back to its width: an int may have 16 bits. */
#include "j1939_codec.h"

#define FORMAT_TO_ALL     240U     /* from this format byte on, a PGN has no destination */
#define INLET_FUNCTION     86U     /* J1939-81: the function of an EV communication controller */
#define ARBITRARY_ADDRESS 0x80U    /* top bit of the NAME: this unit can take another address */

/* what the most significant byte of a number says (SAE J1939DA) */
#define TOP_VALID_MAX     0xFAU
#define TOP_ERROR         0xFEU

#define CURRENT_VALID_MAX 0xFAFFU
#define LIN_AMPS_MAX      250U
#define LIN_AMPS_NONE     255U
#define LIN_VOLTAGE_MAX   10000U
#define LIN_50_HZ         1U
#define LIN_60_HZ         2U

/* ---- identifier ------------------------------------------------------------------------------------------------------ */

static uint8_t format_of(uint32_t pgn) { return (uint8_t)(pgn >> 8); }

uint32_t j1939_id_build(uint8_t priority, uint32_t pgn, uint8_t dest, uint8_t source) {
  uint32_t id = (uint32_t)(((uint32_t)(priority & 7U) << 26) | ((pgn & 0x3FFFFUL) << 8) | source);
  if (format_of(pgn) < FORMAT_TO_ALL) id = (id & ~0xFF00UL) | ((uint32_t)dest << 8);
  return id;
}

void j1939_id_parse(uint32_t id, j1939_id_t *out) {
  uint32_t pgn = (id >> 8) & 0x3FFFFUL;
  out->priority = (uint8_t)((id >> 26) & 7U);
  out->source = (uint8_t)id;
  out->dest = J1939_TO_ALL;
  if (format_of(pgn) < FORMAT_TO_ALL) {
    out->dest = (uint8_t)pgn;
    pgn &= 0x3FF00UL;
  }
  out->pgn = pgn;
}

/* ---- NAME ------------------------------------------------------------------------------------------------------------ */

void j1939_name_build(uint8_t name[J1939_NAME_BYTES], uint16_t manufacturer, uint32_t identity, uint8_t inlet) {
  uint32_t low = ((uint32_t)(manufacturer & 0x7FFU) << 21) | (identity & J1939_IDENTITY_MAX);
  j1939_put24(name, 1, low);
  name[3] = (uint8_t)(low >> 24);
  name[4] = (uint8_t)((inlet & 0x1FU) << 3);   /* function instance; the ECU instance below it is 0 */
  name[5] = INLET_FUNCTION;
  name[6] = 0;                                 /* vehicle system and the reserved bit */
  name[7] = ARBITRARY_ADDRESS;                 /* industry group and vehicle system instance are 0 */
}

int8_t j1939_name_compare(const uint8_t a[J1939_NAME_BYTES], const uint8_t b[J1939_NAME_BYTES]) {
  uint8_t i;
  for (i = J1939_NAME_BYTES; i > 0; i--) {
    if (a[i - 1U] != b[i - 1U]) return (int8_t)((a[i - 1U] < b[i - 1U]) ? -1 : 1);
  }
  return 0;
}

/* ---- numbers in a frame ---------------------------------------------------------------------------------------------- */

static bool holds(uint8_t len, uint8_t first, uint8_t bytes) { return (bool)(first >= 1U && len >= bytes && first <= (uint8_t)(len - bytes + 1U)); }

uint8_t j1939_get8(const uint8_t *data, uint8_t len, uint8_t first) {
  if (!holds(len, first, 1)) return 0xFFU;
  return data[first - 1U];
}

uint16_t j1939_get16(const uint8_t *data, uint8_t len, uint8_t first) {
  if (!holds(len, first, 2)) return 0xFFFFU;
  return (uint16_t)(((uint16_t)data[first] << 8) | data[first - 1U]);
}

uint32_t j1939_get24(const uint8_t *data, uint8_t len, uint8_t first) {
  if (!holds(len, first, 3)) return 0xFFFFFFUL;
  return ((uint32_t)data[first + 1U] << 16) | j1939_get16(data, len, first);
}

uint32_t j1939_get32(const uint8_t *data, uint8_t len, uint8_t first) {
  if (!holds(len, first, 4)) return 0xFFFFFFFFUL;
  return ((uint32_t)data[first + 2U] << 24) | j1939_get24(data, len, first);
}

void j1939_put16(uint8_t *data, uint8_t first, uint16_t value) {
  data[first - 1U] = (uint8_t)value;
  data[first] = (uint8_t)(value >> 8);
}

void j1939_put24(uint8_t *data, uint8_t first, uint32_t value) {
  j1939_put16(data, first, (uint16_t)value);
  data[first + 1U] = (uint8_t)(value >> 16);
}

uint8_t j1939_to_lin8(uint8_t raw) {
  if (raw <= TOP_VALID_MAX || raw == TOP_ERROR) return raw;
  return 0xFFU;
}

/* `rest` is the number of bits below the most significant byte */
static uint32_t to_lin(uint32_t raw, uint8_t rest) {
  uint8_t top = (uint8_t)(raw >> rest);
  if (top <= TOP_VALID_MAX) return raw;
  if (top == TOP_ERROR) return (uint32_t)TOP_ERROR << rest;
  return 0xFFFFFFFFUL;
}

uint16_t j1939_to_lin16(uint16_t raw) { return (uint16_t)to_lin(raw, 8); }
uint32_t j1939_to_lin24(uint32_t raw) { return to_lin(raw & 0xFFFFFFUL, 16) & 0xFFFFFFUL; }
uint32_t j1939_to_lin32(uint32_t raw) { return to_lin(raw, 24); }

/* ---- currents, voltage, frequency ------------------------------------------------------------------------------------ */

uint8_t j1939_current_to_lin(uint16_t raw) {
  uint16_t amps;
  if (raw > CURRENT_VALID_MAX) return LIN_AMPS_NONE;
  amps = (uint16_t)(raw >> 4);
  if ((raw & 0x0FU) != 0U) amps++;
  return (amps > LIN_AMPS_MAX) ? (uint8_t)LIN_AMPS_MAX : (uint8_t)amps;
}

uint16_t j1939_limit_from_amps(uint8_t amps) {
  if (amps > LIN_AMPS_MAX) return 0;
  return (uint16_t)((uint16_t)amps << 4);
}

uint16_t j1939_voltage_from_lin(uint16_t lin) {
  if (lin > LIN_VOLTAGE_MAX) return 0xFFFFU;
  return (uint16_t)(lin << 1);
}

uint8_t j1939_frequency_from_lin(uint8_t lin) {
  if (lin == LIN_50_HZ) return 0;
  if (lin == LIN_60_HZ) return 2;
  return 0xFFU;
}
