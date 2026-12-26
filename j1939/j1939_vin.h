/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * j1939_vin.h - the vehicle identification number for LIN-CP. When lincp_ev_vin_wanted() says that a session needs it, it is requested from all units
 * (PGN 65260), and within 5 s the session gets one result: lincp_ev_vin_set() or lincp_ev_vin_unavailable(). J1939_VIN (config.h) says how much of it
 * leaves the vehicle.
 *
 * Several units may answer, and one that was never programmed must not hide the one that has the VIN: an answer without a usable VIN does not count. The
 * session is told that there is none 1.25 s after the third request, or when a broadcast that runs at that moment has ended, or after the 5 s.
 *
 * A session that begins less than 1 s after the last request of the one before waits for the rest of that second, so sessions that come and go do not
 * fill the bus with requests. Its 5 s run meanwhile.
 */
#ifndef J1939_VIN_H
#define J1939_VIN_H

#include <stdbool.h>
#include <stdint.h>

#define J1939_PGN_VIN 65260UL

void j1939_vin_init(void);

/* Every pass, after j1939_net_step(). */
void j1939_vin_step(uint32_t now);

/* The message with the VIN, or its first bytes, for inlet `ch`: j1939_net.c calls it. The VIN ends at '*', FF, a blank, 00, the 17th character or the end of
   the message. False: it has fewer than 8 characters or one outside 21h to 7Eh, its first 8 are not digits and capital letters or are all the same, or
   nobody waits for it; the request stays open. */
bool j1939_vin_received(uint8_t ch, const uint8_t *data, uint8_t len);

#endif /* J1939_VIN_H */
