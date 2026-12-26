/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * j1939_codec.h - conversions between J1939 frames and the units and codes of J3068. Pure functions: no state, no hardware, no option.
 *
 * Bytes of a frame are counted from 1, as in SAE J1939DA. Numbers are sent least significant byte first. The code reads and writes them byte by
 * byte, so it needs neither alignment nor a byte order of the processor, and an int may have 16 bits.
 */
#ifndef J1939_CODEC_H
#define J1939_CODEC_H

#include <stdbool.h>
#include <stdint.h>

/* ---- identifier (J1939-21) ------------------------------------------------------------------------------------------ */

#define J1939_TO_ALL       255U
#define J1939_NO_SA        254U        /* the source address of a unit that has none */

typedef struct {
    uint32_t pgn;            /* 18 bits; the low byte is 0 when the frame has a destination */
    uint8_t  priority;       /* 0 to 7, 0 is the most urgent */
    uint8_t  dest;           /* J1939_TO_ALL for a PGN that has no destination */
    uint8_t  source;
} j1939_id_t;

/* `dest` counts only for a PGN whose format byte is below 240; the others are always to all. */
uint32_t j1939_id_build(uint8_t priority, uint32_t pgn, uint8_t dest, uint8_t source);
void j1939_id_parse(uint32_t id, j1939_id_t *out);

/* ---- NAME (J1939-81) ------------------------------------------------------------------------------------------------- */

#define J1939_NAME_BYTES   8U
#define J1939_IDENTITY_MAX 0x1FFFFFUL  /* 21 bits */

/* The NAME of the charging inlet number `inlet` (0 for A, 1 for B), in the order of the bus. `manufacturer` has 11 bits, `identity` 21. */
void j1939_name_build(uint8_t name[J1939_NAME_BYTES], uint16_t manufacturer, uint32_t identity, uint8_t inlet);

/* Less than 0: a is the lower number and wins an address; 0: the same; more than 0: b is lower. */
int8_t j1939_name_compare(const uint8_t a[J1939_NAME_BYTES], const uint8_t b[J1939_NAME_BYTES]);

/* ---- numbers in a frame ---------------------------------------------------------------------------------------------- */

/* The number whose least significant byte is byte `first` of a frame with `len` bytes. A frame that ends before the number does gives all ones,
   which is "not available". */
uint8_t  j1939_get8(const uint8_t *data, uint8_t len, uint8_t first);
uint16_t j1939_get16(const uint8_t *data, uint8_t len, uint8_t first);
uint32_t j1939_get24(const uint8_t *data, uint8_t len, uint8_t first);
uint32_t j1939_get32(const uint8_t *data, uint8_t len, uint8_t first);

void j1939_put16(uint8_t *data, uint8_t first, uint16_t value);
void j1939_put24(uint8_t *data, uint8_t first, uint32_t value);

/* What a received number becomes on LIN (J3068/1 6.1 allows no other special value): a valid number stays as it is, an error becomes the one
   error value (FE, FE00, FE0000, FE000000), and everything else becomes all ones, Not Available. */
uint8_t  j1939_to_lin8(uint8_t raw);
uint16_t j1939_to_lin16(uint16_t raw);
uint32_t j1939_to_lin24(uint32_t raw);
uint32_t j1939_to_lin32(uint32_t raw);

/* ---- currents, voltage, frequency ------------------------------------------------------------------------------------ */

/* A charger's present current (1/16 A per bit) as EvPresentCurrentX (1 A per bit): rounded up, so that 1.1 A never reads as 1 A, and at most
   250 A. An error, a reserved value and "not available" are all 255: EvPresentCurrentX has no error code. */
uint8_t j1939_current_to_lin(uint16_t raw);

/* A current limit in amperes for J1939 (16 per ampere). 251 to 255 are not a limit and give 0 A. */
uint16_t j1939_limit_from_amps(uint8_t amps);

/* A nominal voltage of LIN-CP (0.1 V per bit, at most 1000.0 V) for J1939 (0.05 V per bit); FFFF for any other value. */
uint16_t j1939_voltage_from_lin(uint16_t lin);

/* A frequency code of LIN-CP for J1939: 1 (50 Hz) is 0, 2 (60 Hz) is 2, and FF for any other, 400 Hz included, which has no code. */
uint8_t j1939_frequency_from_lin(uint8_t lin);

#endif /* J1939_CODEC_H */
