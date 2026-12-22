/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* Ported from the reference implementation (udv2g/saej3068-ref, commit 83b9ff0): Project/Sources/protocol_version_handler.h, mechanically (rewrites R1-R6 of tools/port_slice.py), then edited by hand. */
#ifndef _protocol_version_HANDLER_H
#define _protocol_version_HANDLER_H

void xmit_protocol_version_page(uint8_t ch);
uint8_t rcv_protocol_version_page(uint8_t ch);

bool check_rcvd_pvers(uint8_t ch, uint8_t pver);
bool check_pver_supported(uint8_t pver);

#endif