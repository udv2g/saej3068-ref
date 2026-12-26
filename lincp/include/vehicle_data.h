/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* The layer's side of lincp_vehicle.h: the store of the vehicle's values, and the way from it into the pages of the data stage. */
#ifndef VEHICLE_DATA_H
#define VEHICLE_DATA_H

#include "lincp_vehicle.h"
#include "ids_handler.h"

#ifdef EV_CONFIG
void vehicle_init(uint8_t ch);                 /* once, at the start-up */
void vehicle_says(uint8_t ch, uint8_t says);   /* LINCP_VEHICLE_x (lincp.h); interrupts are masked */
void vehicle_pass(uint8_t ch);            /* once in every pass of the LIN-CP state machine, before it */
void vehicle_connection_ended(uint8_t ch);     /* the connector is out: the next connection asks for the VIN again */
bool vehicle_vin_pending_p(uint8_t ch);        /* the VIN of this connection is not settled yet */
bool vehicle_wants_p(uint8_t ch);              /* it says so now */
bool vehicle_wish_p(uint8_t ch);               /* it has a wish to charge: one that has begun and has not ended */
/* from the tick, as a cycle of pages begins: every group the vehicle has given, and this unit's own inlet. What nobody has given stays as it is in `v` */
void vehicle_data_fill(uint8_t ch, ev_data_vars_t * _FAR_ v);
#endif

#endif
