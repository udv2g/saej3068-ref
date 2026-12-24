/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* hal_lin_diag_get() for the open core's S12 SCI port: its own counters (LINP_DiagGet) copied into the seam's plain structure. Channel A is the SCI that carries
   the board's LIN interface (SCI2; s12xet256_lin_config.h), or the one the pair bench gives it instead. The configuration header comes first so that the port's
   types are the ones the driver units were built with. */
#include "s12xet256_lin_config.h"
#include "hal.h"
#include "linp_diag.h"

extern uint16_t port_tick_run_max, port_tick_run_max_op;   /* kept by the port around its call of lincp_tick() */

bool hal_lin_diag_get(uint8_t ch, hal_lin_diag_t *out) {
    linp_diag_t d;
    if (ch != 0U || LINP_DiagGet((unsigned)S12XET256_LIN_SCI_A, &d) != 0U) {
        return false;      /* the board has one channel; another is not part of this build */
    }
    out->brk = (uint32_t)d.xg.brk;
    out->rx_ok = (uint32_t)d.xg.rx_ok;
    out->tx_ok = (uint32_t)d.xg.tx_ok;
    out->tick = d.tick;
    out->fe = d.xg.fe;
    out->ovr = d.xg.ovr;
    out->nf = d.xg.nf;
    out->csum = d.xg.csum;
    out->rdbk = d.xg.rdbk;
    out->berr = d.xg.berr;
    out->hdr = d.xg.hdr;
    out->shrt = d.xg.shrt;
    out->wake = d.xg.wake;
    out->tick_merged = d.tick_merged;
    out->tick_lost = d.tick_lost;
    out->thr_max = d.xg.thr_max;
    out->dec_max = d.xg.dec_max;
    out->tick_run_max = port_tick_run_max;
    out->tick_run_max_op = port_tick_run_max_op;
    out->node_state = d.node_state;
    return true;
}
