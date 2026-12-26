/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* Ported from the reference implementation (udv2g/saej3068-ref, commit 83b9ff0): Project/Sources/j3072_handler.h, mechanically (rewrites R1-R6 of tools/port_slice.py), then edited by hand. */
#ifndef J3072_HANDLER_H
#define J3072_HANDLER_H

enum {CERT_NOT_READY = 0, CERT_INCOMPLETE, CERT_COMPLETE, SUNSPEC};

bool cert_parse(uint8_t ch);
void cert_xmit(uint8_t ch, uint8_t page);

void j3072_init(uint8_t ch);
void j3072_data_init(void); /* the objects the reference port initialised statically; called by lincp_data_init() */
void on_j3072_frame_receipt(uint8_t ch);
void tell_certification(void);   /* from the main loop: prints that the certification stage is complete */
void on_j3072_frame_xmit(uint8_t ch);


#endif