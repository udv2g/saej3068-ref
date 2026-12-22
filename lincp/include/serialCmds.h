/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* Ported from the reference implementation (udv2g/saej3068-ref, commit 83b9ff0): Project/Sources/serialCmds.h, mechanically (rewrites R1-R6 of tools/port_slice.py), then edited by hand. */
#ifndef _SERIALCMDS_H
#define _SERIALCMDS_H

#include "lincp_platform.h"

#define CONT_OPEN   0
#define CONT_CLOSED 1

void command_contactor(uint8_t ch, uint8_t state);
void parse_command(int8_t *buffer);

#endif