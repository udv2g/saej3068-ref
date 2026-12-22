/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * s12xet256_reset.c - the entry of the XET256 port.
 *
 * The board's resident loader owns the part's reset vectors; it starts this program by a jump through the word at 0x7FFE (the vector table's reset slot,
 * VECTOR ADDRESS 0x7FFE in the linker file). So nothing is at its reset value here: the entry masks interrupts first, loads the stack pointer, clears the
 * application's RAM and calls main. The RAM is 0x2000-0x3FFF less the port's start guard 0x37E8-0x37EF (a count that must survive a reset; the HAL keeps
 * it, see the port's README) and the loader's handshake bytes 0x37F0-0x37FF; neither is cleared here (the loader reads its bytes at the next reset). This program has no initialised writable data and no start-up descriptor (no copy-down, no zero-out).
 * Written from the S12XE reference manual (RAM pages 0xFE and 0xFF at 0x2000-0x3FFF, 3.3.2) and the compiler manual's documented pragmas NO_ENTRY / NO_EXIT /
 * NO_FRAME / NO_RETURN, inline assembler and INIT directive. The stack is the linker's .stack segment, allocated first at the bottom of RAM; its top is
 * S12XET256_STACK_TOP (s12xet256_layout.h, generated with the linker file), so the two cannot disagree.
 */
#include "s12xet256_device.h"
#include "s12xet256_layout.h"

extern void main(void);

#pragma CODE_SEG __NEAR_SEG NON_BANKED
#pragma NO_ENTRY
#pragma NO_EXIT
#pragma NO_FRAME
#pragma NO_RETURN
void lincp_reset(void) {
  __asm {
    sei
    lds  #S12XET256_STACK_TOP
    ldx  #S12XET256_RAM_START
    ldd  #0
clear_low:
    std  2,x+
    cpx  #S12XET256_GUARD_START
    bne  clear_low
    ldx  #(S12XET256_HANDSHAKE_END + 1)
clear_high:
    std  2,x+
    cpx  #(S12XET256_RAM_END + 1)
    bne  clear_high
  }
  main();
  for (;;) {
  }
}
#pragma CODE_SEG DEFAULT
