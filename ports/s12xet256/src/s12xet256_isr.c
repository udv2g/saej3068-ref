/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* The interrupt routines of the XET256 port: thin wrappers, placed unpaged (the vector table at 0x7F10-0x7FFF points at them; tools/gen_s12xet256_prm.py
   --vector RTI=s12xet256_rti_isr --vector PORT_P=s12xet256_portp_isr --vector ECT_CH3=s12xet256_window_isr --vector SCI4=s12xet256_sci4_isr).
   All four run at level 1, as the LIN port's routines do, so none preempts another (hal.h, one interrupt level). Every other vector of the part leads to
   s12xet256_trap_isr (--default-vector). */
#include "s12xet256_port.h"

#ifdef __HIWARE__
#pragma CODE_SEG __NEAR_SEG NON_BANKED
#define S12XET256_INTERRUPT interrupt
#else
#define S12XET256_INTERRUPT
#endif

S12XET256_INTERRUPT void s12xet256_rti_isr(void)     { s12xet256_rti_service(); }
S12XET256_INTERRUPT void s12xet256_portp_isr(void)   { s12xet256_portp_service(); }
S12XET256_INTERRUPT void s12xet256_window_isr(void)  { s12xet256_window_service(); }
S12XET256_INTERRUPT void s12xet256_sci4_isr(void)    { s12xet256_sci4_service(); }
S12XET256_INTERRUPT void s12xet256_trap_isr(void)    { s12xet256_trap_service(); }

#ifdef __HIWARE__
#pragma CODE_SEG DEFAULT
#endif
