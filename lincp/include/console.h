/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * console.h - the debug console: formatted output to hal_console_putc(), and the receive line buffer fed by the port.
 *
 * Takes the place of the reference's sci.h/sci.c (commit 83b9ff0): the formatters and the line assembly are kept (same output
 * format), the SCI registers, the circular buffer and the transmit interrupt are the port's (hal_console_putc).
 */
#ifndef LINCP_CONSOLE_H
#define LINCP_CONSOLE_H

#include "lincp_platform.h"
#include "config.h"

void console_print_string(const char *s, uint16_t size);   /* size 0: up to the terminating NUL */
void console_print_hex(uint16_t v);                        /* two digits up to 0xFF, else four */
void console_print_hex_fixed(uint16_t v);                  /* always four */
void console_print_long_hex(uint32_t v);                   /* always eight */
void console_print_dec(uint16_t v);
void console_print_char(char c);

uint8_t ConvertCharAscii(uint8_t value);
uint8_t get_hex8_from_2char(uint8_t char1, uint8_t char2);
uint16_t get_hex16_from_4char(uint8_t *buf, uint8_t index, uint8_t size);

/* Receive: the port calls this for every character that arrives; a line ends with CR LF. */
void lincp_console_rx(uint8_t rcv);

/* The names the sources already use. */
#define PrintS2(x, size)  console_print_string((const char *)(x), (size));
#define PrintDec2(x)      console_print_dec(x);
#define PrintChar2(x)     console_print_char((char)(x));
#define PrintHex2(x)      console_print_hex(x);
#define PrintLongHex2(x)  console_print_long_hex(x);
#define PrintFixedHex2(x) console_print_hex_fixed(x)

#define PrintConsoleString(x, y)   PrintS2(x, y)
#define PrintConsoleDec(x)         PrintDec2(x)
#define PrintConsoleChar(x)        PrintChar2(x)
#define PrintConsoleHex(x)         PrintHex2(x)
#define PrintConsoleLongHex(x)     PrintLongHex2(x)
#define PrintConsoleHexFixedW(x)   PrintFixedHex2(x)
#define PrintConsoleFarString(x,y) console_print_string((const char *)(x), (y));

#define EnPrintConsoleString(e, x, y) if(e) {PrintConsoleString(x, y)}
#define EnPrintConsoleDec(e, x)       if(e) {PrintConsoleDec(x)}
#define EnPrintConsoleChar(e, x)      if(e) {PrintConsoleChar(x)}
#define EnPrintConsoleHex(e, x)       if(e) {PrintConsoleHex(x)}
#define EnPrintConsoleLongHex(e, x)   if(e) {PrintConsoleLongHex(x)}
#define EnPrintConsoleHexFixedW(e, x) if(e) {PrintConsoleHexFixedW(x)}

#define PrintCmdsString(x, y) PrintS2(x, y)
#define PrintCmdsHex(x)       PrintHex2(x)

#endif /* LINCP_CONSOLE_H */
