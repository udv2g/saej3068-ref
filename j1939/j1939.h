/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * j1939.h - what a port or a product calls to run the EV's J1939 interface. Both functions belong to the main loop's context. The user's or the station's
 * wish to start is j1939_net_start() (j1939_net.h); so is j1939_net_frame(), for a product that reads the CAN controller itself.
 */
#ifndef J1939_H
#define J1939_H

#include <stdbool.h>
#include <stdint.h>

/* Once, after lincp_init(). The parameters are those of j1939_net_init(): the product's serial number, whether the product reads the CAN controller
   itself, and the time in ms. False: the controller could not be opened. j1939_step() may still be called; it then sends nothing. */
bool j1939_init(uint32_t identity, bool product_reads, uint32_t now);

/* Every pass of the main loop. `now` in ms; it may wrap. A build with J1939_ENABLE has to call it: otherwise the identification waits its full 6 s for the
   VIN in every connection, unless J1939_VIN is J1939_VIN_NONE. */
void j1939_step(uint32_t now);

#endif /* J1939_H */
