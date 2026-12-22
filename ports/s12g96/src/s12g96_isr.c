/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* The interrupt routines of the S12G96 port: thin wrappers, placed unpaged (the vector table points at them; tools/gen_s12g96_prm.py
   --vector RTI=s12g96_rti_isr --vector PORT_P=s12g96_portp_isr --vector TIM_CH1=s12g96_tim1_isr --vector SCI2=s12g96_sci2_isr).
   All four run at the same priority, so none preempts another (hal.h, one interrupt level). Every other vector of the part leads to s12g96_trap_isr (--default-vector). */
#include "s12g96_port.h"

#ifdef __HIWARE__
#pragma CODE_SEG __NEAR_SEG NON_BANKED
#define S12G96_INTERRUPT interrupt
#else
#define S12G96_INTERRUPT
#endif

S12G96_INTERRUPT void s12g96_rti_isr(void)    { s12g96_rti_service(); }
S12G96_INTERRUPT void s12g96_portp_isr(void)  { s12g96_portp_service(); }
S12G96_INTERRUPT void s12g96_tim1_isr(void)   { s12g96_tim1_service(); }
S12G96_INTERRUPT void s12g96_sci2_isr(void)   { s12g96_sci2_service(); }
S12G96_INTERRUPT void s12g96_trap_isr(void)   { s12g96_trap_service(); }

#ifdef __HIWARE__
#pragma CODE_SEG DEFAULT
#endif
