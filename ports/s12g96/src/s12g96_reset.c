/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * s12g96_reset.c - the reset entry of the S12G96.
 *
 * The reset vector points here. The stack pointer is not set by reset, RAM content is undefined, and this program has no initialised
 * writable data and no start-up descriptor (the linker is told so: no copy-down, no zero-out), so the entry loads the stack pointer,
 * clears all of RAM and calls main. Written from the S12G reference manual (reset vector 0xFFFE, RAM 0x2000..0x3FFF) and the
 * compiler manual's documented pragmas NO_ENTRY / NO_EXIT / NO_FRAME / NO_RETURN, inline assembler and INIT directive.
 * The stack is the linker's .stack segment, allocated first at the bottom of RAM; its top is S12G96_STACK_TOP (s12g96_layout.h,
 * generated with the linker file), so the two cannot disagree.
 */
#include "s12g96_device.h"
#include "s12g96_layout.h"

extern void main(void);

#pragma CODE_SEG __NEAR_SEG NON_BANKED
#pragma NO_ENTRY
#pragma NO_EXIT
#pragma NO_FRAME
#pragma NO_RETURN
void lincp_reset(void) {
  __asm {
    lds  #S12G96_STACK_TOP
    ldx  #S12G96_RAM_START
    ldd  #0
clear:
    std  2,x+
    cpx  #(S12G96_RAM_END + 1)
    bne  clear
  }
  main();
  for (;;) {
  }
}
#pragma CODE_SEG DEFAULT
