/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* Ported from the reference implementation (udv2g/saej3068-ref, commit 83b9ff0): Project/Sources/info_code_handler.h, mechanically (rewrites R1-R6 of tools/port_slice.py), then edited by hand. */
#ifndef _INFO_CODE_HANDLER_H
#define _INFO_CODE_HANDLER_H

bool set_info_code(uint8_t ch, uint8_t code);
bool set_priority_info_code(uint8_t ch, uint8_t code);
bool clear_info_code(uint8_t ch, uint8_t code);
void clear_info_codes_but_restarts(uint8_t ch);
void clear_all_info_codes(uint8_t ch);
void clear_info_code_when_sent(uint8_t ch, uint8_t code);   /* remove the code after the first transmitted page that carries it */
void info_code_data_init(void); /* the buffers the reference port initialised statically; called by lincp_data_init() */

void xmit_info_code_page(uint8_t ch);
void info_code_pages(uint8_t ch);          /* in every pass: the own list goes out page by page */
void info_codes_new_start(uint8_t ch);     /* a new control sequence begins: its first list holds what is valid then */
void rcv_info_code_page(uint8_t ch);
void tell_info_code_changes(void);   /* from the main loop: prints what has changed in the other side's list, a line in each call */

void print_info_code_change(uint8_t ch, uint8_t id, uint8_t code, uint8_t op);	//id TRUE->SE, FALSE->EV; op 0->clear, 1-> set, 2->priority set (local only)
void print_all_info_codes(uint8_t ch);

bool check_remote_code(uint8_t ch, uint8_t code);   /* is the code in the last complete list received on this channel? */

#define PRIORITY 2

#endif