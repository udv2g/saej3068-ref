/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* The S12G96 port's main: hardware first (every output safe, interrupts masked), then the layer, then interrupts on, then the loop. */
#include "lincp.h"
#include "s12g96_port.h"

void main(void) {
    uint8_t cause = s12g96_reset_cause();   /* first: nothing else has touched the reset flags */
    s12g96_hw_init();
    lincp_init();
    lincp_reset_cause(cause);
    s12g96_irq_enable();
    for (;;) {
        s12g96_cop_feed();
        lincp_main_step();
    }
}
