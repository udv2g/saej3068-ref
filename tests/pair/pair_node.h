/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * pair_node.h - what the pair bench (pair_main.c) can do to one node, and see of it. A node is one role of lincp (SE or EV) with its own copy of
 * the open LIN core, the generated tables and the host HAL, every global name of which carries the role's prefix (tools/build_pair.py renames
 * them at compile time), so that the two roles live in one process and share only the virtual bus.
 */
#ifndef PAIR_NODE_H
#define PAIR_NODE_H

#include "hal_host.h"
#include "lincp_vehicle.h"

typedef struct {
    const char *name;                 /* "SE" or "EV" */
    hal_host_t *hal;                  /* the node's HAL record: what it did to the machine, what the machine reports to it */
    void (*reset)(void);              /* hal_host_reset() */
    void (*init)(void);               /* lincp_init() */
    void (*tick)(void);               /* lincp_tick(): the RTI */
    void (*main_step)(void);          /* lincp_main_step() */
    void (*pilot_edge)(uint8_t ch, bool rising, uint16_t counter, uint16_t late);
    void (*window_expired)(void);
    void (*console_rx)(uint8_t c);
    void (*timeout_service)(unsigned ifc);   /* the core's 500 us timeout tick for the node's interface */
    uint8_t (*schedule_picker)(uint8_t ch);  /* the LIN-CP schedule state (SCHEDULE_PICKER of lin-cp.h) */
    void (*print_status)(uint8_t ch);        /* PrintLinCPStatus(): the layer's own one-line status, to the node's console */
    int (*own_status_op)(void);              /* SE: the SeStatusOp value its application has written (what the next SeStatus frame would carry); EV: -1 */
    void (*poke_selected_version)(uint8_t v);/* write the node's own SeSelectedVersion (SE) or EvSelectedVersion (EV) signal, as a faulty application would */
    void (*cpu_busy_us)(unsigned us);        /* real-driver build: the CPU runs code with interrupts held off for this long from now (the application's RTI pass); otherwise nothing */
    int (*frame_flag)(unsigned id);          /* the core's received/sent flag of one frame of the node's own role view, -1 if not asked for */
    void (*data_tx)(unsigned seed);          /* the application writes the data-stage values of the next cycle (a pattern per seed, every byte different) into the layer's inactive transmit buffer */
    unsigned (*data_rx)(unsigned seed, char *bad, unsigned bad_size, unsigned *total);  /* how many fields of the peer's data the layer holds as the peer's data_tx(seed) wrote them; the others by name, got/wanted */
    void (*cert_tx)(unsigned seed);          /* the application writes the J3072 certification values (a pattern per seed) into both of the layer's transmit buffers */
    int (*cert_expect)(const char *std_name, unsigned seed, unsigned long *v);   /* 1: a number the layer holds: the value cert_tx(seed) gave it, or for a time the one the host port reports (HAL_HOST_*_TIME); 2: a string it holds (pair_cert_char gives its characters); 0: the layer has no such field */
    int (*data_expect)(const char *std_name, unsigned seed, unsigned long *v);
    int (*avail_amps)(unsigned contact);
    unsigned long (*ram_clear)(void);
    void (*reset_cause)(uint8_t cause);      /* what the port tells the layer after lincp_init(): LINCP_RESET_POWER_ON or LINCP_RESET_SYSTEM */        /* clear the node's RAM as its MCU's reset does (build_pair.py --ram-sections); returns the bytes cleared, 0 in other builds */     /* EV: the current the layer allows its application to draw on contact 0..3 (L1, L2, L3, N: SeAvailAmps), in A; SE: -1 */   /* the value data_tx(seed) gave the field the standard calls std_name; 0 if the layer has no such field */
    int (*set_coding)(unsigned amps);         /* SE: lincp_se_set_connector_coding(0, amps), 1 if taken; EV: -1 */
    int (*set_safety_limit)(unsigned amps);   /* SE: lincp_se_set_safety_limit(0, amps), 1 if taken (255 removes it); EV, or a layer without it: 0 / -1 */
    int (*set_fixed_load)(int needs);         /* EV: lincp_ev_set_fixed_load(0, needs), 1 if taken; SE, or a layer without it: 0 / -1 */
    void (*poke_info_page)(unsigned page, const unsigned char entry[6]);   /* write the node's own information-code page signals (EvInfoList or SeInfoList), as a peer with a list of its own would */
    int (*cert_time_rx)(const char *std_name, unsigned long long *v);      /* 1: the certification time the layer holds as received from the peer; 0: not a time of the peer's */
    void (*poke_max_volts)(unsigned v);       /* EV: both EvMaxVoltage signals, as another vehicle would send them (until the layer writes them again) */
    void (*poke_limits)(const unsigned v[8]); /* EV: its limits as another vehicle would send them: EvMaxVoltage L1N, LL, EvMinVoltage L1N, LL, EvMinCurrent L1, L2, L3, EvFrequencies */
    void (*own_status)(int out[4]);           /* the node's own status signals as it would send them now: Ver, Init, Op, selected version */
    void (*state_pass)(void);                 /* one more pass of the pilot state machine in the same tick, as the LIN code makes them */
    void (*clock_step)(void);                 /* the scheduler's clock goes on by one tick more: another phase between it and the pilot samples */
    void (*restart)(void);                    /* SE: the control sequence starts over at its next pass, as after any reason of its own */
    int (*start_mark)(int set);               /* SE: 1 leaves a mark that only the start values of a new control sequence take away (SeTimeStamp, 9.4.1.2); 0 asks: is it still there? EV: -1 */
    int (*set_vehicle)(int says);             /* EV: lincp_ev_set_vehicle(0, says): 1 if taken */
    int (*present_current)(const unsigned char amps[4]);   /* EV: lincp_ev_present_current_set(0, amps): 1 if taken */
    int (*report_fault)(int fault);           /* lincp_report_fault(0, fault): 1 if taken */
    int (*pwm_duty_for)(unsigned amps);       /* SE: the PWM duty (%) evse_set_c() gives a request of `amps` on a copy of channel 0's state (nothing of the node changes); EV: -1 */
    int (*vehicle_set)(unsigned group, const void *values);   /* EV: lincp_ev_vehicle_group_set(0, group, values), or _clear() with NULL; SE: 0 */
    int (*consent)(int allowed);              /* EV: lincp_ev_charge_consent_set(0, allowed); SE: 0 */
    int (*vin_wanted)(void);                  /* EV: lincp_ev_vin_wanted(0); SE: 0 */
    int (*vin_answer)(const char *vin);       /* EV: lincp_ev_vin_set(0, vin), 1 if taken, or lincp_ev_vin_unavailable(0) with NULL; SE: 0 */
    int (*ev_status)(lincp_ev_status_t *out);  /* EV: lincp_ev_status_get(0, out); SE: 0 */
    int (*rx_field)(const char *std_name, unsigned long *v);   /* the value this node holds of the field that the standard calls std_name, from the peer's last complete cycle; 0: no such field */
} pair_node_t;

/* the character i (0-based) of a certification string field that cert_tx(seed) writes: ASCII letters, never the terminator */
static inline unsigned char pair_cert_char(unsigned i, unsigned seed) { return (unsigned char)('A' + (i + seed) % 26U); }

const pair_node_t *se_pair_node(void);
const pair_node_t *ev_pair_node(void);

#endif
