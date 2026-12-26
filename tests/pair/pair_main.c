/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * pair_main.c - the SE and the EV role of lincp in one process, on one virtual LIN bus and one modelled pilot line.
 *
 * What is real: both roles' lincp, the open LIN core with the open LIN stack's patches, the generated tables, the host HAL. What is modelled: the bus
 * (the stack's tests/bench/vbus.c: bytes, break, wired-AND, virtual time, the core's driver functions), and here the pilot line between the two (the SE's
 * pilot output with the EV's state load makes the levels and edges both nodes measure), the 1 ms ticks, and faults (a muted node, a pilot line
 * that opens or shorts). Nothing here is the S12G96: the pair bench shows the layer over the core, not the port (tools/build_pair.py).
 *
 * Time moves in steps of 10 us. Each node's tick runs every 1000 us at its own phase; the edges of the 1 kHz pilot, the 1.3 ms sample window and the
 * main loops are delivered at their times. The nodes' routines run one after the other (no preemption; the one-interrupt-level rule of hal.h).
 *
 * What the checks compare with: the standard's tables as typed in oracle/ (pair_oracle.h is made from them by tools/build_pair.py), never the
 * generated configuration. A scenario with a `REQ:` line above it shows those requirements (tools/req_coverage.py); the others describe what the
 * ported layer does. One scenario per process: the layer keeps its state in globals.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "lin_common_api.h"
#include "vbus.h"
#include "vbus_ext.h"
#include "pair_node.h"
#include "pair_oracle.h"
#include "lincp.h"           /* LINCP_RESET_* (the port's word to the layer after a reset) */

/* The two roles define globals of the same source name (renamed in the assembly, tools/build_pair.py); the sanitizer's ODR check goes by the
   source name it records, so it would report each of them as defined twice. Everything else it checks stays on. */
const char *__asan_default_options(void) { return "detect_odr_violation=0"; }

/* ---- the bus model asks the core by name; there are two cores, so it asks these, which pass the call on to the node of the hardware instance ---- */
const l_ifc_handle g_lin_hardware_ifc[HARDWARE_INSTANCE_COUNT] = { 0, 1 };   /* a pseudo interface number: the hardware instance, used as the node index */
static const pair_node_t *nodes[2];

void lin_lld_timeout_service(l_ifc_handle h) { nodes[(unsigned)h]->timeout_service(0U); }

#ifdef PAIR_REAL_DRIVER
/* With the real driver each node has its own register-level model (tests/ports/s12-sci/sim/sim.c, one copy per node). A model installs a reset hook and a tick hook into the
   bus model, which keeps one of each: each copy's calls (renamed with the node's prefix) come here, and the bus model gets one hook that calls both. The models' own
   tick hook does nothing (the 500 us tick is the model's own timer). */
static void (*sim_reset_hooks[2])(void);
void se_vb_ext_set_reset_hook(void (*fn)(void)) { sim_reset_hooks[0] = fn; }
void ev_vb_ext_set_reset_hook(void (*fn)(void)) { sim_reset_hooks[1] = fn; }
void se_vb_ext_set_tick_hook(void (*fn)(vb_time_t now)) { (void)fn; }
void ev_vb_ext_set_tick_hook(void (*fn)(vb_time_t now)) { (void)fn; }
static void combined_reset(void) { if (sim_reset_hooks[0]) sim_reset_hooks[0](); if (sim_reset_hooks[1]) sim_reset_hooks[1](); }
static void combined_tick(vb_time_t now) { (void)now; }
#endif

/* ---- reporting -------------------------------------------------------------------------------------------------------------------------- */
static int failures, checks;
#define CHECK(cond, ...) do { checks++; if (!(cond)) { failures++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define INFO(...) do { printf("info: "); printf(__VA_ARGS__); printf("\n"); } while (0)
/* a time from `t0` to `t` in ms, or -1 when `t` is 0 (the event never happened) */
#define DT_MS(t, t0) ((t) ? ((double)(long)((t) - (t0)) / 1e3) : -1.0)

/* ---- the plant: pilot line, ticks, plug-in ------------------------------------------------------------------------------------------------ */
static unsigned long t_us;
static unsigned se_tick_phase_us = 0, ev_tick_phase_us = 400;
static unsigned g_pass_mask = 3U;   /* which nodes' ticks hold interrupts off: bit 0 the SE, bit 1 the EV */
static unsigned g_pass_end;        /* 1: the pass's work is done at the END of the hold-off (the tick's effects, the SE's header included, come when the pass is over); 0: at its start */
static unsigned long tick_due_us[2];   /* with g_pass_end: when each node's delayed tick runs (0: none) */
static unsigned g_pass_us;   /* the application's RTI pass: how long each node's tick holds interrupts off (real-driver build; 0: nothing) */
static unsigned long g_param;   /* an optional number after the scenario name: where in the schedule cycle a scenario acts (ms) */
#define SE_N 0
#define EV_N 1
#define MS(x) ((unsigned long)(x) * 1000UL)
#define NOT_AV 3
#define PICKER_RUN_OP 7   /* RunOp of SCHEDULE_PICKER (lin-cp.h) */
#define PICKER_START_VER 2

/* the board's pilot front end as the 8-bit conversion sees it: 128 + 7.9167 counts per volt (+12 V = 223, +9 V = 199, +6 V = 176, -12 V = 33) */
static uint8_t adc_code(double volts) {
    double c = 128.0 + 7.9167 * volts + 0.5;
    return (uint8_t)(c < 0 ? 0 : (c > 255 ? 255 : c));
}

typedef struct {
    int ev_present;                  /* the connector is in: the EV's load is on the pilot line and the EV node is running */
    unsigned long plug_us;
    int cp_open;                     /* the pilot line reads +12 V DC whatever the EV presents (connector out, conductor broken) */
    double ev_reads;                 /* the EV alone reads this voltage (its own fault); 0: it reads the line. Give 0.1 for 0 V */
    int unplugged;                   /* the connector is out: the SE reads +12 V, the EV 0 V and no connector, and they share no bus (unplug(), plug_in()) */
    struct {                         /* disturbances of the pilot, drawn anew for each node and each event; all 0: none */
        unsigned jitter_us;          /* each edge's time moves by up to this, either way */
        unsigned miss;               /* of 1000 edges so many are not seen */
        unsigned spikes;             /* of 1000 periods so many have a short spike: an extra pair of edges */
        double volts;                /* each sample moves by up to this, either way */
        unsigned hits;               /* of 1000 samples so many read any voltage from -12 to 12 V */
        double hum; unsigned hum_hz; /* a sine on the line: its amplitude (V) and frequency */
        int node;                    /* 0: both nodes, 1: the SE only, 2: the EV only */
    } noise;
    unsigned hold_us;                /* the EV's tick holds its interrupts off for so long, and every 21st for twice that (multiples of 10), and the LIN driver's own tick for 30 us, 270 and 770 us after it:
                                        an edge of the pilot that comes meanwhile waits for the end (ev_serves_at()). 0: every edge is served at once */
    int hold_varies;                 /* each tick at random between 50 us and hold_us */
    unsigned hold_rarely_short;      /* each tick hold_us long but one in so many, at random, which is 50 us */
    unsigned drift;                  /* the station's crystal is slower than the EV's: its pilot falls back by 10 us once in so many periods (200: 50 ppm); 0: they are the same */
    unsigned long hold_from_us, hold_to_us; unsigned hold_n; int held, held_rising; unsigned long held_until_us, served_us, edge_at_us; int edge_was_rising; struct { unsigned long at_us; int rising; } moved[4]; unsigned moved_n;
    unsigned station_pwm;            /* a PWM station: its pilot oscillates, whatever the SE under test does, high for this many us of each ms (a multiple of the 10 us step); 0: none */
    struct {                         /* the inlet's lock: it goes to where it is driven after `needs_ms` without a break; its switch says nothing while it is driven if `silent` */
        int fitted, locked, jammed, silent;
        unsigned needs_ms;
        int drive;                   /* as of the last step */
        unsigned long drive_us, off_us;
        unsigned long shortest_us, longest_us, gap_us;   /* pulses, and the shortest pause between two */
        unsigned pulses;
        int stuck;                   /* the switch has failed: 1 + what it says for ever; 0: it works */
    } lock;
    int tell;                        /* the EV's product tells the layer the load current every 10 ms, in whole amperes rounded up */
    int no_diode;                    /* the EV's diode is shorted: its load is there in the negative half too, which then reads as far below 0 V as the high level is above */
    int cp_short;                    /* the pilot line reads 0 V DC (short to ground) */
    int force_on;                    /* the pilot's high level is forced to force_volts (a level the EV's load does not explain) */
    double force_volts;
    unsigned long pwm_epoch_us;
    int pwm_on;
    unsigned high_us;
    unsigned long next_fall_us, next_rise_us;
    unsigned long window_deadline_us[2];
    unsigned window_restarts_seen[2];
    /* the EV's charger (a load model; the layer has no load-current interface in its HAL): it draws min(demand, the limit the EV layer gives its application) on each
       contact while the SE's contactor and the EV's S2 are both closed, moving towards that target at slew_aps amperes per second, and nothing without voltage */
    double demand_a;                 /* 0: no charger (the scenarios before the load model) */
    double slew_aps;
    double load_a[4];                /* L1, L2, L3, N */
    double load_at_contactor_open, load_at_s2_open;   /* the largest contact current at the last opening of the contactor / of S2 */
    int ev_limit_at_s2_open;                           /* the EV layer's limit for its application (L1) at the last opening of S2 */
    unsigned long contactor_open_us, s2_open_us;
    int prev_contactor, prev_s2;
} plant_t;
static plant_t pl;

static double ev_load_high(void) {
    char st = nodes[EV_N]->hal->ev_state[0];
    if (!pl.ev_present) return 12.0;
    return st == 'C' ? 6.0 : (st == 'B' ? 9.0 : 12.0);   /* A or not yet set: no load */
}

static double high_level(void) { return pl.cp_short ? 0.0 : (pl.cp_open ? 12.0 : (pl.force_on ? pl.force_volts : ev_load_high())); }

static double low_level(void) { return pl.no_diode ? -high_level() : -12.0; }

static double pilot_volts(unsigned long t) {
    const hal_host_t *se = nodes[SE_N]->hal;
    if (pl.cp_short) return 0.0;
    if (se->pilot_mode[0] == HAL_PILOT_LOW) return -12.0;
    if ((pl.station_pwm || se->pilot_mode[0] == HAL_PILOT_PWM) && pl.pwm_on && !pl.cp_open) return ((t - pl.pwm_epoch_us) < pl.high_us) ? high_level() : low_level();
    return high_level();
}

static unsigned long noise_state = 4711UL;
static unsigned noise_rnd(unsigned below) { noise_state = (noise_state * 1103515245UL + 12345UL) & 0x7FFFFFFFUL; return below ? (unsigned)((noise_state >> 8) % below) : 0U; }
static int noisy(unsigned n) { return pl.noise.node == 0 || pl.noise.node == (n == EV_N ? 2 : 1); }
/* a pilot sample of node n as its ADC reads it, disturbances included */
static uint8_t pilot_code(unsigned n, double v) {
    if (noisy(n)) {
        if (pl.noise.hum > 0.0) v += pl.noise.hum * sin(2.0 * 3.14159265358979 * (double)pl.noise.hum_hz * (double)t_us / 1e6);
        if (pl.noise.volts > 0.0) v += pl.noise.volts * ((double)noise_rnd(2001) - 1000.0) / 1000.0;
        if (pl.noise.hits && noise_rnd(1000) < pl.noise.hits) v = (double)noise_rnd(2401) / 100.0 - 12.0;
    }
    return adc_code(v > 13.0 ? 13.0 : (v < -13.0 ? -13.0 : v));
}
/* the routines that hold off the EV's interrupts: when the interrupt of an edge at `t` begins, and what a port says about how late it may be (edge_late() in both ports) */
static unsigned long ev_lin_tick_before(unsigned long t) { unsigned long o = (t + 1000UL - pl.hold_from_us % 1000UL + 1000UL - 270UL) % 500UL; return t - o; }
static unsigned long ev_serves_at(unsigned long t) {
    unsigned long due = ev_lin_tick_before(t), own = pl.hold_to_us, end = t;
    if (t < own) { end = own; if (ev_lin_tick_before(own - 1UL) >= pl.hold_from_us) end += 30UL; }      /* a LIN tick that was due meanwhile runs first */
    else if (due >= pl.hold_from_us && due < own) { if (t < own + 30UL) end = own + 30UL; }
    else if (t < due + 30UL) end = due + 30UL;
    return end + 3UL;                          /* 3 us from the request to the routine */
}
static unsigned long ev_late(unsigned long now) {
    unsigned long since = now - ev_lin_tick_before(now);
    if (now >= pl.hold_to_us && now - pl.hold_to_us < 40UL) return now - pl.hold_from_us + 3UL;
    return since < 40UL ? since + 3UL : 0UL;
}
static double line_at(unsigned long t) {       /* the line a few us ahead of the edges that the bench has worked off; with jitter as the EV's last edge has left it, so that edge and level agree */
    if (pl.noise.jitter_us && pl.pwm_on && !pl.cp_short && !pl.cp_open && t >= pl.edge_at_us) return pl.edge_was_rising ? high_level() : low_level();
    if (pl.pwm_on && !pl.cp_short && !pl.cp_open && t >= pl.next_rise_us) return high_level();
    return pilot_volts(t);
}
static void edge_to(unsigned n, int rising, unsigned long t, double v) {
    hal_host_t *h = nodes[n]->hal;
    if (h->edge_armed[0] && h->edge_rising[0] == (bool)rising) {
        h->pilot_sample[0] = pilot_code(n, v);   /* sampled after the settling delay: the level the edge led to */
        if (n == EV_N && pl.hold_us) {
            if (t >= pl.served_us && !pl.held) { pl.held = 1; pl.held_rising = rising; pl.held_until_us = ev_serves_at(t); }   /* served in plant_step(); an edge before the routine of the last one has armed it is not seen */
            return;
        }
        nodes[n]->pilot_edge(0, rising ? true : false, (uint16_t)(t * 24UL), 0);
    }
}
static void deliver_edge(int rising, unsigned long t) {
    unsigned n;
    for (n = 0; n < 2; n++) {
        double high = pl.unplugged ? 12.0 : high_level();
        unsigned long at = t;
        if (n == EV_N && (!pl.ev_present || pl.unplugged)) continue;
        if (noisy(n)) {
            if (pl.noise.miss && noise_rnd(1000) < pl.noise.miss) continue;
            if (pl.noise.jitter_us && n == EV_N && pl.hold_us) {      /* in the order of time: ev_work_off(); all edges later by the jitter, so that none lies in the past */
                if (pl.moved_n < 4U) { pl.moved[pl.moved_n].at_us = t + noise_rnd(2U * pl.noise.jitter_us + 1U); pl.moved[pl.moved_n++].rising = rising; }
                continue;
            }
            if (pl.noise.jitter_us) at = t + noise_rnd(2U * pl.noise.jitter_us + 1U) - pl.noise.jitter_us;
        }
        edge_to(n, rising, at, rising ? high : low_level());
        if (noisy(n) && rising && pl.noise.spikes && noise_rnd(1000) < pl.noise.spikes) {   /* somewhere in the high half, 2 us long */
            unsigned long k = at + 10UL + noise_rnd(pl.high_us > 30U ? pl.high_us - 30U : 1U);
            edge_to(n, 0, k, -12.0);
            edge_to(n, 1, k + 2UL, high);
        }
    }
}

static double load_max(void) {
    unsigned k;
    double m = 0;
    for (k = 0; k < 4; k++) if (pl.load_a[k] > m) m = pl.load_a[k];
    return m;
}
static void load_step(void) {     /* every millisecond */
    int contactor = nodes[SE_N]->hal->contactor[0] ? 1 : 0, s2 = (pl.ev_present && nodes[EV_N]->hal->ev_state[0] == 'C') ? 1 : 0;
    unsigned k;
    if (pl.prev_contactor && !contactor) { pl.load_at_contactor_open = load_max(); pl.contactor_open_us = t_us; }
    if (pl.prev_s2 && !s2) { pl.load_at_s2_open = load_max(); pl.s2_open_us = t_us; pl.ev_limit_at_s2_open = pl.ev_present ? nodes[EV_N]->avail_amps(0) : -1; }
    pl.prev_contactor = contactor; pl.prev_s2 = s2;
    for (k = 0; k < 4; k++) {
        double target = 0, step_a = pl.slew_aps / 1000.0;
        if (!(contactor && s2) || pl.demand_a <= 0) { pl.load_a[k] = 0; continue; }
        if (pl.ev_present) { int lim = nodes[EV_N]->avail_amps(k); target = lim < 0 ? 0 : (pl.demand_a < lim ? pl.demand_a : (double)lim); }
        if (pl.load_a[k] < target) pl.load_a[k] = (pl.load_a[k] + step_a > target) ? target : pl.load_a[k] + step_a;
        else if (pl.load_a[k] > target) pl.load_a[k] = (pl.load_a[k] - step_a < target) ? target : pl.load_a[k] - step_a;
    }
    if (pl.tell && t_us % 10000UL < 1000UL) {
        unsigned char a[4]; unsigned m;
        for (m = 0; m < 4U; m++) a[m] = (unsigned char)(pl.load_a[m] + 0.999);
        (void)nodes[EV_N]->present_current(a);
    }
}

static void lock_step(void) {
    hal_host_t *h = nodes[EV_N]->hal;
    int d = (int)h->lock_drive[0];
    if (!pl.lock.fitted) return;
    if (d != pl.lock.drive) {
        if (pl.lock.drive != HAL_LOCK_COAST) {
            unsigned long len = t_us - pl.lock.drive_us;
            if (!pl.lock.shortest_us || len < pl.lock.shortest_us) pl.lock.shortest_us = len;
            if (len > pl.lock.longest_us) pl.lock.longest_us = len;
            pl.lock.off_us = t_us;
        }
        if (d != HAL_LOCK_COAST) {
            if (pl.lock.pulses++ && (!pl.lock.gap_us || t_us - pl.lock.off_us < pl.lock.gap_us)) pl.lock.gap_us = t_us - pl.lock.off_us;
            pl.lock.drive_us = t_us;
        }
        pl.lock.drive = d;
    }
    if (d != HAL_LOCK_COAST && !pl.lock.jammed && t_us - pl.lock.drive_us >= MS(pl.lock.needs_ms)) pl.lock.locked = d == HAL_LOCK_LOCK;
    h->lock_state[0] = pl.lock.stuck ? (hal_lock_state_t)(pl.lock.stuck - 1) : ((d != HAL_LOCK_COAST && pl.lock.silent) ? HAL_LOCK_NOT_KNOWN : (pl.lock.locked ? HAL_LOCK_LOCKED : HAL_LOCK_UNLOCKED));
}

/* the interrupt of the edge that waits begins; it samples the line 6 us later */
static void ev_serve(void) {
    pl.held = 0; pl.served_us = pl.held_until_us;
    nodes[EV_N]->hal->pilot_sample[0] = pilot_code(EV_N, line_at(pl.held_until_us + 6UL));
    nodes[EV_N]->pilot_edge(0, pl.held_rising ? true : false, (uint16_t)(pl.held_until_us * 24UL), (uint16_t)(ev_late(pl.held_until_us) * 24UL));
}
/* what happens at the EV before `until`, in the order of time: edges that jitter has moved, and the interrupt that waits */
static void ev_work_off(unsigned long until) {
    for (;;) {
        unsigned k, next = 0; int found = 0;
        for (k = 0; k < pl.moved_n; k++) if (pl.moved[k].at_us < until && (!found || pl.moved[k].at_us < pl.moved[next].at_us)) { next = k; found = 1; }
        if (pl.held && pl.held_until_us < until && (!found || pl.held_until_us + 6UL <= pl.moved[next].at_us)) { ev_serve(); continue; }
        if (!found) return;
        { unsigned long at = pl.moved[next].at_us; int rising = pl.moved[next].rising;
          pl.moved[next] = pl.moved[--pl.moved_n];
          pl.edge_at_us = at; pl.edge_was_rising = rising;
          if (pl.held && pl.held_until_us < at) ev_serve();
          edge_to(EV_N, rising, at, rising ? high_level() : low_level()); }
    }
}

static unsigned long drifted;
static void plant_step(void) {
    lock_step();
    const hal_host_t *se = nodes[SE_N]->hal;
    unsigned n;
    if (t_us % 1000UL == 0) load_step();
    if ((pl.station_pwm || se->pilot_mode[0] == HAL_PILOT_PWM) && !pl.cp_open && !pl.cp_short) {
        if (!pl.pwm_on) { pl.pwm_on = 1; pl.pwm_epoch_us = t_us; pl.next_rise_us = t_us; pl.next_fall_us = 0; }
        if (t_us == pl.next_rise_us) {
            pl.pwm_epoch_us = t_us;
            pl.high_us = pl.station_pwm ? pl.station_pwm : (unsigned)se->pilot_duty[0] * 10U;
            pl.next_fall_us = t_us + pl.high_us;
            pl.next_rise_us = t_us + 1000UL + (pl.drift && ++drifted % pl.drift == 0U ? 10UL : 0UL);
            deliver_edge(1, t_us);
        }
        if (pl.next_fall_us && t_us == pl.next_fall_us) { pl.next_fall_us = 0; deliver_edge(0, t_us); }
    } else {
        pl.pwm_on = 0;
    }
    ev_work_off(t_us + 10UL);
    for (n = 0; n < 2; n++) {
        hal_host_t *h = nodes[n]->hal;
        if (n == EV_N && !pl.ev_present) continue;
        if (h->window_restarts != pl.window_restarts_seen[n]) { pl.window_restarts_seen[n] = h->window_restarts; pl.window_deadline_us[n] = t_us + 1300UL; }
        if (pl.window_deadline_us[n] && t_us >= pl.window_deadline_us[n]) {
            pl.window_deadline_us[n] = 0;
            h->pilot_sample[0] = pilot_code(n, pl.unplugged ? (n == EV_N ? 0.0 : 12.0) : (n == EV_N && pl.ev_reads > 0.0 ? pl.ev_reads : pilot_volts(t_us)));
            nodes[n]->window_expired();
        }
    }
}

/* ---- a log of what the nodes did to the outside world, with the time ---------------------------------------------------------------------- */
typedef struct { unsigned long t_us; char what; int value; } change_t;
static change_t chg[8192];
static unsigned nchg;
static int prev_ev_state, prev_contactor, prev_picker, prev_pilot_mode, prev_cp_se, prev_cp_ev, prev_bus;
static int prev_lock, closed_by_the_ev;
static unsigned unsafe_unlock_ms;   /* the EV drove the inlet open while the contactor was closed: never */
static unsigned long exposed_since_us, max_exposed_us;   /* how long the SE's contactor has been closed while the EV's S2 is open: it must not be longer than TSEopen (3 s, 9.7.4.2) */

static void note(char what, int value) {
    if (nchg < sizeof chg / sizeof chg[0]) { chg[nchg].t_us = t_us; chg[nchg].what = what; chg[nchg].value = value; nchg++; }
}
static void track(void) {
    int s = nodes[EV_N]->hal->ev_state[0], c = nodes[SE_N]->hal->contactor[0], p = nodes[SE_N]->schedule_picker(0), m = (int)nodes[SE_N]->hal->pilot_mode[0];
    if (s != prev_ev_state) { prev_ev_state = s; note('S', s); }          /* the EV's state pins: 'A', 'B', 'C' */
    if (c != prev_contactor) { prev_contactor = c; note('K', c); }        /* the SE's contactor */
    if (pl.lock.fitted && pl.lock.locked != prev_lock) { prev_lock = pl.lock.locked; note('L', prev_lock); }   /* the inlet's lock */
    if (!c) closed_by_the_ev = 0; else if (s == 'C') closed_by_the_ev = 1;   /* not when the bench itself holds CP at level 6 with S2 open */
    if (pl.lock.fitted && c && closed_by_the_ev && pl.lock.drive == HAL_LOCK_UNLOCK && t_us % 1000UL == 0) unsafe_unlock_ms++;
    if (p != prev_picker) { prev_picker = p; note('P', p); }              /* the SE's LIN-CP schedule state */
    if (m != prev_pilot_mode) { prev_pilot_mode = m; note('M', m); }      /* the SE's pilot output mode */
    if (c && s != 'C' && !(pl.force_on && pl.force_volts > 5.0 && pl.force_volts < 7.0)) {   /* not while the bench holds CP at level 6 itself: the SE cannot know then */
        if (!exposed_since_us) exposed_since_us = t_us; if (t_us - exposed_since_us > max_exposed_us) max_exposed_us = t_us - exposed_since_us; }
    else exposed_since_us = 0;
    {   /* what the bench does to them: the CP voltage each side is shown (tenths of a volt; with PWM its high level; without the noise of a scenario), and who is off the LIN bus */
        double line = high_level();
        int vs = (int)((pl.unplugged ? 12.0 : line) * 10.0 + 0.5), ve = (int)((pl.unplugged ? 0.0 : (pl.ev_reads > 0.0 ? pl.ev_reads : line)) * 10.0 + 0.5);
        int bus = (vb_ext_is_muted(SE_N) ? 1 : 0) | (vb_ext_is_muted(EV_N) ? 2 : 0) | (vb_ext_bus_of(SE_N) != vb_ext_bus_of(EV_N) ? 4 : 0);
        if (vs != prev_cp_se) { prev_cp_se = vs; note('V', vs); }         /* at the SE */
        if (ve != prev_cp_ev) { prev_cp_ev = ve; note('v', ve); }         /* at the EV */
        if (bus != prev_bus) { prev_bus = bus; note('B', bus); }          /* 1: the SE is muted, 2: the EV is muted, 4: they share no bus */
    }
}
/* the connector out, as each side sees it, and in again with a cord whose coding the proximity input shows (0x66: 32 A, 0x38: 63 A) */
static void unplug(void) { pl.unplugged = 1; nodes[EV_N]->hal->prox_sample[0] = 0xE5; vb_attach(1, 1); }
static void plug_in(unsigned prox) { pl.unplugged = 0; nodes[EV_N]->hal->prox_sample[0] = (uint8_t)prox; vb_attach(1, 0); }
static int both_charge(void) { return nodes[SE_N]->hal->contactor[0] && nodes[EV_N]->hal->ev_state[0] == 'C'; }

/* the time of the first change of `what` to `value` at or after `after_us`; 0 if none */
static unsigned long when(char what, int value, unsigned long after_us) {
    unsigned i;
    for (i = 0; i < nchg; i++) if (chg[i].what == what && chg[i].value == value && chg[i].t_us >= after_us) return chg[i].t_us;
    return 0;
}
static unsigned long max_tick_print;   /* the most characters one tick of the SE has printed */
static unsigned long max_tick_print_ev;   /* the same for the EV */
static void node_tick(unsigned n) {
    unsigned long before = (unsigned long)nodes[n]->hal->console_len;
    nodes[n]->tick();
    if (n == EV_N && pl.hold_us) { pl.hold_from_us = t_us; if (pl.hold_rarely_short) pl.hold_to_us = t_us + (noise_rnd(pl.hold_rarely_short) == 0U ? 50UL : pl.hold_us);
        else pl.hold_to_us = t_us + (pl.hold_varies ? 50UL + 10UL * noise_rnd((pl.hold_us - 50U) / 10U + 1U) : pl.hold_us) * (++pl.hold_n % 21U == 0U ? 2UL : 1UL); }
    if (n == SE_N && (unsigned long)nodes[n]->hal->console_len > before + max_tick_print) max_tick_print = (unsigned long)nodes[n]->hal->console_len - before;
    if (n == EV_N && (unsigned long)nodes[n]->hal->console_len > before + max_tick_print_ev) max_tick_print_ev = (unsigned long)nodes[n]->hal->console_len - before;
}

static void step(void) {
    vb_run_for_us(10);
    t_us += 10;
    if (!pl.ev_present && t_us >= pl.plug_us) {      /* the connector goes in: the EV starts up and its load comes onto the pilot line */
        pl.ev_present = 1;
        nodes[EV_N]->init();
    }
    {
        unsigned n;
        for (n = 0; n < 2; n++) {
            unsigned long phase = n == SE_N ? se_tick_phase_us : ev_tick_phase_us;
            unsigned pass = (g_pass_us && (g_pass_mask & (1U << n))) ? g_pass_us : 0U;
            if (n == EV_N && !pl.ev_present) continue;
            if (t_us % 1000UL == phase) {
                nodes[n]->hal->ticks++;
                if (pass && g_pass_end) { nodes[n]->cpu_busy_us(pass); tick_due_us[n] = t_us + pass; }
                else { node_tick(n); if (pass) nodes[n]->cpu_busy_us(pass); }
            }
            if (tick_due_us[n] && t_us >= tick_due_us[n]) { tick_due_us[n] = 0; node_tick(n); }
        }
    }
    plant_step();
    if (t_us % 50UL == 0) { nodes[SE_N]->main_step(); if (pl.ev_present) nodes[EV_N]->main_step(); }
    track();
}

static void run_ms(unsigned long ms) {
    unsigned long end = t_us + ms * 1000UL;
    while (t_us < end) step();
}

/* plug_ms: when the connector goes in (0: the EV is there from the start). `setup` may change the HAL records (identity strings) before lincp_init(). */
static void bench_start_with(unsigned long plug_ms, void (*setup)(void)) {
    memset(&pl, 0, sizeof pl);
    if (getenv("PAIR_LOCK")) { pl.lock.fitted = 1; pl.lock.needs_ms = 300; }   /* any scenario with an inlet lock (a build that has one) */
    nchg = 0;
    prev_ev_state = prev_contactor = prev_picker = prev_pilot_mode = prev_cp_se = prev_cp_ev = prev_bus = -1;
    prev_lock = -1; closed_by_the_ev = 0;
    unsafe_unlock_ms = 0;
    exposed_since_us = max_exposed_us = 0;
    t_us = 0;
    if (getenv("PAIR_EV_LATER")) plug_ms += strtoul(getenv("PAIR_EV_LATER"), NULL, 10) % 20UL;   /* the two sides' 20 ms passes shifted against each other: in the scenarios as written they fall together */
    pl.plug_us = MS(plug_ms);
    vb_reset();
    vb_attach(0, 0);
    vb_attach(1, 0);
    nodes[SE_N] = se_pair_node();
    nodes[EV_N] = ev_pair_node();
    nodes[SE_N]->reset();
    nodes[EV_N]->reset();
    nodes[SE_N]->hal->prox_sample[0] = 0xF0;
    nodes[EV_N]->hal->prox_sample[0] = 0x66;      /* the cord's rating on the proximity pin: the 32 A band of the layer's table (0x59..0x74) */
    nodes[SE_N]->hal->pilot_sample[0] = adc_code(12.0);
    nodes[EV_N]->hal->pilot_sample[0] = adc_code(12.0);
    if (setup) setup();
    nodes[SE_N]->init();
    if (plug_ms == 0) { pl.ev_present = 1; nodes[EV_N]->init(); }
}
static void bench_start(unsigned long plug_ms) { bench_start_with(plug_ms, NULL); }

/* ---- the wire: checks that need nothing of the nodes ------------------------------------------------------------------------------------- */

static uint8_t lin_pid(uint8_t id) {   /* LIN 2.2A 2.3.1.3: P0 = ID0^ID1^ID2^ID4, P1 = !(ID1^ID3^ID4^ID5) */
    unsigned b[6], i, p0, p1;
    for (i = 0; i < 6; i++) b[i] = (id >> i) & 1U;
    p0 = b[0] ^ b[1] ^ b[2] ^ b[4];
    p1 = (b[1] ^ b[3] ^ b[4] ^ b[5]) ^ 1U;
    return (uint8_t)(id | (p0 << 6) | (p1 << 7));
}
static uint8_t lin_checksum_enhanced(uint8_t pid, const uint8_t *d, unsigned n) {   /* LIN 2.2A 2.3.1.5: inverted sum with end-around carry, PID included */
    unsigned sum = pid, i;
    for (i = 0; i < n; i++) { sum += d[i]; if (sum > 255U) sum -= 255U; }
    return (uint8_t)(~sum & 0xFFU);
}

static char publisher_of(unsigned id) {
    unsigned i;
    for (i = 0; i < ORACLE_PUBLISHER_COUNT; i++) if (ORACLE_PUBLISHERS[i].frame == id) return ORACLE_PUBLISHERS[i].publisher;
    return 0;
}

static int sig_get(const vb_frame_t *f, const char *name, unsigned *out) {
    unsigned i, b;
    for (i = 0; i < ORACLE_SIGNAL_COUNT; i++) {
        if (ORACLE_SIGNALS[i].frame == f->id && strcmp(ORACLE_SIGNALS[i].name, name) == 0) {
            unsigned long raw = 0;
            for (b = 0; b < (ORACLE_SIGNALS[i].bit + ORACLE_SIGNALS[i].width + 7U) / 8U; b++) raw |= (unsigned long)f->bytes[ORACLE_SIGNALS[i].byte + b] << (8U * b);
            *out = (unsigned)((raw >> ORACLE_SIGNALS[i].bit) & ((1UL << ORACLE_SIGNALS[i].width) - 1UL));
            return 1;
        }
    }
    return 0;
}
static unsigned sig(const vb_frame_t *f, const char *name) {
    unsigned v = 0xDEADU;
    if (!sig_get(f, name, &v)) { printf("bench error: no signal %s in frame %u\n", name, f->id); exit(2); }
    return v;
}

/* a frame's response ends this long after its break began: break + delimiter 14 bits, sync, PID, the response space, 8 data bytes and the checksum */
static unsigned long frame_start_us(const vb_frame_t *f) { return (unsigned long)(f->break_start_ns / 1000ULL); }
static unsigned long frame_end_us(const vb_frame_t *f) { return frame_start_us(f) + (unsigned long)((14U + 10U + 10U + VB_RESPONSE_SPACE_BITS + (f->nbytes ? 90U : 0U)) * VB_BIT_NS / 1000ULL); }

/* J3068/1 7.2.2.4, 7.2.2.6 (with J3068 9.4.1.2, 9.4.1.3 for a restart): in each paged stream (ID and J3072, EV and SE), the page that follows a control
   page of the ID or certification stage is the first page that control page announced (its byte C). A restart sets the stream back to its control
   page, so the first cycle after a restart is a whole cycle too. Returns the number of cycles judged. */
static unsigned long audit_first_pages(const char *label) {
    static const char *const stream[4][3] = { { "EvIDPage", "EvIDByteA", "EvIDByteC" }, { "SeIDPage", "SeIDByteA", "SeIDByteC" },
                                              { "EvJ3072Page", "EvJ3072ByteA", "EvJ3072ByteC" }, { "SeJ3072Page", "SeJ3072ByteA", "SeJ3072ByteC" } };
    unsigned long n = vb_frame_count(0), i, judged = 0, bad = 0;
    unsigned k;
    for (k = 0; k < 4; k++) {
        int expect = -1;
        for (i = 0; i < n; i++) {
            const vb_frame_t *f = vb_frame(0, i);
            unsigned page, status, first;
            if (!f) { expect = -1; continue; }   /* a frame the capped log no longer holds */
            if (!f->nbytes || !sig_get(f, stream[k][0], &page)) continue;
            if (expect >= 0 && page != 0) {
                judged++;
                if (page != (unsigned)expect) { bad++; if (bad <= 3) printf("  %s: %s: frame #%lu at %.3f ms carries page %u, its control page announced first page %d\n", label, stream[k][0], i, frame_start_us(f) / 1e3, page, expect); }
            }
            expect = -1;
            if (page == 0 && sig_get(f, stream[k][1], &status) && sig_get(f, stream[k][2], &first) && (status == 1 || status == 2) && first != 0xFFU) expect = (int)first;
        }
    }
    CHECK(bad == 0, "%s: %lu of %lu paged cycles did not begin with the first page their control page announced (J3068/1 7.2.2.4, 7.2.2.6)", label, bad, judged);
    return judged;
}

/* every frame of the log from `first` on: the id is one of the family's, the protected identifier carries the right parity, a response is eight data
   bytes and the enhanced checksum. Returns the number of frames with a response. */
static unsigned audit_wire(unsigned long first, const char *label) {
    unsigned long n = vb_frame_count(0), i;
    unsigned bad = 0, with_response = 0;
    for (i = first; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        int ok = 1;
        if (i + 1UL == n && frame_end_us(f) > t_us) break;       /* still being sent */
        if (f->id == 0xFFU) ok = 0;
        else if (f->pid != lin_pid(f->id)) ok = 0;
        else if (publisher_of(f->id) == 0) ok = 0;
        if (ok && f->nbytes) {
            with_response++;
            if (f->nbytes != 9U || f->bytes[8] != lin_checksum_enhanced(f->pid, f->bytes, 8U)) ok = 0;
        }
        if (!ok) { bad++; if (bad <= 3) printf("  %s: frame #%lu id %u pid %02X nbytes %u is not a valid frame of the family\n", label, i, f->id, f->pid, f->nbytes); }
    }
    CHECK(bad == 0, "%s: %u frames on the wire are not valid frames of the standard's family (identifier, parity, length, checksum)", label, bad);
    return with_response;
}

/* the status signals of the wire, in order: the values the standard forbids and the changes it forbids. */
typedef struct { int se_ver, se_init, se_op, ev_ver, ev_init, ev_op; unsigned bad_na, bad_reserved, bad_permit_se, bad_permit_ev, bad_regress; } status_audit_t;

static void audit_status(unsigned long first, status_audit_t *a) {
    unsigned long n = vb_frame_count(0), i;
    memset(a, 0, sizeof *a);
    a->se_ver = a->se_init = a->se_op = a->ev_ver = a->ev_init = a->ev_op = -1;
    for (i = first; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (!f->nbytes) continue;
        if (f->id == 0 || f->id == 2) {
            int v = (int)sig(f, "SeStatusVer"), in = (int)sig(f, "SeStatusInit"), op = (int)sig(f, "SeStatusOp");
            if (v == NOT_AV || in == NOT_AV || op == NOT_AV) a->bad_na++;                         /* 8.3.30.1, 8.3.31.1, 8.3.32.1 */
            if (sig(f, "reserved_0_0") != 1U || sig(f, "reserved_1_7") != 1U) a->bad_reserved++;  /* Table 12 */
            if (op == 1 && !(v == 1 && in == 1)) a->bad_permit_se++;                              /* 8.3.31.2 */
            if ((a->se_ver == 1 && v != 1) || (a->se_init == 1 && in != 1)) a->bad_regress++;     /* 9.5.2.4, 9.6.2.6 */
            a->se_ver = v; a->se_init = in; a->se_op = op;
        } else if (f->id == 1 || f->id == 3) {
            int v = (int)sig(f, "EvStatusVer"), in = (int)sig(f, "EvStatusInit"), op = (int)sig(f, "EvStatusOp");
            if (v == NOT_AV || in == NOT_AV || op == NOT_AV) a->bad_na++;                         /* 8.3.16.1, 8.3.17.1, 8.3.18.1 */
            if (op == 1 && !(a->se_ver == 1 && a->se_init == 1)) a->bad_permit_ev++;               /* 8.3.17.2 */
            if ((a->ev_ver == 1 && v != 1) || (a->ev_init == 1 && in != 1)) a->bad_regress++;     /* 9.5.3.3, 9.6.3.2 */
            a->ev_ver = v; a->ev_init = in; a->ev_op = op;
        }
    }
}

/* Rules of the status signals that span restarts, judged over the whole log (an invariant of every scenario but the fuzzed bus):
   - J3068 8.3.17.2: the EV writes EvStatusOp = Permit_V only while the SE's last statuses showed SeStatusVer = SeStatusInit = Complete;
   - J3068 Table 13 with 9.5.2.1, 9.4.1.3: SeVersionList is in schedule Ver only, so every EvVersionList the EV answers shows EvStatusInit =
     Incomplete and EvStatusOp = Deny_V (an EV still past Ver has missed the SE's restart);
   - J3068 9.5.2.3 with 9.5.2.1 (and the project decision of 2026-11-25): the SE writes SeStatusVer = Complete only after an EvVersionList with
     EvStatusVer = Complete, EvStatusInit = Incomplete and EvStatusOp = Deny_V;
   - J3068 10.3.2.1, 10.4.2.1 with 9.5.2.4: an SE status that went out as Error does not go out as Complete next; a restart (start values) comes first. */
/* the SE's schedule state shows that it has started over between two times */
static int started_over(unsigned long from_us, unsigned long to_us) {
    unsigned long a = when('P', PICKER_START_VER, from_us), b = when('P', PICKER_START_VER + 1, from_us);
    return (a && a <= to_us) || (b && b <= to_us);
}
static int v1_ev_partner, v1_se_partner;   /* this side behaves as version 1's: its own statuses are not judged, only the other side's */
static void audit_sequence(const char *label) {
    unsigned long n = vb_frame_count(0), i, permit = 0, stale = 0, early = 0, back = 0;
    int se_ver = -1, se_init = -1, ev_ver = -1, ev_init = -1, ev_op = -1, last_se_id = -1, grace = 0;
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (!f) { se_ver = se_init = ev_ver = ev_init = ev_op = -1; continue; }   /* a frame the capped log no longer holds: judge afresh after it */
        if (!f->nbytes) continue;
        if (f->id == 0 || f->id == 2) {
            int v = (int)sig(f, "SeStatusVer"), in = (int)sig(f, "SeStatusInit");
            /* the EV's first EvVersionList after the SE enters Ver may come before the EV has handled that SeVersionList (an SE that restarted on its own,
               a watchdog reset): the EV's own two rules start with the next one */
            if (f->id == 0 && last_se_id != 0) grace = 1;
            last_se_id = (int)f->id;
            if (v == 1 && se_ver != -1 && se_ver != 1 && !(ev_ver == 1 && ev_init == 0 && ev_op == 0)) { early++; if (early <= 3) printf("  %s: frame #%lu at %.3f ms: SeStatusVer = Complete after EvVersionList statuses %d %d %d\n", label, i, frame_start_us(f) / 1e3, ev_ver, ev_init, ev_op); }
            if ((v == 1 && se_ver == 2) || (in == 1 && se_init == 2)) { back++; if (back <= 3) printf("  %s: frame #%lu at %.3f ms: an SE status went from Error to Complete\n", label, i, frame_start_us(f) / 1e3); }
            se_ver = v; se_init = in;
        } else if (f->id == 1 || f->id == 3) {
            int op = (int)sig(f, "EvStatusOp"), judged = !(f->id == 1 && (grace || last_se_id != 0));   /* nor before a SeVersionList has gone out at all: with the SE off the bus for a moment the first one is lost */
            if (f->id == 1) grace = 0;
            if (judged && op == 1 && se_ver != -1 && !(se_ver == 1 && se_init == 1)) { permit++; if (permit <= 3) printf("  %s: frame #%lu at %.3f ms: EvStatusOp = Permit_V while the SE showed %d %d\n", label, i, frame_start_us(f) / 1e3, se_ver, se_init); }
            if (f->id == 1) {
                ev_ver = (int)sig(f, "EvStatusVer"); ev_init = (int)sig(f, "EvStatusInit"); ev_op = op;
                if (judged && (ev_init != 0 || ev_op != 0)) { stale++; if (stale <= 3) printf("  %s: frame #%lu at %.3f ms: EvVersionList shows EvStatusInit %d, EvStatusOp %d\n", label, i, frame_start_us(f) / 1e3, ev_init, ev_op); }
            }
        }
    }
    if (v1_ev_partner) permit = stale = 0;
    if (v1_se_partner) early = back = 0;
    CHECK(permit == 0, "%s: %lu EV frames show EvStatusOp = Permit_V while the SE's statuses were not both Complete (J3068 8.3.17.2)", label, permit);
    CHECK(stale == 0, "%s: %lu EvVersionList responses show EvStatusInit or EvStatusOp away from its start value (J3068 Table 13, 9.5.2.1, 9.4.1.3)", label, stale);
    CHECK(early == 0, "%s: the SE wrote SeStatusVer = Complete %lu times without an EvVersionList showing Complete, Incomplete, Deny_V (J3068 9.5.2.3, 9.5.2.1)", label, early);
    CHECK(back == 0, "%s: an SE status went from Error to Complete %lu times without a restart (J3068 10.3.2.1, 10.4.2.1, 9.5.2.4)", label, back);
    {   /* J3068 9.4.1.2, 9.5.2.3: in Ver, every frame the SE publishes carries the same SeSelectedVersion. An SeInfoList (11) between two SeVersionLists (0)
           that both still show Not Available must not carry a version (seen on the build before the fixes: 252 from before a restart, for one cycle) */
        unsigned long prev0 = (unsigned long)-1, stale11 = 0, j;
        for (i = 0; i < n; i++) {
            const vb_frame_t *f = vb_frame(0, i);
            if (!f || !f->nbytes) continue;
            if (f->id == 0) prev0 = i;
            else if (f->id == 2) prev0 = (unsigned long)-1;     /* SeStatus: not in Ver */
            else if (f->id == 11 && prev0 != (unsigned long)-1 && sig(f, "SeSelectedVersion") != 0xFFU && sig(vb_frame(0, prev0), "SeSelectedVersion") == 0xFFU) {
                for (j = i + 1; j < n; j++) { const vb_frame_t *g = vb_frame(0, j); if (g && g->nbytes && (g->id == 0 || g->id == 2)) break; }
                if (j < n && vb_frame(0, j)->id == 0 && sig(vb_frame(0, j), "SeSelectedVersion") == 0xFFU && !started_over(frame_start_us(f), frame_start_us(vb_frame(0, j)))) {   /* chosen, sent once, and started over */
                    stale11++;
                    if (stale11 <= 3) printf("  %s: frame #%lu at %.3f ms: SeInfoList carries SeSelectedVersion %02X while SeVersionList shows FF\n", label, i, frame_start_us(f) / 1e3, sig(f, "SeSelectedVersion"));
                }
            }
        }
        CHECK(stale11 == 0, "%s: %lu SeInfoList frames carried a SeSelectedVersion the SE's SeVersionList did not (J3068 9.4.1.2, 9.5.2.3)", label, stale11);
    }
}

/* the first frame of an id at or after `first` (with a response when `with_response`); NULL if none */
static const vb_frame_t *first_frame(unsigned id, unsigned long first, int with_response) {
    unsigned long n = vb_frame_count(0), i;
    for (i = first; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (f->id == id && (!with_response || f->nbytes)) return f;
    }
    return NULL;
}

static void print_console(const char *who, const hal_host_t *h) { printf("--- %s console (%u bytes) ---\n%s\n", who, h->console_len, h->console); }

static void dump_changes(void) {
    unsigned i;
    for (i = 0; i < nchg; i++) printf("  %9.3f ms  %c %d\n", chg[i].t_us / 1e3, chg[i].what, chg[i].value);
}

/* a session from plug-in to charging, the common start of most scenarios: returns when the SE has closed the contactor (or after `limit_ms`) */
static int run_to_charging(unsigned long limit_ms) {
    unsigned long end = t_us + MS(limit_ms);
    while (t_us < end) {
        step();
        if (nodes[SE_N]->hal->contactor[0] && nodes[SE_N]->schedule_picker(0) == PICKER_RUN_OP) { run_ms(500); return 1; }
    }
    return 0;
}

/* ---- scenarios: the session ---------------------------------------------------------------------------------------------------------------- */

/* what the ported layer does: plug in at 200 ms, charge starts, the identification and certification pages are exchanged */
static void sc_session(void) {
    int ok;
    bench_start(200);
    ok = run_to_charging(8000);
    CHECK(ok, "the SE did not close the contactor in the Op schedule within 8 s");
    max_tick_print = max_tick_print_ev = 0;
    run_ms(6000);   /* the identification and certification pages come after charging has begun */
    CHECK(max_tick_print == 0U && max_tick_print_ev == 0U, "a tick in Operation printed %lu (SE) and %lu (EV) characters; the main loop prints the identity", max_tick_print, max_tick_print_ev);
    CHECK(nodes[EV_N]->hal->ev_state[0] == 'C', "the EV presents state C (got %c)", nodes[EV_N]->hal->ev_state[0]);
    CHECK(strstr(nodes[EV_N]->hal->console, "Version Negotiation successful") != NULL, "the EV reports a successful version negotiation");
    CHECK(strstr(nodes[SE_N]->hal->console, "ID COMPLETE") != NULL && strstr(nodes[EV_N]->hal->console, "ID COMPLETE") != NULL, "both nodes complete the identification exchange");
    CHECK(strstr(nodes[SE_N]->hal->console, "CERT COMPLETE") != NULL && strstr(nodes[EV_N]->hal->console, "CERT COMPLETE") != NULL, "both nodes complete the certification exchange");
    INFO("charging at %.3f s; frames on the bus %lu", t_us / 1e6, vb_frame_count(0));
    INFO("EV started at %.3f s, SE contactor closed at %.3f s, EV state C at %.3f s", pl.plug_us / 1e6, when('K', 1, 0) / 1e6, when('S', 'C', 0) / 1e6);
}

/* REQ: J3068 9.4.1.2 */
static void sc_se_starts_ver_in_time(void) {
    const vb_frame_t *f0;
    unsigned long plug = 1000, first_break;
    bench_start(plug);
    run_ms(plug + 1500);
    CHECK(vb_frame_count(0) > 0, "no frame on the bus");
    if (vb_frame_count(0) == 0) return;
    f0 = vb_frame(0, 0);
    first_break = frame_start_us(f0);
    CHECK(first_break >= MS(plug), "the SE sent a header at %.3f ms, before the connector went in (%lu ms)", first_break / 1e3, plug);
    CHECK(first_break <= MS(plug) + 500000UL, "the SE began the Ver schedule %.1f ms after the CP changed from 12 to 9, TSEstart is 500 ms", (first_break - MS(plug)) / 1e3);
    INFO("first header %.1f ms after the connector went in", (first_break - MS(plug)) / 1e3);
    CHECK(f0->id == 0, "the first frame of the Ver schedule is SeVersionList (id 0), got id %u", f0->id);
    /* the SE's published signals are at their start values when the schedule begins (8.3.30, .31, .32: Incomplete, Incomplete, Deny_V; 8.3.29: FF) */
    if (f0->nbytes && f0->id == 0) {
        CHECK(sig(f0, "SeStatusVer") == 0 && sig(f0, "SeStatusInit") == 0 && sig(f0, "SeStatusOp") == 0, "first SeVersionList: statuses %u %u %u, start values are 0 0 0",
              sig(f0, "SeStatusVer"), sig(f0, "SeStatusInit"), sig(f0, "SeStatusOp"));
        CHECK(sig(f0, "SeSelectedVersion") == 0xFFU, "first SeVersionList: SeSelectedVersion %02X, its start value is FF", sig(f0, "SeSelectedVersion"));
    }
}

/* REQ: J3068 9.4.1.3 */
static void sc_ev_ready_in_time(void) {
    unsigned long plug = 500, n, i, unanswered = 0, answered = 0;
    const vb_frame_t *f1;
    bench_start(plug);
    run_ms(plug + 3000);
    n = vb_frame_count(0);
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (publisher_of(f->id) != 'E') continue;
        if (frame_start_us(f) < MS(plug) + 1000000UL) continue;   /* before TEVstart is over the EV need not answer */
        if (f->nbytes) answered++; else unanswered++;
    }
    CHECK(answered > 0, "no EV frame was answered after TEVstart");
    CHECK(unanswered == 0, "%lu EV frames were not answered more than 1 s after the EV started (TEVstart)", unanswered);
    f1 = first_frame(1, 0, 1);
    CHECK(f1 != NULL, "the EV never answered EvVersionList");
    if (f1) {
        INFO("first EV response %.1f ms after the EV started", (frame_start_us(f1) - MS(plug)) / 1e3);
        CHECK(frame_start_us(f1) - MS(plug) <= 1000000UL, "first EV response %.1f ms after start, TEVstart is 1 s", (frame_start_us(f1) - MS(plug)) / 1e3);
        /* the EV's published signals are at their start values (8.3.15..8.3.18: Incomplete, Incomplete, Deny_V; EvResponseError 0; 8.3.8: FF) */
        /* an EV that read SeVersionList before its first response may already carry its choice and, with it, EvStatusVer = Complete (9.5.3.2): the selection is then
           in the same frame; anything else must be the start values */
        CHECK((sig(f1, "EvStatusVer") == 0 || (sig(f1, "EvStatusVer") == 1 && sig(f1, "EvSelectedVersion") != 0xFFU)) && sig(f1, "EvStatusInit") == 0 && sig(f1, "EvStatusOp") == 0,
              "first EvVersionList: statuses %u %u %u, start values are 0 0 0 (or Complete 0 0 with the choice)", sig(f1, "EvStatusVer"), sig(f1, "EvStatusInit"), sig(f1, "EvStatusOp"));
        CHECK(sig(f1, "EvResponseError") == 0, "first EvVersionList: EvResponseError %u, its start value is 0", sig(f1, "EvResponseError"));
        CHECK(sig(f1, "EvSelectedVersion") == 0xFFU || sig(f1, "EvSelectedVersion") == 0x02U || sig(f1, "EvSelectedVersion") == 0x03U || sig(f1, "EvSelectedVersion") == 0xFCU, "first EvVersionList: EvSelectedVersion %02X", sig(f1, "EvSelectedVersion"));
    }
}

/* REQ: J3068 8.4.1.1, J3068 8.2, LIN 2.2A 2.3.1.3, J3068 8.4.1, J3068/1 5.2, J3068/2 6.2 */
static void sc_wire_is_valid(void) {
    unsigned seen[64], i, with_response;
    unsigned long n;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(2000);
    with_response = audit_wire(0, "session");
    CHECK(with_response > 100, "too few responses on the wire (%u)", with_response);
    memset(seen, 0, sizeof seen);
    n = vb_frame_count(0);
    for (i = 0; i < n; i++) { const vb_frame_t *f = vb_frame(0, i); if (f->id < 64 && f->nbytes) seen[f->id]++; }
    /* every frame the family defines for a session between a SE and an EV appears, answered (CaProperties, id 10, belongs to a cable assembly; 13 and 14 are
       reserved for protocol version 1) */
    for (i = 0; i < 64; i++) {
        char p = publisher_of(i);
        int expected = (p == 'S' || p == 'E') && i != 13U && i != 14U;
        if (expected) CHECK(seen[i] > 0, "frame %u of the family never appeared with a response", i);
        else CHECK(seen[i] == 0, "frame %u appeared with a response, but no node of this session publishes it", i);
    }
}

/* REQ: J3068 8.1, J3068 8.4.1, J3068 8.4.1.3 */
static void sc_publishers(void) {
    unsigned long first, n, i;
    unsigned s_seen[64], e_seen[64];
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    {   /* 8.4.1.3: each node answers every header of a frame it publishes (with start values at least); 2 s of Op before the EV is muted */
        unsigned long a = vb_frame_count(0), b, j;
        unsigned unanswered[64], asked[64];
        memset(unanswered, 0, sizeof unanswered); memset(asked, 0, sizeof asked);
        run_ms(2000);
        b = vb_frame_count(0);
        for (j = a; j < b; j++) {
            const vb_frame_t *f = vb_frame(0, j);
            if (f->id >= 64 || !publisher_of(f->id)) continue;
            asked[f->id]++;
            if (!f->nbytes) unanswered[f->id]++;
        }
        for (j = 0; j < 64; j++) if (asked[j]) CHECK(unanswered[j] == 0, "8.4.1.3: frame %lu (publisher %c) went unanswered %u of %u times in Op", j, publisher_of(j), unanswered[j], asked[j]);
    }
    /* mute the EV: it listens and never drives. A frame it publishes then comes without a response; one the SE publishes keeps its response. */
    vb_set_mute(1, 1);
    first = vb_frame_count(0);
    run_ms(800);
    n = vb_frame_count(0);
    memset(s_seen, 0, sizeof s_seen); memset(e_seen, 0, sizeof e_seen);
    for (i = first; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (f->id >= 64) continue;
        if (f->nbytes) s_seen[f->id]++; else e_seen[f->id]++;
    }
    for (i = 0; i < 64; i++) {
        char p = publisher_of(i);
        if (s_seen[i]) CHECK(p == 'S', "frame %lu got a response from the SE but the standard says its publisher is %c", i, p ? p : '-');
        if (e_seen[i]) CHECK(p == 'E', "frame %lu got no response while the EV was muted, so the SE does not publish it, but the standard says its publisher is %c", i, p ? p : '-');
    }
    CHECK(s_seen[2] > 0 && s_seen[11] > 0, "SeStatus and SeInfoList did not keep coming from the SE");
    CHECK(e_seen[3] > 0 && e_seen[4] > 0 && e_seen[12] > 0, "EvStatus, EvPresentCurrents and EvInfoList were not asked for while the EV was muted");
}

/* REQ: J3068 8.1 */
static void sc_ev_never_sends_headers(void) {
    unsigned long before;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    vb_set_mute(0, 1);   /* the SE listens and never drives */
    before = vb_frame_count(0);
    run_ms(1500);
    CHECK(vb_frame_count(0) == before, "%lu headers appeared on the bus while the SE was silent: the EV must not send any", vb_frame_count(0) - before);
}

/* REQ: J3068 8.3.31.2, J3068 8.3.17.2, J3068 8.3.30.1, J3068 8.3.31.1, J3068 8.3.32.1, J3068 8.3.16.1, J3068 8.3.17.1, J3068 8.3.18.1, J3068 9.5.2.4, J3068 9.6.2.6, J3068 9.5.3.3, J3068 9.6.3.2, J3068 9.7.2.2, J3068 9.7.2.3 */
static void sc_status_signals(void) {
    status_audit_t a;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(3000);
    audit_status(0, &a);
    CHECK(a.bad_na == 0, "%u status values read Not Available during normal operation", a.bad_na);
    CHECK(a.bad_reserved == 0, "%u SE frames had a reserved bit that was not 1", a.bad_reserved);
    CHECK(a.bad_permit_se == 0, "%u times the SE wrote SeStatusOp = Permit_V before SeStatusVer and SeStatusInit were Complete", a.bad_permit_se);
    CHECK(a.bad_permit_ev == 0, "%u times the EV wrote EvStatusOp = Permit_V before the SE's Ver and Init were Complete", a.bad_permit_ev);
    CHECK(a.bad_regress == 0, "%u times a Complete status went back", a.bad_regress);
    CHECK(a.se_ver == 1 && a.se_init == 1 && a.se_op == 1, "at the end SeStatus Ver/Init/Op = %d/%d/%d, expected Complete/Complete/Permit_V", a.se_ver, a.se_init, a.se_op);
    CHECK(a.ev_ver == 1 && a.ev_init == 1 && a.ev_op == 1, "at the end EvStatus Ver/Init/Op = %d/%d/%d, expected Complete/Complete/Permit_V", a.ev_ver, a.ev_init, a.ev_op);
}

/* REQ: J3068 9.5.1.3, J3068 9.6.1.3, J3068 9.7.1.3, J3068 8.5.1.1, J3068 9.5.1.1, J3068 9.5.1.2, J3068 9.6.1.1, J3068 9.6.1.2, J3068 9.7.1.1, J3068 9.7.1.2 */
static void sc_schedule_frames(void) {
    /* the schedule the SE runs follows its status: Ver while SeStatusVer is not Complete, Init until SeStatusInit is Complete, then Op. Per stretch: every
       frame the table requires comes, and in Ver only those frames come. */
    unsigned long n, i;
    unsigned seen[3][64], stretch = 0, k, count_frames[3];
    int se_ver = 0, se_init = 0;
    static const unsigned *req_list[3];
    static const unsigned req_count[3] = { ORACLE_SCHEDULE_VER_COUNT, ORACLE_SCHEDULE_INIT_COUNT, ORACLE_SCHEDULE_OP_COUNT };
    static const char *const names[3] = { "Ver", "Init", "Op" };
    req_list[0] = ORACLE_SCHEDULE_VER; req_list[1] = ORACLE_SCHEDULE_INIT; req_list[2] = ORACLE_SCHEDULE_OP;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(2000);
    memset(seen, 0, sizeof seen); memset(count_frames, 0, sizeof count_frames);
    n = vb_frame_count(0);
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (f->id >= 64) continue;
        seen[stretch][f->id]++; count_frames[stretch]++;
        if (f->nbytes && (f->id == 0 || f->id == 2)) {
            se_ver = (int)sig(f, "SeStatusVer"); se_init = (int)sig(f, "SeStatusInit");
            stretch = (se_ver == 1) ? ((se_init == 1) ? 2U : 1U) : 0U;
        }
    }
    for (k = 0; k < 3; k++) {
        unsigned j;
        INFO("%s schedule: %u frames", names[k], count_frames[k]);
        for (j = 0; j < req_count[k]; j++) CHECK(seen[k][req_list[k][j]] > 0, "the %s schedule never carried frame %u", names[k], req_list[k][j]);
    }
    {   /* in Ver, nothing but the four frames of the table (the frame that carries the change is the last of the stretch: allow the next schedule's first) */
        unsigned extra = 0, j;
        for (j = 0; j < 64; j++) {
            unsigned in_table = 0, m;
            for (m = 0; m < ORACLE_SCHEDULE_VER_COUNT; m++) if (ORACLE_SCHEDULE_VER[m] == j) in_table = 1;
            if (!in_table && seen[0][j] > 1) extra += seen[0][j];
        }
        CHECK(extra == 0, "frames other than those of the Ver table came %u times in the Ver stretch", extra);
    }
}

/* ---- scenarios: lost communication --------------------------------------------------------------------------------------------------------- */


/* the start of the last header on the wire before `t`, and the end of the last response of a node's frames before it */
static unsigned long last_header_before_us(unsigned long t) {
    unsigned long n = vb_frame_count(0), i, best = 0;
    for (i = 0; i < n; i++) { const vb_frame_t *f = vb_frame(0, i); if (frame_start_us(f) < t) best = frame_start_us(f); }
    return best;
}
static unsigned long last_response_end_before_us(char publisher, unsigned long t) {
    unsigned long n = vb_frame_count(0), i, best = 0;
    for (i = 0; i < n; i++) { const vb_frame_t *f = vb_frame(0, i); if (f->nbytes && publisher_of(f->id) == publisher && frame_end_us(f) < t) best = frame_end_us(f); }
    return best;
}

/* REQ: J3068 10.7.1.1 */
static void sc_ev_no_headers_s2_closed(void) {
    unsigned long t_mute, t_last, t_open;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    CHECK(nodes[EV_N]->hal->ev_state[0] == 'C', "S2 is not closed before the test");
    run_ms(g_param);     /* where in the Op schedule's cycle the SE goes silent */
    t_mute = t_us;
    vb_set_mute(0, 1);   /* the SE sends nothing more */
    run_ms(5000);
    t_open = when('S', 'B', t_mute);
    CHECK(t_open != 0, "the EV did not open S2 within 5 s of the last header");
    if (t_open) {
        t_last = last_header_before_us(t_open);
        INFO("EV opened S2 %.3f s after the last header", (t_open - t_last) / 1e6);
        CHECK(t_open - t_last > 2000000UL, "the EV opened S2 %.3f s after the last header: TnoLIN (2 s) is the least it waits (Table 14)", (t_open - t_last) / 1e6);
        CHECK(t_open - t_last <= 3000000UL, "the EV opened S2 %.3f s after the last header, TEVopen is 3 s", (t_open - t_last) / 1e6);
    }
}

/* REQ: J3068 10.7.2.1 */
static void sc_se_no_responses_contactor_closed(void) {
    unsigned long t_mute, t_last, t_open;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    CHECK(nodes[SE_N]->hal->contactor[0], "the contactor is not closed before the test");
    run_ms(g_param);     /* where in the Op schedule's cycle the EV goes silent */
    t_mute = t_us;
    vb_set_mute(1, 1);   /* the EV hears and says nothing */
    run_ms(5000);
    t_open = when('K', 0, t_mute);
    CHECK(t_open != 0, "the SE did not open the contactor within 5 s");
    if (t_open) {
        t_last = last_response_end_before_us('E', t_open);
        INFO("SE opened the contactor %.3f s after the last response of the EV", (t_open - t_last) / 1e6);
        CHECK(t_open - t_last > 2000000UL, "the SE opened the contactor %.3f s after the last response: TnoLIN (2 s) is the least it waits (Table 14)", (t_open - t_last) / 1e6);
        CHECK(t_open - t_last <= 3000000UL, "the SE opened the contactor %.3f s after the last response, TSEopen is 3 s", (t_open - t_last) / 1e6);
    }
}

static unsigned long wire_signal_time(const char *signal, unsigned value, unsigned long after_us);
/* REQ: J3068 10.7.2.2 */
static void sc_se_no_responses_contactor_open(void) {
    /* 10.7.2.2 applies once the SE has read valid values from the EV in the control sequence (project decision, 2026-12-20): here the EV answers
       through version selection, then goes silent in Initialization, with the contactor open. */
    unsigned long mute_ms = 5000, t_init = 0, t_mute, t_last = 0, t_r, n, i;
    bench_start(200);
    for (i = 0; i < 300 && !t_init; i++) { run_ms(10); t_init = when('P', 5, 0); }   /* RunInit */
    CHECK(t_init != 0, "the SE never reached Initialization");
    if (!t_init) return;
    vb_set_mute(1, 1);        /* the EV stops answering */
    t_mute = t_us;
    run_ms(mute_ms);
    CHECK(!nodes[SE_N]->hal->contactor[0], "the contactor closed with no response from the EV");
    n = vb_frame_count(0);
    for (i = 0; i < n; i++) { const vb_frame_t *f = vb_frame(0, i); if (f && f->nbytes && publisher_of(f->id) == 'E' && frame_start_us(f) <= t_mute) t_last = frame_end_us(f); }
    t_r = when('P', 2, t_mute);   /* StartVer: the restart */
    CHECK(t_r != 0, "10.7.2.2: the SE did not restart with no response for more than TnoLIN (2 s) and the contactor open");
    if (t_r && t_last) {
        INFO("restart %.1f ms after the EV's last response (in Initialization)", (t_r - t_last) / 1e3);
        CHECK(t_r - t_last >= 1990000UL && t_r - t_last <= 2500000UL, "10.7.2.2: the SE restarted %.1f ms after the EV's last response (a last EvVersionList that ends in Initialization does not count: up to a frame less): TnoLIN is 2 s, then Ver within TSEstart (0.5 s)", (t_r - t_last) / 1e3);
    }
    vb_set_mute(1, 0);        /* the EV answers again: the SE is ready to continue with the new control sequence */
    CHECK(run_to_charging(8000), "after the EV resumed, the SE did not get to charging within 8 s");
}

/* REQ: J3068 10.3.2.1 */
static void sc_se_silent_ev_from_plug_in(void) {
    /* An EV that never answers after plug-in: no control sequence has started (project decision, 2026-12-20), so 10.7.2.2 does not apply; the SE writes
       SeStatusVer = Error when Tver (5 s, from the first header) runs out (10.3.2.1), and does not restart before it. It holds that Error for 2 s, then
       restarts (10.3.2.1 "for a limited time", 9.4.1.2; project decision, 2026-12-21), and once the EV answers the pair reaches charging. */
    unsigned long mute_ms = 10000, t_first, t_err, t_r, t_r2;
    const vb_frame_t *f0;
    bench_start(200);
    vb_set_mute(1, 1);        /* the EV never answers */
    run_ms(mute_ms);
    CHECK(!nodes[SE_N]->hal->contactor[0], "the contactor closed with no response from the EV");
    f0 = first_frame(0, 0, 0);
    CHECK(f0 != NULL, "no header from the SE");
    if (!f0) return;
    t_first = frame_start_us(f0);
    t_err = wire_signal_time("SeStatusVer", 2, 0);
    t_r = when('P', 2, t_first + 1);   /* StartVer after the first: a restart */
    INFO("SeStatusVer = Error on the wire %.3f s after the first header; first restart %s", t_err ? (t_err - t_first) / 1e6 : 0.0, t_r ? "during the silence" : "none");
    CHECK(t_err != 0 && t_err >= t_first + 4900000UL && t_err <= t_first + 5200000UL, "10.3.2.1: SeStatusVer = Error should go out when Tver (5 s) runs out; it went out %.3f s after the first header", t_err ? (t_err - t_first) / 1e6 : 0.0);
    CHECK(t_r == 0 || (t_err && t_r > t_err), "the SE restarted %.1f ms after the first header with no response from the EV, before Tver: no control sequence has started, so no TnoLIN restart (10.7.2.2, project decision 2026-12-20)", t_r ? (t_r - t_first) / 1e3 : 0.0);
    t_r2 = t_err ? when('P', 2, t_err) : 0;   /* StartVer after the Error: the restart after the hold */
    if (t_r2) INFO("restart %.1f ms after SeStatusVer = Error went out", (t_r2 - t_err) / 1e3);
    CHECK(t_r2 != 0 && t_r2 >= t_err + 1950000UL && t_r2 <= t_err + 2100000UL,
          "10.3.2.1: the SE should hold SeStatusVer = Error for 2 s, then restart (project decision, 2026-12-21); restart %s", t_r2 ? "out of range" : "none");
    vb_set_mute(1, 0);        /* the EV answers at last */
    CHECK(run_to_charging(8000), "after the EV began answering, the pair did not get to charging within 8 s");
}

/* REQ: J3068 10.7.1.2 */
static void sc_ev_no_headers_s2_open(void) {
    bench_start(0);
    vb_set_mute(0, 1);        /* the SE sends no header at first */
    run_ms(4000);
    CHECK(nodes[EV_N]->hal->ev_state[0] != 'C', "the EV closed S2 with no header from the SE");
    vb_set_mute(0, 0);        /* the SE resumes: the EV is ready to restart the control sequence */
    CHECK(run_to_charging(8000), "after the SE resumed, charging did not start within 8 s");
}

/* ---- scenarios: the pilot line ----------------------------------------------------------------------------------------------------------- */

/* REQ: J3068 10.8.4.1 */
static void sc_cp_level_12_while_charging(void) {
    unsigned long t0, t_open, t_deny = 0, n, i;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    t0 = t_us;
    pl.cp_open = 1;           /* the pilot reads +12 V whatever the EV presents */
    run_ms(3000);
    t_open = when('K', 0, t0);
    CHECK(t_open != 0, "the SE did not open the contactor when the pilot read +12 V");
    if (t_open) {
        INFO("contactor opened %.1f ms after the pilot went to +12 V", (t_open - t0) / 1e3);
        CHECK(t_open - t0 <= 100000UL, "contactor opened %.1f ms after CP level 12 appeared, TSE_12 is 100 ms", (t_open - t0) / 1e3);
    }
    CHECK(nodes[SE_N]->own_status_op() == 0, "the SE's SeStatusOp is %d after CP level 12, it must be Deny_V (0)", nodes[SE_N]->own_status_op());
    n = vb_frame_count(0);
    for (i = 0; i < n && !t_deny; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (f->id == 2 && f->nbytes && frame_start_us(f) >= t0 && sig(f, "SeStatusOp") == 0) t_deny = frame_start_us(f);
    }
    if (t_deny) INFO("SeStatusOp = Deny_V on the wire %.1f ms after the pilot went to +12 V", (t_deny - t0) / 1e3);
    else INFO("SeStatusOp = Deny_V never went out on the wire after CP level 12 (the SE stopped its schedule)");
    {   /* the last SeStatus frame the SE sent before it stopped its schedule */
        const vb_frame_t *last = NULL;
        for (i = 0; i < n; i++) { const vb_frame_t *f = vb_frame(0, i); if (f->id == 2 && f->nbytes && frame_start_us(f) <= t_open + 20000UL) last = f; }
        if (last) INFO("the last SeStatus before the SE stopped its schedule (at %.1f ms) carried SeStatusOp = %u", frame_start_us(last) / 1e3, sig(last, "SeStatusOp"));
    }
}

static const vb_frame_t *first_response_after(unsigned frame, unsigned long after_us);

/* REQ: J3068 10.8.3.1 */
static void sc_cp_level_0_while_charging(void) {
    unsigned long t0, t_open, t_deny = 0, n, i;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    t0 = t_us;
    pl.cp_short = 1;          /* the pilot reads 0 V */
    run_ms(12000);
    t_open = when('K', 0, t0);
    CHECK(t_open != 0, "the SE did not interrupt the supply when the pilot read 0 V");
    if (t_open) {
        INFO("contactor opened %.1f ms after the pilot went to 0 V", (t_open - t0) / 1e3);
        CHECK(t_open - t0 <= 9000000UL, "contactor opened %.1f ms after CP level 0 appeared: 9.7.5 allows Trampdown (6 s) and TSEopen (3 s)", (t_open - t0) / 1e3);
    }
    n = vb_frame_count(0);
    for (i = 0; i < n && !t_deny; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (f->id == 2 && f->nbytes && frame_start_us(f) >= t0 && sig(f, "SeStatusOp") == 0) t_deny = frame_start_us(f);
    }
    CHECK(t_deny != 0, "SeStatusOp = Deny_V never appeared on the wire after CP level 0");
    if (t_deny) INFO("SeStatusOp = Deny_V on the wire %.1f ms after the pilot went to 0 V", (t_deny - t0) / 1e3);
    CHECK(first_response_after(0, t_open) == NULL, "10.8.3.1 (project decision, 2026-12-24): the SE started schedule Ver while the pilot was at 0 V");
    t0 = t_us;
    pl.cp_short = 0;
    run_ms(10000);
    {   /* the pilot is back: every signal at its start value and schedule Ver within TSEstart, as after a plug-in (9.4.1.2) */
        const vb_frame_t *f0 = first_response_after(0, t0);
        CHECK(f0 != NULL && frame_start_us(f0) <= t0 + MS(500), "10.8.3.1, 9.4.1.2: the SE did not start schedule Ver within 0.5 s of the pilot's return");
        if (f0) CHECK(sig(f0, "SeStatusVer") == 0 && sig(f0, "SeStatusInit") == 0 && sig(f0, "SeStatusOp") == 0 && sig(f0, "SeSelectedVersion") == 0xFF, "9.4.1.2: the first SeVersionList after CP level 0 does not carry the start values");
    }
    CHECK(nodes[SE_N]->hal->contactor[0], "no charging within 10 s of the pilot's return");
}

/* ---- scenarios: what the layer does on its own ------------------------------------------------------------------------------------------- */

static void set_identity(void) {
    hal_host_t *se = nodes[SE_N]->hal, *ev = nodes[EV_N]->hal;
    se->identity[HAL_ID_SE_SERIAL] = "SE-SERIAL-0001";
    se->identity[HAL_ID_SE_FIRMWARE] = "SE-FW-1.2.3";
    se->identity[HAL_ID_SE_MANUFACTURER] = "SE-MAKER";
    ev->identity[HAL_ID_EV_VIN] = "1EVVINNUMBER00001";
    ev->identity[HAL_ID_EV_VEHICLE_NAME] = "EV-NAME";
    ev->identity[HAL_ID_EV_FIRMWARE] = "EV-FW-9.8.7";
    ev->identity[HAL_ID_EV_MANUFACTURER] = "EV-MAKER";
}

/* what the ported layer does: the strings each node is given arrive, in full, at the other */
static void sc_identity_arrives(void) {
    const char *se_log, *ev_log;
    unsigned long limit;
    bench_start_with(200, set_identity);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    for (limit = 0; limit < 30000UL; limit += 100) {   /* the strings go in pages of a few bytes, one page a schedule cycle */
        run_ms(100);
        if (strstr(nodes[SE_N]->hal->console, "ID COMPLETE") && strstr(nodes[EV_N]->hal->console, "ID COMPLETE")) break;
    }
    INFO("identification complete at %.1f s", t_us / 1e6);
    se_log = nodes[SE_N]->hal->console;   /* what the SE learnt of the EV */
    ev_log = nodes[EV_N]->hal->console;   /* what the EV learnt of the SE */
    CHECK(strstr(se_log, "1EVVINNUMBER00001") != NULL, "the SE did not learn the EV's VIN");
    CHECK(strstr(se_log, "EV-NAME") != NULL, "the SE did not learn the vehicle name");
    CHECK(strstr(se_log, "EV-MAKER") != NULL && strstr(se_log, "EV-FW-9.8.7") != NULL, "the SE did not learn the EV's manufacturer and firmware");
    CHECK(strstr(ev_log, "SE-SERIAL-0001") != NULL, "the EV did not learn the SE's serial number");
    CHECK(strstr(ev_log, "SE-MAKER") != NULL && strstr(ev_log, "SE-FW-1.2.3") != NULL, "the EV did not learn the SE's manufacturer and firmware");
}

/* what the ported layer does: the session completes whatever the phase of the two ticks (arguments: EV phase and SE phase in us, 0..999) */
static void sc_tick_phases(unsigned ev_phase, unsigned se_phase) {
    se_tick_phase_us = se_phase; ev_tick_phase_us = ev_phase;
    bench_start(200);
    CHECK(run_to_charging(8000), "ticks at SE phase %u us, EV phase %u us: no charging within 8 s", se_phase, ev_phase);
    if (when('K', 1, 0)) INFO("SE %u us, EV %u us: contactor closed at %.3f s", se_phase, ev_phase, when('K', 1, 0) / 1e6);
}

/* what the ported layer does: wrong checksums on the bus (every 7th response of the EV loses its last bit) do not break the session */
static void sc_checksum_faults(void) {
    vb_fault_t f;
    int slot;
    memset(&f, 0, sizeof f);
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    f.bus = 0; f.frame_no = -1; f.id = 3; f.byte_index = 9; f.xor_mask = 0x01; f.and_mask = 0xFF; f.drop = 0; f.listeners = 0xFFFFFFFFU; f.remaining = 20;   /* the checksum of EvStatus */
    slot = vb_add_fault(&f);
    CHECK(slot >= 0, "no fault slot");
    run_ms(3000);
    INFO("fault hit %lu times", vb_fault_hits(slot));
    CHECK(vb_fault_hits(slot) > 0, "the fault never hit");
    CHECK(nodes[SE_N]->hal->contactor[0], "the SE opened the contactor over a few bad checksums");
    CHECK(nodes[EV_N]->hal->ev_state[0] == 'C', "the EV left state C over a few bad checksums");
}

/* the first time at or after `after_us` that a frame on the wire carried `signal` = `value` (0 if never); the signal's frames come from the oracle */
/* the value of a signal in the last response that carries it (0xFFFF if none) */
static unsigned last_wire_value(const char *signal) {
    unsigned long n = vb_frame_count(0), i;
    for (i = n; i-- > 0;) {
        const vb_frame_t *f = vb_frame(0, i);
        unsigned v;
        if (f->nbytes == 9U && sig_get(f, signal, &v)) return v;
    }
    return 0xFFFFU;
}
static unsigned long wire_signal_time(const char *signal, unsigned value, unsigned long after_us) {
    unsigned long n = vb_frame_count(0), i;
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        unsigned v;
        if (f->nbytes == 9U && frame_start_us(f) >= after_us && sig_get(f, signal, &v) && v == value) return frame_start_us(f);
    }
    return 0;
}

/* ---- scenarios: failing selection, failing initialisation, restarts ---------------------------------------------------------------------- */

/* REQ: J3068 10.3.1.1, J3068 10.3.2.1 */
static void sc_ver_outcome(void) {
    /* argument: bit 0 = the SE must write SeStatusVer = Error, bit 1 = the EV must write EvStatusVer = Error (0: the selection succeeds and neither does); bit 2 = the SE's Error must wait for Tver */
    unsigned long first, t_se_err, t_ev_err, t_se_ok;
    bench_start(200);
    run_ms(9000);
    CHECK(vb_frame_count(0) > 0, "no frame on the bus");
    if (vb_frame_count(0) == 0) return;
    first = frame_start_us(vb_frame(0, 0));
    t_se_err = wire_signal_time("SeStatusVer", 2, 0);
    t_ev_err = wire_signal_time("EvStatusVer", 2, 0);
    t_se_ok = wire_signal_time("SeStatusVer", 1, 0);
    INFO("Ver started %.3f s; SeStatusVer Error at %.3f s, EvStatusVer Error at %.3f s, SeStatusVer Complete at %.3f s", first / 1e6, t_se_err / 1e6, t_ev_err / 1e6, t_se_ok / 1e6);
    if (g_param & 1U) {
        CHECK(t_se_err != 0 && t_se_err <= first + 5100000UL, "the SE did not write SeStatusVer = Error within Tver (5 s) of the start (%.3f s)", t_se_err / 1e6);
        {   /* 10.3.2.1: the Error is the SE's status for a limited time (the communication may go on); it does not go back to Incomplete on the SE's next pass.
               The SE holds it for 2 s and then restarts with the start values (9.4.1.2; project decision, 2026-12-21), so Incomplete may come only after that hold */
            unsigned long n = vb_frame_count(0), i, t_back = 0;
            unsigned v;
            for (i = 0; i < n && t_se_err; i++) {
                const vb_frame_t *f = vb_frame(0, i);
                if (f && f->nbytes && (f->id == 0 || f->id == 2) && frame_start_us(f) > t_se_err && sig_get(f, "SeStatusVer", &v) && v == 0U) { t_back = frame_start_us(f); break; }
            }
            CHECK(t_back == 0 || t_back >= t_se_err + 1950000UL, "10.3.2.1: the SE's SeStatusVer = Error went back to Incomplete %.1f ms later, before its 2 s hold ended", t_back ? (t_back - t_se_err) / 1e3 : 0.0);
        }
    } else CHECK(t_se_err == 0, "the SE wrote SeStatusVer = Error at %.3f s", t_se_err / 1e6);
    if ((g_param & 4U) && t_se_err)   /* 9.5.2.1 with 10.3.2.1 (project decision, 2026-12-20): on EV statuses it does not expect, the SE waits for Tver */
        CHECK(t_se_err >= first + 4900000UL, "the SE wrote SeStatusVer = Error %.3f s after the start, before Tver (5 s) ran out: on unexpected EV statuses it waits (9.5.2.1)", (t_se_err - first) / 1e6);
    if (g_param & 2U) CHECK(t_ev_err != 0 && t_ev_err <= first + 5100000UL, "the EV did not write EvStatusVer = Error within Tver (5 s) of the start (%.3f s)", t_ev_err / 1e6);
    else CHECK(t_ev_err == 0, "the EV wrote EvStatusVer = Error at %.3f s", t_ev_err / 1e6);
    if (g_param) CHECK(t_se_ok == 0, "the SE wrote SeStatusVer = Complete although the selection failed");
    else CHECK(t_se_ok != 0, "the SE never wrote SeStatusVer = Complete");
}

/* 9.5.3.1 asks the EV to wait for the SE's start values, while 9.5.1.1 / Table 13 / 10.8.2.1 let an SE publish other statuses (an Error) from the start: this project's
   reading (project decision, 2026-12-01) is that the EV waits, and only Tver running out (10.3.1.1) makes it write EvStatusVer = Error. Built with an SE whose
   SeStatusInit reads Error during the first two seconds (argument 1: then the start values) or throughout (argument 2) (tests/test_pair_bench.py, the variants
   "se_shows_init_error_for_2_s" and "se_shows_init_error_throughout"). */
/* REQ: J3068 9.5.3.1, J3068 10.3.1.1 */
static void sc_ev_waits_for_tver(void) {
    unsigned long first, t_ev_err, t_ok, t_se_err;
    bench_start(200);
    run_ms(12000);
    CHECK(vb_frame_count(0) > 0, "no frame on the bus");
    if (vb_frame_count(0) == 0) return;
    first = frame_start_us(vb_frame(0, 0));
    t_se_err = wire_signal_time("SeStatusInit", 2, 0);
    t_ev_err = wire_signal_time("EvStatusVer", 2, 0);
    t_ok = when('K', 1, 0);
    INFO("Ver started %.3f s; SeStatusInit Error on the wire at %.3f s; EvStatusVer Error at %.3f s; contactor closed at %.3f s", first / 1e6, t_se_err / 1e6, t_ev_err / 1e6, t_ok / 1e6);
    CHECK(t_se_err != 0, "the SE never showed SeStatusInit = Error (the variant is not what it should be)");
    if (g_param == 1U) {
        CHECK(t_ev_err == 0, "9.5.3.1: the EV wrote EvStatusVer = Error %.3f s after the start, although the SE reached its start values within Tver", (t_ev_err - first) / 1e6);
        CHECK(t_ok != 0, "the session did not reach charging after the SE reached its start values");
    } else {
        CHECK(t_ev_err != 0 && t_ev_err >= first + 4900000UL, "9.5.3.1: the EV wrote EvStatusVer = Error %.3f s after the start, before Tver (5 s) ran out", t_ev_err ? (t_ev_err - first) / 1e6 : 0.0);
        CHECK(t_ev_err != 0 && t_ev_err <= first + 5100000UL, "10.3.1.1: the EV did not write EvStatusVer = Error when Tver (5 s) ran out");
        CHECK(t_ok == 0, "the contactor closed although the SE never reached its start values");
    }
}

/* REQ: J3068 10.4.1.1, J3068 10.4.2.1, J3068 9.6.2.3, J3068 9.6.3.1 */
static void sc_init_outcome(void) {
    /* argument as above, for SeStatusInit and EvStatusInit within Tinit (5 s) of the start of the Init schedule */
    unsigned long t_init, t_header, t_se_err, t_ev_err, t_se_ok, t_ev_ok;
    const vb_frame_t *f_init;
    bench_start(200);
    run_ms(g_param ? 24000 : 12000);   /* a failed Initialization: the SE holds its Error and restarts, SE_RESTART_RETRIES times; after the last the EV's Tinit runs out (project decision, 2026-12-23) */
    t_init = when('P', 5, 0);   /* RunInit */
    CHECK(t_init != 0, "the SE never began the Init schedule");
    if (!t_init) return;
    t_se_err = wire_signal_time("SeStatusInit", 2, 0);
    t_ev_err = wire_signal_time("EvStatusInit", 2, 0);
    t_se_ok = wire_signal_time("SeStatusInit", 1, 0);
    t_ev_ok = wire_signal_time("EvStatusInit", 1, 0);
    INFO("Init started %.3f s; SeStatusInit Error at %.3f s, EvStatusInit Error at %.3f s, SeStatusInit Complete at %.3f s, EvStatusInit Complete at %.3f s", t_init / 1e6, t_se_err / 1e6, t_ev_err / 1e6, t_se_ok / 1e6, t_ev_ok / 1e6);
    if (g_param & 1U) CHECK(t_se_err != 0 && t_se_err <= t_init + 5100000UL, "the SE did not write SeStatusInit = Error within Tinit (5 s) of the start of Init (%.3f s)", t_se_err / 1e6);
    else CHECK(t_se_err == 0, "the SE wrote SeStatusInit = Error at %.3f s", t_se_err / 1e6);
    f_init = first_frame(2, 0, 0);      /* SeStatus opens schedule Init (Table 13) */
    t_header = f_init ? frame_start_us(f_init) : 0;
    if (t_ev_err) {                     /* the Initialization in which the EV gave up: the first SeStatus after the last SeVersionList before its Error */
        unsigned long n = vb_frame_count(0), i;
        int ver = 0;
        for (i = 0; i < n; i++) {
            const vb_frame_t *f = vb_frame(0, i);
            if (!f || frame_start_us(f) >= t_ev_err) break;
            if (f->id == 0) ver = 1;
            if (f->id == 2 && ver) { ver = 0; t_header = frame_start_us(f); }
        }
    }
    /* the EV's Tinit runs from the first header of Init (project decision, 2026-12-06); on the wire the Error comes up to one Init cycle (94 ms) and one pass of the layer after it */
    if (g_param & 2U) {
        CHECK(t_ev_err != 0 && t_ev_err <= t_header + 5200000UL, "the EV did not write EvStatusInit = Error within Tinit (5 s) of the start of its last Init (%.3f s)", t_ev_err / 1e6);
        CHECK(t_ev_err == 0 || t_ev_err >= t_header + 5000000UL, "10.4.1.1: the EV wrote EvStatusInit = Error %.3f s after the first header of Init, before Tinit (5 s) ran out", (t_ev_err - t_header) / 1e6);
    }
    else CHECK(t_ev_err == 0, "the EV wrote EvStatusInit = Error at %.3f s", t_ev_err / 1e6);
    if (g_param) CHECK(t_se_ok == 0, "the SE wrote SeStatusInit = Complete although initialisation failed (9.6.2.3)");
    else CHECK(t_se_ok != 0, "the SE never wrote SeStatusInit = Complete");
    if (g_param) CHECK(t_ev_ok == 0, "the EV wrote EvStatusInit = Complete although initialisation failed (9.6.3.1)");
    else CHECK(t_ev_ok != 0, "the EV never wrote EvStatusInit = Complete");
}

/* REQ: J3068 10.2.1.3 */
static void sc_se_restarts_on_ev_not_available(void) {
    unsigned long t0, t_ver;
    const vb_frame_t *f;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    t0 = t_us;
    nodes[EV_N]->poke_selected_version(0xFF);   /* the EV application reads as "restart": EvSelectedVersion = Not Available */
    run_ms(5000);
    t_ver = when('P', 3, t0);   /* RunVer */
    CHECK(t_ver != 0, "the SE did not restart the Protocol Version selection after EvSelectedVersion = Not Available");
    if (t_ver) {
        INFO("SE back in the Ver schedule %.1f ms after EvSelectedVersion = Not Available", (t_ver - t0) / 1e3);
        f = first_frame(0, 0, 1);
        { unsigned long n = vb_frame_count(0), i; f = NULL;
          for (i = 0; i < n; i++) { const vb_frame_t *g = vb_frame(0, i); if (g->id == 0 && g->nbytes && frame_start_us(g) >= t_ver) { f = g; break; } } }
        CHECK(f != NULL, "no SeVersionList after the restart");
        if (f) CHECK(sig(f, "SeStatusVer") == 0 && sig(f, "SeStatusInit") == 0 && sig(f, "SeStatusOp") == 0 && sig(f, "SeSelectedVersion") == 0xFFU,
                     "the first SeVersionList after the restart carries statuses %u %u %u and version %02X, the start values are 0 0 0 and FF", sig(f, "SeStatusVer"),
                     sig(f, "SeStatusInit"), sig(f, "SeStatusOp"), sig(f, "SeSelectedVersion"));
    }
}

/* REQ: J3068 9.4.1.2, J3068 10.4.2.1 */
static void sc_se_init_restart_storm(void) {
    /* An EV that sends the SE back from Initialization to Ver over and over (here its EvSelectedVersion goes to Not Available each time the SE reaches
       Init), for longer than Tinit (5 s) after the first Init. Each restart is a new control sequence (9.4.1.2), so a Tinit of an earlier sequence must not
       run out in a later one and write SeStatusInit = Error (10.4.2.1 counts from the Init schedule of its own sequence). Bench A, 2026-12-21: an SE that
       left that timer running latched V:02 I:02 O:00 behind an EV that restarted about every 100 ms. After the storm the pair must reach charging. */
    unsigned long t_first_init = 0, t_in, t_poke = 0, t_storm_end, t_err, i;
    unsigned restarts = 0;
    bench_start(200);
    for (i = 0; i < 300 && !t_first_init; i++) { run_ms(10); t_first_init = when('P', 5, 0); }   /* RunInit */
    CHECK(t_first_init != 0, "the SE never reached Initialization");
    if (!t_first_init) return;
    t_storm_end = t_first_init + 8000000UL;
    t_in = t_first_init;
    while (t_us < t_storm_end) {
        if (t_in) {
            run_ms(50);                                      /* some Init frames first */
            nodes[EV_N]->poke_selected_version(0xFF);        /* the SE reads a changed EvSelectedVersion in Init and goes back to Ver */
            restarts++;
            t_poke = t_us;
        }
        run_ms(10);
        t_in = when('P', 5, t_poke);                         /* the SE back in RunInit since the last poke */
    }
    t_err = wire_signal_time("SeStatusInit", 2, 0);
    INFO("%u restarts from Init in %.1f s", restarts, (t_us - t_first_init) / 1e6);
    CHECK(restarts >= 5, "only %u restarts from Init: the storm did not happen", restarts);
    CHECK(t_err == 0, "SeStatusInit = Error at %.3f s, %.3f s after the first Init: a Tinit of an earlier control sequence ran out in a later one (9.4.1.2, 10.4.2.1)",
          t_err / 1e6, t_err ? (t_err - t_first_init) / 1e6 : 0.0);
    CHECK(run_to_charging(8000), "after the restarts stopped, the pair did not get to charging within 8 s");
}

/* REQ: J3068 10.2.2.3 */
static void sc_ev_restarts_on_se_not_available(void) {
    unsigned long t0, t_reset = 0, t_open;
    unsigned long n, i;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    t0 = t_us;
    nodes[SE_N]->poke_selected_version(0xFF);   /* the SE application reads as "restart": SeSelectedVersion = Not Available */
    run_ms(5000);
    /* the EV stops drawing current: its S2 is the only thing the bench sees of that (there is no load model), so it is reported, not judged */
    t_open = when('S', 'B', t0);
    INFO("S2 %s after SeSelectedVersion = Not Available", t_open ? "was opened" : "stayed closed");
    /* the EV's published signals go back to their start values: an EvStatus with all three statuses 0 after the change */
    n = vb_frame_count(0);
    for (i = 0; i < n && !t_reset; i++) {
        const vb_frame_t *g = vb_frame(0, i);
        if (g->nbytes && (g->id == 3 || g->id == 1) && frame_start_us(g) > t0 && sig(g, "EvStatusVer") == 0 && sig(g, "EvStatusInit") == 0 && sig(g, "EvStatusOp") == 0) t_reset = frame_start_us(g);
    }
    CHECK(t_reset != 0, "the EV did not reset its statuses to their start values after SeSelectedVersion = Not Available");
    if (t_reset) INFO("EV statuses back at their start values %.1f ms after SeSelectedVersion = Not Available", (t_reset - t0) / 1e3);
}

/* the debug console is an input of both nodes: a command typed there stands for an operator or a supervisor */
static void console_send(unsigned node, const char *text) {
    while (*text) nodes[node]->console_rx((uint8_t)*text++);
    nodes[node]->console_rx('\r'); nodes[node]->console_rx('\n');
}

/* the first time at or after `after_us` that a node's frame carried `signal` = `value`, only counting frames at or before `before_us` */
static unsigned long last_wire_signal_time(const char *signal, unsigned value, unsigned long before_us) {
    unsigned long n = vb_frame_count(0), i, best = 0;
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        unsigned v;
        if (f->nbytes == 9U && frame_start_us(f) <= before_us && sig_get(f, signal, &v) && v == value) best = frame_start_us(f);
    }
    return best;
}

/* REQ: J3068 9.7.2.4, J3068 9.7.2.5 */
static void sc_closing_times(void) {
    unsigned long t_ev_p, t_se_p, t_s2, t_k, t_both;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    t_ev_p = wire_signal_time("EvStatusOp", 1, 0);
    t_se_p = wire_signal_time("SeStatusOp", 1, 0);
    t_s2 = when('S', 'C', 0);
    t_k = when('K', 1, 0);
    INFO("EvStatusOp Permit_V on the wire %.3f s, SeStatusOp Permit_V %.3f s, S2 closed %.3f s, contactor closed %.3f s", t_ev_p / 1e6, t_se_p / 1e6, t_s2 / 1e6, t_k / 1e6);
    CHECK(t_ev_p && t_se_p && t_s2 && t_k, "a step of the closing sequence did not happen");
    if (!(t_ev_p && t_se_p && t_s2 && t_k)) return;
    t_both = t_ev_p > t_se_p ? t_ev_p : t_se_p;
    CHECK(t_s2 <= t_both + 3000000UL, "S2 closed %.3f s after both statuses were Permit_V, TEVclose is 3 s", (long)(t_s2 - t_both) / 1e6);
    CHECK(t_k >= t_s2, "the contactor closed at %.3f s, before S2 (%.3f s)", t_k / 1e6, t_s2 / 1e6);
    CHECK(t_k <= t_s2 + 3000000UL, "the contactor closed %.3f s after S2, TSEclose is 3 s", (t_k - t_s2) / 1e6);
}

/* REQ: J3068 9.7.4.2, J3068 9.7.4.3, J3068 9.7.2.4, J3068 9.7.2.5 */
static void sc_ev_stops_and_resumes(void) {
    unsigned long t0, t_deny, t_k_open, t_s2_open, t1, t_permit, t_se_permit, t_both, t_s2, t_k;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    t0 = t_us;
    console_send(EV_N, ">EU:82:S#");   /* the EV stops wanting to charge */
    run_ms(6000);
    t_deny = wire_signal_time("EvStatusOp", 0, t0);
    t_s2_open = when('S', 'B', t0);
    t_k_open = when('K', 0, t0);
    INFO("after the EV stopped: EvStatusOp Deny_V on the wire %.1f ms, S2 open %.1f ms, contactor open %.1f ms", DT_MS(t_deny, t0), DT_MS(t_s2_open, t0), DT_MS(t_k_open, t0));
    if (!t_deny) INFO("the EV opened S2 without ever writing EvStatusOp = Deny_V (9.7.4 describes both)");
    CHECK(t_s2_open != 0, "the EV never opened S2");
    CHECK(t_k_open != 0, "the SE never opened the contactor");
    /* the SE sees the EV's interruption as Deny_V or as CP level 9 (S2 open): 9.7.4.2 gives it 3 s from there */
    { unsigned long t_see = t_deny && t_deny < t_s2_open ? t_deny : t_s2_open;
      if (t_see && t_k_open) CHECK(t_k_open <= t_see + 3000000UL, "the contactor opened %.3f s after the EV's Deny_V or S2 opening, TSEopen is 3 s", (long)(t_k_open - t_see) / 1e6); }
    /* the EV is ready again: it writes Permit_V, and the sequence of 9.7.2.4 and 9.7.2.5 runs again */
    t1 = t_us;
    console_send(EV_N, ">EU:82:C#");
    run_ms(6000);
    t_permit = wire_signal_time("EvStatusOp", 1, t1);
    t_se_permit = last_wire_signal_time("SeStatusOp", 1, t1) ? t1 : 0;   /* the SE's Permit_V is on the wire from before */
    (void)t_se_permit;
    t_s2 = when('S', 'C', t1);
    t_k = when('K', 1, t1);
    INFO("after the EV resumed: EvStatusOp Permit_V on the wire %.1f ms, S2 closed %.1f ms, contactor closed %.1f ms", DT_MS(t_permit, t1), DT_MS(t_s2, t1), DT_MS(t_k, t1));
    CHECK(t_permit != 0, "the EV never wrote EvStatusOp = Permit_V again");
    CHECK(t_s2 != 0 && t_k != 0, "the supply did not resume (S2 %s, contactor %s)", t_s2 ? "closed" : "open", t_k ? "closed" : "open");
    if (t_permit && t_s2) { t_both = t_permit; CHECK(t_s2 <= t_both + 3000000UL, "S2 closed %.3f s after EvStatusOp = Permit_V, TEVclose is 3 s", (long)(t_s2 - t_both) / 1e6); }
    if (t_s2 && t_k) CHECK(t_k <= t_s2 + 3000000UL, "the contactor closed %.3f s after S2, TSEclose is 3 s", (t_k - t_s2) / 1e6);
}

/* ---- the load: the EV's charger as a plant model (pl.demand_a, pl.slew_aps), so that the current rules of 9.7.3 to 9.7.5 can be judged ------------------------------------
   The layer has no load-current interface: the model's charger draws what the EV layer allows its application (SeAvailAmps), on every contact, while there is voltage.
   What a check below attributes to the layer is what the layer controls: the values it writes, the limit it hands its application, and when it opens S2 or the contactor. */
#define CORD_AMPS 32U         /* the rating of the bench's cord: the proximity sample of bench_start (0x66), the layer's 32 A band */

static void charge_with_load(double demand, double slew) {
    pl.demand_a = demand; pl.slew_aps = slew;
}

/* the time the EV layer's limit for its application first equals `amps` on contact L1 at or after now, polling every millisecond for up to `limit_ms`; also follows the load */
static unsigned long run_until_ev_limit(unsigned amps, unsigned long limit_ms, unsigned long *t_load_ok) {
    unsigned long end = t_us + MS(limit_ms), t_lim = 0;
    *t_load_ok = 0;
    while (t_us < end) {
        run_ms(1);
        if (!t_lim && nodes[EV_N]->avail_amps(0) == (int)amps) t_lim = t_us;
        if (!*t_load_ok && load_max() <= (double)amps + 1e-9) *t_load_ok = t_us;
    }
    return t_lim;
}

/* REQ: J3068 9.7.3.2, J3068 9.7.3.6, J3068 9.7.3.3 */
static void sc_current_adaptation(void) {
    unsigned long t0, t_wire, t_lim, t_load;
    double before;
    bench_start(200);
    charge_with_load(30.0, 20.0);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(4000);
    before = load_max();
    INFO("charging: the EV layer allows its application %d A on L1 (SeAvailableCurrentL1 on the wire %u A); the charger draws %.1f A", nodes[EV_N]->avail_amps(0), last_wire_value("SeAvailableCurrentL1"), before);
    CHECK(before > 25.0, "the charger did not reach its demand (%.1f A): the bench's load model is not running", before);
    /* an energy management system lowers the supply to 10 A: on the SE's console, which is the layer's input for it */
    t0 = t_us;
    console_send(SE_N, ">SI:0A#");
    t_lim = run_until_ev_limit(10, 12000, &t_load);
    t_wire = wire_signal_time("SeAvailableCurrentL1", 10, t0);
    INFO("10 A requested at the SE: SeAvailableCurrentL1 = 10 on the wire after %.1f ms, the EV layer's limit 10 A after %.1f ms, the load at or below 10 A after %.1f ms", DT_MS(t_wire, t0), DT_MS(t_lim, t0), DT_MS(t_load, t0));
    CHECK(t_wire != 0 && t_wire <= t0 + MS(10000), "9.7.3.2: SeAvailableCurrentL1 did not become 10 A within TSEadapt (10 s) of the new limit (%.3f s)", t_wire ? (t_wire - t0) / 1e6 : -1.0);
    CHECK(t_lim != 0, "the EV layer never handed its application the new 10 A limit");
    CHECK(t_wire && t_load && t_load <= t_wire + MS(5000), "9.7.3.6: the load was not at or below the new 10 A within TEVadapt (5 s) of SeAvailableCurrentL1 = 10 on the wire (%.3f s)", t_load && t_wire ? ((double)t_load - (double)t_wire) / 1e6 : -1.0);
    /* and back up: the load follows the higher value, never above what the SE writes */
    t0 = t_us;
    console_send(SE_N, ">SI:1E#");
    run_ms(6000);
    INFO("30 A requested at the SE: the EV layer's limit %d A, the load %.1f A", nodes[EV_N]->avail_amps(0), load_max());
    CHECK(nodes[EV_N]->avail_amps(0) == 30, "the EV layer's limit did not follow the SE back to 30 A (%d A)", nodes[EV_N]->avail_amps(0));
    CHECK(load_max() <= 30.0 + 1e-9, "9.7.3.3: the load (%.1f A) is above SeAvailableCurrentL1 (30 A)", load_max());
    /* the cord: 9.7.3.4 forbids drawing more than the cord's coding shows (32 A here) unless the connection types rule cable assemblies and adapters out; the layer's limit
       for its application is SeAvailableCurrentX capped by SeMaxCurrentX only, so an application that follows it alone would draw up to 48 A on a 32 A cord */
    INFO("the EV layer's limit for its application (lincp_ev_current_limit) is SeAvailableCurrentX capped by SeMaxCurrentX and, unless the connection types rule out an adapter, by the %u A coding (9.7.3.4; scenario current_coding)", CORD_AMPS);
}

/* 9.6.2.5: once the SE has completed Init, it never offers a current between 0 and the EV's smallest current while it supplies. An energy management system asks the SE for
   6 A; run as it is (EvMinCurrent 0) and with an EV whose smallest current is 10 A (variant "ev_needs_at_least_10_a"), the SE must write 10 A (the layer clamps it: 9.6.2.5). */
/* REQ: J3068 9.6.2.5 */
static void sc_se_keeps_ev_minimum(void) {
    unsigned long t0, n, i;
    unsigned ev_min = 0xFFU, bad = 0, low = 0xFFFFU, seen = 0;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    {   const vb_frame_t *f = NULL; unsigned v;
        n = vb_frame_count(0);
        for (i = 0; i < n; i++) { const vb_frame_t *g = vb_frame(0, i); if (g->id == 9 && g->nbytes) f = g; }
        if (f && sig_get(f, "EvMinCurrentL1", &v)) ev_min = v;
    }
    CHECK(ev_min != 0xFFU, "EvMinCurrentL1 never seen on the wire");
    run_ms(2000);
    t0 = t_us;
    console_send(SE_N, ">SI:06#");     /* 6 A asked of the SE */
    run_ms(4000);
    n = vb_frame_count(0);
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        unsigned v;
        if (f->id != 2 || !f->nbytes || frame_start_us(f) < t0 || !sig_get(f, "SeAvailableCurrentL1", &v)) continue;
        seen++;
        if (v < low) low = v;
        if (v != 0U && v < ev_min) bad++;
    }
    INFO("EvMinCurrentL1 = %u A; after 6 A was asked of the SE, the smallest SeAvailableCurrentL1 on the wire was %u A (%u frames)", ev_min, low, seen);
    CHECK(seen > 0, "no SeStatus frame after the request");
    CHECK(bad == 0, "9.6.2.5: the SE wrote SeAvailableCurrentL1 between 0 and EvMinCurrentL1 (%u A) %u times while it supplied", ev_min, bad);
    CHECK(low != 0xFFFFU && low == (ev_min > 6U ? ev_min : 6U), "the SE did not follow the request: smallest SeAvailableCurrentL1 %u A, expected %u A", low, ev_min > 6U ? ev_min : 6U);
}

/* 9.7.3.4 and 9.7.3.5 with Tables 10 and 11 (and this project's reading, 2026-12-02): a 32 A or 63 A (70 A) coding may be exceeded, by the SE's offer
   and by the EV's load, only when the connection types rule out an EV cable assembly and a dumb adapter (an SE connector and an EV inlet of one
   coupler); otherwise both fall back to the coding. The argument is the limit expected on both sides (A); 63 and above put the 63 A resistor on the
   proximity pin. The configurations are the variants in tests/test_pair_bench.py ("current_coding_*"). 70 is the 63 A coding on two wires, which
   Init settles (the SE provides contact 1 only, or the EV draws single-phase only): then 8.3.21.3 lets L1 and N above 63 A only while L2 and L3 are 0
   or Not Available, which is checked whenever the expected limit is 70 A or below (the coding counts). */
/* REQ: J3068 9.7.3.4, J3068 9.7.3.5, J3068 8.3.21.3 */
static void sc_current_coding(void) {
    unsigned expect = (unsigned)g_param, sa_max = 0, se_type = 0xFFU, ev_type = 0xFFU, v, l1, l2, l3, nn, over63 = 0, bad_23 = 0;
    unsigned long t_c, n, i;
    int lim;
    bench_start(200);
    if (expect >= 63U) nodes[EV_N]->hal->prox_sample[0] = 0x38;   /* the 63 A band (0x2F..0x43) */
    charge_with_load(120.0, 40.0);   /* a charger that takes all it is allowed */
    CHECK(run_to_charging(8000), "no charging within 8 s");
    t_c = t_us;
    run_ms(4000);
    n = vb_frame_count(0);
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (!f->nbytes) continue;
        if (f->id == 6 && sig_get(f, "SeConnectionType", &v)) se_type = v;
        if (f->id == 8 && sig_get(f, "EvConnectionType", &v)) ev_type = v;
        if (f->id == 2 && frame_start_us(f) >= t_c && sig_get(f, "SeAvailableCurrentL1", &v) && v != 0xFFU && v > sa_max) sa_max = v;
        if (f->id == 2 && frame_start_us(f) >= t_c && sig_get(f, "SeAvailableCurrentL1", &l1) && sig_get(f, "SeAvailableCurrentL2", &l2) &&
            sig_get(f, "SeAvailableCurrentL3", &l3) && sig_get(f, "SeAvailableCurrentN", &nn) &&
            ((l1 != 0xFFU && l1 > 63U) || (nn != 0xFFU && nn > 63U))) {
            over63++;
            if (!((l2 == 0U || l2 == 0xFFU) && (l3 == 0U || l3 == 0xFFU))) bad_23++;
        }
    }
    lim = nodes[EV_N]->avail_amps(0);
    INFO("SeConnectionType %u, EvConnectionType %u; the SE offered up to %u A on L1, the EV layer allows its application %d A, the load %.1f A (expected %u A)",
         se_type, ev_type, sa_max, lim, load_max(), expect);
    CHECK(sa_max == expect, "9.7.3.5: the SE offered up to %u A, expected %u A (SeConnectionType %u, EvConnectionType %u)", sa_max, expect, se_type, ev_type);
    CHECK(lim == (int)expect, "9.7.3.4: the EV layer allows its application %d A, expected %u A (SeConnectionType %u, EvConnectionType %u)", lim, expect, se_type, ev_type);
    CHECK(load_max() <= (double)expect + 0.5, "9.7.3.4: the load reached %.1f A, above %u A", load_max(), expect);
    if (over63) INFO("%u SeStatus frames offered more than 63 A on L1 or N; %u of them had L2 or L3 other than 0 or Not Available", over63, bad_23);
    if (expect <= 70U) CHECK(bad_23 == 0, "8.3.21.3: the SE offered more than 63 A on L1 or N with L2 or L3 not 0 or Not Available (%u frames)", bad_23);
}

/* the first time at or after `after_us` that `signal` = `value` on the wire, reading only whole frames (a frame still on the wire has zeros where its bytes are missing) that are in the bus log (0 if none) */
static unsigned long wire_value_since(const char *signal, unsigned value, unsigned long after_us) {
    unsigned long n = vb_frame_count(0), i;
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        unsigned v;
        if (f && f->nbytes == 9U && frame_start_us(f) >= after_us && sig_get(f, signal, &v) && v == value) return frame_start_us(f);
    }
    return 0;
}
/* the smallest and largest value of `signal` on the wire in [from_us, to_us), and how many frames carried it; 0xFF (Not Available) left out */
static unsigned wire_range(const char *signal, unsigned long from_us, unsigned long to_us, unsigned *lo, unsigned *hi) {
    unsigned long n = vb_frame_count(0), i;
    unsigned seen = 0;
    *lo = 0xFFFFU; *hi = 0;
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        unsigned v;
        if (!f || f->nbytes != 9U || frame_start_us(f) < from_us || frame_start_us(f) >= to_us || !sig_get(f, signal, &v) || v == 0xFFU) continue;
        seen++;
        if (v < *lo) *lo = v;
        if (v > *hi) *hi = v;
    }
    return seen;
}

/* one step of sc_coding_tracks: the EV's proximity sample and/or the SE's coding change; both sides must follow within the bench's bounds (no clause
   sets a time for a coding change: TEVadapt, 5 s, is used for the EV and its load, TSEadapt, 10 s, for the SE's signal) */
static void coding_step(const char *what, int ev_prox, int se_coding, unsigned ev_expect, int se_expect) {
    unsigned long t0 = t_us, t_lim, t_load, t_wire = 0;
    unsigned lo, hi, n;
    if (ev_prox >= 0) nodes[EV_N]->hal->prox_sample[0] = (uint8_t)ev_prox;
    if (se_coding >= 0) CHECK(nodes[SE_N]->set_coding((unsigned)se_coding) == 1, "lincp_se_set_connector_coding(0, %d) was refused", se_coding);
    t_lim = run_until_ev_limit(ev_expect, 6000, &t_load);
    if (se_expect >= 0) t_wire = wire_value_since("SeAvailableCurrentL1", (unsigned)se_expect, t0);
    n = wire_range("SeAvailableCurrentL1", t_wire ? t_wire : t0, t_us, &lo, &hi);
    INFO("%s: the EV layer's limit %d A (expected %u A, reached after %.1f ms), the load %.1f A (at or below after %.1f ms); SeAvailableCurrentL1 %u..%u A in %u frames%s",
         what, nodes[EV_N]->avail_amps(0), ev_expect, t_lim ? DT_MS(t_lim, t0) : -1.0, load_max(), t_load ? DT_MS(t_load, t0) : -1.0, n ? lo : 0U, hi, n,
         se_expect >= 0 ? " (from the first frame with the new value)" : "");
    CHECK(t_lim != 0 && t_lim <= t0 + MS(5000), "%s: the EV layer's limit did not become %u A within 5 s (it is %d A)", what, ev_expect, nodes[EV_N]->avail_amps(0));
    CHECK(t_load != 0 && t_load <= t0 + MS(5000), "%s: the load was not at or below %u A within 5 s (%.1f A)", what, ev_expect, load_max());
    CHECK(nodes[EV_N]->avail_amps(0) == (int)ev_expect, "%s: the EV layer's limit is %d A at the end of the step, expected %u A", what, nodes[EV_N]->avail_amps(0), ev_expect);
    if (se_expect >= 0) {
        CHECK(t_wire != 0 && t_wire <= t0 + MS(10000), "%s: SeAvailableCurrentL1 did not become %d A on the wire", what, se_expect);
        CHECK(n > 0 && lo == (unsigned)se_expect && hi == (unsigned)se_expect, "%s: after it first showed %d A, SeAvailableCurrentL1 went %u..%u A", what, se_expect, lo, hi);
    }
}

/* Project decision (2026-12-02): the plug's or the connector's coding can change during a session, and where the coding is what limits, the limit must follow.
   The EV reads its proximity pin on every pass; the SE takes a new reading through lincp_se_set_connector_coding(). The argument is the limit at the
   32 A coding: 48 with matching connection types (the coding may be exceeded), 32 where it may not (variant "coding_tracks_ev_sends_no_type").
   20 A and 13 A always limit. */
/* REQ: J3068 9.7.3.4, J3068 9.7.3.5 */
static void sc_coding_tracks(void) {
    unsigned e32 = (unsigned)g_param;
    bench_start(200);
    charge_with_load(120.0, 40.0);   /* a charger that takes all it is allowed */
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(4000);
    CHECK(nodes[EV_N]->avail_amps(0) == (int)e32, "at the start (32 A coding) the EV layer allows %d A, expected %u A", nodes[EV_N]->avail_amps(0), e32);
    coding_step("the EV's coding 32 -> 20 A, the SE's stays 32 A", 0xA3, -1, 20U, -1);
    coding_step("the SE's coding 32 -> 20 A too", -1, 20, 20U, 20);
    coding_step("both codings 20 -> 13 A", 0xBB, 13, 13U, 13);
    coding_step("both codings 13 -> 32 A", 0x66, 32, e32, (int)e32);
    coding_step("both codings 32 -> 63 A (the SE's rating, 48 A, limits)", 0x38, 63, 48U, 48);
}

/* The plug codings of Table B1 that Table 10 lacks (project decision, 2026-12-03: "Approved."): 150 ohm = 48 A and 480 ohm = 0 A, which B.1.2.2 uses to cut the
   current of a cable assembly that runs hot. A socket-outlet SE measures them on the plug of the cable assembly and gives them to
   lincp_se_set_connector_coding(), the 0 A one as LINCP_CODING_0_A (0xFE; 0 means no coding resistor); it stops the supply (project decision, 2026-12-25). Neither is ever exceeded (Table 10's "or higher
   if permitted by LIN signals" is for 32 A and 63 A only). The argument is the limit before and after: 48 on the reference configuration (its rating),
   63 on the socket-outlet SE rated 80 A with the 63 A coding (variant "plug_codings_outlet_80_a"). The EV's own coding is the 63 A one, so the SE's
   coding is what limits. */
/* REQ: J3068 9.7.3.4, J3068 9.7.3.5 */
static void sc_plug_codings(void) {
    unsigned start = (unsigned)g_param;
    bench_start(200);
    nodes[EV_N]->hal->prox_sample[0] = 0x38;   /* the EV's inlet sees the 63 A band (0x2F..0x43) */
    charge_with_load(120.0, 40.0);   /* a charger that takes all it is allowed */
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(4000);
    CHECK(nodes[EV_N]->avail_amps(0) == (int)start, "at the start the EV layer allows %d A, expected %u A", nodes[EV_N]->avail_amps(0), start);
    coding_step("the SE's coding -> the 48 A plug coding (150 ohm)", -1, 48, 48U, 48);
    coding_step("the SE's coding -> the 0 A plug coding (480 ohm, LINCP_CODING_0_A)", -1, 0xFE, 0U, 0);
    run_ms(5000);
    CHECK(!nodes[SE_N]->hal->contactor[0] && nodes[EV_N]->hal->ev_state[0] != 'C', "B.1.2.2: the 0 A coding did not stop the supply (contactor %d, EV state %c)", nodes[SE_N]->hal->contactor[0], nodes[EV_N]->hal->ev_state[0]);
    coding_step("the SE's coding -> back to the 48 A plug coding", -1, 48, 48U, 48);
    coding_step("the SE's coding -> back to the 63 A coding", -1, 63, start, (int)start);
}

/* one step of sc_se_limits_below_ev_minimum: run `ms` and report SeAvailableCurrentL1 on the wire from `t0` (the first frame with `settle` on, its range) */
static unsigned long limit_step_wire(unsigned long t0, unsigned settle, unsigned *lo, unsigned *hi, unsigned *n) {
    unsigned long t = wire_value_since("SeAvailableCurrentL1", settle, t0);
    *n = wire_range("SeAvailableCurrentL1", t ? t : t0, t_us, lo, hi);
    return t;
}

static void safety_step(const char *what, int fixed, int safety, int coding, unsigned expect) {
    unsigned long t0 = t_us, t_v, t_deny = 0, t_k = 0, t_zero = 0;
    unsigned lo, hi, n;
    if (safety >= 0) CHECK(nodes[SE_N]->set_safety_limit((unsigned)safety) == 1, "lincp_se_set_safety_limit(0, %d) was refused", safety);
    if (coding >= 0) CHECK(nodes[SE_N]->set_coding((unsigned)coding) == 1, "lincp_se_set_connector_coding(0, %d) was refused", coding);
    run_ms(fixed ? 10000 : 5000);
    if (!fixed) {
        t_v = limit_step_wire(t0, expect, &lo, &hi, &n);
        INFO("%s: SeAvailableCurrentL1 = %u after %.1f ms, then %u..%u A in %u frames; the EV layer's limit %d A, the load %.1f A, the contactor %s",
             what, expect, t_v ? DT_MS(t_v, t0) : -1.0, n ? lo : 0U, hi, n, nodes[EV_N]->avail_amps(0), load_max(), nodes[SE_N]->hal->contactor[0] ? "closed" : "open");
        CHECK(t_v != 0 && n > 0 && lo == expect && hi == expect, "%s: SeAvailableCurrentL1 should settle at %u A (%u..%u A)", what, expect, n ? lo : 0U, hi);
        CHECK(nodes[SE_N]->hal->contactor[0] && nodes[EV_N]->hal->ev_state[0] == 'C', "%s: the session stopped (contactor %d, EV state %c); no fixed load was reported", what, nodes[SE_N]->hal->contactor[0], nodes[EV_N]->hal->ev_state[0]);
    } else {
        t_zero = wire_value_since("SeAvailableCurrentL1", 0, t0);
        t_deny = wire_value_since("SeStatusOp", 0, t0);
        t_k = pl.contactor_open_us >= t0 ? pl.contactor_open_us : 0;
        INFO("%s with a fixed load: SeAvailableCurrentL1 = 0 after %.1f ms, SeStatusOp = Deny_V after %.1f ms, the contactor opened after %.1f ms (%.1f A flowing)",
             what, DT_MS(t_zero, t0), DT_MS(t_deny, t0), DT_MS(t_k, t0), pl.load_at_contactor_open);
        CHECK(t_zero != 0, "%s: with a fixed load (0x25) the SE did not write SeAvailableCurrentL1 = 0", what);
        CHECK(t_deny != 0 && t_zero != 0 && t_deny >= t_zero + MS(6000), "%s: 9.7.5.1: SeStatusOp = Deny_V did not follow SeAvailableCurrentX = 0 after Trampdown (6 s)", what);
        CHECK(t_k != 0, "%s: the SE did not open the contactor after Deny_V", what);
        n = wire_range("SeAvailableCurrentL1", t_zero ? t_zero : t0, t_deny ? t_deny : t_us, &lo, &hi);
        CHECK(n > 0 && hi == 0U, "%s: between the zeros and Deny_V the SE wrote SeAvailableCurrentL1 up to %u A", what, hi);
        n = wire_range("SeAvailableCurrentL1", t_deny ? t_deny : t_us, t_us, &lo, &hi);   /* no offer next to Deny_V (project decision, 2026-12-02) */
        INFO("%s: after Deny_V, while the SE does not want to supply: SeAvailableCurrentL1 %u..%u A in %u frames", what, n ? lo : 0U, hi, n);
        CHECK(n > 0 && hi == 0U, "%s: after Deny_V, while the SE does not want to supply, it wrote SeAvailableCurrentL1 up to %u A", what, hi);
    }
}
static void resume_step(const char *what, int fixed, int safety, int coding) {
    unsigned long t0 = t_us, t_v, t_c = 0, end;
    unsigned lo, hi, n;
    if (safety >= 0) CHECK(nodes[SE_N]->set_safety_limit((unsigned)safety) == 1, "lincp_se_set_safety_limit(0, %d) was refused", safety);
    if (coding >= 0) CHECK(nodes[SE_N]->set_coding((unsigned)coding) == 1, "lincp_se_set_connector_coding(0, %d) was refused", coding);
    end = t_us + MS(fixed ? 10000 : 5000);
    while (t_us < end) { run_ms(1); if (!t_c && nodes[SE_N]->hal->contactor[0] && nodes[EV_N]->hal->ev_state[0] == 'C') t_c = t_us; }
    t_v = limit_step_wire(t0, 48, &lo, &hi, &n);
    INFO("%s: SeAvailableCurrentL1 = 48 after %.1f ms (%u..%u A after), charging %s after %.1f ms", what, t_v ? DT_MS(t_v, t0) : -1.0, n ? lo : 0U, hi,
         t_c ? "again" : "not", t_c ? DT_MS(t_c, t0) : -1.0);
    CHECK(t_v != 0, "%s: the SE did not offer 48 A again", what);
    CHECK(t_c != 0 && nodes[SE_N]->hal->contactor[0] && nodes[EV_N]->hal->ev_state[0] == 'C', "%s: charging did not resume (9.7.5.4)", what);
}
/* The project decision (2026-12-02) on EvMinCurrentX, built with an EV whose smallest current is 16 A (variants "limits_below_ev_minimum_*"):
   - the SE's management lowering the supply (here the console, as an energy management would) is raised to EvMinCurrentX (9.6.2.5): 6 A asked, 16 A
     written;
   - a safety limit (lincp_se_set_safety_limit(): a cable running hot; and the coding through lincp_se_set_connector_coding()) is never exceeded, and
     below EvMinCurrentX it is offered all the same: 10 A (argument bit 1 clear) or 13 A (bit 1 set) written, the session goes on;
   - unless the EV reports it needs EvMinCurrentX for a fixed load (info code 0x25; argument bit 0): then the SE stops as in 9.7.5.1 (zeros, Trampdown,
     Deny_V, the contactor open) and supplies again when the limit allows 16 A (9.7.5.4). */
/* REQ: J3068 9.6.2.5, J3068 9.7.3.5, J3068 9.7.5.1, J3068 9.7.5.4 */
static void sc_se_limits_below_ev_minimum(void) {
    int fixed = (g_param & 1) != 0, coding = (g_param & 2) != 0;   /* the bus log keeps about 40 s: one limit per run */
    unsigned long t0, t_v;
    unsigned lo, hi, n;
    bench_start(200);
    charge_with_load(120.0, 40.0);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    if (fixed) CHECK(nodes[EV_N]->set_fixed_load(1) == 1, "lincp_ev_set_fixed_load(0, 1) was refused");   /* the EV's application, once charging (the layer is set up at plug-in) */
    run_ms(3000);
    /* management: 6 A asked, EvMinCurrentL1 written */
    t0 = t_us;
    console_send(SE_N, ">SI:06#");
    run_ms(3000);
    t_v = limit_step_wire(t0, 16, &lo, &hi, &n);
    INFO("energy management asks 6 A: SeAvailableCurrentL1 = 16 after %.1f ms (%u..%u A after)", t_v ? DT_MS(t_v, t0) : -1.0, n ? lo : 0U, hi);
    CHECK(t_v != 0 && n > 0 && lo == 16U && hi == 16U, "9.6.2.5: a management request of 6 A should be written as EvMinCurrentL1 = 16 A (%u..%u A)", n ? lo : 0U, hi);
    console_send(SE_N, ">SI:30#");    /* 48 A again */
    run_ms(2000);
    if (!coding) {
        safety_step("a safety limit of 10 A (a cable running hot)", fixed, 10, -1, 10U);
        resume_step("the safety limit removed", fixed, 255, -1);
    } else {
        safety_step("the SE's coding 32 -> 13 A", fixed, -1, 13, 13U);
        resume_step("the SE's coding back to 32 A", fixed, -1, 32);
    }
}

static unsigned j1772_duty(unsigned a) { return a <= 51U ? a * 5U / 3U : (a < 55U ? 85U : a * 2U / 5U + 64U); }   /* 6..51 A: A / 0.6 %; 55..80 A: A / 2.5 + 64 %; between them 85 % (51 A) */

/* The SE's PWM duty for a large request: never above the connector's coding, never above the 80 A a PWM duty can signal (project decision, 2026-12-02). The
   argument is the PWM current expected for a 100 A request: 32 on the reference configuration (48 A SE, 32 A coding), 80 for a 100 A SE whose
   connector has no coding resistor (variant "pwm_duty_100_a_no_coding"), 63 for a 100 A SE with the 63 A coding ("pwm_duty_100_a_63_a_coding").
   Then the coding falls to 20 A (an SE that measures it) and the duty follows. */
/* REQ: J3068 9.7.3.5 */
static void sc_pwm_duty_cap(void) {
    unsigned expect = (unsigned)g_param;
    int d100, d255, d20;
    unsigned a;
    bench_start(200);
    run_ms(50);
    d100 = nodes[SE_N]->pwm_duty_for(100);
    d255 = nodes[SE_N]->pwm_duty_for(250);
    for (a = 6; a <= expect; a++) CHECK(nodes[SE_N]->pwm_duty_for(a) == (int)j1772_duty(a), "J1772 Table 6: the duty for %u A is %d %%, not %u %%", a, nodes[SE_N]->pwm_duty_for(a), j1772_duty(a));
    CHECK(nodes[SE_N]->set_coding(20) == 1, "lincp_se_set_connector_coding(0, 20) was refused");
    d20 = nodes[SE_N]->pwm_duty_for(100);
    INFO("PWM duty for 100 A: %d %%, for 250 A: %d %% (expected %u %%, %u A); after the coding fell to 20 A: %d %% (expected %u %%)", d100, d255, j1772_duty(expect), expect, d20, j1772_duty(20));
    CHECK(d100 == (int)j1772_duty(expect) && d255 == (int)j1772_duty(expect), "the PWM duty for 100 A / 250 A is %d / %d %%, expected %u %% (%u A)", d100, d255, j1772_duty(expect), expect);
    CHECK(d20 == (int)j1772_duty(20), "after the coding fell to 20 A the PWM duty for 100 A is %d %%, expected %u %%", d20, j1772_duty(20));
}

/* Project decision (2026-12-02): a J3068 AC6 inlet may accept a J1772 connector's proximity values (through an adapter; EV_ACCEPT_J1772_PROX, on by default).
   There is no current coding then: the EV's limit is the SE's pilot. Pressing S3 makes it 0 A; releasing it gives the SE's offer back. Run with an SE
   that has a J1772 connector without a coding resistor (variant "j1772_proximity_on_a_j3068_inlet"); the argument is the SE's offer (48 A). */
/* REQ: J3068 9.7.3.4 */
static void sc_j1772_proximity(void) {
    unsigned expect = (unsigned)g_param;
    unsigned long t0, t_lim, t_load, t_s2 = 0;
    bench_start_with(200, NULL);
    nodes[EV_N]->hal->prox_sample[0] = 0x4E;   /* J1772 connector, S3 closed: the layer's band 0x44..0x58 */
    charge_with_load(120.0, 40.0);
    CHECK(run_to_charging(8000), "no charging within 8 s with a J1772 connector on the inlet");
    run_ms(4000);
    INFO("J1772 connector, S3 closed: the EV layer allows %d A (expected the SE's %u A), the load %.1f A", nodes[EV_N]->avail_amps(0), expect, load_max());
    CHECK(nodes[EV_N]->avail_amps(0) == (int)expect, "with a J1772 connector the EV layer allows %d A, expected the SE's offer %u A", nodes[EV_N]->avail_amps(0), expect);
    t0 = t_us;
    nodes[EV_N]->hal->prox_sample[0] = 0x86;   /* S3 pressed: band 0x75..0x97 */
    t_lim = t_load = 0;
    {   unsigned long end = t_us + MS(5000);
        while (t_us < end) {
            run_ms(1);
            if (!t_lim && nodes[EV_N]->avail_amps(0) == 0) t_lim = t_us;
            if (!t_load && load_max() <= 1e-9) t_load = t_us;
            if (!t_s2 && nodes[EV_N]->hal->ev_state[0] != 'C') t_s2 = t_us;
        }
    }
    INFO("S3 pressed: the EV layer's limit 0 A after %.1f ms, the load 0 after %.1f ms, S2 open after %.1f ms", t_lim ? DT_MS(t_lim, t0) : -1.0, t_load ? DT_MS(t_load, t0) : -1.0, t_s2 ? DT_MS(t_s2, t0) : -1.0);
    CHECK(t_lim != 0, "S3 pressed: the EV layer's limit did not become 0 A");
    CHECK(t_load != 0 && t_load <= t0 + MS(5000), "S3 pressed: the load did not reach 0 A within 5 s");
    t0 = t_us;
    nodes[EV_N]->hal->prox_sample[0] = 0x4E;   /* S3 released */
    t_lim = run_until_ev_limit(expect, 8000, &t_load);
    INFO("S3 released: the EV layer allows %d A after %.1f ms; S2 %s", nodes[EV_N]->avail_amps(0), t_lim ? DT_MS(t_lim, t0) : -1.0, nodes[EV_N]->hal->ev_state[0] == 'C' ? "closed again" : "open");
    CHECK(t_lim != 0, "S3 released: the EV layer's limit did not go back to %u A", expect);
}

/* 10.4.1.1, 10.4.1, 10.2.1.2, 10.1.1 (project decision, 2026-12-02): when its Initialization fails, the EV writes EvStatusInit = Error and holds it (2 s, the
   communication going on), then restarts with every signal at its start value, at most 3 times per connection, and after the last requests sleep
   (EvAwake = 0) and stops. Built with an EV whose smallest current (40 A) is above the 32 A cord (variant "ev_needs_40_a_on_a_32_a_cord"). The
   SE, which accepts the EV, writes SeStatusInit = Error when its own Tinit runs out during the hold (10.4.2.1). */
/* REQ: J3068 10.4.1.1, J3068 10.4.1, J3068 10.4.2.1, J3068 10.2.1.2 */
static void sc_ev_init_failure_retries(void) {
    unsigned long n, i, next = 0, err_since = 0, last_restart = 0, se_restart = 0, t_end, step;
    unsigned restarts = 0, holds_short = 0, se_errors = 0, prev_init = 0, v_init, v_ver, v_sel, v_awake = 1;
    double min_hold = 1e9;
    bench_start(200);
    for (step = 0; step < 450 && nodes[SE_N]->schedule_picker(0) != 11; step++) {   /* until the SE has let the EV sleep (RunSleep), or 45 s; the frames read as they come (the bus log keeps only the latest) */
        run_ms(100);
        n = vb_frame_count(0);
        while (n > next && vb_frame(0, n - 1U) && vb_frame(0, n - 1U)->nbytes != 9U && frame_start_us(vb_frame(0, n - 1U)) + 9000UL > t_us) n--;   /* one still on the wire is read the next time */
        for (i = next; i < n; i++) {
            const vb_frame_t *f = vb_frame(0, i);
            unsigned v;
            if (!f || !f->nbytes) continue;
            if ((f->id == 0 || f->id == 2) && sig_get(f, "SeStatusInit", &v) && v == 2U) se_errors++;
            if (f->id == 0 && sig_get(f, "SeSelectedVersion", &v) && v == 0xFFU) se_restart = frame_start_us(f);
            if ((f->id != 1 && f->id != 3) || !sig_get(f, "EvStatusInit", &v_init) || !sig_get(f, "EvStatusVer", &v_ver) || !sig_get(f, "EvSelectedVersion", &v_sel) || !sig_get(f, "EvAwake", &v_awake)) continue;
            if (v_init == 2U && prev_init != 2U) err_since = frame_start_us(f);
            if (prev_init == 2U && v_init == 0U && v_ver == 0U && v_sel == 0xFFU) {      /* the restart: every status back at its start value */
                double hold = (frame_start_us(f) - err_since) / 1e6;
                restarts++; last_restart = frame_start_us(f);
                if (hold < min_hold) min_hold = hold;
                if (hold < (se_restart > err_since ? 1.5 : 1.8)) holds_short++;   /* the SE's own restart, 2 s after its own Error, ends the hold (10.2.2.3). Otherwise the layer holds 2 s; on the wire it shows between the frames that carry the two values (one schedule cycle) */
            }
            prev_init = v_init;
        }
        next = n;
    }
    t_end = t_us;
    INFO("EV restarts after Init errors: %u (shortest hold of the Error %.2f s); last restart at %.1f s; at the end EvStatusInit %u, EvAwake %u; SeStatusInit = Error in %u SE frames",
         restarts, restarts ? min_hold : 0.0, last_restart / 1e6, prev_init, v_awake, se_errors);
    CHECK(restarts == 3U, "10.4.1: the EV restarted %u times after failed Initializations, expected 3 (a limited number of retries)", restarts);
    CHECK(holds_short == 0U, "10.4.1.1: the EV held its EvStatusInit = Error for only %.2f s before it restarted", min_hold);
    CHECK(prev_init == 2U && v_awake == 0U, "10.1.1: after the last retry the EV should hold EvStatusInit = Error and request sleep (EvAwake = 0); it shows %u and %u", prev_init, v_awake);
    CHECK(last_restart < t_end - 6000000UL, "the EV kept restarting until the end of the run");
    CHECK(se_errors > 0U, "10.4.2.1: the SE never wrote SeStatusInit = Error, although its Tinit ran out while the EV held its Error");
}

/* REQ: J3068 9.7.5.1 */
static void sc_se_ramp_down(void) {
    unsigned long t0, t_zero, t_deny, t_k;
    bench_start(200);
    charge_with_load(30.0, 20.0);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(4000);
    t0 = t_us;
    console_send(SE_N, ">EU:82:S#");    /* the SE is asked to stop supplying: an ordinary stop, not an exceptional one */
    run_ms(10000);
    t_zero = wire_signal_time("SeAvailableCurrentL1", 0, t0);
    t_deny = wire_signal_time("SeStatusOp", 0, t0);
    t_k = pl.contactor_open_us >= t0 ? pl.contactor_open_us : 0;
    INFO("the SE stops: SeAvailableCurrentL1 = 0 on the wire after %.1f ms, SeStatusOp = Deny_V after %.1f ms, the contactor opened after %.1f ms with %.1f A flowing", DT_MS(t_zero, t0), DT_MS(t_deny, t0), DT_MS(t_k, t0), pl.load_at_contactor_open);
    CHECK(t_zero != 0 && (!t_k || t_zero <= t_k), "9.7.5.1: the SE did not write SeAvailableCurrentX = 0 before it interrupted the supply");
    CHECK(t_k == 0 || pl.load_at_contactor_open <= 1.0 || (t_zero && t_k >= t_zero + MS(6000)), "9.7.5.1: the SE opened the contactor with %.1f A flowing, before Trampdown (6 s) after SeAvailableCurrentX = 0", pl.load_at_contactor_open);
    /* this project's reading: a console or energy-management stop is the normal stop, and with EvPresentCurrentX Not Available the SE waits the full Trampdown */
    CHECK(t_deny != 0 && t_zero != 0 && t_deny >= t_zero + MS(6000), "9.7.5.1: SeStatusOp = Deny_V came %.1f ms after SeAvailableCurrentX = 0, before Trampdown (6 s); the EV reports no present current", DT_MS(t_deny, t_zero));
    {
        unsigned long t_s2 = when('S', 'B', t0);
        INFO("S2 opened %.1f ms after Deny_V; the contactor opened %.1f ms after S2", DT_MS(t_s2, t_deny), DT_MS(t_k, t_s2));
        CHECK(t_deny && t_s2 && t_s2 > t_deny && t_s2 <= t_deny + MS(3000), "9.7.5.2: the EV did not open S2 within TEVopen (3 s) of SeStatusOp = Deny_V");
        CHECK(t_k && t_s2 && t_k <= t_s2 + MS(3000), "9.7.5.3: the SE did not open the contactor within TSEopen (3 s) of the EV opening S2");
        CHECK(t_k && t_deny && t_k >= t_deny, "9.7.5.3: the SE opened the contactor %.1f ms before SeStatusOp = Deny_V reached the wire (the EV responded: its load was down)", DT_MS(t_deny, t_k));
    }
}

/* 9.7.5.4: the SE that becomes ready to supply again during Trampdown writes its currents again and never interrupts */
/* REQ: J3068 9.7.5.4 */
static void sc_se_resumes_during_ramp_down(void) {
    unsigned long t0, t1, t_zero, t_back, t_deny, t_k;
    bench_start(200);
    charge_with_load(30.0, 20.0);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(4000);
    t0 = t_us;
    console_send(SE_N, ">EU:82:S#");    /* an ordinary stop ... */
    run_ms(3000);
    t1 = t_us;
    console_send(SE_N, ">EU:82:C#");    /* ... withdrawn within Trampdown */
    run_ms(8000);
    t_zero = wire_signal_time("SeAvailableCurrentL1", 0, t0);
    t_back = 0;
    {
        unsigned long n = vb_frame_count(0), i;
        for (i = 0; i < n && !t_back; i++) {
            const vb_frame_t *f = vb_frame(0, i);
            if (f->id == 2 && f->nbytes && frame_start_us(f) > t1 && f->bytes[2] != 0) t_back = frame_start_us(f);
        }
    }
    t_deny = wire_signal_time("SeStatusOp", 0, t0);
    t_k = when('K', 0, t0);
    INFO("stop withdrawn after 3 s: SeAvailableCurrentL1 = 0 after %.1f ms, back above 0 %.1f ms after the withdrawal; Deny_V %s, contactor %s, load %.1f A at the end",
         DT_MS(t_zero, t0), DT_MS(t_back, t1), t_deny ? "written" : "never written", t_k ? "opened" : "stayed closed", pl.load_a[0]);
    CHECK(t_zero != 0 && t_zero < t1, "9.7.5.1: the SE did not write SeAvailableCurrentX = 0 after the stop");
    CHECK(t_deny == 0, "9.7.5.4: the SE wrote SeStatusOp = Deny_V although it became ready again within Trampdown");
    CHECK(t_k == 0, "9.7.5.4: the SE opened the contactor although it became ready again within Trampdown");
    CHECK(t_back != 0 && t_back <= t1 + MS(1000), "9.7.5.4: the SE did not write its available currents again within 1 s of becoming ready");
    CHECK(pl.load_a[0] > 1.0, "the load did not come back (%.1f A)", pl.load_a[0]);
}

/* the exceptional stop of 9.7.5 ("at any load current"): the layer's error and residual-current causes open the contactor at once */
/* REQ: J3068 9.7.5 */
static void sc_se_fault_stop(void) {
    unsigned long t0, t_k, t_deny;
    bench_start(200);
    charge_with_load(30.0, 20.0);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(4000);
    t0 = t_us;
    console_send(SE_N, ">EU:84:S#");    /* a residual-current trip */
    run_ms(5000);
    t_k = when('K', 0, t0);
    t_deny = wire_signal_time("SeStatusOp", 0, t0);
    INFO("residual-current stop: contactor open after %.1f ms (%.1f A flowing), SeStatusOp = Deny_V on the wire after %.1f ms", DT_MS(t_k, t0), pl.load_at_contactor_open, DT_MS(t_deny, t0));
    CHECK(t_k != 0 && t_k <= t0 + MS(500), "9.7.5: a residual-current stop did not open the contactor at once (the exceptional case needs no ramp-down)");
    CHECK(t_deny != 0, "9.7.5: the SE interrupted the supply without writing SeStatusOp = Deny_V");
}

/* REQ: J3068 9.7.4.1 */
static void sc_ev_ramp_down(void) {
    unsigned long t0, t_s2;
    bench_start(200);
    charge_with_load(30.0, 20.0);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(4000);
    t0 = t_us;
    console_send(EV_N, ">EU:82:S#");    /* the EV is asked to stop charging: an ordinary stop */
    run_ms(6000);
    t_s2 = pl.s2_open_us >= t0 ? pl.s2_open_us : 0;
    INFO("the EV stops: S2 opened after %.1f ms with %.1f A flowing; EvStatusOp = Deny_V on the wire after %.1f ms", DT_MS(t_s2, t0), pl.load_at_s2_open, DT_MS(wire_signal_time("EvStatusOp", 0, t0), t0));
    CHECK(t_s2 != 0, "the EV never opened S2");
    CHECK(pl.ev_limit_at_s2_open <= 1, "9.7.4.1: when the EV opened S2 its layer still allowed its application %d A (it should have brought the load current to 1 A first)", pl.ev_limit_at_s2_open);
    CHECK(pl.load_at_s2_open <= 1.0, "9.7.4.1: the EV opened S2 with %.1f A flowing; S2 opened %.1f ms after the stop request (a charger that follows the layer's limit at 20 A/s)", pl.load_at_s2_open, DT_MS(t_s2, t0));
    /* the interruption may also come from the SE's side, when it reads the EV's Deny_V (9.7.4.2): it too must not cut the load (9.7.4.1 asks the EV to reduce it first) */
    if (pl.contactor_open_us >= t0)
        CHECK(pl.load_at_contactor_open <= 1.0, "9.7.4.1: the supply was interrupted (the contactor opened %.1f ms after the EV's stop request) with %.1f A flowing", DT_MS(pl.contactor_open_us, t0), pl.load_at_contactor_open);
}

/* 9.8.2: the user ends the session while the supply is on. The EV is told on its console with the code the layer has for it (an unlock request); 9.8.2.1 has it command the
   interruption as in 9.7.4 (load to 1 A, EvStatusOp = Deny_V, S2 open), the SE opens the contactor within TSEopen (9.7.4.2), and then the connector comes out: nothing may
   be supplied afterwards. The bench has no inlet lock (9.8.1.1's unlock is not exercised) and no immobiliser (9.8.1.2). */
/* REQ: J3068 9.8.2.1, J3068 9.7.4.2 */
static void sc_session_end_by_user(void) {
    unsigned long t0, t_deny, t_s2, t_k, t_out, t_see, t_k_after;
    bench_start(200);
    charge_with_load(30.0, 20.0);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(4000);
    t0 = t_us;
    console_send(EV_N, ">EU:85:S#");    /* the user asks to end the session (the layer's "unlock request" reason) */
    run_ms(7000);                        /* 5 s for the load, then Deny_V and S2 */
    t_deny = wire_signal_time("EvStatusOp", 0, t0);
    t_s2 = pl.s2_open_us >= t0 ? pl.s2_open_us : 0;
    t_k = pl.contactor_open_us >= t0 ? pl.contactor_open_us : 0;
    INFO("session end requested at the EV: EvStatusOp = Deny_V on the wire after %.1f ms, S2 open after %.1f ms (%.1f A flowing, the layer's limit %d A), contactor open after %.1f ms",
         DT_MS(t_deny, t0), DT_MS(t_s2, t0), pl.load_at_s2_open, pl.ev_limit_at_s2_open, DT_MS(t_k, t0));
    CHECK(t_deny != 0, "9.8.2.1 (9.7.4): the EV ended the session without writing EvStatusOp = Deny_V");
    CHECK(t_s2 != 0, "9.8.2.1 (9.7.4): the EV never opened S2");
    t_see = t_deny && (!t_s2 || t_deny < t_s2) ? t_deny : t_s2;
    CHECK(t_k != 0 && t_see && t_k <= t_see + MS(3000), "9.7.4.2: the contactor did not open within TSEopen (3 s) of the EV's Deny_V or S2 opening");
    /* the connector comes out */
    t_out = t_us;
    pl.cp_open = 1;
    run_ms(8000);
    t_k_after = when('K', 1, t_out);
    CHECK(t_k_after == 0, "the contactor closed again %.1f ms after the connector came out", DT_MS(t_k_after, t_out));
    CHECK(load_max() == 0.0, "current flows after the session ended (%.1f A)", load_max());
}

/* ---- 10.6: a watchdog reset of one node while the other runs. Only in the --ram-sections build: the node's RAM is cleared (its start-up clears RAM and copies nothing down),
   its outputs go to their reset levels (hal_host_reset), and its reset entry runs again (lincp_init); the bus model's driver for its interface is set up again by that init. */
static unsigned long watchdog_reset(unsigned n) {
    unsigned long cleared = nodes[n]->ram_clear();
    nodes[n]->reset();
    nodes[n]->hal->prox_sample[0] = n == SE_N ? 0xF0 : 0x66;
    nodes[n]->hal->pilot_sample[0] = adc_code(12.0);
    nodes[n]->init();
    nodes[n]->reset_cause(LINCP_RESET_SYSTEM);   /* what the port reads from the part: not a power-on reset */
    return cleared;
}
/* the first time at or after `after_us` (and before `before_us`, 0: no limit) that an SeInfoList response carries `code` in one of its entries; 0 if none */
static unsigned long se_info_code_time(unsigned code, unsigned long after_us, unsigned long before_us) {
    unsigned long n = vb_frame_count(0), i;
    unsigned k;
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (f->id != 11 || !f->nbytes || frame_start_us(f) < after_us || (before_us && frame_start_us(f) >= before_us)) continue;
        for (k = 1; k <= 6; k++) { char name[24]; snprintf(name, sizeof name, "SeInfoEntry%u", k); if (sig(f, name) == code) return frame_start_us(f); }
    }
    return 0;
}
/* the first response of `frame` that starts at or after `after_us` */
static const vb_frame_t *first_response_after(unsigned frame, unsigned long after_us) {
    unsigned long n = vb_frame_count(0), i;
    for (i = 0; i < n; i++) { const vb_frame_t *f = vb_frame(0, i); if (f->id == frame && f->nbytes && frame_start_us(f) >= after_us) return f; }
    return NULL;
}

/* REQ: J3068 10.6.1.1, J3068 10.6.1.2, J3068 11.1 */
static void sc_watchdog_reset_se(void) {
    unsigned long t0, cleared, t_hdr = 0, t_back, n, i;
    const vb_frame_t *f0, *f1;
    bench_start(200);
    charge_with_load(30.0, 20.0);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(3000);
    t0 = t_us;
    cleared = watchdog_reset(SE_N);
    CHECK(cleared > 0, "this build cannot clear a node's RAM (build it with tools/build_pair.py --ram-sections)");
    if (!cleared) return;
    run_ms(15000);
    n = vb_frame_count(0);
    for (i = 0; i < n && !t_hdr; i++) { const vb_frame_t *f = vb_frame(0, i); if (f->id == 0 && frame_start_us(f) >= t0) t_hdr = frame_start_us(f); }
    f0 = first_response_after(0, t0);     /* SeVersionList: the SE's own signals after its restart */
    t_back = when('K', 1, t0);
    INFO("SE watchdog reset (%lu bytes of RAM cleared): contactor open at the reset, schedule Ver (SeVersionList header) %.1f ms after it, charging again after %.1f ms", cleared, DT_MS(t_hdr, t0), DT_MS(t_back, t0));
    CHECK(t_hdr != 0 && t_hdr <= t0 + MS(500), "10.6.1.1 (9.4.1.2): the SE did not begin schedule Ver within TSEstart (0.5 s) of its reset");
    if (f0) CHECK(sig(f0, "SeStatusVer") == 0 && sig(f0, "SeStatusInit") == 0 && sig(f0, "SeStatusOp") == 0 && sig(f0, "SeSelectedVersion") == 0xFF,
                  "10.6.1.1 (9.4.1.2): the SE's first SeVersionList after its reset does not carry the start values (SeStatusVer/Init/Op %u/%u/%u, SeSelectedVersion %02X)",
                  sig(f0, "SeStatusVer"), sig(f0, "SeStatusInit"), sig(f0, "SeStatusOp"), sig(f0, "SeSelectedVersion"));
    /* the new selection, as this project reads 9.5.2.1/9.5.2.3 (2026-11-25): the SE may accept EvStatusVer = Complete with a valid EvSelectedVersion; it need not first read
       EvStatusVer = Incomplete (an EV following 9.5.3.2 may never show it; the literal wait is an erratum). What is judged: the SE writes SeStatusVer = Complete only after an
       EvVersionList of the new selection that carries either the EV's start values or its choice with Complete. Whether the EV's Init/Op statuses of the old session matter is
       not judged: an SE restart during Ver looks to the EV like a plug-in (only an info code tells them apart). */
    f1 = NULL;
    {
        unsigned long t_ev_ready = 0, t_se_complete = 0;
        for (i = 0; i < n && t_hdr; i++) {
            const vb_frame_t *f = vb_frame(0, i);
            if (!f->nbytes || frame_start_us(f) < t_hdr) continue;
            if (f->id == 1 && !f1) f1 = f;
            if (f->id == 1 && !t_ev_ready && (sig(f, "EvStatusVer") == 0 || (sig(f, "EvStatusVer") == 1 && sig(f, "EvSelectedVersion") != 0xFFU))) t_ev_ready = frame_start_us(f);
            if (f->id == 0 && !t_se_complete && sig(f, "SeStatusVer") == 1) t_se_complete = frame_start_us(f);
        }
        INFO("after the SE's restart: the EV's first EvVersionList of the new selection after %.1f ms (statuses %u/%u/%u), SeStatusVer = Complete after %.1f ms", DT_MS(t_ev_ready, t0),
             f1 ? sig(f1, "EvStatusVer") : 9U, f1 ? sig(f1, "EvStatusInit") : 9U, f1 ? sig(f1, "EvStatusOp") : 9U, DT_MS(t_se_complete, t0));
        CHECK(!t_se_complete || (t_ev_ready && t_ev_ready < t_se_complete), "9.5.2.3 (10.6.1.2): the SE wrote SeStatusVer = Complete before it read the EV's choice in the new selection");
    }
    CHECK(f0 && f1, "no SeVersionList/EvVersionList response after the reset");
    CHECK(t_back != 0, "the session did not establish again within 15 s of the SE's reset");
    {   /* the reset is reported to the EV in the restarted sequence (Table 16, 0x15; 11.1: values with an asterisk may be sent during schedule Ver after they occurred
           within the connection session). The layer clears its restart codes when Init begins, but only after one SeInfoList has carried them (a quick restart can end
           schedule Ver before a list slot): so the code appears in Ver or just after it, and then stops */
        unsigned long t_init = when('P', 5, t0), t_code = se_info_code_time(ORACLE_SE_INFO_MCU_RESET_RESTART, t0, 0), t_before = se_info_code_time(ORACLE_SE_INFO_MCU_RESET_RESTART, 0, t0);
        unsigned long t_last = 0, i2, n2 = vb_frame_count(0);
        unsigned k2;
        for (i2 = 0; i2 < n2; i2++) {
            const vb_frame_t *f = vb_frame(0, i2);
            if (f->id != 11 || !f->nbytes || frame_start_us(f) < t0) continue;
            for (k2 = 1; k2 <= 6; k2++) { char name[24]; snprintf(name, sizeof name, "SeInfoEntry%u", k2); if (sig(f, name) == ORACLE_SE_INFO_MCU_RESET_RESTART) t_last = frame_start_us(f); }
        }
        INFO("SeInfoEntry 0x15 (MCU reset restart) in SeInfoList from %.1f ms to %.1f ms after the reset; Init began at %.1f ms", DT_MS(t_code, t0), DT_MS(t_last, t0), DT_MS(t_init, t0));
        CHECK(t_code != 0, "the SE did not report its MCU reset (SeInfoEntry 0x15) after the restart");
        CHECK(!t_code || !t_init || t_code <= t_init + MS(1000), "the SE reported its MCU reset only %.1f ms after Init began", DT_MS(t_code, t_init));
        CHECK(!t_last || !t_init || t_last <= (t_init > t_code ? t_init : t_code) + MS(1000), "the SE still reported its MCU reset %.1f ms after the restarted sequence reached Init", DT_MS(t_last, t_init));
        CHECK(t_before == 0, "SeInfoEntry 0x15 was on the wire before the SE was reset");
    }
}

/* REQ: J3068 11.1 */
static void sc_watchdog_reset_se_nothing_connected(void) {
    /* the SE is reset while nothing is connected (CP level 12): the next EV's session is a new connection session, so the reset is not reported to it */
    unsigned long t0, t_plug, cleared, t_back;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(2000);
    pl.cp_open = 1;            /* the connector comes out */
    run_ms(3000);
    t0 = t_us;
    cleared = watchdog_reset(SE_N);
    CHECK(cleared > 0, "this build cannot clear a node's RAM (build it with tools/build_pair.py --ram-sections)");
    if (!cleared) return;
    run_ms(3000);              /* the SE measures CP level 12 */
    t_plug = t_us;
    pl.cp_open = 0;            /* a connector goes in */
    run_ms(15000);
    t_back = when('K', 1, t_plug);
    INFO("SE reset with nothing connected; after the next plug-in, charging after %.1f ms; SeInfoEntry 0x15 in SeInfoList after %.1f ms", DT_MS(t_back, t_plug),
         DT_MS(se_info_code_time(ORACLE_SE_INFO_MCU_RESET_RESTART, t0, 0), t0));
    CHECK(t_back != 0, "no charging within 15 s of the plug-in after the SE's reset");
    CHECK(se_info_code_time(ORACLE_SE_INFO_MCU_RESET_RESTART, t0, 0) == 0, "the SE reported its MCU reset (SeInfoEntry 0x15) to a connection session that began after it");
}

/* REQ: J3068 10.6.2.1, J3068 10.6.2.2 */
static void sc_watchdog_reset_ev(void) {
    unsigned long t0, cleared, t_k, t_back;
    const vb_frame_t *f1;
    bench_start(200);
    charge_with_load(30.0, 20.0);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(3000);
    t0 = t_us;
    cleared = watchdog_reset(EV_N);
    CHECK(cleared > 0, "this build cannot clear a node's RAM (build it with tools/build_pair.py --ram-sections)");
    if (!cleared) return;
    run_ms(15000);
    t_k = when('K', 0, t0);
    t_back = when('K', 1, t0);
    f1 = first_response_after(1, t0);    /* the EV's first EvVersionList after its restart */
    INFO("EV watchdog reset (%lu bytes of RAM cleared): its outputs at reset levels (S2 open), the contactor open after %.1f ms, charging again after %.1f ms", cleared, DT_MS(t_k, t0), DT_MS(t_back, t0));
    CHECK(t_k != 0 && t_k <= t0 + MS(3000), "the SE did not open the contactor within TSEopen (3 s) of the EV's reset (its S2 opened)");
    if (f1) CHECK(sig(f1, "EvStatusVer") == 0 && sig(f1, "EvStatusInit") == 0 && sig(f1, "EvStatusOp") == 0 && sig(f1, "EvSelectedVersion") == 0xFF,
                  "10.6.2.1 (9.4.1.3): the EV's first EvVersionList after its reset does not carry the start values (EvStatusVer/Init/Op %u/%u/%u, EvSelectedVersion %02X)",
                  sig(f1, "EvStatusVer"), sig(f1, "EvStatusInit"), sig(f1, "EvStatusOp"), sig(f1, "EvSelectedVersion"));
    CHECK(f1 != NULL, "the EV never answered EvVersionList after its reset");
    CHECK(t_back != 0, "10.6.2.2: the session did not establish again within 15 s of the EV's reset");
}

/* REQ: J3068 9.7.5 */
static void sc_se_stops(void) {
    unsigned long t0, t_zero, t_deny, t_s2_open, t_k_open;
    const vb_frame_t *f;
    unsigned long n, i;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    t0 = t_us;
    console_send(SE_N, ">EU:82:S#");   /* the SE stops wanting to supply */
    run_ms(14000);
    t_zero = 0;
    n = vb_frame_count(0);
    for (i = 0; i < n && !t_zero; i++) {
        f = vb_frame(0, i);
        if (f->id == 2 && f->nbytes && frame_start_us(f) > t0 && f->bytes[2] == 0 && f->bytes[3] == 0 && f->bytes[4] == 0 && f->bytes[5] == 0) t_zero = frame_start_us(f);
    }
    t_deny = wire_signal_time("SeStatusOp", 0, t0);
    t_s2_open = when('S', 'B', t0);
    t_k_open = when('K', 0, t0);
    INFO("after the SE stopped: all SeAvailableCurrentX = 0 on the wire %.1f ms, SeStatusOp Deny_V %.1f ms, S2 open %.1f ms, contactor open %.1f ms",
         DT_MS(t_zero, t0), DT_MS(t_deny, t0), DT_MS(t_s2_open, t0), DT_MS(t_k_open, t0));
    CHECK(t_k_open != 0, "the SE never opened the contactor");
    CHECK(t_deny != 0, "the SE interrupted the supply without writing SeStatusOp = Deny_V (9.7.5)");
}

/* REQ: J3068 9.7.5.2, J3068 9.7.5.3 */
static void sc_ev_follows_deny_v(void) {
    /* built with a layer whose SE writes SeStatusOp = Deny_V three seconds after it starts (tests/test_pair_bench.py, the variant "se_signals_deny_v"): the standard's
       rule for the EV that reads it, and for the SE that sees S2 open */
    unsigned long t_deny, t_s2_open, t_k_open;
    bench_start(200);
    run_ms(12000);
    t_deny = wire_signal_time("SeStatusOp", 0, 4000000UL);
    t_s2_open = when('S', 'B', 4000000UL);
    t_k_open = when('K', 0, 4000000UL);
    INFO("SeStatusOp Deny_V on the wire %.3f s, S2 open %.3f s, contactor open %.3f s", t_deny / 1e6, t_s2_open / 1e6, t_k_open / 1e6);
    CHECK(t_deny != 0, "the SE did not write SeStatusOp = Deny_V (the variant is not what it should be)");
    CHECK(t_s2_open != 0, "the EV did not open S2 after reading SeStatusOp = Deny_V");
    CHECK(t_k_open != 0, "the contactor did not open");
    if (t_deny && t_s2_open) CHECK(t_s2_open <= t_deny + 3000000UL, "S2 opened %.3f s after SeStatusOp = Deny_V was on the wire, TEVopen is 3 s", (long)(t_s2_open - t_deny) / 1e6);
    if (t_s2_open && t_k_open) CHECK(t_k_open <= t_s2_open + 3000000UL, "the contactor opened %.3f s after S2, TSEopen is 3 s", (long)(t_k_open - t_s2_open) / 1e6);
}

/* REQ: J3068 9.7.2.6 */
static void sc_cp_glitch_is_ignored(void) {
    unsigned long t0;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    t0 = t_us;
    pl.force_on = 1; pl.force_volts = 9.0;       /* the pilot reads CP level 9 for 0.8 s although S2 is closed */
    run_ms(800);
    pl.force_on = 0;
    run_ms(3000);
    CHECK(when('K', 0, t0) == 0, "the SE opened the contactor %.1f ms after a CP level 9 glitch of 0.8 s (Tglitch is up to 1 s)", (when('K', 0, t0) - t0) / 1e3);
}

/* REQ: J3068 9.7.4.2 */
static void sc_cp_level_9_stays(void) {
    unsigned long t0, t_open;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    t0 = t_us;
    pl.force_on = 1; pl.force_volts = 9.0;       /* CP level 9 and it stays */
    run_ms(8000);
    t_open = when('K', 0, t0);
    CHECK(t_open != 0, "the SE did not open the contactor with CP level 9 for 8 s");
    if (t_open) {
        INFO("contactor opened %.1f ms after CP level 9 appeared", (t_open - t0) / 1e3);
        CHECK(t_open - t0 <= 4000000UL, "contactor opened %.3f s after CP level 9 appeared: Tglitch (1 s) and TSEopen (3 s) allow 4 s", (t_open - t0) / 1e6);
    }
}

/* the period after which a run of frame identifiers repeats, in us (0 if it does not repeat within `max_k` frames): the smallest k with seq[i] == seq[i+k] over frames
   [first, last), and the time from frame `first` to frame `first + k` */
static unsigned long wire_period_us(unsigned long first, unsigned long last, unsigned *frames_in_cycle) {
    unsigned long k, i;
    for (k = 1; k <= 64 && first + 2 * k <= last; k++) {
        int same = 1;
        for (i = first; i + k < last && same; i++) if (vb_frame(0, i)->id != vb_frame(0, i + k)->id) same = 0;
        if (same) { *frames_in_cycle = (unsigned)k; return frame_start_us(vb_frame(0, first + k)) - frame_start_us(vb_frame(0, first)); }
    }
    return 0;
}

/* the fewest frames of one id in any window of one second that starts at one of its frames and lies inside [from, to) */
static unsigned fewest_per_second(unsigned id, unsigned long from_us, unsigned long to_us) {
    unsigned long n = vb_frame_count(0), i, j;
    unsigned fewest = 0xFFFFU;
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        unsigned count = 0;
        if (f->id != id || frame_start_us(f) < from_us || frame_start_us(f) + 1000000UL > to_us) continue;
        for (j = i; j < n; j++) { const vb_frame_t *g = vb_frame(0, j); if (frame_start_us(g) >= frame_start_us(f) + 1000000UL) break; if (g->id == id) count++; }
        if (count < fewest) fewest = count;
    }
    return fewest;
}

static unsigned long longest_gap_us(unsigned id, unsigned long from_us, unsigned long to_us) {
    unsigned long n = vb_frame_count(0), i, prev = 0, best = 0;
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (f->id != id || frame_start_us(f) < from_us || frame_start_us(f) >= to_us) continue;
        if (prev && frame_start_us(f) - prev > best) best = frame_start_us(f) - prev;
        prev = frame_start_us(f);
    }
    return best;
}

/* is `period_us` a whole number of periods of the mains (50 Hz: 20 ms; 60 Hz: 16.667 ms)? within 0.3 ms: the bus's time base is 1 ms */
static int mains_multiple(unsigned long period_us) {
    double p = period_us / 1e3, m50 = p / 20.0, m60 = p / (100.0 / 6.0);
    double d50 = (m50 - (long)(m50 + 0.5)) * 20.0, d60 = (m60 - (long)(m60 + 0.5)) * (100.0 / 6.0);
    return (d50 > -0.3 && d50 < 0.3) || (d60 > -0.3 && d60 < 0.3);
}

/* REQ: J3068 8.5.1.2, J3068 8.5.1.3, J3068/2 6.3.1.1 */
static void sc_schedule_repetition(void) {
    unsigned long t_op, end, n, first_op, p_op, p_ver;
    unsigned cyc_op = 0, cyc_ver = 0;
    bench_start(200);
    /* the EV stays silent for its first 500 ms, so that the SE's Ver schedule runs several cycles whatever the EV's speed (an EV that writes its choice and Complete
       at once lets the selection end within one cycle, which leaves no repetition to measure) */
    vb_set_mute(1, 1);
    run_ms(700);
    vb_set_mute(1, 0);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    {   /* J3068 9.5.2.3 with 10.2.1.2: a start delayed this way is no reason for a restart. The EV may first read the SE's selection in SeStatus (no
           SeVersionList carried it): the version it chose itself, not a change of version */
        unsigned long t_charge = t_us, t_rv = when('P', 3, 0), t_rs = t_rv ? when('P', 2, t_rv + 1) : 0;
        CHECK(t_rs == 0 || t_rs > t_charge, "the control sequence restarted %.1f ms after it began, in a start delayed by a silent EV", (t_rs - t_rv) / 1e3);
    }
    run_ms(12000);
    end = t_us;
    t_op = when('P', 7, 0) + 6000000UL;   /* well into Op, after the identification pages have been going for a while */
    n = vb_frame_count(0);
    /* Op: the cycle of the steady state */
    for (first_op = 0; first_op < n && frame_start_us(vb_frame(0, first_op)) < t_op; first_op++) { }
    p_op = wire_period_us(first_op, n - 1, &cyc_op);   /* not the last frame: the run may end in the middle of it */
    INFO("Op schedule repeats every %.1f ms (%u frames)", p_op / 1e3, cyc_op);
    CHECK(p_op != 0, "the Op schedule's frame sequence does not repeat");
    if (p_op) CHECK(!mains_multiple(p_op), "the Op schedule's period %.1f ms is a whole number of mains periods (8.5.1.2)", p_op / 1e3);
    /* Ver: the cycle at the start */
    p_ver = wire_period_us(0, 8, &cyc_ver);
    INFO("Ver schedule repeats every %.1f ms (%u frames)", p_ver / 1e3, cyc_ver);
    CHECK(p_ver != 0, "the Ver schedule's frame sequence does not repeat");
    if (p_ver) CHECK(!mains_multiple(p_ver), "the Ver schedule's period %.1f ms is a whole number of mains periods (8.5.1.2)", p_ver / 1e3);
    {
        unsigned s2 = fewest_per_second(2, t_op, end), s3 = fewest_per_second(3, t_op, end);
        unsigned s21 = fewest_per_second(21, t_op, end), s22 = fewest_per_second(22, t_op, end), s25 = fewest_per_second(25, t_op, end);
        INFO("fewest frames in any second: SeStatus %u, EvStatus %u, EvModeCtrl %u, SeModeCtrl %u, SeTargets1 %u; longest gaps (ms): %.0f %.0f %.0f %.0f %.0f", s2, s3, s21, s22, s25,
             longest_gap_us(2, t_op, end) / 1e3, longest_gap_us(3, t_op, end) / 1e3, longest_gap_us(21, t_op, end) / 1e3, longest_gap_us(22, t_op, end) / 1e3, longest_gap_us(25, t_op, end) / 1e3);
        CHECK(s2 >= 9U, "SeStatus came %u times in a second, at least nine are required (8.5.1.3)", s2);
        CHECK(s3 >= 9U, "EvStatus came %u times in a second, at least nine are required (8.5.1.3)", s3);
        CHECK(s21 >= 4U, "EvModeCtrl came %u times in a second, at least four are required (J3068/2 6.3.1.1)", s21);
        CHECK(s22 >= 4U, "SeModeCtrl came %u times in a second, at least four are required (J3068/2 6.3.1.1)", s22);
        CHECK(s25 >= 4U, "SeTargets1 came %u times in a second, at least four are required (J3068/2 6.3.1.1)", s25);
    }
}

/* ---- the paged identification frames (J3068/1 clause 7): EvID (15) and SeID (16) ---------------------------------------------------------- */

/* CRC-32/ISO-HDLC (reflected, polynomial 0xEDB88320, initial value and final xor 0xFFFFFFFF), the one the standard names for EvCrc32 and SeCrc32 (J3068/1 6.1.9) */
static uint32_t crc32_hdlc(const uint8_t *p, unsigned n) {
    uint32_t crc = 0xFFFFFFFFUL;
    unsigned i, b;
    for (i = 0; i < n; i++) {
        crc ^= p[i];
        for (b = 0; b < 8; b++) crc = (crc & 1UL) ? (crc >> 1) ^ 0xEDB88320UL : (crc >> 1);
    }
    return crc ^ 0xFFFFFFFFUL;
}

typedef struct {
    unsigned cycles, id_cycles, control_pages;
    unsigned bad_order, bad_page_number, bad_first, bad_last, bad_count_pages, bad_count_with_control, bad_status_order, skipped_complete, bad_change, bad_persist, bad_crc_absent;
    unsigned bad_data_before_peer_complete;
    int final_status;
    unsigned long data_from_us;
} id_audit_t;

/* walk the frames of one id and judge them against 7.2.2.x, 7.2.3.x and 7.2.4.2; `peer_status_at` gives the peer's status at a time (for 7.2.3.2) */
static void audit_id_stream(unsigned frame_id, unsigned last_id_page, unsigned data_lo, unsigned data_hi, id_audit_t *a, int (*peer_status_at)(unsigned long t_us)) {
    unsigned long n = vb_frame_count(0), i;
    int status = -1, last_page = -1, in_cycle = 0, prev_status = -1;
    unsigned cycle_pages[256], ncycle = 0, first = 0, last = 0, num = 0, crc_status = 0;
    unsigned seen_data_pages[256];
    uint8_t id_content[256][8];
    unsigned id_have[256];
    memset(a, 0, sizeof *a);
    memset(seen_data_pages, 0, sizeof seen_data_pages);
    memset(id_have, 0, sizeof id_have);
    a->final_status = -1;
    for (i = 0; i <= n; i++) {
        const vb_frame_t *f = i < n ? vb_frame(0, i) : NULL;
        int is_control, end_of_cycle;
        if (f && (f->id != frame_id || !f->nbytes)) continue;
        if (!f) break;                          /* the last cycle of the log may be cut short by the end of the run: it is not judged */
        is_control = f->bytes[0] == 0;
        end_of_cycle = is_control;
        /* a complete cycle (closed by the next control page) is judged against its control page, unless the next control page changes the stage: 7.2.3.2 lets a device
           start the data stage with its control page at once, which cuts the cycle in progress short */
        if (end_of_cycle && in_cycle && ncycle > 0) {
            unsigned k, count = 0, lastp = 0;
            int data_stage = (status == 3);
            for (k = 0; k < ncycle; k++) if (cycle_pages[k] != 251U) { count++; lastp = cycle_pages[k]; }
            if (f->bytes[1] != (unsigned)status && lastp != last) goto next_cycle;   /* cut short by the start of the next stage */
            a->cycles++;
            if (!data_stage) a->id_cycles++;
            if (!data_stage) {
                if (cycle_pages[0] != first) a->bad_first++;
                if (lastp != last) a->bad_last++;
                if (count != num) a->bad_count_pages++;
                if (count + 1U != num) a->bad_count_with_control++;
            }
            for (k = 0; k < ncycle; k++) {
                unsigned pg = cycle_pages[k];
                int ok = data_stage ? ((pg >= data_lo && pg <= data_hi) || pg == 251U) : ((pg >= 1U && pg <= last_id_page) || pg == 251U);
                if (!ok) a->bad_page_number++;
                if (pg == 251U && ((crc_status >> 4) & 1U) == 0U) a->bad_crc_absent++;
            }
            if (data_stage) {   /* 7.2.4.2: a page once sent in the data stage is sent in every later cycle */
                unsigned seen_now[256];
                memset(seen_now, 0, sizeof seen_now);
                for (k = 0; k < ncycle; k++) seen_now[cycle_pages[k]] = 1;
                for (k = data_lo; k <= data_hi; k++) if (seen_data_pages[k] && !seen_now[k]) a->bad_persist++;
                for (k = 0; k < ncycle; k++) seen_data_pages[cycle_pages[k]] = 1;
            }
        }
    next_cycle:
        if (is_control) {
            status = f->bytes[1]; num = f->bytes[2]; first = f->bytes[3]; last = f->bytes[4]; crc_status = f->bytes[5];
            a->control_pages++;
            if (prev_status >= 0 && status < prev_status) a->bad_status_order++;
            if (status == 3 && prev_status != 2 && prev_status != 3) a->skipped_complete++;
            if (status == 3 && prev_status != 3) {
                a->data_from_us = frame_start_us(f);
                if (peer_status_at && peer_status_at(frame_start_us(f)) < 2) a->bad_data_before_peer_complete++;
            }
            prev_status = status; a->final_status = status;
            in_cycle = 1; ncycle = 0; last_page = 0;
            continue;
        }
        if (!in_cycle) continue;
        if ((int)f->bytes[0] <= last_page) a->bad_order++;
        last_page = f->bytes[0];
        if (ncycle < 256) cycle_pages[ncycle++] = f->bytes[0];
        if (status != 3 && f->bytes[0] >= 1U && f->bytes[0] <= 250U) {   /* 7.2.2.5: ID page data does not change once ID_INCOMPLETE */
            unsigned pg = f->bytes[0];
            if (id_have[pg] && memcmp(id_content[pg], f->bytes + 1, 7) != 0 && status >= 1) a->bad_change++;
            memcpy(id_content[pg], f->bytes + 1, 7); id_have[pg] = 1;
        }
    }
}

static unsigned long g_ev_status_t[512], g_se_status_t[512];
static int g_ev_status_v[512], g_se_status_v[512];
static unsigned g_ev_status_n, g_se_status_n;
static int status_at(const unsigned long *t, const int *v, unsigned n, unsigned long when_us) {
    unsigned i; int s = -1;
    for (i = 0; i < n && t[i] <= when_us; i++) s = v[i];
    return s;
}
static int ev_status_at(unsigned long t) { return status_at(g_ev_status_t, g_ev_status_v, g_ev_status_n, t); }
static int se_status_at(unsigned long t) { return status_at(g_se_status_t, g_se_status_v, g_se_status_n, t); }
static void collect_statuses(unsigned frame_id, unsigned long *t, int *v, unsigned *n) {
    unsigned long cnt = vb_frame_count(0), i;
    *n = 0;
    for (i = 0; i < cnt && *n < 512; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (f->id == frame_id && f->nbytes && f->bytes[0] == 0) { t[*n] = frame_start_us(f); v[*n] = f->bytes[1]; (*n)++; }
    }
}

/* REQ: J3068/1 7.2.2.4, J3068/1 7.2.2.5, J3068/1 7.2.2.6, J3068/1 7.2.3.1, J3068/1 7.2.3.2, J3068/1 7.2.4.2 */
static void sc_id_protocol(void) {
    static const uint8_t example[16] = { 0x68, 0x58, 0x1B, 0xD0, 0x84, 0xFA, 0xAF, 0xFF, 0x69, 0x48, 0x71, 0x12, 0x7A, 0xAF, 0xFF, 0xFF };
    id_audit_t ev, se;
    CHECK(crc32_hdlc(example, 16) == 0x74BC80FDUL, "the CRC-32/ISO-HDLC routine of this bench gives %08lX on the standard's example, the standard says 74BC80FD", (unsigned long)crc32_hdlc(example, 16));
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(14000);
    collect_statuses(15, g_ev_status_t, g_ev_status_v, &g_ev_status_n);
    collect_statuses(16, g_se_status_t, g_se_status_v, &g_se_status_n);
    audit_id_stream(15, 38, 97, 110, &ev, se_status_at);
    audit_id_stream(16, 47, 97, 110, &se, ev_status_at);
    INFO("EvID: %u cycles, final status %d, data stage from %.3f s; SeID: %u cycles, final status %d, data stage from %.3f s", ev.cycles, ev.final_status, ev.data_from_us / 1e6,
         se.cycles, se.final_status, se.data_from_us / 1e6);
    CHECK(ev.cycles > 3 && se.cycles > 3, "too few complete cycles (EV %u, SE %u)", ev.cycles, se.cycles);
    CHECK(ev.final_status == 3 && se.final_status == 3, "the exchange did not reach the data stage (EV %d, SE %d)", ev.final_status, se.final_status);
    CHECK(ev.bad_order + se.bad_order == 0, "pages out of order within a cycle (EV %u, SE %u)", ev.bad_order, se.bad_order);
    CHECK(ev.bad_page_number + se.bad_page_number == 0, "pages outside the stage's range (EV %u, SE %u)", ev.bad_page_number, se.bad_page_number);
    CHECK(ev.bad_first + se.bad_first == 0, "FirstIDPage is not the first page sent (EV %u, SE %u cycles)", ev.bad_first, se.bad_first);
    CHECK(ev.bad_last + se.bad_last == 0, "LastIDPage is not the last page sent (EV %u, SE %u cycles)", ev.bad_last, se.bad_last);
    INFO("of the complete ID cycles (EV %u, SE %u) NumIDPages equals the pages after the control page in %u and %u, and that number plus one in %u and %u", ev.id_cycles, se.id_cycles,
         ev.id_cycles - ev.bad_count_pages, se.id_cycles - se.bad_count_pages, ev.id_cycles - ev.bad_count_with_control, se.id_cycles - se.bad_count_with_control);
    CHECK(ev.bad_count_pages + se.bad_count_pages == 0, "NumIDPages is not the number of ID pages that follow the control page (EV %u, SE %u cycles)", ev.bad_count_pages, se.bad_count_pages);
    CHECK(ev.bad_status_order + se.bad_status_order == 0, "the status went back (EV %u, SE %u)", ev.bad_status_order, se.bad_status_order);
    CHECK(ev.bad_change + se.bad_change == 0, "ID page data changed after ID_INCOMPLETE (EV %u, SE %u)", ev.bad_change, se.bad_change);
    CHECK(ev.bad_persist + se.bad_persist == 0, "a data page stopped being sent (EV %u, SE %u)", ev.bad_persist, se.bad_persist);
    CHECK(ev.bad_crc_absent + se.bad_crc_absent == 0, "a CRC page was sent although the control page says no CRC is transmitted (EV %u, SE %u)", ev.bad_crc_absent, se.bad_crc_absent);
    /* 7.2.3.2 (project decision, 2026-12-02): a device may go on to DATA in the pass in which it sets ID_COMPLETE when the other already shows ID_COMPLETE or DATA,
       so ID_COMPLETE need not be on the wire; reported, not judged. What is judged is the next check: nobody moves on before the other shows ID_COMPLETE or DATA. */
    INFO("ID_COMPLETE on the wire before DATA: EV %s, SE %s (both allowed)", ev.skipped_complete ? "skipped" : "sent", se.skipped_complete ? "skipped" : "sent");
    CHECK(ev.bad_data_before_peer_complete + se.bad_data_before_peer_complete == 0, "a device signalled DATA while the other had not yet signalled ID_COMPLETE (EV %u, SE %u)", ev.bad_data_before_peer_complete, se.bad_data_before_peer_complete);
}

/* where each identification string lies in the pages (J3068/1 Table 4 for the EV, Table 7 for the SE) and how wide the field is */
typedef struct { hal_identity_t id; unsigned frame, first_page, last_page, width; const char *what; const char *text; } id_field_t;
static const id_field_t ID_FIELDS[] = {
    { HAL_ID_EV_VIN, 15, 1, 3, 17, "EvVIN", "1EVVIN0123456789X" },
    { HAL_ID_EV_SERIAL, 15, 17, 22, 42, "EvSerialNum", "EV-SERIAL-FORTY-TWO-CHARACTERS-LONG-0123456789-AND-MORE" },
    { HAL_ID_EV_VEHICLE_NAME, 15, 26, 28, 21, "EvVehicleName", "EV-NAME" },
    { HAL_ID_EV_FIRMWARE, 15, 29, 32, 28, "EvFirmwareRevision", "EV-FW-9.8.7" },
    { HAL_ID_EV_MANUFACTURER, 15, 33, 38, 42, "EvManufacturer", "EV-MAKER" },
    { HAL_ID_SE_EVSE_ID, 16, 1, 6, 39, "SeEVSEID", "SE-EVSEID-0001" },
    { HAL_ID_SE_SECC_ID, 16, 7, 16, 70, "SeSECCID", "SE-SECCID-WITH-A-LONG-NAME-OF-SIXTY-NINE-CHARACTERS-0123456789-0123456789" },
    { HAL_ID_SE_SERIAL, 16, 17, 22, 42, "SeSerialNum", "SE-SERIAL-0001" },
    { HAL_ID_SE_FIRMWARE, 16, 23, 26, 28, "SeFirmwareRevision", "SE-FW-1.2.3" },
    { HAL_ID_SE_MANUFACTURER, 16, 27, 32, 42, "SeManufacturer", "SE-MAKER" },
    { HAL_ID_SE_PUBLIC_NAME, 16, 33, 38, 42, "SePublicName", "SE-PUBLIC-NAME" },
};

static void set_all_identity(void) {
    unsigned i;
    for (i = 0; i < sizeof ID_FIELDS / sizeof ID_FIELDS[0]; i++) {
        hal_host_t *h = ID_FIELDS[i].frame == 15 ? nodes[EV_N]->hal : nodes[SE_N]->hal;
        h->identity[ID_FIELDS[i].id] = ID_FIELDS[i].text;
    }
}

/* REQ: J3068/1 6.2.2, J3068/1 6.2.5 */
static void sc_id_content(void) {
    unsigned i, k, p;
    uint8_t page[2][256][7];
    unsigned have[2][256];
    unsigned long n, j;
    memset(page, 0, sizeof page); memset(have, 0, sizeof have);
    bench_start_with(200, set_all_identity);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(10000);
    n = vb_frame_count(0);
    for (j = 0; j < n; j++) {   /* the data the pages carried in the ID stage (it does not change in it, 7.2.2.5) */
        const vb_frame_t *f = vb_frame(0, j);
        unsigned who = f->id == 15 ? 0U : 1U;
        if ((f->id == 15 || f->id == 16) && f->nbytes && f->bytes[0] >= 1U && f->bytes[0] <= 47U) { memcpy(page[who][f->bytes[0]], f->bytes + 1, 7); have[who][f->bytes[0]] = 1; }
    }
    for (i = 0; i < sizeof ID_FIELDS / sizeof ID_FIELDS[0]; i++) {
        const id_field_t *fd = &ID_FIELDS[i];
        unsigned who = fd->frame == 15 ? 0U : 1U, got_len = 0, want_len = (unsigned)strlen(fd->text);
        char got[80];
        int all = 1;
        memset(got, 0, sizeof got);
        for (p = fd->first_page; p <= fd->last_page; p++) {
            if (!have[who][p]) { all = 0; continue; }
            for (k = 0; k < 7U; k++) {
                unsigned pos = (p - fd->first_page) * 7U + k;
                if (pos < fd->width) got[pos] = (char)page[who][p][k];
            }
        }
        if (want_len > fd->width) want_len = fd->width;
        for (got_len = 0; got_len < fd->width && got[got_len] != 0; got_len++) { }
        CHECK(all, "%s: a page of the field (%u to %u) was never sent", fd->what, fd->first_page, fd->last_page);
        CHECK(got_len == want_len && memcmp(got, fd->text, want_len) == 0, "%s: the pages carry \"%.*s\" (%u chars), the string was \"%.*s\" cut to the field's %u bytes", fd->what, (int)got_len, got, got_len,
              (int)want_len, fd->text, fd->width);
    }
}

/* The values of the data stage (the SunSpec-style data of J3068/1 and the status data of J3068/2 are not typed in oracle/ yet, so this scenario compares what a node's application wrote with what the peer's layer
   holds, field by field; whether the pages carry the values in the positions of the standard is not judged here). The layer receives a cycle's values into a buffer that is handed to the application only when
   it has seen the whole cycle. Each application writes a new pattern every 7 s; each peer must hold the pattern of the one before at the end of its 7 s. */
static void data_phase(unsigned seed, unsigned ms, unsigned *se_good_first_ms, unsigned *ev_good_first_ms, unsigned *se_good, unsigned *ev_good, char *se_bad, char *ev_bad, unsigned bad_size, unsigned *se_total, unsigned *ev_total) {
    unsigned t;
    *se_good_first_ms = *ev_good_first_ms = 0;
    for (t = 0; t < ms; t += 10U) {
        char b1[8], b2[8];
        unsigned t1 = 0, t2 = 0, g1, g2;
        nodes[SE_N]->data_tx(seed); nodes[EV_N]->data_tx(seed);
        run_ms(10);
        g1 = nodes[SE_N]->data_rx(seed, b1, sizeof b1, &t1);
        g2 = nodes[EV_N]->data_rx(seed, b2, sizeof b2, &t2);
        if (!*se_good_first_ms && g1 == t1) *se_good_first_ms = t + 10U;   /* the SE holds the EV's whole pattern */
        if (!*ev_good_first_ms && g2 == t2) *ev_good_first_ms = t + 10U;
    }
    *se_good = nodes[SE_N]->data_rx(seed, se_bad, bad_size, se_total);
    *ev_good = nodes[EV_N]->data_rx(seed, ev_bad, bad_size, ev_total);
}

static void sc_data_values(void) {
    unsigned seed;
    unsigned se_first, ev_first, se_good, ev_good, se_total = 0, ev_total = 0;
    char se_bad[600], ev_bad[600];
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(8000);                      /* the identification stage first */
    for (seed = 1; seed <= 3; seed++) {
        data_phase(seed, 12000, &se_first, &ev_first, &se_good, &ev_good, se_bad, ev_bad, sizeof se_bad, &se_total, &ev_total);
        INFO("pattern %u: the SE holds %u of the EV's %u values (first all of them after %u ms); the EV holds %u of the SE's %u values (first all of them after %u ms)", seed, se_good, se_total, se_first, ev_good, ev_total, ev_first);
        if (se_good != se_total) INFO("   SE got/wanted: %s", se_bad);
        if (ev_good != ev_total) INFO("   EV got/wanted: %s", ev_bad);
        CHECK(ev_good == ev_total, "pattern %u: the EV's layer holds only %u of the SE's %u data values after 12 s of the data stage", seed, ev_good, ev_total);
        CHECK(se_good == se_total, "pattern %u: the SE's layer holds only %u of the EV's %u data values after 12 s of the data stage", seed, se_good, se_total);
    }
}

/* The values the signals of the Protocol Version 252 frames 21 (EvModeCtrl), 22 (SeModeCtrl) and 25 (SeTargets1) take on the wire, against the value tables of J3068/2 6.1 as typed in oracle/j3068_layouts.py: every
   response of the frames in a charging session holds a value the table lists (or, for the two capability words, an "or" of the single-bit values), the reserved bits are ones, and the first response of each frame shows
   the start values the standard names for the publisher's own signals. */
static int value_listed(const char *name, unsigned long v, int *has_table) {
    unsigned i;
    int listed = 0;
    *has_table = 0;
    for (i = 0; i < ORACLE_VALUE_RANGE_COUNT; i++)
        if (strcmp(ORACLE_VALUE_RANGES[i].name, name) == 0) { *has_table = 1; if (v >= ORACLE_VALUE_RANGES[i].lo && v <= ORACLE_VALUE_RANGES[i].hi) listed = 1; }
    for (i = 0; i < ORACLE_VALUE_MASK_COUNT; i++)
        if (strcmp(ORACLE_VALUE_MASKS[i].name, name) == 0) { *has_table = 1; if ((v & ~ORACLE_VALUE_MASKS[i].v) == 0UL) listed = 1; }
    return listed;
}

/* REQ: J3068/2 6.1.1, J3068/2 6.1.2, J3068/2 6.1.3, J3068/2 6.1.6, J3068/2 6.1.7, J3068/2 6.1.8, J3068/2 6.1.9, J3068/2 6.1.10, J3068/2 6.1.13, J3068/2 6.1.14, J3068/2 6.1.15, J3068/2 6.1.16, J3068/2 6.1.17, J3068/2 6.2 */
static void sc_j3068_2_values(void) {
    static const unsigned FRAMES[3] = { 21, 22, 25 };
    unsigned fi, i, k, checked = 0, bad_value = 0, bad_reserved = 0, bad_start = 0;
    unsigned long n, j;
    char first_bad[500], first_reserved[200], first_start[300];
    int first_seen[3] = { 0, 0, 0 };
    first_bad[0] = first_reserved[0] = first_start[0] = 0;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(12000);
    n = vb_frame_count(0);
    for (j = 0; j < n; j++) {
        const vb_frame_t *f = vb_frame(0, j);
        for (fi = 0; fi < 3; fi++) {
            if (f->id != FRAMES[fi] || !f->nbytes) continue;
            for (i = 0; i < ORACLE_SIGNAL_COUNT; i++) {
                const oracle_signal_t *o = &ORACLE_SIGNALS[i];
                unsigned v;
                int has_table;
                if (o->frame != f->id || !sig_get(f, o->name, &v)) continue;
                if (strncmp(o->name, "reserved", 8) == 0) {
                    if (v != (1U << o->width) - 1U) { bad_reserved++; if (strlen(first_reserved) < 150U) { char one[60]; snprintf(one, sizeof one, "%sframe %u %s = %X", first_reserved[0] ? "; " : "", f->id, o->name, v); strcat(first_reserved, one); } }
                    continue;
                }
                checked++;
                if (!value_listed(o->name, v, &has_table) && has_table) {
                    bad_value++;
                    if (strlen(first_bad) < 400U && strstr(first_bad, o->name) == NULL) { char one[80]; snprintf(one, sizeof one, "%s%s = %X", first_bad[0] ? "; " : "", o->name, v); strcat(first_bad, one); }
                }
                if (!first_seen[fi]) {
                    unsigned m;
                    for (m = 0; m < ORACLE_START_VALUE_COUNT; m++)
                        if (strcmp(ORACLE_START_VALUES[m].name, o->name) == 0 && v != ORACLE_START_VALUES[m].v) {
                            bad_start++;
                            if (strlen(first_start) < 250U) { char one[80]; snprintf(one, sizeof one, "%s%s = %X (start value %lX)", first_start[0] ? "; " : "", o->name, v, ORACLE_START_VALUES[m].v); strcat(first_start, one); }
                        }
                }
            }
            first_seen[fi] = 1;
        }
    }
    for (fi = 0; fi < 3; fi++) { CHECK(first_seen[fi], "frame %u never had a response in a charging session of Protocol Version 252", FRAMES[fi]); (void)k; }
    INFO("%u signal values of frames 21, 22 and 25 compared with the value tables", checked);
    CHECK(bad_value == 0, "%u values are not in the value tables of J3068/2 6.1: %s", bad_value, first_bad);
    CHECK(bad_reserved == 0, "%u reserved fields were not all ones: %s", bad_reserved, first_reserved);
    CHECK(bad_start == 0, "the first response of a frame does not show the standard's start value: %s", first_start);
}

/* Where the certification pages of each role (EvJ3072, frame 23; SeJ3072, frame 24) put each field, against J3068/2 Tables 7 and 10 as typed in oracle/j3068_layouts.py (J3072_PAGES): each application writes a pattern, and every
   field the layer has a member for must hold the pattern at the table's bytes; the characters of a string field follow the pattern; the bytes of a page that no field of the table covers are Not Available (8.4.1.3, 8.4.2.3). */
static unsigned long cert_field_value(const uint8_t *bytes, const oracle_certfield_t *f) {
    unsigned i, nb = (f->bit + f->width + 7U) / 8U;
    unsigned long raw = 0;
    for (i = 0; i < nb; i++) raw |= (unsigned long)bytes[1U + f->byte + i] << (8U * i);
    raw >>= f->bit;
    return f->width >= 32U ? raw : (raw & ((1UL << f->width) - 1UL));
}

/* REQ: J3068/2 7.4.2, J3068/2 7.4.5, J3068/2 8.4.1.3, J3068/2 8.4.2.3 */
static void sc_j3072_pages_on_wire(void) {
    unsigned role, i, k, t, pg;
    unsigned long j, n, from_us;
    unsigned seen_pages[2][256], compared[2] = { 0, 0 }, bad_value[2] = { 0, 0 }, bad_text[2] = { 0, 0 }, bad_unused[2] = { 0, 0 }, unknown_page[2] = { 0, 0 };
    char first_bad[2][400], missing[2][400];
    memset(seen_pages, 0, sizeof seen_pages);
    first_bad[0][0] = first_bad[1][0] = 0;
    bench_start(0);                                      /* both nodes initialised at once, so that the pattern is in their buffers before the first frame: the certification stage is the first thing after the version and init steps */
    for (t = 0; t < 14000U; t += 10U) { nodes[SE_N]->cert_tx(7); nodes[EV_N]->cert_tx(7); run_ms(10); }
    from_us = 0UL;
    n = vb_frame_count(0);
    CHECK(n < 4000UL, "the bus model's frame log (4096 frames) is nearly full: the last frames may be missing from the check");
    for (j = 0; j < n; j++) {
        const vb_frame_t *f = vb_frame(0, j);
        const pair_node_t *sender;
        unsigned used[8];
        if ((f->id != 23 && f->id != 24) || !f->nbytes || frame_start_us(f) < from_us) continue;
        role = f->id == 23 ? 0U : 1U;
        sender = role == 0 ? nodes[EV_N] : nodes[SE_N];
        pg = f->bytes[0];
        if (pg < 1U || pg > 15U) continue;               /* control page, certification CRC page, SunSpec pages */
        seen_pages[role][pg] = 1;
        memset(used, 0, sizeof used);
        {
            unsigned any = 0;
            for (i = 0; i < ORACLE_CERT_FIELD_COUNT; i++) {
                const oracle_certfield_t *d = &ORACLE_CERT_FIELDS[i];
                unsigned long want = 0, got;
                int kind;
                if (d->role != (role == 0 ? 'E' : 'S') || d->page != pg) continue;
                any = 1;
                for (k = d->byte; k < d->byte + (d->bit + d->width + 7U) / 8U && k < 7U; k++) used[k] = 1;
                kind = sender->cert_expect(d->name, 7, &want);
                if (kind == 0) continue;
                compared[role]++;
                if (kind == 1) {
                    got = cert_field_value(f->bytes, d);
                    if (got != want) {
                        bad_value[role]++;
                        if (strlen(first_bad[role]) < 300U) { char one[100]; snprintf(one, sizeof one, "%spage %u %s: wire %lX, written %lX", first_bad[role][0] ? "; " : "", pg, d->name, got, want); strcat(first_bad[role], one); }
                    }
                } else {                                  /* a string: the characters of this page, up to the terminator */
                    unsigned nchar = d->width / 8U, bad = 0;
                    for (k = 0; k < nchar; k++) {
                        unsigned ci = (unsigned)d->str_first + k;
                        unsigned char c = f->bytes[1U + d->byte + k];
                        /* the SMN, the one string of these pages, has 32 characters; past the end of the string a byte is 00 (8.4.1.2) or Not Available */
                        unsigned maxc = 32U;
                        if (ci < maxc ? c != pair_cert_char(ci, 7) : (c != 0x00 && c != 0xFF)) bad = 1;
                    }
                    if (bad) { bad_text[role]++; if (strlen(first_bad[role]) < 300U) { char one[100]; snprintf(one, sizeof one, "%spage %u %s: characters differ", first_bad[role][0] ? "; " : "", pg, d->name); strcat(first_bad[role], one); } }
                }
            }
            if (!any) unknown_page[role]++;
        }
        for (k = 0; k < 7U; k++) if (!used[k] && f->bytes[1U + k] != 0xFFU) bad_unused[role]++;
    }
    for (role = 0; role < 2; role++) {
        const char *who = role == 0 ? "EV" : "SE";
        char listed[200];
        listed[0] = missing[role][0] = 0;
        for (i = 0; i < 256; i++) if (seen_pages[role][i]) { char one[16]; snprintf(one, sizeof one, "%s%u", listed[0] ? " " : "", i); strcat(listed, one); }
        for (i = 0; i < ORACLE_CERT_FIELD_COUNT; i++) {
            const oracle_certfield_t *d = &ORACLE_CERT_FIELDS[i];
            unsigned long dummy;
            if (d->role != (role == 0 ? 'E' : 'S')) continue;
            if (seen_pages[role][d->page]) { if ((role == 0 ? nodes[EV_N] : nodes[SE_N])->cert_expect(d->name, 7, &dummy) == 0 && strstr(missing[role], d->name) == NULL && strlen(missing[role]) < 330U) { strcat(missing[role], missing[role][0] ? " " : ""); strcat(missing[role], d->name); } }
        }
        INFO("%s certification pages sent: %s; %u fields compared with the tables; fields of pages it sends that it has no member for: %s", who, listed, compared[role], missing[role]);
        CHECK(compared[role] > 0, "%s: no certification field was compared (no certification page seen)", who);
        CHECK(unknown_page[role] == 0, "%s sent %u certification pages the standard's table does not define for it", who, unknown_page[role]);
        CHECK(bad_value[role] + bad_text[role] == 0, "%s: %u certification field values differ from what the application wrote, at the table's position: %s", who, bad_value[role] + bad_text[role], first_bad[role]);
        CHECK(bad_unused[role] == 0, "%s: %u bytes of certification pages that no field of the table covers are not Not Available (FF)", who, bad_unused[role]);
    }
}

/* The three times of the certification pages are 56-bit numbers (J3068/2 7.3.2, 7.3.16, 7.3.49): page and position from the oracle's table, the number from the host port, whose times have no two
   bytes alike, so another byte order, a lost byte or a copy that stops at a zero shows. Byte A is the least significant (docs/CONFORMANCE.md, Readings). And the peer holds the same number. */
/* REQ: J3068/2 7.3.2, J3068/2 7.3.16, J3068/2 7.3.49 */
static void sc_j3072_times(void) {
    static const struct { const char *name; unsigned sender; unsigned long long value; } T[] = {
        { "EvCertificationDate", EV_N, HAL_HOST_EV_CERTIFICATION_TIME }, { "EvUpdateTime", EV_N, HAL_HOST_EV_UPDATE_TIME }, { "SeUpdateTimeEVSE", SE_N, HAL_HOST_SE_UPDATE_TIME } };
    unsigned k, i, b;
    unsigned long n, j;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(8000);
    CHECK(strstr(nodes[SE_N]->hal->console, "CERT COMPLETE") != NULL && strstr(nodes[EV_N]->hal->console, "CERT COMPLETE") != NULL, "the certification exchange did not complete");
    n = vb_frame_count(0);
    for (k = 0; k < sizeof T / sizeof T[0]; k++) {
        const oracle_certfield_t *d = NULL;
        unsigned long long held = 0;
        unsigned pages = 0, bad = 0;
        for (i = 0; i < ORACLE_CERT_FIELD_COUNT; i++) if (strcmp(ORACLE_CERT_FIELDS[i].name, T[k].name) == 0) d = &ORACLE_CERT_FIELDS[i];
        CHECK(d != NULL && d->width == 56U && d->byte == 0U && d->str_first < 0, "%s is not a 56-bit number in bytes A to G in the oracle", T[k].name);
        if (!d) continue;
        for (j = 0; j < n; j++) {
            const vb_frame_t *f = vb_frame(0, j);
            unsigned long long v = 0;
            if (f->id != (T[k].sender == EV_N ? 23 : 24) || !f->nbytes || f->bytes[0] != d->page) continue;
            pages++;
            for (b = 0; b < 7U; b++) v |= (unsigned long long)f->bytes[1U + b] << (8U * b);
            if (v != T[k].value) { if (!bad) INFO("%s: page %u carries %014llX", T[k].name, d->page, v); bad++; }
        }
        CHECK(pages > 0, "page %u (%s) was never sent", d->page, T[k].name);
        CHECK(bad == 0, "%s: %u of %u pages do not carry the port's time %014llX, least significant byte in byte A", T[k].name, bad, pages, T[k].value);
        CHECK(nodes[T[k].sender == EV_N ? SE_N : EV_N]->cert_time_rx(T[k].name, &held) == 1 && held == T[k].value, "%s: the other side holds %014llX, sent was %014llX", T[k].name, held, T[k].value);
    }
}

/* Neither role implements power control, so the EV offers none: no mode (J3068/2 9.5.2.1), no unit scheme (6.1.8: with a Target mode only), and it acknowledges no mode, from
   its first EvModeCtrl to the end, the identification and certification exchanges completed in between. */
/* REQ: J3068/2 9.5.2.1 */
static void sc_no_power_control_offered(void) {
    unsigned long n, i, frames = 0, bad = 0;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(12000);
    CHECK(strstr(nodes[EV_N]->hal->console, "ID COMPLETE") != NULL && strstr(nodes[EV_N]->hal->console, "CERT COMPLETE") != NULL, "the EV did not complete the identification and certification exchanges");
    n = vb_frame_count(0);
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        unsigned modes, units, ack;
        if (f->id != 21 || !f->nbytes) continue;
        frames++;
        modes = sig(f, "EvPwrCtrlModesAvail"); units = sig(f, "EvPwrCtrlUnitsAvail"); ack = sig(f, "EvPwrCtrlModeAck");
        if (modes != 0U || units != 0xFFFFU || ack != 0xFFU) { if (!bad) INFO("at %.3f s: EvPwrCtrlModesAvail %04X, EvPwrCtrlUnitsAvail %04X, EvPwrCtrlModeAck %02X", frame_start_us(f) / 1e6, modes, units, ack); bad++; }
    }
    INFO("%lu EvModeCtrl responses", frames);
    CHECK(frames > 20, "too few EvModeCtrl responses (%lu)", frames);
    CHECK(bad == 0, "9.5.2.1: %lu of %lu EvModeCtrl responses offer a mode or a unit scheme, or acknowledge a mode, that the EV cannot operate", bad, frames);
}

/* The information-code list is the other side's: it chooses the page numbers. `from` sends its list as given here until `count` pages have gone out, one after the other. */
static void send_info_pages(unsigned from, unsigned count, unsigned code, unsigned last_code) {
    unsigned p, id = from == EV_N ? 12U : 11U;
    for (p = 0; p < count; p++) {
        unsigned char e[6];
        unsigned long before = vb_frame_count(0), limit = t_us + 1000000UL, i;
        int sent = 0;
        memset(e, (int)code, sizeof e);
        if (p + 1U == count) { memset(e, 0xFF, sizeof e); e[0] = (unsigned char)last_code; }
        while (!sent && t_us < limit) {
            nodes[from]->poke_info_page(p, e);   /* at every step: the layer writes its own page to the signals after each transmission */
            step();
            if (t_us % 1000UL) continue;         /* the log of frames is read once a millisecond */
            for (i = vb_frame_count(0); i > before && i + 2U > vb_frame_count(0) && !sent; i--) {
                const vb_frame_t *f = vb_frame(0, i - 1U);
                if (f->id == id && f->nbytes == 9 && f->bytes[1] == p && f->bytes[2] == e[0]) sent = 1;
            }
        }
        CHECK(sent, "information-code page %u of the %s did not go out", p, nodes[from]->name);
    }
}
/* the EV's list: 17 codes from `first` on, in three pages */
static void send_info_lists(unsigned first) {
    unsigned p, e;
    for (p = 0; p < 3U; p++) {
        unsigned char entry[6];
        unsigned long before = vb_frame_count(0), limit = t_us + 1000000UL, i;
        int sent = 0;
        for (e = 0; e < 6U; e++) entry[e] = (unsigned char)(p == 2U && e == 5U ? 0xFFU : first + p * 6U + e);
        while (!sent && t_us < limit) {
            nodes[EV_N]->poke_info_page(p, entry);
            step();
            if (t_us % 1000UL) continue;
            for (i = vb_frame_count(0); i > before && i + 2U > vb_frame_count(0) && !sent; i--) {
                const vb_frame_t *f = vb_frame(0, i - 1U);
                if (f->id == 12U && f->nbytes == 9 && f->bytes[1] == p && f->bytes[2] == entry[0]) sent = 1;
            }
        }
        CHECK(sent, "page %u of the EV's list did not go out", p);
    }
}
static unsigned count_of(const char *text, const char *what) {
    unsigned n = 0;
    const char *p;
    for (p = strstr(text, what); p; p = strstr(p + 1, what)) n++;
    return n;
}

/* what the ported layer does: a list one page longer than the receiver's buffer (18 pages in an EV, 12 in an SE) is not stored past its end, does not complete, and
   leaves the session as it was; and a peer that clears its last code is reported as doing so */
static void sc_info_code_pages(void) {
    unsigned from;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(1000);
    for (from = 0; from < 2; from++) {
        unsigned to = from == EV_N ? SE_N : EV_N, room = to == SE_N ? 12U : 18U;
        const char *who = from == EV_N ? "E" : "S";
        hal_host_t *h = nodes[to]->hal;
        char set1[20], set2[20], clear2[20];
        snprintf(set1, sizeof set1, ">IA:%s:26:S#", who);
        snprintf(set2, sizeof set2, ">IA:%s:2A:S#", who);
        snprintf(clear2, sizeof clear2, ">IA:%s:2A:C#", who);
        /* the page numbers 0 to `room`: the last is one past the buffer and its last entry is Empty, which ends a list */
        h->console_len = 0; h->console[0] = '\0';
        send_info_pages(from, room + 1U, 0x26, 0x2A);
        run_ms(100);
        CHECK(count_of(h->console, set1) == 0 && count_of(h->console, set2) == 0, "the %s took a list whose last page (%u) is past its buffer for complete: \"%.60s\"", nodes[to]->name, room, h->console);
        run_ms(500);                                   /* the sender's own list again */
        CHECK(count_of(h->console, ">IA:") == 0, "the %s reported codes after the list it had to drop: \"%.60s\"", nodes[to]->name, h->console);
        /* a list of one code, then the sender's own list, which is empty: the code is reported set, then cleared */
        h->console_len = 0; h->console[0] = '\0';
        send_info_pages(from, 1U, 0x26, 0x2A);
        run_ms(100);
        CHECK(count_of(h->console, set2) == 1, "the %s did not report the code 2A of the %s: \"%.60s\"", nodes[to]->name, nodes[from]->name, h->console);
        run_ms(1000);
        CHECK(count_of(h->console, clear2) == 1, "the %s did not report that the %s cleared its last code: \"%.60s\"", nodes[to]->name, nodes[from]->name, h->console);
        CHECK(count_of(h->console, ">IA:") == 2, "the %s reported more than one code set and cleared: \"%.120s\"", nodes[to]->name, h->console);
    }
    CHECK(nodes[SE_N]->hal->contactor[0] && nodes[EV_N]->hal->ev_state[0] == 'C' && nodes[SE_N]->schedule_picker(0) == PICKER_RUN_OP, "charging did not go on");
}

/* An SE built with PWM_CHARGE_ENABLE and an EV that never answers on LIN: the SE goes on with version selection for Tpwm_min (1.3 s) to Tpwm_max (1.5 s) after its first
   header, then offers PWM (tests/test_pair_bench.py, the variant "pwm_fallback_time"). Argument 1: an SE whose supply is above 480Y/277 V (a variant) offers no PWM and does not list version 0 (5.3.2.2) */
/* REQ: J3068 9.5.2.2, J3068 5.3.2.2, J3068 5.3.1.4 */
static void sc_pwm_fallback(void) {
    unsigned long t_first, t_pwm, n, i, t_last = 0;
    const vb_frame_t *f0;
    bench_start(200);
    vb_set_mute(1, 1);        /* the EV never answers */
    run_ms(5000);
    f0 = first_frame(0, 0, 0);
    CHECK(f0 != NULL, "no header from the SE");
    if (!f0) return;
    t_first = frame_start_us(f0);
    t_pwm = when('M', HAL_PILOT_PWM, t_first);
    n = vb_frame_count(0);
    if (g_param == 1UL) {
        CHECK(t_pwm == 0, "5.3.2.2: PWM at a supply above 480Y/277 V");
        CHECK(sig(f0, "SeSupportedVersion1") != 0U && sig(f0, "SeSupportedVersion2") != 0U, "5.3.2.2: the SE lists version 0 at a supply above 480Y/277 V");
        return;
    }
    for (i = 0; i < n; i++) t_last = frame_start_us(vb_frame(0, i));
    CHECK(sig(f0, "SeSupportedVersion1") == 2U, "Table 12: the first entry of the SE's list is %u, not version 2; an EV may look at it alone", sig(f0, "SeSupportedVersion1"));
    CHECK(t_pwm != 0, "9.5.2.2: the SE did not offer PWM");
    if (!t_pwm) return;
    INFO("first header %.3f s, last header %.3f s after it, PWM %.3f s after it", t_first / 1e6, (t_last - t_first) / 1e6, (t_pwm - t_first) / 1e6);
    CHECK(t_pwm >= t_first + 1300000UL && t_pwm <= t_first + 1500000UL, "9.5.2.2: the SE switched to PWM %.3f s after its first header, not 1.3 to 1.5 s", (t_pwm - t_first) / 1e6);
    CHECK(t_last >= t_first + 1300000UL - 100000UL && t_last <= t_pwm, "the SE's last header came %.3f s after its first: version selection goes on until the switch and stops there", (t_last - t_first) / 1e6);
}

/* the distinct values a signal takes in the responses of its frame from `first` on (up to 8 are kept), and whether the frame was ever answered */
typedef struct { unsigned v[8]; unsigned n, count; } seen_t;
static void seen_signal(unsigned id, const char *name, unsigned long first, unsigned long last, seen_t *out) {
    unsigned long n = vb_frame_count(0), i;
    unsigned k;
    memset(out, 0, sizeof *out);
    for (i = first; i < n && i < last; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        unsigned v;
        if (f->id != id || !f->nbytes || !sig_get(f, name, &v)) continue;
        out->count++;
        for (k = 0; k < out->n && out->v[k] != v; k++) { }
        if (k == out->n && out->n < 8U) out->v[out->n++] = v;
    }
}
static const char *seen_text(const seen_t *s, char *buf, unsigned size) {
    unsigned k;
    buf[0] = 0;
    for (k = 0; k < s->n; k++) { char one[16]; snprintf(one, sizeof one, "%s%u", k ? "," : "", s->v[k]); if (strlen(buf) + strlen(one) + 1 < size) strcat(buf, one); }
    return buf;
}

/* the current signals of the Init and Op frames: what the layer's single-phase product (L1 and N wired) puts on the wire, against the rules of 8.3.6, 8.3.9, 8.3.12, 8.3.13, 8.3.21 and 8.3.26 */
/* REQ: J3068 8.3.6.2, J3068 8.3.9.1, J3068 8.3.12.3, J3068 8.3.13.2, J3068 8.3.21.2, J3068 8.3.21.3, J3068 8.3.26.1, J3068 8.3.12.2, J3068 8.3.13.1, J3068 8.3.21.1, J3068 9.7.3.1 */
static void sc_current_signals(void) {
    static const char *const X[4] = { "L1", "L2", "L3", "N" };
    unsigned c, k;
    unsigned long first_op, end;
    seen_t sa[4], sm[4], em[4], en[4], ep[4], er[4];
    char name[64];
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(6000);
    end = vb_frame_count(0);
    first_op = 0;
    for (c = 0; c < 4; c++) {
        snprintf(name, sizeof name, "SeAvailableCurrent%s", X[c]);  seen_signal(2, name, first_op, end, &sa[c]);
        snprintf(name, sizeof name, "SeMaxCurrent%s", X[c]);        seen_signal(6, name, first_op, end, &sm[c]);
        snprintf(name, sizeof name, "EvMaxCurrent%s", X[c]);        seen_signal(9, name, first_op, end, &em[c]);
        snprintf(name, sizeof name, "EvRequestedCurrent%s", X[c]);  seen_signal(3, name, first_op, end, &er[c]);
        snprintf(name, sizeof name, "EvPresentCurrent%s", X[c]);    seen_signal(4, name, first_op, end, &ep[c]);
        if (c < 3) { snprintf(name, sizeof name, "EvMinCurrent%s", X[c]); seen_signal(9, name, first_op, end, &en[c]); }
        else memset(&en[c], 0, sizeof en[c]);
    }
    for (c = 0; c < 4; c++) {
        char t1[40], t2[40], t3[40], t4[40], t5[40], t6[40];
        INFO("%-2s SeMaxCurrent {%s}  SeAvailableCurrent {%s}  EvMaxCurrent {%s}  EvRequestedCurrent {%s}  EvPresentCurrent {%s}  EvMinCurrent {%s}", X[c], seen_text(&sm[c], t1, sizeof t1), seen_text(&sa[c], t2, sizeof t2),
             seen_text(&em[c], t3, sizeof t3), seen_text(&er[c], t4, sizeof t4), seen_text(&ep[c], t5, sizeof t5), seen_text(&en[c], t6, sizeof t6));
    }
    for (c = 0; c < 4; c++) {
        CHECK(sm[c].count > 0 && sa[c].count > 0, "%s: the Init/Op frames were never answered", X[c]);
        for (k = 0; k < sm[c].n; k++) CHECK(sm[c].v[k] != 0xFFU && sm[c].v[k] <= 250U, "8.3.26.1: SeMaxCurrent%s = %u is not a valid value (Not Available is not allowed)", X[c], sm[c].v[k]);
    }
    for (c = 0; c < 4; c++) {
        /* a contact the EV does not wire is one whose EvMaxCurrent is Not Available (8.3.6.3) */
        unsigned wired = !(em[c].n == 1 && em[c].v[0] == 0xFFU);
        for (k = 0; k < em[c].n; k++) CHECK(em[c].v[k] <= 250U || em[c].v[k] == 0xFFU, "8.3.6: EvMaxCurrent%s = %u is a reserved value", X[c], em[c].v[k]);
        for (k = 0; k < ep[c].n; k++) CHECK(ep[c].v[k] <= 250U || ep[c].v[k] == 0xFFU, "8.3.12: EvPresentCurrent%s = %u is a reserved value", X[c], ep[c].v[k]);
        for (k = 0; k < er[c].n; k++) CHECK(er[c].v[k] <= 250U || er[c].v[k] == 0xFFU, "8.3.13: EvRequestedCurrent%s = %u is a reserved value", X[c], er[c].v[k]);
        if (!wired) {
            if (c < 3) for (k = 0; k < en[c].n; k++) CHECK(en[c].v[k] == 0xFFU, "8.3.9.1: EvMaxCurrent%s is Not Available (contact not wired) but EvMinCurrent%s = %u", X[c], X[c], en[c].v[k]);
            for (k = 0; k < ep[c].n; k++) CHECK(ep[c].v[k] == 0U, "8.3.12.3: EvMaxCurrent%s is Not Available (contact not wired) but EvPresentCurrent%s = %u, not zero", X[c], X[c], ep[c].v[k]);
            for (k = 0; k < er[c].n; k++) CHECK(er[c].v[k] == 0U, "8.3.13.2: EvMaxCurrent%s is Not Available (contact not wired) but EvRequestedCurrent%s = %u, not zero", X[c], X[c], er[c].v[k]);
        } else {
            /* the layer neither measures the load current nor supports a requested current (it has no input for either): Not Available on every wired contact */
            for (k = 0; k < ep[c].n; k++) CHECK(ep[c].v[k] == 0xFFU, "8.3.12.2: the EV does not measure its load current, but EvPresentCurrent%s = %u, not Not Available", X[c], ep[c].v[k]);
            for (k = 0; k < er[c].n; k++) CHECK(er[c].v[k] == 0xFFU, "8.3.13.1: the EV does not support a requested current, but EvRequestedCurrent%s = %u, not Not Available", X[c], er[c].v[k]);
        }
    }
    /* 8.3.6.2: an EV that draws single-phase current between L1 and N gives L1 and N the same maximum and the other contacts Not Available */
    if (em[1].n == 1 && em[1].v[0] == 0xFFU && em[2].n == 1 && em[2].v[0] == 0xFFU && em[0].n == 1 && em[3].n == 1) CHECK(em[0].v[0] == em[3].v[0], "8.3.6.2: single-phase EV: EvMaxCurrentL1 = %u and EvMaxCurrentN = %u differ", em[0].v[0], em[3].v[0]);
    for (c = 0; c < 4; c++) {
        unsigned provided = !(sm[c].n == 1 && sm[c].v[0] == 0U);
        for (k = 0; k < sa[c].n; k++) {
            unsigned v = sa[c].v[k];
            CHECK(v <= 250U || v == 0xFFU, "8.3.21: SeAvailableCurrent%s = %u is a reserved value", X[c], v);
            CHECK(v == 0xFFU || v <= 63U, "8.3.21.3: SeAvailableCurrent%s = %u A is above 63 A", X[c], v);
            if (!provided) CHECK(v == 0xFFU, "8.3.21.2: SeMaxCurrent%s is 0 (contact not provided) but SeAvailableCurrent%s = %u, not Not Available", X[c], X[c], v);
            else CHECK(v != 0xFFU, "8.3.21.1, 9.7.3.1: contact %s is provided (SeMaxCurrent%s = %u) but SeAvailableCurrent%s is Not Available while charging", X[c], X[c], sm[c].v[0], X[c]);
        }
    }
}

/* Where the data pages of each role put each field, against J3068/1 Tables 5 and 8 as typed in oracle/j3068_layouts.py (DATA_PAGES). Each application writes a pattern; the pages sent in the data stage of the
   last cycles are read from the wire, and every field the layer has a member for must hold the pattern's value at the table's byte, bit and width. A page the table does not define for the sender is a failure; a page
   of the table that the layer does not send, or a field of a page it sends that the layer has no member for, is reported (the standard does not require every page: 7.2.4.1). */
static unsigned long data_field_value(const uint8_t *bytes, const oracle_datafield_t *f) {
    unsigned i, nb = (f->bit + f->width + 7U) / 8U;
    unsigned long raw = 0;
    for (i = 0; i < nb; i++) raw |= (unsigned long)bytes[1U + f->byte + i] << (8U * i);
    raw >>= f->bit;
    return f->width >= 32U ? raw : (raw & ((1UL << f->width) - 1UL));
}

/* REQ: J3068/1 6.2.3, J3068/1 6.2.6 */
static void sc_data_pages_on_wire(void) {
    unsigned role, i, t;
    unsigned long j, n, from_us;
    unsigned seen_pages[2][256];
    unsigned bad_unknown_page[2] = {0, 0}, compared[2] = {0, 0}, bad_value[2] = {0, 0};
    char first_bad[2][400];
    memset(seen_pages, 0, sizeof seen_pages);
    first_bad[0][0] = first_bad[1][0] = 0;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(8000);
    for (t = 0; t < 12000U; t += 10U) { nodes[SE_N]->data_tx(5); nodes[EV_N]->data_tx(5); run_ms(10); }
    from_us = t_us;
    for (t = 0; t < 8000U; t += 10U) { nodes[SE_N]->data_tx(5); nodes[EV_N]->data_tx(5); run_ms(10); }
    n = vb_frame_count(0);
    CHECK(n < 4000UL, "the bus model's frame log (4096 frames) is nearly full: the last frames may be missing from the check");
    for (j = 0; j < n; j++) {
        const vb_frame_t *f = vb_frame(0, j);
        const pair_node_t *sender;
        if ((f->id != 15 && f->id != 16) || !f->nbytes || frame_start_us(f) < from_us) continue;
        role = f->id == 15 ? 0U : 1U;                    /* 0: EV (EvID), 1: SE (SeID) */
        sender = role == 0 ? nodes[EV_N] : nodes[SE_N];
        if (f->bytes[0] < 97U || f->bytes[0] > 250U) continue;   /* control page, ID stage pages, CRC page: not in the data pages' tables */
        {
            unsigned page = f->bytes[0], any = 0;
            seen_pages[role][page] = 1;
            for (i = 0; i < ORACLE_DATA_FIELD_COUNT; i++) {
                const oracle_datafield_t *d = &ORACLE_DATA_FIELDS[i];
                unsigned long want, got;
                if (d->role != (role == 0 ? 'E' : 'S') || d->page != page) continue;
                any = 1;
                if (!sender->data_expect(d->name, 5, &want)) continue;
                got = data_field_value(f->bytes, d);
                compared[role]++;
                if (got != want) {
                    bad_value[role]++;
                    if (strlen(first_bad[role]) < 300U) { char one[100]; snprintf(one, sizeof one, "%spage %u %s: wire %lX, written %lX", first_bad[role][0] ? "; " : "", page, d->name, got, want); strcat(first_bad[role], one); }
                }
            }
            if (!any) bad_unknown_page[role]++;
        }
    }
    for (role = 0; role < 2; role++) {
        char listed[300], missing[300], unexpressed[500];
        listed[0] = missing[0] = unexpressed[0] = 0;
        for (i = 0; i < 256; i++) if (seen_pages[role][i]) { char one[16]; snprintf(one, sizeof one, "%s%u", listed[0] ? " " : "", i); strcat(listed, one); }
        for (i = 0; i < ORACLE_DATA_FIELD_COUNT; i++) {
            const oracle_datafield_t *d = &ORACLE_DATA_FIELDS[i];
            unsigned long dummy;
            if (d->role != (role == 0 ? 'E' : 'S')) continue;
            if (!seen_pages[role][d->page]) { if (strstr(missing, d->name) == NULL && strlen(missing) < 250U) { strcat(missing, missing[0] ? " " : ""); strcat(missing, d->name); } continue; }
            if (!(role == 0 ? nodes[EV_N] : nodes[SE_N])->data_expect(d->name, 5, &dummy) && strlen(unexpressed) < 400U) { strcat(unexpressed, unexpressed[0] ? " " : ""); strcat(unexpressed, d->name); }
        }
        INFO("%s data pages sent: %s; %u field values compared with the table; fields of pages it does not send: %s; fields of pages it sends that it has no member for: %s",
             role == 0 ? "EV" : "SE", listed, compared[role], missing, unexpressed);
        CHECK(bad_unknown_page[role] == 0, "%s sent %u data pages the standard's table does not define for it", role == 0 ? "EV" : "SE", bad_unknown_page[role]);
        CHECK(compared[role] > 0, "%s: no data field was compared (no data page seen)", role == 0 ? "EV" : "SE");
        CHECK(bad_value[role] == 0, "%s: %u data field values differ from what the application wrote, at the table's position: %s", role == 0 ? "EV" : "SE", bad_value[role], first_bad[role]);
    }
}

/* REQ: J3068/2 8.1.1.1, J3068/2 8.4.1.1, J3068/2 8.4.2.1 */
static void sc_j3072_protocol(void) {
    /* EvJ3072 (23) and SeJ3072 (24) follow the multiplexed exchange of J3068/1 with "certification" for "identification" and "SunSpec" for "data" (8.1.1.1): the same audit,
       with the page ranges of Tables 7, 8, 10 and 11 */
    id_audit_t ev, se;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(10000);
    collect_statuses(23, g_ev_status_t, g_ev_status_v, &g_ev_status_n);
    collect_statuses(24, g_se_status_t, g_se_status_v, &g_se_status_n);
    audit_id_stream(23, 14, 97, 133, &ev, se_status_at);
    audit_id_stream(24, 15, 97, 133, &se, ev_status_at);
    INFO("EvJ3072: %u cycles, final status %d; SeJ3072: %u cycles, final status %d; NumJ3072Pages = pages after the control page in %u+%u of the complete certification cycles (EV %u, SE %u)",
         ev.cycles, ev.final_status, se.cycles, se.final_status, ev.id_cycles - ev.bad_count_pages, se.id_cycles - se.bad_count_pages, ev.id_cycles, se.id_cycles);
    CHECK(ev.cycles >= 1 && se.cycles >= 1 && ev.final_status == 3 && se.final_status == 3, "the exchange did not complete (EV %u cycles, status %d; SE %u cycles, status %d)", ev.cycles, ev.final_status, se.cycles, se.final_status);
    CHECK(ev.bad_order + se.bad_order == 0, "pages out of order within a cycle (EV %u, SE %u)", ev.bad_order, se.bad_order);
    CHECK(ev.bad_page_number + se.bad_page_number == 0, "pages outside the stage's range (EV %u, SE %u)", ev.bad_page_number, se.bad_page_number);
    CHECK(ev.bad_first + se.bad_first == 0, "the first J3072 page is not the first page sent (EV %u, SE %u cycles)", ev.bad_first, se.bad_first);
    CHECK(ev.bad_last + se.bad_last == 0, "the last J3072 page is not the last page sent (EV %u, SE %u cycles)", ev.bad_last, se.bad_last);
    CHECK(ev.bad_count_pages + se.bad_count_pages == 0, "NumJ3072Pages is not the number of J3072 pages that follow the control page (EV %u, SE %u cycles)", ev.bad_count_pages, se.bad_count_pages);
    CHECK(ev.bad_status_order + se.bad_status_order == 0, "the status went back (EV %u, SE %u)", ev.bad_status_order, se.bad_status_order);
    CHECK(ev.bad_change + se.bad_change == 0, "certification page data changed after the stage began (EV %u, SE %u)", ev.bad_change, se.bad_change);
    CHECK(ev.bad_crc_absent + se.bad_crc_absent == 0, "a CRC page was sent although the control page says no CRC is transmitted (EV %u, SE %u)", ev.bad_crc_absent, se.bad_crc_absent);
    INFO("certification complete on the wire before the SunSpec stage: EV %s, SE %s (both allowed, as for ID_COMPLETE)", ev.skipped_complete ? "skipped" : "sent", se.skipped_complete ? "skipped" : "sent");
    CHECK(ev.bad_data_before_peer_complete + se.bad_data_before_peer_complete == 0, "a device signalled the SunSpec stage while the other had not signalled complete (EV %u, SE %u)", ev.bad_data_before_peer_complete, se.bad_data_before_peer_complete);
}

/* ---- the CRC page of the paged exchanges (J3068/1 7.3.1, 7.4.1; J3068/2 8.2.2, 8.3.2) ------------------------------------------------------- */

/* The four streams. Each device's control page carries its own CrcStatus (byte 5 of the response): the high nibble says whether it sends a CRC, the low nibble what
   it found in the other device's last cycle. `other` is the stream the other device sends. */
typedef struct {
    unsigned id, other, listener;          /* the frame, the other device's frame, and the node that receives this one */
    const char *what;
    unsigned long next;                    /* the first frame of the log not looked at yet */
    uint8_t cycle[260 * 8];                /* the pages of the cycle in progress, control page left out */
    unsigned n;                            /* bytes in it */
    int status, crc_status, last_announced;  /* of the last control page; -1 before any */
    unsigned first_page;
    uint8_t page[256][8];
    uint8_t have[256];
    int newest;                            /* the page of the stream's newest response, -1 when none came since the last look */
    unsigned tampered, tampered_control;
} crc_stream_t;
static crc_stream_t g_crc[4];

static void crc_streams_init(void) {
    static const unsigned IDS[4] = { 15, 16, 23, 24 };
    static const char *const WHAT[4] = { "EvID", "SeID", "EvJ3072", "SeJ3072" };
    unsigned i;
    memset(g_crc, 0, sizeof g_crc);
    for (i = 0; i < 4; i++) {
        g_crc[i].id = IDS[i]; g_crc[i].other = IDS[i ^ 1U]; g_crc[i].listener = (i & 1U) ? EV_N : SE_N; g_crc[i].what = WHAT[i];
        g_crc[i].status = g_crc[i].crc_status = g_crc[i].last_announced = g_crc[i].newest = -1;
    }
}

/* the CRC page a cycle needs, from this bench's own routine (checked against the standard's example), least significant byte in byte A (J3068/1 6.2) */
static void crc_page_of(const uint8_t *cycle, unsigned n, uint8_t *page) {
    uint32_t crc = crc32_hdlc(cycle, n);
    page[0] = 251; page[1] = (uint8_t)crc; page[2] = (uint8_t)(crc >> 8); page[3] = (uint8_t)(crc >> 16); page[4] = (uint8_t)(crc >> 24);
    page[5] = page[6] = page[7] = 0xFF;
}

/* read the new responses of a stream from the log */
static void crc_stream_look(crc_stream_t *s) {
    unsigned long n = vb_frame_count(0);
    s->newest = -1;
    for (; s->next < n; s->next++) {
        const vb_frame_t *f = vb_frame(0, s->next);
        if (f->id != s->id) { if (s->next + 1U == n && f->nbytes != 9U) break; continue; }
        if (f->nbytes != 9U) { if (s->next + 1U == n) break; continue; }   /* still on the wire: look again */
        s->newest = f->bytes[0];
        memcpy(s->page[f->bytes[0]], f->bytes, 8); s->have[f->bytes[0]] = 1;
        if (f->bytes[0] == 0) { s->status = f->bytes[1]; s->first_page = f->bytes[3]; s->last_announced = f->bytes[4]; s->crc_status = f->bytes[5]; s->n = 0; }
        else if (f->bytes[0] != 251U && s->n + 8U <= sizeof s->cycle) { memcpy(s->cycle + s->n, f->bytes, 8); s->n += 8U; }
    }
}

/* the next response of the frame reaches the listener with these bits of wire byte `index` flipped (2: the page number, 3 to 9: bytes A to G, 10: the checksum) */
static void crc_flip(const crc_stream_t *s, int index, unsigned mask) {
    vb_fault_t f;
    memset(&f, 0, sizeof f);
    f.bus = 0; f.frame_no = -1; f.id = (int)s->id; f.byte_index = index; f.xor_mask = (l_u8)mask; f.and_mask = 0xFF; f.listeners = 1U << s->listener; f.remaining = 1;
    CHECK(vb_add_fault(&f) >= 0, "no fault slot");
}

/* the next response, known to be `sent`, reaches the listener with bit 0 of byte A flipped and a checksum that fits: LIN sees a good frame */
static void crc_flip_with_good_checksum(const crc_stream_t *s, const uint8_t *sent) {
    uint8_t heard[8], pid = lin_pid((uint8_t)s->id);
    memcpy(heard, sent, 8);
    heard[1] ^= 0x01U;
    crc_flip(s, 3, 0x01U);
    crc_flip(s, 10, (unsigned)(lin_checksum_enhanced(pid, sent, 8) ^ lin_checksum_enhanced(pid, heard, 8)));
}

enum { CRC_WRONG = 1, CRC_MISSING, CRC_DAMAGED_PAGE, CRC_NEVER_SENT };

/* CRC_NEVER_SENT: the control page is heard with CrcStatus 0x instead of 1x. Byte F, reserved, goes from FF to 10, which leaves the checksum as it was */
static void crc_hide_in_control_page(crc_stream_t *s) { crc_flip(s, 7, 0x10U); crc_flip(s, 8, 0xEFU); s->tampered_control++; }

/* one look at a stream: when its newest response is the one before the page to change, change that page as the other device hears it */
static void crc_tamper(crc_stream_t *s, unsigned mode) {
    int crc_next;
    crc_stream_look(s);
    if (s->newest < 0) return;
    crc_next = s->newest == s->last_announced && (s->crc_status & 0xF0) == 0x10;
    if (mode == CRC_WRONG && crc_next) {
        uint8_t sent[8];
        crc_page_of(s->cycle, s->n, sent);
        crc_flip_with_good_checksum(s, sent);
        s->tampered++;
    } else if (mode == CRC_DAMAGED_PAGE && s->newest == 0 && s->have[s->first_page]) {   /* from the second cycle on: the page's content is known from the first */
        crc_flip_with_good_checksum(s, s->page[s->first_page]);
        s->tampered++;
    } else if ((mode == CRC_MISSING || mode == CRC_NEVER_SENT || (mode == CRC_DAMAGED_PAGE && !s->tampered)) && crc_next) {
        crc_flip(s, 10, 0x01U);                                                          /* the checksum no longer fits: the response is not received */
        if (mode != CRC_DAMAGED_PAGE) s->tampered++;
    } else if (mode == CRC_NEVER_SENT && s->newest == 251) {
        crc_hide_in_control_page(s);
    }
}
static void crc_run_tampered(unsigned long ms, unsigned mode, unsigned nstreams) {
    unsigned long end = t_us + ms * 1000UL;
    unsigned i;
    while (t_us < end) { for (i = 0; i < nstreams; i++) crc_tamper(&g_crc[i], mode); run_ms(1); }
}

/* which low nibbles of CrcStatus a frame's control pages carried in [from, to), as a bit mask, and the last one; *not_sent counts those whose high nibble is not 1 */
static unsigned crc_nibbles(unsigned id, unsigned long from_us, unsigned long to_us, int *last, int *stage, unsigned *not_sent) {
    unsigned long n = vb_frame_count(0), i;
    unsigned mask = 0;
    *last = -1; *stage = -1; *not_sent = 0;
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (f->id != id || f->nbytes != 9U || f->bytes[0] != 0 || frame_start_us(f) < from_us || frame_start_us(f) >= to_us) continue;
        *stage = f->bytes[1];
        if (id >= 23U && f->bytes[1] == 3U) continue;   /* the SunSpec stage has no CRC: its status is 00 */
        mask |= 1U << (f->bytes[5] & 0x0FU); *last = f->bytes[5] & 0x0F;
        if ((f->bytes[5] & 0xF0U) != 0x10U) (*not_sent)++;
    }
    return mask;
}

/* whether the frame `id` closed a whole cycle with a CRC page, in the stage (0 the first, 1 the second) its control page announced, before log entry `before` */
static int crc_cycle_before(unsigned id, unsigned stage, unsigned long before) {
    unsigned long i;
    int now = -1;
    for (i = 0; i < before; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (f->id != id || f->nbytes != 9U) continue;
        if (f->bytes[0] == 0) now = f->bytes[1] == 3U ? 1 : 0;
        else if (f->bytes[0] == 251U && now == (int)stage) return 1;
    }
    return 0;
}

/* Every cycle on the wire against the clauses. The argument says who sends no CRC: 1 the EV, 2 the SE, 3 both (variants of the layer). */
/* REQ: J3068/1 6.2.1, J3068/1 6.2.4, J3068/1 7.2.2.7, J3068/1 7.3.1.1, J3068/1 7.3.1.2, J3068/1 7.3.1.3, J3068/1 7.4.1.1, J3068/1 7.4.1.2, J3068/1 7.4.1.3, J3068/2 8.2.2.1, J3068/2 8.2.2.2, J3068/2 8.2.2.3, J3068/2 8.3.2.1, J3068/2 8.3.2.2, J3068/2 8.3.2.3 */
static void sc_crc_pages(void) {
    unsigned i;
    unsigned long n, j;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(14000);
    n = vb_frame_count(0);
    CHECK(n < 4000UL, "the bus model's frame log (4096 frames) is nearly full: the last frames may be missing from the check");
    for (i = 0; i < 4; i++) {
        static const unsigned IDS[4] = { 15, 16, 23, 24 };
        static const char *const WHAT[4] = { "EvID", "SeID", "EvJ3072", "SeJ3072" };
        unsigned id = IDS[i], sends = !(g_param & ((i & 1U) ? 2U : 1U)), peer_sends = !(g_param & ((i & 1U) ? 1U : 2U));
        unsigned good[2] = { 0, 0 }, wrong = 0, missing = 0, early = 0, bad_unused = 0, unannounced = 0, in_sunspec = 0, bad_sunspec = 0, bad_high = 0;
        unsigned nbytes = 0, crc_pages = 0, after = 0, nib_seen = 0, bad_nib = 0, first_nib = 0xFFU, last_nib = 0xFFU, controls = 0, other_stage = 0, back = 0, matched[2] = { 0, 0 };
        int status = -1, last = -1, prev = -1;
        uint8_t cycle[260 * 8], want[8];
        for (j = 0; j < n; j++) {
            const vb_frame_t *f = vb_frame(0, j);
            unsigned pg;
            if (f->id != id || f->nbytes != 9U) continue;
            pg = f->bytes[0];
            if (pg == 0) {
                unsigned sunspec = id >= 23U && f->bytes[1] == 3U;
                /* the cycle this control page closes is whole unless the stage changed before its last page (7.2.3.2) */
                if (status >= 0 && !(id >= 23U && status == 3) && prev != 0 && sends && crc_pages == 0 && !(f->bytes[1] != (unsigned)status)) missing++;
                status = f->bytes[1]; last = f->bytes[4]; nbytes = 0; crc_pages = 0; after = 0;
                controls++;
                if (sunspec) { if (f->bytes[5] != 0x00U) bad_sunspec++; }
                else {
                    unsigned nib = f->bytes[5] & 0x0FU;
                    if ((f->bytes[5] >> 4) != (sends ? 1U : 0U)) bad_high++;
                    if (first_nib == 0xFFU) first_nib = nib;
                    last_nib = nib; nib_seen |= 1U << nib;
                    if (!(nib == 0x0FU || nib == (peer_sends ? 0x01U : 0x00U))) bad_nib++;
                    if (peer_sends) {   /* 6.1.10, 6.1.63: the status is that of the current stage */
                        unsigned stage = f->bytes[1] == 3U ? 1U : 0U;
                        if (nib == 0x01U && !crc_cycle_before(IDS[i ^ 1U], stage, j)) other_stage++;
                        if (nib == 0x01U) matched[stage] = 1; else if (matched[stage]) back++;
                    }
                }
            } else if (pg == 251U) {
                crc_pages++;
                if (id >= 23U && status == 3) in_sunspec++;
                if (!sends) unannounced++;
                if (prev != last || crc_pages > 1U) early++;
                crc_page_of(cycle, nbytes, want);
                if (memcmp(want, f->bytes, 5) != 0) wrong++; else good[status == 3 ? 1 : 0]++;
                if (memcmp(want + 5, f->bytes + 5, 3) != 0) bad_unused++;
            } else {
                if (crc_pages) after++;
                if (nbytes + 8U <= sizeof cycle) { memcpy(cycle + nbytes, f->bytes, 8); nbytes += 8U; }
            }
            if (after) { early++; after = 0; }
            prev = (int)pg;
        }
        INFO("%s: %u control pages, CRC pages right in the first stage %u and in the second %u, wrong %u; what it found in the other's cycles: first %X, last %X (seen, as bits: %04X)", WHAT[i], controls, good[0], good[1], wrong,
             first_nib, last_nib, nib_seen);
        CHECK(status == 3, "%s: the exchange did not reach the second stage (status %d)", WHAT[i], status);
        CHECK(wrong == 0, "%s: %u CRC pages do not carry the CRC-32 of the cycle's pages, byte A least significant (7.3.1.1, 7.3.1.2, 7.4.1.1, 7.4.1.2)", WHAT[i], wrong);
        CHECK(missing == 0, "%s: %u whole cycles without a CRC page although the control page announces one (7.2.2.7)", WHAT[i], missing);
        CHECK(early == 0, "%s: a CRC page did not come once, right after the cycle's last page (%u times) (7.2.2.7)", WHAT[i], early);
        CHECK(bad_unused == 0, "%s: bytes E to G of %u CRC pages are not Not Available", WHAT[i], bad_unused);
        CHECK(unannounced == 0, "%s: %u CRC pages from a device that sends none", WHAT[i], unannounced);
        CHECK(in_sunspec == 0 && bad_sunspec == 0, "%s: %u CRC pages in the SunSpec stage, %u of its control pages with a CrcStatus other than 00 (J3068/2 8.2.2, 8.3.2, 7.3.9, 7.3.38)", WHAT[i], in_sunspec, bad_sunspec);
        CHECK(bad_high == 0, "%s: the high nibble of CrcStatus is wrong on %u control pages (the device %s a CRC)", WHAT[i], bad_high, sends ? "sends" : "does not send");
        CHECK(first_nib == 0x0FU, "%s: the first CrcStatus says %X, not F (no complete cycle received yet)", WHAT[i], first_nib);
        CHECK(bad_nib == 0, "%s: %u control pages with a low nibble other than F and %u (seen, as bits: %04X)", WHAT[i], bad_nib, peer_sends ? 1U : 0U, nib_seen);
        CHECK(other_stage == 0, "%s: %u control pages report a match before the other device has sent a whole cycle in the same stage (6.1.10, 6.1.63)", WHAT[i], other_stage);
        CHECK(back == 0, "%s: %u control pages fell back from a match although every cycle matched", WHAT[i], back);
        if (id < 23U) CHECK(last_nib == (peer_sends ? 0x01U : 0x00U), "%s: the last CrcStatus says %X, expected %u", WHAT[i], last_nib, peer_sends ? 1U : 0U);
        if (sends) CHECK(good[0] >= 1U && (id >= 23U || good[1] >= 2U), "%s: too few CRC pages to judge (%u and %u)", WHAT[i], good[0], good[1]);
    }
}

/* What a receiver does with a CRC page that is wrong (1), one that never arrives (2), a page damaged under a good LIN checksum (3), and a peer that never sends a CRC (4): the argument.
   All four streams are changed on their way to the receiver from the first frame on, for 14 s; then the bus is left alone. */
/* REQ: J3068/1 7.2.3.1, J3068/1 7.3.1.3, J3068/1 7.4.1.3, J3068/2 8.1.1.1, J3068/2 8.2.2.3, J3068/2 8.3.2.3 */
static void sc_crc_faults(void) {
    unsigned mode = (unsigned)g_param, i, not_sent;
    unsigned long t_off;
    int last, stage;
    crc_streams_init();
    bench_start(200);
    if (mode == CRC_NEVER_SENT) for (i = 0; i < 4; i++) crc_hide_in_control_page(&g_crc[i]);
    crc_run_tampered(14000, mode, 4);
    t_off = t_us;
    CHECK(nodes[SE_N]->hal->contactor[0] && nodes[EV_N]->hal->ev_state[0] == 'C', "the session does not charge while the paged exchange is disturbed (contactor %d, EV %c)", nodes[SE_N]->hal->contactor[0], nodes[EV_N]->hal->ev_state[0]);
    for (i = 0; i < 4; i++) {
        const crc_stream_t *s = &g_crc[i];
        unsigned mask = crc_nibbles(s->other, 0, t_off, &last, &stage, &not_sent);
        INFO("%s changed %u times: its receiver's status %d, CrcStatus low nibble last %X (seen, as bits: %04X)", s->what, s->tampered, stage, (unsigned)last, mask);
        CHECK(s->tampered >= (mode == CRC_NEVER_SENT ? 1U : 2U), "%s: only %u cycles were changed", s->what, s->tampered);
        CHECK(not_sent == 0, "the receiver of %s stopped announcing its own CRC", s->what);
        if (mode == CRC_NEVER_SENT) {
            CHECK(stage == 3, "the receiver of %s did not complete the exchange with a peer that sends no CRC (status %d)", s->what, stage);
            CHECK((mask & (1U << 0x0E)) == 0, "the receiver of %s reports a CRC that does not match, and none was sent", s->what);
            CHECK((mask & 1U) != 0 || s->id >= 23U, "the receiver of %s never reported that it checks no CRC", s->what);
        } else {
            CHECK(stage == 1, "the receiver of %s took a cycle whose CRC does not match, or did not come, as complete (status %d) (7.2.3.1)", s->what, stage);
            CHECK((mask & 0x0003U) == 0, "the receiver of %s reports a match, or no check (seen, as bits: %04X)", s->what, mask);
            CHECK(last == (mode == CRC_MISSING ? 0x0F : 0x0E), "the receiver of %s reports %X, expected %X", s->what, (unsigned)last, mode == CRC_MISSING ? 0x0FU : 0x0EU);
        }
    }
    vb_clear_faults();
    run_ms(14000);
    CHECK(vb_frame_count(0) < 4000UL, "the bus model's frame log (4096 frames) is nearly full: the last frames may be missing from the check");
    for (i = 0; i < 4; i++) {
        unsigned mask = crc_nibbles(g_crc[i].other, t_off + 8000000UL, t_us, &last, &stage, &not_sent);
        (void)mask;
        CHECK(stage == 3, "the receiver of %s did not complete the exchange once its cycles arrived whole (status %d)", g_crc[i].what, stage);
        if (g_crc[i].id < 23U) CHECK(last == 0x01, "the receiver of %s reports %X at the end, not a match", g_crc[i].what, (unsigned)last);
    }
}

/* The data stage: values of a cycle whose CRC does not match do not reach the application, which keeps those of the last cycle that did */
/* REQ: J3068/1 7.3.1.3, J3068/1 7.4.1.3 */
static void sc_crc_data_stage(void) {
    unsigned t, i, good[2], total[2], not_sent;
    unsigned long from;
    int last, stage;
    char bad[2][400];
    crc_streams_init();
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    for (t = 0; t < 14000U; t += 10U) { nodes[SE_N]->data_tx(1); nodes[EV_N]->data_tx(1); run_ms(10); }
    for (i = 0; i < 2; i++) good[i] = nodes[i]->data_rx(1, bad[i], sizeof bad[i], &total[i]);
    CHECK(good[0] == total[0] && good[1] == total[1], "before the damage the layers hold %u of %u and %u of %u values", good[0], total[0], good[1], total[1]);
    from = t_us;
    for (t = 0; t < 9000U; t += 1U) {
        if (t % 10U == 0) { nodes[SE_N]->data_tx(2); nodes[EV_N]->data_tx(2); }
        crc_tamper(&g_crc[0], CRC_WRONG); crc_tamper(&g_crc[1], CRC_WRONG);
        run_ms(1);
    }
    for (i = 0; i < 2; i++) {
        good[i] = nodes[i]->data_rx(1, bad[i], sizeof bad[i], &total[i]);
        crc_nibbles(g_crc[i].other, from + 5000000UL, t_us, &last, &stage, &not_sent);
        INFO("%s: %u cycles with a wrong CRC; the receiver holds %u of the %u values from before, CrcStatus low nibble %X", g_crc[i].what, g_crc[i].tampered, good[i], total[i], (unsigned)last);
        CHECK(g_crc[i].tampered >= 3U, "%s: only %u cycles were changed", g_crc[i].what, g_crc[i].tampered);
        CHECK(last == 0x0E, "the receiver of %s reports %X for cycles whose CRC does not match, not E", g_crc[i].what, (unsigned)last);
        CHECK(stage == 3, "the receiver of %s left the data stage (status %d)", g_crc[i].what, stage);
    }
    for (i = 0; i < 2; i++) CHECK(good[i] == total[i], "node %u took values from cycles whose CRC does not match: it holds %u of the %u earlier ones: %s", i, good[i], total[i], bad[i]);
    vb_clear_faults();
    for (t = 0; t < 8000U; t += 10U) { nodes[SE_N]->data_tx(2); nodes[EV_N]->data_tx(2); run_ms(10); }
    for (i = 0; i < 2; i++) {
        good[i] = nodes[i]->data_rx(2, bad[i], sizeof bad[i], &total[i]);
        CHECK(good[i] == total[i], "node %u holds %u of the %u new values once the CRC matches again: %s", i, good[i], total[i], bad[i]);
    }
    CHECK(vb_frame_count(0) < 4000UL, "the bus model's frame log (4096 frames) is nearly full: the last frames may be missing from the check");
}

/* ---- LIN sleep and wake-up (J3068 10.1) ---------------------------------------------------------------------------------------------------- */

#define PICKER_RUN_SLEEP 11   /* RunSleep of SCHEDULE_PICKER (lin-cp.h) */

/* the go-to-sleep commands on the wire in [from, to): how many, and the time of the first; a command has first byte 00 (LIN 2.2A 2.6.3) */
static unsigned sleep_commands(unsigned long from_us, unsigned long to_us, unsigned long *first) {
    unsigned long n = vb_frame_count(0), i;
    unsigned k = 0;
    *first = 0;
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (!f || f->id != 60 || frame_start_us(f) < from_us || frame_start_us(f) >= to_us) continue;
        CHECK(f->nbytes == 9U && f->bytes[0] == 0U && f->bytes[1] == 0xFFU, "10.1: the go-to-sleep command does not carry 00 FF ...");
        if (!k) *first = frame_start_us(f);
        k++;
    }
    return k;
}
/* headers in [from, to), and the first of them */
static unsigned long headers_in(unsigned long from_us, unsigned long to_us, unsigned long *first) {
    unsigned long n = vb_frame_count(0), i, k = 0;
    *first = 0;
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (!f || frame_start_us(f) < from_us || frame_start_us(f) >= to_us) continue;
        if (!k) *first = frame_start_us(f);
        k++;
    }
    return k;
}
static unsigned said(unsigned node, const char *what) {   /* how often a node's console said it */
    const char *p = nodes[node]->hal->console;
    unsigned k = 0;
    while ((p = strstr(p, what)) != NULL) { k++; p += strlen(what); }
    return k;
}
/* runs for ms, and fails if S2 or the contactor closes meanwhile */
static void run_ms_open(unsigned long ms, const char *what) {
    unsigned long end = t_us + ms * 1000UL;
    unsigned bad = 0;
    while (t_us < end) { run_ms(1); if (nodes[SE_N]->hal->contactor[0] || nodes[EV_N]->hal->ev_state[0] == 'C') bad++; }
    CHECK(bad == 0, "%s: S2 or the contactor was closed for %u ms while the pair slept", what, bad);
}
/* from charging to sleep: the vehicle stops wanting to charge, EV_SLEEP_DELAY (60 s, 6 s on the bench: tools/build_pair.py) passes, the SE sends the command. Returns the time of the command */
static unsigned long to_sleep(void) {
    unsigned long t0 = t_us, t_cmd, t_awake, first;
    console_send(EV_N, ">EU:82:S#");
    run_ms(5500);
    CHECK(sleep_commands(t0, t_us, &first) == 0, "E3: the EV asked for sleep before its delay was over");
    run_ms(3000);
    t_awake = wire_value_since("EvAwake", 0, t0);
    CHECK(t_awake != 0 && t_awake >= t0 + MS(6000) && t_awake <= t0 + MS(6500), "E3, 10.1.1.1: EvAwake = 0 came %.1f s after the vehicle stopped wanting to charge", DT_MS(t_awake, t0) / 1e3);
    CHECK(pl.s2_open_us >= t0 && pl.s2_open_us < t_awake, "E4, 10.1.1.1: EvAwake = 0 was written before S2 opened");
    CHECK(sleep_commands(t0, t_us, &t_cmd) == 1, "S3, 10.1.1.2: not exactly one go-to-sleep command");
    CHECK(t_cmd >= t_awake && t_cmd <= t_awake + MS(1000), "S2: the command came %.0f ms after EvAwake = 0", DT_MS(t_cmd, t_awake));
    CHECK(headers_in(t_cmd + 1UL, t_us, &first) == 0, "S2, 10.1.1.2: headers after the go-to-sleep command");
    CHECK(nodes[SE_N]->schedule_picker(0) == PICKER_RUN_SLEEP, "the SE does not sleep (picker %u)", nodes[SE_N]->schedule_picker(0));
    INFO("EvAwake = 0 %.2f s after the vehicle stopped wanting to charge, the go-to-sleep command %.0f ms later", DT_MS(t_awake, t0) / 1e3, DT_MS(t_cmd, t_awake));
    return t_cmd;
}

/* REQ: J3068 10.1.1.1, J3068 10.1.1.2, J3068 10.1.1.3, J3068 10.1.2.1, J3068 10.1.2.2 */
static void sc_sleep_ev_wakes(void) {
    unsigned long t0, first, t_k;
    unsigned round;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    for (round = 0; round < 2; round++) {
        run_ms(1000);
        to_sleep();
        run_ms_open(20000, "asleep");
        t0 = t_us;
        console_send(EV_N, ">EU:82:C#");       /* the vehicle wants to charge again: the EV wakes the SE */
        run_ms(8000);
        CHECK(headers_in(t0, t_us, &first) > 0 && first >= t0 + MS(100) && first <= t0 + MS(600), "W1, W4, 10.1.2.2: the SE's first header came %.0f ms after the wish to charge", DT_MS(first, t0));
        t_k = when('K', 1, t0);
        CHECK(t_k != 0, "10.1.2: no charging within 8 s of the EV's wake-up");
        INFO("the EV wakes the SE: first header after %.0f ms, charging after %.0f ms", DT_MS(first, t0), DT_MS(t_k, t0));
    }
    CHECK(said(EV_N, "LIN sleep") == 2 && said(EV_N, "LIN wake") == 2 && said(SE_N, "LIN sleep") == 2 && said(SE_N, "LIN wake") == 2, "L5: sleeps and wake-ups of the EV %u, %u and of the SE %u, %u; two each were caused",
          said(EV_N, "LIN sleep"), said(EV_N, "LIN wake"), said(SE_N, "LIN sleep"), said(SE_N, "LIN wake"));
}

/* a response of the frame reaches `listener` with these bits of byte `index` flipped (10: the checksum), `times` times (-1: until vb_clear_faults) */
static void hear_wrong(unsigned id, unsigned listener, int index, unsigned mask, int times) {
    vb_fault_t f;
    memset(&f, 0, sizeof f);
    f.bus = 0; f.frame_no = -1; f.id = (int)id; f.byte_index = index; f.xor_mask = (l_u8)mask; f.and_mask = 0xFF; f.listeners = 1U << listener; f.remaining = times;
    CHECK(vb_add_fault(&f) >= 0, "no fault slot");
}
static int asleep_se(void) { return nodes[SE_N]->schedule_picker(0) == PICKER_RUN_SLEEP; }
static int charging(void) { return nodes[SE_N]->hal->contactor[0] && nodes[EV_N]->hal->ev_state[0] == 'C'; }
static unsigned ev_answers(unsigned long from_us, unsigned long to_us) {
    unsigned long n = vb_frame_count(0), i;
    unsigned k = 0;
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (f && f->nbytes && publisher_of(f->id) == 'E' && frame_start_us(f) >= from_us && frame_start_us(f) < to_us) k++;
    }
    return k;
}

/* The SE wakes the EV (10.1.3): it can supply again. The vehicle still does not want to charge, so the EV asks for sleep again at once: one cycle, no more */
/* REQ: J3068 10.1.3.1, J3068 10.1.3.2 */
static void sc_sleep_se_wakes(void) {
    unsigned long t0, first, t_cmd;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    to_sleep();
    run_ms_open(2000, "asleep");
    console_send(SE_N, ">EU:82:S#");           /* nothing to offer: no reason to wake anybody */
    run_ms_open(3000, "asleep");
    CHECK(asleep_se(), "the SE left its sleep because it has nothing to offer");
    t0 = t_us;
    console_send(SE_N, ">EU:82:C#");           /* it can supply again */
    run_ms_open(6000, "woken, the vehicle does not want to charge");
    CHECK(headers_in(t0, t_us, &first) > 0 && first <= t0 + MS(600), "10.1.3.1: the SE did not start schedule Ver within 0.6 s");
    CHECK(ev_answers(t0, t_us) > 0, "10.1.3.2: the EV did not answer the SE's headers");
    CHECK(sleep_commands(t0, t_us, &t_cmd) == 1 && t_cmd <= t0 + MS(2000), "W5: the EV did not ask for sleep again at once");
    CHECK(asleep_se(), "the pair does not sleep again");
    run_ms_open(4000, "asleep again");
    CHECK(headers_in(t_cmd + 1UL, t_us, &first) == 0, "L1: headers although nothing has changed");
    run_ms_open(30000, "asleep for good");       /* W7: the timed wake-up (12 s on the bench) is for a failed negotiation. This vehicle only does not want to charge */
    CHECK(said(SE_N, "LIN wake") == 1 && asleep_se(), "W7: the SE woke a vehicle that only does not want to charge");
    INFO("the SE wakes the EV: first header after %.0f ms, the EV does not want to charge, the second command after %.0f ms", DT_MS(first, t0), DT_MS(t_cmd, t0));
    t0 = t_us;
    console_send(EV_N, ">EU:82:C#");
    run_ms(8000);
    CHECK(charging(), "no charging after the vehicle wanted to again");
    CHECK(said(EV_N, "LIN sleep") == 2 && said(EV_N, "LIN wake ch A: 01") == 1 && said(EV_N, "LIN wake ch A: 03") == 1, "L5: the EV named its causes wrongly: %u sleeps, %u wake-ups by headers, %u of its own", said(EV_N, "LIN sleep"),
          said(EV_N, "LIN wake ch A: 01"), said(EV_N, "LIN wake ch A: 03"));
}

/* The go-to-sleep command does not reach the EV: it takes the silence after its request as agreed (10.7.1.2 "no sleep agreed" does not apply), and it can still wake the SE.
   Argument 1: the first block of wake-up signals is lost as well, and the second one (EV_WAKE_PAUSE later) does it. */
/* REQ: J3068 10.1.1.3, J3068 10.7.1.2 */
static void sc_sleep_command_lost(void) {
    unsigned long t0, first, t_cmd;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    hear_wrong(60, EV_N, 10, 0x01U, 1);
    t_cmd = to_sleep();
    run_ms_open(3000, "asleep");
    CHECK(said(EV_N, "LIN sleep ch A: 02") == 1 && said(EV_N, "LIN sleep") == 1, "E7: the EV did not take the silence for the SE's consent");
    run_ms_open(3000, "asleep");
    CHECK(headers_in(t_cmd + 1UL, t_us, &first) == 0, "headers during the sleep");
    t0 = t_us;
    if (g_param) vb_set_mute(EV_N, 1);
    console_send(EV_N, ">EU:82:C#");
    run_ms(3000);
    if (g_param) {
        CHECK(asleep_se() && headers_in(t0, t_us, &first) == 0, "the SE woke although the EV's signals were lost");
        vb_set_mute(EV_N, 0);
        run_ms(5000);
    }
    run_ms(6000);
    (void)headers_in(t0, t_us, &first);
    INFO("the SE's first header %.0f ms after the wish to charge", DT_MS(first, t0));
    CHECK(charging(), "W2: no charging %s", g_param ? "after a lost block of wake-up signals" : "after the EV's wake-up signals");
}

/* A station that never lets the EV sleep: it does not read EvStatus (its checksum is damaged on the way), so it never sees EvAwake = 0. After EV_SLEEP_GRACE the EV sleeps anyway and
   answers nothing; headers that go on do not wake it; headers after a silence of more than TnoLIN do. */
/* REQ: J3068 10.1.3.2 */
static void sc_sleep_without_consent(void) {
    unsigned long t0, t_awake, t_quiet, first;
    unsigned a;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    t0 = t_us;
    console_send(EV_N, ">EU:82:S#");
    run_ms(5000);                              /* the supply ends as usual */
    hear_wrong(3, SE_N, 10, 0x01U, -1);        /* from here on the SE reads neither EvStatus nor EvVersionList: it never knows that the EV asks */
    hear_wrong(1, SE_N, 10, 0x01U, -1);
    run_ms(2000);
    t_awake = wire_value_since("EvAwake", 0, t0);
    CHECK(t_awake != 0, "the EV did not ask for sleep");
    run_ms(9500);
    t_quiet = t_us;
    CHECK(said(EV_N, "LIN sleep ch A: 04") == 1, "N1: the EV did not go to sleep 10 s after its first request (sleeps: %u)", said(EV_N, "LIN sleep"));
    run_ms_open(6000, "the EV asleep, the station's headers go on");
    a = ev_answers(t_quiet, t_us);
    CHECK(headers_in(t_quiet, t_us, &first) > 200, "the station's headers stopped: nothing was shown");
    CHECK(a == 0, "N1: the sleeping EV answered %u headers", a);
    CHECK(said(EV_N, "LIN wake") == 0, "N2: headers that simply go on woke the EV");
    INFO("the EV asked at %.2f s and slept 10 s later; %lu headers without an answer since", t_awake / 1e6, headers_in(t_quiet, t_us, &first));
    vb_clear_faults();
    vb_set_mute(SE_N, 1);
    run_ms(2600);                              /* the station is silent for more than TnoLIN */
    vb_set_mute(SE_N, 0);
    t0 = t_us;
    run_ms(10000);                             /* if the SE starts over just after the EV has woken, the EV counts EV_SLEEP_DELAY again before it asks */
    CHECK(said(EV_N, "LIN wake ch A: 01") == 1, "N2: headers after a silence of more than TnoLIN did not wake the EV");
    CHECK(sleep_commands(t0, t_us, &first) == 1 && asleep_se(), "the station, which reads the request now, did not let the EV sleep");
    console_send(EV_N, ">EU:82:C#");
    run_ms(8000);
    CHECK(charging(), "no charging after the vehicle wanted to again");
}

/* The same station, but it pauses its headers for more than TnoLIN again and again. Each pause wakes the EV, which asks and sleeps again; after the third such sleep headers no longer
   wake it (N7), and its own wish still does: it answers the headers that are there, without a wake-up signal. (The bus log is full before the end: the consoles tell) */
/* REQ: J3068 10.1.3.2 */
static void sc_sleep_never_let(void) {
/* run on, and read the EV's console every 100 ms: it holds 4096 characters */
#define SLICES(ms) for (k = 0; k < (ms) / 100U; k++) { nodes[EV_N]->hal->console_len = 0; nodes[EV_N]->hal->console[0] = 0; run_ms(100); \
        own += said(EV_N, "LIN sleep ch A: 04"); by_headers += said(EV_N, "LIN wake ch A: 01"); by_wish += said(EV_N, "LIN wake ch A: 03"); }
    unsigned round, own = 0, by_headers = 0, by_wish = 0, k;
    unsigned long pulses;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    console_send(EV_N, ">EU:82:S#");
    run_ms(5000);
    hear_wrong(3, SE_N, 10, 0x01U, -1);
    hear_wrong(1, SE_N, 10, 0x01U, -1);
    SLICES(12500);
    for (round = 0; round < 4; round++) {
        CHECK(own == (round < 3 ? round + 1U : 3U), "round %u: the EV has gone to sleep by itself %u times", round, own);
        vb_set_mute(SE_N, 1);
        run_ms(2600);
        vb_set_mute(SE_N, 0);
        SLICES(12500);
    }
    CHECK(by_headers == 2, "N7: headers woke the EV %u times, 2 are expected: not after the third sleep", by_headers);
    vb_clear_faults();
    pulses = vb_events(SE_N)->count[LIN_WAKEUP_SIGNAL];
    console_send(EV_N, ">EU:82:C#");
    SLICES(9000);
    CHECK(by_wish == 1, "N4: the EV's own wish did not wake it");
    CHECK(vb_events(SE_N)->count[LIN_WAKEUP_SIGNAL] == pulses, "W1: a wake-up signal although headers are on the bus");
    CHECK(charging(), "N4: no charging after the vehicle wanted to again");
    INFO("the EV slept by itself %u times, headers woke it %u times, its own wish %u time", own, by_headers, by_wish);
#undef SLICES
}

/* A go-to-sleep command nobody asked for. Argument 0: while charging, from a station that stops its headers; 1: with a first byte other than 00, which is no such command (LIN 2.2A 2.6.3);
   2: with other values in bytes 2 to 8, which still is one */
/* REQ: J3068 10.1.1.3, J3068 10.7.1.1 */
static void sc_sleep_unasked(void) {
    static const l_u8 CMD[3][8] = { { 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }, { 1, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }, { 0, 1, 2, 3, 4, 5, 6, 7 } };
    unsigned long t0, t_open;
    unsigned counts = g_param != 1UL;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(1000);
    vb_set_mute(SE_N, 1);                      /* the station's schedule stops ... */
    run_ms(30);
    t0 = t_us;
    vb_script_frame(0, 1000, 60, CMD[g_param], 8);   /* ... and somebody sends the command */
    run_ms(1500);
    t_open = when('S', 'B', t0);
    CHECK(said(EV_N, "LIN sleep ch A: 03") == counts, "E8: the EV %s", counts ? "did not go to sleep" : "took a frame with another first byte for the command");
    if (counts) CHECK(t_open != 0 && t_open <= t0 + MS(3000), "E8, 10.7.1.1: S2 did not open within TEVopen (3 s) of the command");
    else CHECK(t_open == 0, "S2 opened");
    INFO("S2 opened %.0f ms after the command", DT_MS(t_open, t0));
    run_ms(1500);
    CHECK(when('S', 'B', t0) != 0 && when('S', 'B', t0) <= t0 + MS(3100), "10.7.1.1: S2 did not open within 3 s of the last header");
    vb_set_mute(SE_N, 0);
    run_ms(12000);
    CHECK(charging(), "10.1.3.2: the station's headers came back, and the pair does not charge");
}

/* The vehicle changes its mind around the moment of the go-to-sleep command: so many ms after the EV has begun to ask (the argument); 10000 more: the command does not reach the EV. The pair must charge again, whichever
   comes first (8.3.1.1; a command that crosses the wish is followed by a wake-up) */
/* REQ: J3068 8.3.1.1 */
static void sc_sleep_wish_crosses(void) {
    unsigned long t0, t_awake = 0;
    unsigned k;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    t0 = t_us;
    console_send(EV_N, ">EU:82:S#");
    for (k = 0; k < 9000U && !t_awake; k++) { run_ms(1); if (k % 5U == 0 && t_us > t0 + MS(5900)) t_awake = wire_value_since("EvAwake", 0, t0); }
    CHECK(t_awake != 0, "the EV did not ask");
    if (g_param >= 10000UL) hear_wrong(60, EV_N, 10, 0x01U, 1);
    run_ms(g_param % 10000UL);
    console_send(EV_N, ">EU:82:C#");
    run_ms(9000);
    INFO("wish %lu ms after the request was seen on the wire: %u sleeps and %u wake-ups of the SE, charging %d", g_param % 10000UL, said(SE_N, "LIN sleep"), said(SE_N, "LIN wake"), charging());
    CHECK(charging(), "L1: the pair does not charge although the vehicle wants to (wish %lu ms after the request)", g_param);
    CHECK(said(SE_N, "LIN sleep") <= 1, "the pair went round: %u sleeps", said(SE_N, "LIN sleep"));
}

/* EvAwake = 0 while the contactor is closed, which 10.1.1.1 does not allow: the SE keeps the supply and sends no command (10.1). The bit is changed on the way to the SE */
/* REQ: J3068 10.1.1.2 */
static void sc_sleep_asked_while_supplying(void) {
    unsigned long t0, next = 0, n, first;
    unsigned told = 0, k;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(1000);
    t0 = t_us;
    for (k = 0; k < 4000U; k++) {
        n = vb_frame_count(0);
        for (; next < n; next++) {
            const vb_frame_t *f = vb_frame(0, next);
            uint8_t heard[8];
            if (f->nbytes != 9U && next + 1U == n) break;
            if (f->id != 3 || f->nbytes != 9U || frame_start_us(f) < t0) continue;
            memcpy(heard, f->bytes, 8);
            heard[1] ^= 0x80U;                 /* EvAwake: bit 15 of the frame */
            hear_wrong(3, SE_N, 3, 0x80U, 1);
            hear_wrong(3, SE_N, 10, (unsigned)(lin_checksum_enhanced(f->pid, f->bytes, 8) ^ lin_checksum_enhanced(f->pid, heard, 8)), 1);
            told++;
        }
        run_ms(1);
    }
    CHECK(told > 20U, "only %u frames were changed", told);
    CHECK(charging(), "S4: the SE interrupted the supply on EvAwake = 0");
    CHECK(sleep_commands(t0, t_us, &first) == 0, "S4, 10.1: a go-to-sleep command with the contactor closed");
    INFO("%u EvStatus frames said EvAwake = 0 to the SE while it supplied", told);
}

/* The connector goes out while the pair sleeps, and comes back: a normal start. The argument: how long it is out (ms) */
/* REQ: J3068 9.4.1.2 */
static void sc_sleep_unplugged(void) {
    unsigned long t0, first;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    to_sleep();
    run_ms_open(1000, "asleep");
    console_send(EV_N, ">EU:82:C#");           /* the vehicle wants to charge at its next session, and the plug is pulled in the same moment */
    pl.cp_open = 1;
    run_ms(g_param ? g_param : 3000);
    t0 = t_us;
    pl.cp_open = 0;
    run_ms(9000);
    CHECK(headers_in(t0, t_us, &first) > 0, "no headers after the plug-in");
    CHECK(charging(), "U1: no charging within 9 s of a new plug-in after sleep");
}

/* Another maker's EV: it asks for sleep and sends its block of wake-up signals so many ms (the argument) after the end of the go-to-sleep command, as early as the bus allows. The SE must
   wake (10.1.2.2). Our own EV stays quiet here: its vehicle does not want to charge */
/* REQ: J3068 10.1.2.2 */
static void sc_sleep_early_signal(void) {
    unsigned long t0, t_cmd = 0, first, k;
    unsigned sent = 0;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(g_param / 100UL);                   /* moves the command against the SE's 20 ms pass */
    t0 = t_us;
    console_send(EV_N, ">EU:82:S#");
    for (k = 0; k < 9000UL && !t_cmd; k++) {
        const vb_frame_t *f;
        run_ms(1);
        f = vb_frame(0, vb_frame_count(0) - 1UL);
        if (f && f->id == 60 && f->nbytes == 9U && frame_start_us(f) >= t0) t_cmd = t_us;
    }
    CHECK(t_cmd != 0, "no go-to-sleep command");
    for (k = 0; k < 600UL; k++) {
        if (sent < 3U && k == g_param % 100UL + 200UL * sent && headers_in(t_cmd, t_us, &first) == 0) { vb_inject_pulse(0, 1, 417); sent++; }
        run_ms(1);
    }
    INFO("first signal %lu ms after the command: %u signals, the SE's first header %.0f ms after the command", g_param % 100UL, sent, headers_in(t_cmd, t_us, &first) ? DT_MS(first, t_cmd) : -1.0);
    CHECK(headers_in(t_cmd, t_us, &first) > 0 && first <= t_cmd + MS(500), "10.1.2.2: the SE did not wake within 0.5 s of a signal %lu ms after its command", g_param % 100UL);
}

/* The SE can supply again so many ms (the argument) after it has begun to go to sleep, so also while its command is on the way: one wake-up, however early the reason came (10.1.3.1) */
/* REQ: J3068 10.1.3.1 */
static void sc_sleep_supply_returns(void) {
    unsigned long t0, t_awake = 0, k;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    t0 = t_us;
    console_send(EV_N, ">EU:82:S#");
    run_ms(3000);
    console_send(SE_N, ">EU:82:S#");
    for (k = 0; k < 9000UL && !t_awake; k++) { run_ms(1); if (t_us > t0 + MS(5900)) t_awake = wire_value_since("EvAwake", 0, t0); }
    CHECK(t_awake != 0, "the EV did not ask");
    for (k = 0; k < 1000UL && said(SE_N, "LIN sleep") == 0; k++) run_ms(1);
    run_ms(g_param);
    CHECK(said(SE_N, "LIN sleep") == 1, "the SE had not begun to go to sleep: this moment shows nothing");
    console_send(SE_N, ">EU:82:C#");
    run_ms(6000);
    INFO("the SE can supply again %lu ms after it has begun to go to sleep: it slept %u times and woke for it %u times", g_param, said(SE_N, "LIN sleep"), said(SE_N, "LIN wake ch A: 04"));
    { unsigned long t_d = wire_value_since("EvStatusOp", 0, t0), t_b = when('S', 'B', t0);
      CHECK(t_d && t_b >= t_d && t_b <= t_d + MS(200), "9.7.4: both sides stop at once, and S2 opened %.0f ms after Deny_V", DT_MS(t_b, t_d)); }
    CHECK(said(SE_N, "LIN wake ch A: 04") == 1, "W3: the SE's reason to wake the EV was lost while it went to sleep");
    CHECK(said(SE_N, "LIN sleep") == 2 && asleep_se(), "W5: the EV, whose vehicle does not want to charge, was not let to sleep again");
}

/* A watchdog reset of the EV while the pair goes to sleep, sleeps or wakes (10.6.2, 10.1). The EV has forgotten the station, which sleeps: it wakes it by itself, because after its start it wants
   to charge. The argument: ms after the request; 100000 more: ms after the wish that ends the sleep */
/* REQ: J3068 10.6.2.1, J3068 10.1.2.1 */
static void sc_sleep_reset_ev(void) {
    static const unsigned long AT[] = { 0, 20, 100, 2500, 100005, 100020, 100040, 100300 };
    unsigned i;
    for (i = 0; i < sizeof AT / sizeof AT[0]; i++) {
        unsigned long t0, t_awake = 0, t_reset, k;
        bench_start(200);
        CHECK(run_to_charging(8000), "no charging within 8 s");
        t0 = t_us;
        if (AT[i] < 100000UL) {
            console_send(EV_N, ">EU:82:S#");
            for (k = 0; k < 9000UL && !t_awake; k++) { run_ms(1); if (t_us > t0 + MS(5900)) t_awake = wire_value_since("EvAwake", 0, t0); }
            CHECK(t_awake != 0, "the EV did not ask");
        } else {
            (void)to_sleep();
            run_ms(1000);
            console_send(EV_N, ">EU:82:C#");
        }
        run_ms(AT[i] % 100000UL);
        t_reset = t_us;
        CHECK(watchdog_reset(EV_N) > 0, "this build cannot clear a node's RAM");
        run_ms(12000);
        INFO("reset %lu ms after the %s: charging again after %.0f ms", AT[i] % 100000UL, AT[i] < 100000UL ? "request" : "wish", DT_MS(when('K', 1, t_reset), t_reset));
        CHECK(charging(), "L3: no charging within 12 s of a reset of the EV %lu ms after the %s", AT[i] % 100000UL, AT[i] < 100000UL ? "request" : "wish");
    }
}

/* A pair that cannot agree: the EV asks for sleep after its last restart, the SE agrees, and nobody wakes anybody without a new reason. A wake-up by the SE gives one more attempt, not four
   (a variant of the layer makes the pair incompatible) */
/* REQ: J3068 10.4.1, J3068 10.1.1.2 */
static void sc_sleep_after_failure(void) {
    unsigned long t0, first;
    unsigned k;
    bench_start(200);
    for (k = 0; k < 450U && !asleep_se(); k++) run_ms(100);
    CHECK(asleep_se(), "the SE never slept although the EV had used up its restarts");
    INFO("the pair sleeps %.1f s after the start", t_us / 1e6);
    CHECK(said(EV_N, "LIN sleep") == 1, "the EV went to sleep %u times", said(EV_N, "LIN sleep"));
    t0 = t_us;
    run_ms_open(8000, "asleep after a failed negotiation");
    CHECK(headers_in(t0 + MS(100), t_us, &first) == 0 && asleep_se(), "L2: the pair woke without a new reason");
    run_ms_open(20000, "one timed wake-up");   /* W7: 12 s after the sleep on the bench; the attempt takes 7 s */
    CHECK(said(SE_N, "LIN wake ch A: 07") == 1 && asleep_se(), "W7: %u timed wake-ups after a failed negotiation, one is expected, and sleep again", said(SE_N, "LIN wake ch A: 07"));
    run_ms_open(20000, "asleep for good");
    CHECK(said(SE_N, "LIN wake") == 1 && asleep_se(), "W7: a second timed wake-up in one connection");
    for (k = 0; k < 2U; k++) { nodes[k]->hal->console_len = 0; nodes[k]->hal->console[0] = 0; }
    console_send(SE_N, ">EU:82:S#");
    run_ms(200);
    console_send(SE_N, ">EU:82:C#");           /* the SE wakes the EV */
    t0 = t_us;
    for (k = 0; k < 300U && !said(EV_N, "LIN sleep"); k++) run_ms(100);
    INFO("woken by the SE, the EV sleeps again after %.1f s", (t_us - t0) / 1e6);
    CHECK(said(EV_N, "LIN sleep") == 1 && t_us - t0 < MS(11000), "W8: a wake-up by headers after a failed negotiation gave more than one attempt (%.1f s; one takes Tinit, 5 s, and the Error, 2 s)", (t_us - t0) / 1e6);
}

/* The SE goes to sleep by itself. The argument: 0 an internal fault, once its Error has been on the wire for 2 s (10.8.2.1); 1 nothing to offer for SE_SLEEP_DELAY (10 s on the bench). The
   vehicle still wants to charge, which is no new reason: nobody wakes until the SE can supply again */
/* REQ: J3068 10.8.2.1, J3068 10.1.3.1 */
static void sc_sleep_se_own_reason(void) {
    unsigned long t0, t_err, t_cmd, t_back;
    unsigned cause = g_param ? 9U : 8U;
    char text[32];
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(500);
    t0 = t_us;
    if (g_param) console_send(SE_N, ">EU:82:S#"); else CHECK(nodes[SE_N]->report_fault(1) == 1, "the call was refused");
    run_ms(g_param ? 20000 : 6000);
    CHECK(sleep_commands(t0, t_us, &t_cmd) == 1 && asleep_se(), "S5: the SE did not go to sleep by itself");
    if (g_param) {
        CHECK(pl.contactor_open_us >= t0 && t_cmd >= pl.contactor_open_us + MS(9900) && t_cmd <= pl.contactor_open_us + MS(10600), "S5: the command came %.1f s after the contactor opened, not 10 s", DT_MS(t_cmd, pl.contactor_open_us) / 1e3);
    } else {
        t_err = wire_value_since("SeStatusOp", 2, t0);
        CHECK(t_err && t_cmd >= t_err + MS(1800) && t_cmd <= t_err + MS(2600), "S5, 10.8.2.1: the command came %.1f s after the Error, not 2 s", DT_MS(t_cmd, t_err) / 1e3);
    }
    snprintf(text, sizeof text, "LIN sleep ch A: %02X", cause);
    CHECK(said(SE_N, text) == 1 && said(EV_N, "LIN sleep ch A: 03") == 1, "L5: the causes are named wrongly");
    run_ms_open(20000, "asleep, the SE cannot supply");
    CHECK(said(SE_N, "LIN wake") == 0 && said(EV_N, "LIN wake") == 0, "L2: somebody woke although nothing has changed");
    t_back = t_us;
    if (g_param) console_send(SE_N, ">EU:82:C#"); else (void)nodes[SE_N]->report_fault(0);
    run_ms(8000);
    CHECK(charging() && said(SE_N, "LIN wake ch A: 04") == 1, "W3: no charging within 8 s of the moment the SE can supply again");
    INFO("asleep %.1f s after the reason, charging %.1f s after it was gone", DT_MS(t_cmd, t0) / 1e3, DT_MS(when('K', 1, t_back), t_back) / 1e3);
}

/* The EV closes S2 while the SE sleeps: a change of CP level 9 to 6 wakes the SE (J1772 6.4.8.1), and the contactor stays open. The argument: how long S2 is closed (ms); 10 is shorter than the
   pilot filter: no wake-up */
/* REQ: J3068 9.4.1.2 */
static void sc_sleep_s2_toggle(void) {
    unsigned long t0, first;
    unsigned woken;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    to_sleep();
    run_ms_open(1000, "asleep");
    t0 = t_us;
    pl.force_on = 1; pl.force_volts = 6.0;
    run_ms_open(g_param, "S2 closed at a sleeping SE");
    pl.force_on = 0;
    run_ms_open(3000, "after the toggle");
    woken = said(SE_N, "LIN wake ch A: 06");
    CHECK(woken == (g_param > 100UL), "W9: S2 closed for %lu ms woke the SE %u times", g_param, woken);
    if (g_param > 100UL) CHECK(headers_in(t0, t_us, &first) > 0 && first <= t0 + MS(700), "W9, W4: no schedule Ver within TSEstart of the toggle");
    run_ms_open(4000, "the vehicle does not want to charge");
    CHECK(asleep_se(), "W5: the pair does not sleep again");
    console_send(EV_N, ">EU:82:C#");
    run_ms(8000);
    CHECK(charging(), "no charging after the vehicle wanted to again");
}

/* CP level 0 with the connector in (10.5.1.1). The argument: 0 the SE loses its power while charging; 1 CP level 0 for 5 s while the pair sleeps, the SE keeps its power, and the vehicle wants to
   charge again meanwhile; 2 CP switches between 0 and 9 five times */
/* REQ: J3068 10.5.1.1, J3068 10.5.1.2 */
static void sc_sleep_power_loss(void) {
    unsigned long t0, pulses;
    unsigned k;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    if (g_param == 1UL) to_sleep();
    run_ms(500);
    pulses = vb_events(SE_N)->count[LIN_WAKEUP_SIGNAL];
    for (k = 0; k < (g_param == 2UL ? 5U : 1U); k++) {
        t0 = t_us;
        pl.cp_short = 1;
        if (g_param != 1UL) vb_set_mute(SE_N, 1);
        run_ms(g_param == 2UL ? 1800 : 5000);
        CHECK(nodes[EV_N]->hal->ev_state[0] == 'B', "10.5.1.1: S2 is closed at CP level 0");
        if (g_param == 1UL) console_send(EV_N, ">EU:82:C#");
        run_ms(200);
        CHECK(said(EV_N, "LIN wake") == k, "P1: something other than the pilot woke the EV at CP level 0");
        pl.cp_short = 0;
        if (g_param != 1UL) vb_set_mute(SE_N, 0);
        run_ms(g_param == 2UL ? 1500 : 300);
        CHECK(said(EV_N, "LIN wake ch A: 05") == k + 1U, "P3, P4: %u starts of the EV after %u returns of the pilot", said(EV_N, "LIN wake ch A: 05"), k + 1U);
    }
    if (g_param != 1UL) CHECK(said(EV_N, "LIN sleep ch A: 06") == k, "P1: the EV went to sleep %u times for %u power losses", said(EV_N, "LIN sleep ch A: 06"), k);
    run_ms(9000);
    CHECK(charging(), "10.5.1.1, 10.5.1.2: no charging within 9 s of the pilot's return");
    if (g_param != 1UL) CHECK(vb_events(SE_N)->count[LIN_WAKEUP_SIGNAL] == pulses, "P3: a wake-up signal to an SE that starts by itself");
    (void)t0;
}

/* An EV that never writes EvAwake = 1 (a variant; early public builds keep it at 0 after a time-out). The SE negotiates first and the pair charges; when the vehicle pauses, nothing comes of the
   session any more and after 3 s the SE lets it sleep */
/* REQ: J3068 10.1.1.2 */
static void sc_sleep_stuck_request(void) {
    unsigned long t0, t_cmd, t_s2;
    bench_start(200);
    CHECK(run_to_charging(8000), "the SE put an EV to sleep that asks for it from its first answer on and wants to charge");
    run_ms(5000);
    CHECK(charging(), "the supply did not last");
    t0 = t_us;
    console_send(EV_N, ">EU:82:S#");
    run_ms(10500);                           /* up to 5 s for the current to fall (9.7.4.1), then S2 opens, and 3 s later the SE sends the command */
    t_s2 = when('S', 'B', t0);
    CHECK(t_s2 != 0UL, "9.7.4: S2 did not open");
    CHECK(sleep_commands(t0, t_us, &t_cmd) == 1, "10.1.1.2: the SE does not let this EV sleep");
    INFO("the command %.1f s after S2 opened", DT_MS(t_cmd, t_s2) / 1e3);
    CHECK(t_cmd >= t_s2 + MS(2900) && t_cmd <= t_s2 + MS(4000), "the command came %.1f s after S2 opened, not about 3 s", DT_MS(t_cmd, t_s2) / 1e3);
}

/* A vehicle whose controllers do not answer. The EV asks for sleep as usual. When the SE wakes it, it asserts the vehicle's wake line and waits EV_SLEEP_DELAY for an answer: none comes in the first
   round, in the second the vehicle wants to charge. (The line is also asserted for the first 60 s of a connection, so this begins after them) */
/* REQ: J3068 10.1.3.2 */
static void sc_sleep_vehicle_silent(void) {
    unsigned round, line = 0;
    unsigned long t0;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(60000);
    CHECK(!nodes[EV_N]->hal->vmu_wakeup, "the wake line is still asserted: this shows nothing");
    CHECK(nodes[EV_N]->set_vehicle(2) == 1, "the call was refused");
    run_ms(9000);
    CHECK(asleep_se() && !nodes[EV_N]->hal->vmu_wakeup, "E1: the pair does not sleep although the vehicle is silent");
    for (round = 0; round < 2U; round++) {
        console_send(SE_N, ">EU:82:S#"); run_ms(300);
        t0 = t_us;
        console_send(SE_N, ">EU:82:C#");       /* the station has energy again */
        run_ms(1500);
        line = nodes[EV_N]->hal->vmu_wakeup;
        CHECK(line, "W5: the vehicle's wake line is not asserted");
        run_ms(3500);
        CHECK(!asleep_se(), "W5: the EV did not give the vehicle time to answer (%.1f s)", DT_MS(t_us, t0) / 1e3);
        if (round == 1U) { CHECK(nodes[EV_N]->set_vehicle(0) == 1, "the call was refused"); break; }
        run_ms(4000);
        CHECK(asleep_se() && !nodes[EV_N]->hal->vmu_wakeup, "W5: no sleep after EV_SLEEP_DELAY without an answer, or the wake line still asserted");
    }
    run_ms(6000);
    CHECK(charging(), "W5: no charging although the vehicle has answered that it wants to");
}

/* A PWM station without LIN: there is nobody to ask. The vehicle does not want to charge, so the EV sleeps with S2 open while the pilot oscillates (state B2). Edges that go on do not wake it; a pilot
   that was steady and begins to oscillate does (J1772 Appendix E, transition 14), and so does the vehicle, without a LIN wake-up signal. S2 stays open all the time */
static void sc_sleep_on_pwm(void) {
    unsigned long pulses;
    bench_start(200);
    vb_set_mute(SE_N, 1);
    pl.station_pwm = 530;                      /* about 32 A */
    console_send(EV_N, ">EU:82:S#");
    run_ms_open(5000, "state B2");
    CHECK(said(EV_N, "LIN sleep") == 0, "the EV slept before EV_SLEEP_DELAY");
    run_ms_open(3000, "state B2");
    CHECK(said(EV_N, "LIN sleep ch A: 07") == 1, "N3: the EV does not sleep on an oscillating pilot");
    run_ms_open(20000, "asleep in state B2");
    CHECK(said(EV_N, "LIN wake") == 0, "N3: edges that go on woke the EV");
    pl.station_pwm = 0;
    run_ms_open(3000, "a steady pilot");
    CHECK(said(EV_N, "LIN wake") == 0, "a steady pilot woke the EV");
    pl.station_pwm = 530;
    run_ms_open(1000, "B1 to B2");
    CHECK(said(EV_N, "LIN wake ch A: 05") == 1, "N4: B1 to B2 did not wake the EV");
    run_ms_open(7000, "state B2");
    CHECK(said(EV_N, "LIN sleep ch A: 07") == 2, "the EV does not sleep again");
    pulses = vb_events(SE_N)->count[LIN_WAKEUP_SIGNAL];
    console_send(EV_N, ">EU:82:C#");
    run_ms(1000);
    CHECK(said(EV_N, "LIN wake ch A: 03") == 1, "N4: the vehicle's wish did not wake the EV");
    CHECK(vb_events(SE_N)->count[LIN_WAKEUP_SIGNAL] == pulses, "N4: a LIN wake-up signal on a PWM pilot");
}

/* The simulated battery (a build option): full after 5 s of charging in this variant. The EV stops, asks for sleep, and stays asleep; the next connection charges again */
/* REQ: J3068 10.1.1.1 */
static void sc_sleep_battery_full(void) {
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(3000);
    CHECK(charging(), "the battery was full too early");
    run_ms(11500);
    CHECK(!charging() && asleep_se() && said(EV_N, "LIN sleep ch A: 01") == 1, "E1: a full battery did not end in sleep");
    run_ms_open(10000, "asleep with a full battery");
    unplug(); run_ms(3000); plug_in(0x66);
    run_ms(4000);                              /* charging starts after about 1 s and goes on for 5 s */
    CHECK(charging(), "U1: the next connection does not charge");
}

/* The user ends the session while the pair sleeps, or during a power loss (argument 1). Built with an inlet lock (a variant): the lock is open within Tunlock (3 s) (10.1.1.4, 9.8.1.1, 10.5.1.3), and LIN
   does not wake for it */
/* REQ: J3068 10.1.1.4, J3068 10.5.1.3 */
static void sc_sleep_user_unlocks(void) {
    unsigned long k, t_drive = 0, t0 = 0;
    int drive, last = -1;
    bench_start(200);
    for (k = 0; k < 40000UL; k++) {            /* the lock follows its drive after 200 ms */
        run_ms(1);
        drive = (int)nodes[EV_N]->hal->lock_drive[0];
        if (drive != last) { last = drive; t_drive = t_us; }
        if (t_us - t_drive >= MS(200) && drive == HAL_LOCK_LOCK) nodes[EV_N]->hal->lock_state[0] = HAL_LOCK_LOCKED;
        if (t_us - t_drive >= MS(200) && drive == HAL_LOCK_UNLOCK) nodes[EV_N]->hal->lock_state[0] = HAL_LOCK_UNLOCKED;
        if (k == 9000UL) {
            CHECK(charging() && nodes[EV_N]->hal->lock_state[0] == HAL_LOCK_LOCKED, "not charging with the lock closed: this shows nothing");
            if (g_param) { pl.cp_short = 1; vb_set_mute(SE_N, 1); } else console_send(EV_N, ">EU:82:S#");
        }
        if (k == 19000UL) {
            CHECK(said(EV_N, "LIN sleep") == 1, "the EV does not sleep");
            t0 = t_us;
            console_send(EV_N, ">EU:85:S#");
        }
        if (k == 22000UL) break;
    }
    CHECK(t0 && nodes[EV_N]->hal->lock_state[0] == HAL_LOCK_UNLOCKED, "U2, 10.1.1.4: the inlet is still locked 3 s after the user ended the session");
    CHECK(said(EV_N, "LIN wake") == 0, "U2: LIN woke for it");
}

/* ---- the inlet's lock and its stop button (variants built with them; lock.c) ------------------------------------------------------------------ */
static void fit_the_lock(unsigned needs_ms) { pl.lock.fitted = 1; pl.lock.needs_ms = needs_ms; }
static void press(unsigned long ms) { nodes[EV_N]->hal->stop_button[0] = true; run_ms(ms); nodes[EV_N]->hal->stop_button[0] = false; }

/* The lock in a session: locked before EvStatusOp = Permit_V (9.7.2.1); a stop on the console opens it, not before S2 has been open for 3 s; again; the user's end (>EU:85) and an unplug. The argument: how long the lock
   has to be driven (ms), 1000 more: its switch says nothing while it moves */
/* REQ: J3068 9.7.2.1, J3068 9.8.2.2 */
static void sc_lock_session(void) {
    unsigned long t0, t_l, t_permit, t_s2;
    bench_start(200);
    fit_the_lock((unsigned)(g_param % 1000UL)); pl.lock.silent = g_param >= 1000UL;
    CHECK(run_to_charging(10000), "no charging within 10 s");
    t_l = when('L', 1, 0); t_permit = wire_value_since("EvStatusOp", 1, 0);
    INFO("locked %.0f ms after the plug-in, Permit_V on the wire after %.0f ms", DT_MS(t_l, MS(200)), DT_MS(t_permit, MS(200)));
    CHECK(t_l && t_permit > t_l, "9.7.2.1: Permit_V went out %.0f ms before the inlet was locked", DT_MS(t_l, t_permit));
    run_ms(3000);
    t0 = t_us; console_send(EV_N, ">EU:82:S#"); run_ms(12000);
    t_s2 = when('S', 'B', t0); t_l = when('L', 0, t0);
    INFO("a stop: S2 open after %.0f ms, the inlet after %.0f ms", DT_MS(t_s2, t0), DT_MS(t_l, t0));
    CHECK(t_s2 && t_l >= t_s2 + MS(3000) && t_l <= t_s2 + MS(3000) + MS(g_param % 1000UL) + MS(1600), "the inlet opened %.0f ms after S2, not after TSEopen (3 s)", DT_MS(t_l, t_s2));
    console_send(EV_N, ">EU:82:C#"); run_ms(6000);
    CHECK(both_charge() && pl.lock.locked, "no charging after the stop");
    t0 = t_us; console_send(EV_N, ">EU:85:S#"); run_ms(12000);
    CHECK(when('L', 0, t0) && !pl.lock.locked && !both_charge(), "9.8.2.2: the inlet is locked after the user has ended the session");
    unplug(); run_ms(3000); plug_in(0x66); run_ms(8000);
    CHECK(both_charge(), "no charging after a new plug-in");
    INFO("%u pulses of %.0f to %.0f ms, at least %.0f ms apart", pl.lock.pulses, pl.lock.shortest_us / 1e3, pl.lock.longest_us / 1e3, pl.lock.gap_us / 1e3);
    CHECK(pl.lock.shortest_us >= MS(490) && pl.lock.longest_us <= MS(520) && pl.lock.gap_us >= MS(1000), "the pulses are not as configured");
}

/* The wish to charge comes back so many ms (the argument) after the EV has begun to open the inlet: the lock may still read locked, and S2 does not close before the inlet has been locked again */
/* REQ: J3068 9.7.2.1 */
static void sc_lock_wanted_while_it_opens(void) {
    unsigned long t0, k;
    bench_start(200);
    fit_the_lock(300); pl.tell = 1;          /* a quick stop: the link does not sleep before the inlet opens */
    CHECK(run_to_charging(10000), "no charging within 10 s");
    run_ms(1000);
    console_send(EV_N, ">EU:82:S#");
    for (k = 0; k < 10000UL && pl.lock.drive != HAL_LOCK_UNLOCK; k++) run_ms(1);
    CHECK(k < 10000UL, "the EV does not open the inlet");
    run_ms(g_param);
    t0 = t_us; console_send(EV_N, ">EU:82:C#"); run_ms(6000);
    CHECK(both_charge() && pl.lock.locked, "no charging after the wish has come back");
    CHECK(when('S', 'C', t0) > when('L', 1, t0) && when('L', 1, t0), "9.7.2.1: S2 closed before the inlet was locked again");
}

/* A lock that never locks: no Permit_V, no charging, code 23h, five pulses, one that opens the inlet and no more; a new plug-in with a sound lock charges. Argument 1: it is locked and does not open: tried again for ever, more slowly after five pulses */
/* REQ: J3068 9.7.2.1, J3068 9.8.1.1 */
static void sc_lock_jammed(void) {
    unsigned n;
    bench_start(200);
    fit_the_lock(300);
    if (g_param) {
        CHECK(run_to_charging(10000), "no charging within 10 s");
        run_ms(1000); pl.lock.jammed = 1; pl.lock.pulses = 0;
        console_send(EV_N, ">EU:85:S#"); run_ms(40000);
        INFO("the inlet does not open: %u pulses in 40 s", pl.lock.pulses);
        CHECK(pl.lock.pulses >= 6U && pl.lock.pulses <= 9U && said(EV_N, "does not unlock") == 1, "%u pulses in 40 s", pl.lock.pulses);
        pl.lock.jammed = 0; run_ms(12000);
        CHECK(!pl.lock.locked, "it did not go on trying");
            return;
    }
    pl.lock.jammed = 1;
    run_ms(40000);
    n = pl.lock.pulses;
    INFO("the inlet does not lock: %u pulses in 40 s", n);
    CHECK(n == 6U && said(EV_N, "does not lock") == 1, "%u pulses, not 5 and one that opens the inlet", n);
    CHECK(wire_value_since("EvStatusOp", 1, 0) == 0, "9.7.2.1: Permit_V with an inlet that is not locked");
    CHECK(said(EV_N, ">IA:E:23:S") == 1 && said(SE_N, ">IA:E:23:S") == 1, "Table 15, 23h: the SE does not know that the inlet does not lock");
    CHECK(!nodes[SE_N]->hal->contactor[0], "the contactor closed with an open inlet");
    unplug(); pl.lock.jammed = 0; run_ms(3000); plug_in(0x66); run_ms(8000);
    CHECK(both_charge(), "no charging with a sound lock after a new plug-in");
}

/* S2 has closed so many times with the pin out */
static unsigned s2_closed_with_the_pin_out(unsigned long t0) {
    unsigned i, n = 0; int pin = 0;
    for (i = 0; i < nchg; i++) {
        if (chg[i].what == 'L') pin = chg[i].value;
        else if (chg[i].what == 'S' && chg[i].value == 'C' && !pin && chg[i].t_us >= t0) n++;
    }
    return n;
}

/* The pin moves and the lock's switch has failed: the argument's tens 1, it always says open, 2, it says nothing. The EV does not charge, says so, and lets go of the connector. Then (the units) 0 the user asks for the
   connector on the console, 1 presses the button, 2 nobody asks: the pin is out in the end */
/* REQ: J3068 9.7.2.1, J3068 9.8.1.1 */
static void sc_lock_switch_fails(void) {
    unsigned who = (unsigned)(g_param % 10UL), n;
    bench_start(200); fit_the_lock(300); pl.lock.stuck = 1 + (int)(g_param / 10UL == 1UL ? HAL_LOCK_UNLOCKED : HAL_LOCK_NOT_KNOWN);
    run_ms(16000); n = pl.lock.pulses;
    INFO("16 s after the start: %u pulses, the pin is %s", n, pl.lock.locked ? "in" : "out");
    CHECK(said(EV_N, "does not lock") == 1 && !both_charge() && s2_closed_with_the_pin_out(0) == 0U, "it charges, or does not say that the inlet does not lock");
    CHECK(!pl.lock.locked && n == 6U, "a failed switch holds the connector: %u pulses", n);
    if (who == 0U) console_send(EV_N, ">EU:85:S#"); else if (who == 1U) press(200);
    run_ms(60000);
    CHECK(!pl.lock.locked && !both_charge(), "the connector is trapped, or the pair charges");
}

/* The switch says "locked" for ever, from a moment in the first session on. A stop opens the inlet; so many ms later (the argument) the wish to charge comes back: S2 does not close with the pin out */
/* REQ: J3068 9.7.2.1 */
static void sc_lock_switch_says_locked(void) {
    unsigned long t0;
    bench_start(200); fit_the_lock(300); CHECK(run_to_charging(10000), "no charging within 10 s"); run_ms(1000);
    pl.lock.stuck = 1 + (int)HAL_LOCK_LOCKED;
    console_send(EV_N, ">EU:82:S#"); run_ms(g_param); t0 = t_us;
    console_send(EV_N, ">EU:82:C#"); run_ms(12000);
    CHECK(s2_closed_with_the_pin_out(0) == 0U, "9.7.2.1: S2 closed with the inlet open, because a failed switch says locked");
    CHECK(both_charge() && pl.lock.locked, "no charging %.0f s after the wish has come back", DT_MS(t_us, t0) / 1e3);
}

/* No connector, and the lock does not say that it is open: the argument 1 it says locked, 2 nothing, 3 the pin is in and jammed. It is tried a few times, then slowly, and said once */
/* REQ: J3068 9.8.1.1 */
static void sc_lock_without_a_connector(void) {
    unsigned n;
    bench_start(200); fit_the_lock(300); unplug();
    if (g_param == 3UL) { pl.lock.locked = 1; pl.lock.jammed = 1; } else pl.lock.stuck = 1 + (int)(g_param == 1UL ? HAL_LOCK_LOCKED : HAL_LOCK_NOT_KNOWN);
    run_ms(5000); n = pl.lock.pulses; run_ms(60000); n = pl.lock.pulses - n;
    INFO("%u pulses in a minute", n);
    CHECK(n >= 4U && n <= 10U && said(EV_N, "does not unlock") == 1, "%u pulses in a minute without a connector, \"does not unlock\" said %u times", n, said(EV_N, "does not unlock"));
}

/* The button, and 20 s later another reason not to charge: 0 the user asks on the console as well, 1 an ordinary stop on the console, 2 the vehicle wants no more. The inlet opens once and stays open; without that reason
   the pair charges again */
/* REQ: J3068 9.8.1.1 */
static void sc_stop_button_and_more(void) {
    unsigned long t0; unsigned i, moves = 0;
    bench_start(200); fit_the_lock(300); CHECK(run_to_charging(10000), "no charging within 10 s"); run_ms(1000);
    t0 = t_us; press(200); run_ms(20000);
    if (g_param == 0UL) console_send(EV_N, ">EU:85:S#"); else if (g_param == 1UL) console_send(EV_N, ">EU:82:S#"); else CHECK(nodes[EV_N]->set_vehicle(1) == 1, "not taken");
    run_ms(60000);
    for (i = 0; i < nchg; i++) if (chg[i].what == 'L' && chg[i].t_us > t0) moves++;
    CHECK(moves == 1U && !pl.lock.locked && !both_charge(), "the inlet moved %u times, and it is %s", moves, pl.lock.locked ? "locked" : "open");
    if (g_param != 1UL) return;
    console_send(EV_N, ">EU:82:C#"); run_ms(8000);
    CHECK(pl.lock.locked && both_charge(), "no charging after the last reason has gone");
}

/* The button is pressed with no connector in; so many ms later (the argument) one is plugged in: it charges as after any plug-in */
/* REQ: J3068 9.8.1.1 */
static void sc_stop_button_before_the_plug_in(void) {
    unsigned long t0;
    bench_start(200); fit_the_lock(300); CHECK(run_to_charging(10000), "no charging within 10 s"); run_ms(1000);
    console_send(EV_N, ">EU:85:S#"); run_ms(9500); unplug(); run_ms(4000);
    press(200); run_ms(g_param); t0 = t_us; plug_in(0x66); run_ms(5000);
    CHECK(said(EV_N, "stop button") == 1, "the press was not seen: this shows nothing");
    CHECK(both_charge(), "no charging within 5 s of the plug-in");
    INFO("charging %.0f ms after the plug-in", DT_MS(when('K', 1, t0), t0));
}

/* The product tells the load current. An ordinary stop of the EV ends when at most 1 A flows, and EvPresentCurrentX carries the current */
/* REQ: J3068 9.7.4.1, J3068 8.3.12.1 */
static void sc_ev_tells_its_current(void) {
    unsigned long t0, t_deny;
    bench_start(200); charge_with_load(30.0, 20.0); pl.tell = 1;
    CHECK(run_to_charging(8000), "no charging within 8 s"); run_ms(4000);
    CHECK(last_wire_value("EvPresentCurrentL1") == 30U, "8.3.12.1: EvPresentCurrentL1 = %u on the wire, the load is %.1f A", last_wire_value("EvPresentCurrentL1"), load_max());
    t0 = t_us; console_send(EV_N, ">EU:82:S#"); run_ms(7000);
    t_deny = wire_signal_time("EvStatusOp", 0, t0);
    INFO("30 A at 20 A/s: Deny_V %.0f ms after the stop, %.1f A when the contactor opened", DT_MS(t_deny, t0), pl.load_at_contactor_open);
    CHECK(t_deny > t0 + MS(1400) && t_deny < t0 + MS(1800), "9.7.4.1: Deny_V %.0f ms after the stop; the load needs 1450 ms to 1 A", DT_MS(t_deny, t0));
    CHECK(pl.load_at_contactor_open <= 1.0 && pl.load_at_s2_open <= 1.0, "9.7.4.1: %.1f A at the contactor, %.1f A at S2", pl.load_at_contactor_open, pl.load_at_s2_open);
    CHECK(last_wire_value("EvPresentCurrentL1") <= 1U, "8.3.12.1: EvPresentCurrentL1 = %u after the stop", last_wire_value("EvPresentCurrentL1"));
}

/* The EV ends the charging by itself, here because its simulated battery is full (a variant: after 5 s with S2 closed) or, with the argument 1 and a build that asks for consent, because the vehicle has not said
   yes for EV_SLEEP_DELAY, at 40 moments of the schedule and with 30 A flowing. A stop that begins inside the tick
   is as ordinary as one from the console: Deny_V goes out, and the contactor opens, at 1 A at most */
/* REQ: J3068 9.7.4.1 */
static void sc_ev_stops_by_itself(void) {
    unsigned k, early = 0, cut = 0, none = 0, silent = 0, late = 0; double worst = 0, latest = -1e9;
    for (k = 0; k < 40U; k++) {
        unsigned long t0, i; double at_deny = -1.0;
        bench_start(200); charge_with_load(30.0, 20.0); pl.tell = 1;
        if (g_param) { run_ms(400); (void)nodes[EV_N]->consent(1); (void)nodes[EV_N]->set_vehicle(0); }
        if (!run_to_charging(8000)) { none++; continue; }
        run_ms(1000);
        if (g_param) { run_ms(3000UL + 7UL * k); (void)nodes[EV_N]->set_vehicle(1); }
        else { console_send(EV_N, ">EU:82:S#"); run_ms(3000UL + 7UL * k); console_send(EV_N, ">EU:82:C#"); }   /* moves the end against the schedule */
        run_ms(1000); t0 = t_us;
        for (i = 0; i < 9000UL && !(pl.contactor_open_us >= t0); i++) { run_ms(1); if (at_deny < 0 && wire_value_since("EvStatusOp", 0, t0)) at_deny = load_max(); }
        if (!(pl.contactor_open_us >= t0) || at_deny < 0) { none++; continue; }
        if (at_deny > 1.0) early++;
        if (pl.load_at_contactor_open > 1.0) cut++;
        if (at_deny > worst) worst = at_deny;
        run_ms(300);                            /* S2 may open after the contactor */
        { double lead = DT_MS(wire_value_since("EvStatusOp", 0, t0), pl.s2_open_us); if (lead > latest) latest = lead; if (lead > 0) silent++; }
        { unsigned long t_b = when('S', 'B', t0), t_d = wire_value_since("EvStatusOp", 0, t0); if (!t_b || (t_d && t_b > t_d + MS(200))) late++; }
    }
    INFO("40 ends: %u times Deny_V with more than 1 A, at up to %.1f A; the contactor opened %u times under load", early, worst, cut);
    CHECK(none == 0, "%u rounds without charging or without an end: this shows nothing", none);
    CHECK(early == 0 && cut == 0, "9.7.4.1: Deny_V went out at up to %.1f A in %u of 40 ends, and the contactor opened under load in %u", worst, early, cut);
    CHECK(silent == 0, "9.7.4: S2 opened before Deny_V was on the wire in %u of 40 ends, by up to %.0f ms", silent, latest);
    CHECK(late == 0, "9.7.4: S2 was not open 200 ms after Deny_V in %u of 40 ends", late);
}

/* A stop of the EV that is taken back within its first 180 ms, with a charger that follows the limit at 2 000 A/s: the contactor never opens while S2 stays closed, and never above 1 A; the pair charges in the end */
/* REQ: J3068 9.7.4.1, J3068 9.7.4.2 */
static void sc_ev_stop_taken_back(void) {
    unsigned k, cut = 0, opened = 0, lost = 0; double worst = 0;
    for (k = 1; k < 180U; k += 4U) {
        unsigned long t0, t_k, t_s2;
        bench_start(200); charge_with_load(30.0, 2000.0); pl.tell = 1;
        if (!run_to_charging(8000)) { lost++; continue; }
        run_ms(1500U + k % 7U); t0 = t_us;
        console_send(EV_N, ">EU:82:S#"); run_ms(k); console_send(EV_N, ">EU:82:C#"); run_ms(4000);
        t_k = pl.contactor_open_us >= t0 ? pl.contactor_open_us : 0; t_s2 = when('S', 'B', t0);
        if (t_k) { opened++; if (pl.load_at_contactor_open > worst) worst = pl.load_at_contactor_open; if (!t_s2 || t_s2 > t_k + MS(200)) cut++; }
        if (!both_charge()) lost++;
    }
    INFO("45 moments: the contactor opened in %u, at up to %.1f A", opened, worst);
    CHECK(opened >= 3U && opened <= 42U, "the moments do not lie around Deny_V: %u", opened);
    CHECK(cut == 0U && worst <= 1.0, "9.7.4.1: the contactor opened %u times while S2 stayed closed, at up to %.1f A", cut, worst);
    CHECK(lost == 0U, "not charging in the end in %u cases", lost);
}

/* The SE stops for a short fault, and before S2 is open the user of the EV stops, too: the EV says so at once, and the SE, ready again, does not close its contactor for it. 15 pairs of moments, the end of the fault at least 200 ms after the user's stop */
/* REQ: J3068 9.7.4.1 */
static void sc_ev_stops_after_the_se(void) {
    unsigned a, b, again = 0, late = 0, lost = 0; double worst = 0;
    for (b = 100; b <= 500U; b += 200U) for (a = b + 200U; a <= 900U; a += 100U) {     /* the fault lasts a ms; the user stops b ms after it began */
        unsigned long t0, t_u, t_d;
        bench_start(200);                          /* nobody tells the EV its current: beside an SE that supplies it would wait 5 s */
        if (!run_to_charging(8000)) { lost++; continue; }
        run_ms(1500); t0 = t_us; (void)nodes[SE_N]->report_fault(1);
        run_ms(b); console_send(EV_N, ">EU:82:S#"); t_u = t_us;
        run_ms(a - b); (void)nodes[SE_N]->report_fault(0);
        run_ms(3000);
        t_d = wire_value_since("EvStatusOp", 0, t_u);
        if (when('K', 1, t0)) { again++; INFO("fault for %u ms, stop after %u: closed again at %.0f ms, open at %.0f, Deny_V at %.0f, S2 open at %.0f", a, b, DT_MS(when('K', 1, t0), t0), DT_MS(when('K', 0, when('K', 1, t0)), t0), DT_MS(t_d, t0), DT_MS(when('S', 'B', t0), t0)); }
        if (!t_d || t_d > t_u + MS(200)) late++;
        if (t_d && DT_MS(t_d, t_u) > worst) worst = DT_MS(t_d, t_u);
    }
    INFO("15 pairs of moments: Deny_V after %.0f ms at the latest", worst);
    CHECK(lost == 0, "no charging in %u cases", lost);
    CHECK(again == 0, "the SE closed its contactor again in %u of 15 cases, for an EV that had stopped", again);
    CHECK(late == 0, "9.7.4: Deny_V came later than 200 ms after the user's stop in %u of 15 cases, %.0f ms at worst", late, worst);
}

/* Somebody opens the inlet by hand while the pair charges, for so many ms (the argument): the EV's limit is 0 within 100 ms (10.8.5.1); under 1 s it goes on; after it the EV stops in order (10.8.5.2, 9.7.4), does not lock
   against the hand, and allows the charging again 45 s later */
/* REQ: J3068 10.8.5.1, J3068 10.8.5.2 */
static void sc_lock_opened_by_hand(void) {
    unsigned long t0, t_zero = 0, k, t_s2;
    bench_start(200);
    fit_the_lock(300);
    charge_with_load(30.0, 60.0);
    CHECK(run_to_charging(10000), "no charging within 10 s");
    run_ms(4000);
    t0 = t_us;
    pl.lock.locked = 0; pl.lock.jammed = 1;
    for (k = 0; k < 8000UL; k++) {
        run_ms(1);
        if (k == g_param) { pl.lock.jammed = 0; if (g_param < 1000UL) pl.lock.locked = 1; }
        if (!t_zero && nodes[EV_N]->avail_amps(0) == 0) t_zero = t_us;
    }
    t_s2 = when('S', 'B', t0);
    INFO("opened by hand for %lu ms: the limit 0 A after %.0f ms, S2 open after %.0f ms with %.1f A flowing", g_param, DT_MS(t_zero, t0), DT_MS(t_s2, t0), pl.load_at_s2_open);
    CHECK(t_zero && t_zero <= t0 + MS(100), "10.8.5.1: the limit went to 0 A after %.0f ms, not within TEV_unlocked (100 ms)", DT_MS(t_zero, t0));
    if (g_param < 1000UL) { CHECK(t_s2 == 0 && both_charge() && nodes[EV_N]->avail_amps(0) > 0, "the charging does not go on after %lu ms", g_param); return; }
    CHECK(t_s2 >= t0 + MS(1000) && t_s2 <= t0 + MS(6500) && pl.load_at_s2_open <= 1.0, "10.8.5.2: S2 opened after %.0f ms with %.1f A", DT_MS(t_s2, t0), pl.load_at_s2_open);
    CHECK(when('L', 1, t0) == 0, "the lock closed against the hand that had opened it");
    run_ms(36000);
    CHECK(!both_charge(), "charging again before the 45 s are over");
    run_ms(12000);
    CHECK(both_charge() && pl.lock.locked, "no charging after 45 s with the connector still in");
}

/* The stop button. The argument / 100: the case, % 100: a time in seconds. 0 pressed once and left plugged in: the inlet opens after S2, charging again 45 s after the press; 1 pressed again after so many s: 45 s from there; 2 held
   down for 60 s: counts once, is named; 3 unplugged after so many s: over at once, the next plug-in charges; 4 the lock does not close at the end: a fault, no charging; 5 the SE starts over, 6 falls silent for 6 s,
   7 CP at 0 V for 3 s, each after so many s: the 45 s stay; 8 pressed while the SE pauses, so that nothing is charging and the inlet is locked: the inlet is open within 3 s; 9 the pair sleeps when the 45 s end */
/* REQ: J3068 9.8.1.1, J3068 9.8.2.1, J3068 9.8.2.2 */
static void sc_stop_button(void) {
    unsigned what = (unsigned)(g_param / 100UL);
    unsigned long t0, t_press, t_k, t_end, t_l, s = g_param % 100UL;
    bench_start(200);
    fit_the_lock(300);
    CHECK(run_to_charging(10000), "no charging within 10 s");
    run_ms(2000);
    if (what == 8U) { console_send(SE_N, ">EU:82:S#"); run_ms(9500); CHECK(pl.lock.locked && !both_charge(), "not locked while the SE pauses: this shows nothing"); t0 = t_us; press(200); run_ms(3000);
        CHECK(!pl.lock.locked && when('L', 0, t0) <= t0 + MS(3000), "9.8.1.1: the inlet opened %.0f ms after the press", DT_MS(when('L', 0, t0), t0)); return; }
    t0 = t_press = t_us;
    press(what == 2U ? 60000UL : 200UL);
    if (what == 9U) console_send(SE_N, ">EU:82:S#");
    if (what != 2U) run_ms(s * 1000UL + 1UL);
    if (what == 1U) { t_press = t_us; press(200); }
    else if (what == 3U) {
        unplug(); run_ms(3000);
        CHECK(!nodes[SE_N]->hal->contactor[0], "the contactor is closed without a connector");
        plug_in(0x66); t0 = t_us; run_ms(8000);
        CHECK(both_charge(), "no charging after a new plug-in %lu s after the press", s);
        return;
    } else if (what == 4U) pl.lock.jammed = 1;
    else if (what == 5U) nodes[SE_N]->restart();
    else if (what == 6U) { vb_set_mute(SE_N, 1); run_ms(6000); vb_set_mute(SE_N, 0); }
    else if (what == 7U) { pl.cp_short = 1; run_ms(3000); pl.cp_short = 0; }
    t_end = t_press + MS(45000);
    if (what != 2U) {
        while (t_us < t_end - MS(500)) run_ms(10);
        t_l = when('L', 0, t0);
        CHECK(t_l && when('S', 'B', t0) && t_l >= when('S', 'B', t0) + MS(3000), "the inlet opened %.0f ms after the press, S2 after %.0f ms", DT_MS(t_l, t0), DT_MS(when('S', 'B', t0), t0));
        CHECK(!pl.lock.locked && !nodes[SE_N]->hal->contactor[0] && when('K', 1, t0) == 0, "locked or charging before the 45 s are over");
        if (what == 9U) { CHECK(asleep_se(), "the SE does not sleep: this shows nothing"); console_send(SE_N, ">EU:82:C#"); }
        run_ms(what == 9U ? 15000 : 12000);
    }
    t_k = when('K', 1, t0);
    if (what == 4U) {
        CHECK(t_k == 0 && said(EV_N, "does not lock") == 1 && !nodes[SE_N]->hal->contactor[0], "charging with an inlet that does not lock");
        run_ms(15000);
        CHECK(when('K', 1, t0) == 0, "charging with an inlet that does not lock");
    } else {
        INFO("case %u, %lu s: charging again %.1f s after the last press", what, s, DT_MS(t_k, t_press) / 1e3);
        CHECK(t_k >= t_end && t_k <= t_end + MS(what == 9U ? 12000 : 6000) && pl.lock.locked && both_charge(), "charging again %.1f s after the last press, not after 45 s", DT_MS(t_k, t_press) / 1e3);
    }
    CHECK(said(EV_N, "stop button\r") == (what == 1U ? 2U : 1U), "%u presses counted", said(EV_N, "stop button\r"));
    CHECK(said(EV_N, "the stop button is stuck") == (what == 2U ? 1U : 0U), "a stuck button is %snamed", what == 2U ? "not " : "");
}

/* Anything at any time: forty events at random moments (the argument is the seed): the vehicle and the station change their minds, faults come and go, the connector goes out and in, CP falls to 0 V, S2 closes
   at the station, the station's headers stop. Whatever happens: S2 and the contactor are open while their node sleeps; the pair does not go round (no more sleeps than causes); when everything is right
   again the pair charges without an unplug; and a new plug-in always charges */
static unsigned long rnd_state;
static unsigned rnd(unsigned below) { rnd_state = (rnd_state * 1103515245UL + 12345UL) & 0x7FFFFFFFUL; return (unsigned)((rnd_state >> 8) % below); }
static unsigned slept[2], woke[2], closed_asleep;
static void run_watched(unsigned long ms) {   /* the consoles hold 4096 characters: read and emptied every 100 ms */
    unsigned long end = t_us + ms * 1000UL;
    unsigned n;
    while (t_us < end) {
        unsigned long slice = t_us + MS(100) < end ? t_us + MS(100) : end;
        while (t_us < slice) {
            run_ms(1);
            if (asleep_se() && nodes[SE_N]->hal->contactor[0]) closed_asleep++;
        }
        for (n = 0; n < 2U; n++) {
            slept[n] += said(n, "LIN sleep"); woke[n] += said(n, "LIN wake");
            nodes[n]->hal->console_len = 0; nodes[n]->hal->console[0] = 0;
        }
    }
}
/* REQ: J3068 10.1.1.3, J3068 10.1.2.2, J3068 10.1.3.2 */
static void sc_sleep_random(void) {
    static const unsigned long WAIT[] = { 7, 40, 130, 400, 1100, 2300, 6500, 13000 };
    unsigned i, what, events = 40, causes = 0;
    unsigned long k, t0;
    rnd_state = 7919UL * (g_param + 1UL);
    slept[0] = slept[1] = woke[0] = woke[1] = closed_asleep = 0;
    bench_start(200);
    for (i = 0; i < events; i++) {
        what = rnd(14);
        switch (what) {
            case 0: case 1: console_send(EV_N, ">EU:82:S#"); break;
            case 2: case 3: console_send(EV_N, ">EU:82:C#"); break;
            case 4: console_send(SE_N, ">EU:82:S#"); break;
            case 5: console_send(SE_N, ">EU:82:C#"); break;
            case 6: (void)nodes[EV_N]->report_fault(1); break;
            case 7: (void)nodes[EV_N]->report_fault(0); break;
            case 8: (void)nodes[SE_N]->report_fault(1); break;
            case 9: (void)nodes[SE_N]->report_fault(0); break;
            case 10: unplug(); run_watched(200UL + rnd(3000)); plug_in(0x66); causes += 2; break;
            case 11: pl.cp_short = 1; run_watched(300UL + rnd(3000)); pl.cp_short = 0; causes += 2; break;
            case 12: vb_set_mute(SE_N, 1); run_watched(300UL + rnd(4000)); vb_set_mute(SE_N, 0); causes += 2; break;
            default: pl.force_on = 1; pl.force_volts = 6.0; run_watched(100UL + rnd(3000)); pl.force_on = 0; causes += 2; break;
        }
        causes++;
        run_watched(WAIT[rnd(8)] + rnd(50));
    }
    CHECK(closed_asleep == 0, "the contactor was closed for %u ms while the SE slept", closed_asleep);
    CHECK(slept[SE_N] <= 2U * causes && slept[EV_N] <= 2U * causes, "the pair goes round: %u and %u sleeps for %u causes", slept[SE_N], slept[EV_N], causes);
    console_send(EV_N, ">EU:82:S#"); run_watched(200);   /* everything is right again, and the vehicle begins to want to */
    (void)nodes[EV_N]->report_fault(0); (void)nodes[SE_N]->report_fault(0); console_send(SE_N, ">EU:82:C#"); run_watched(200);
    console_send(EV_N, ">EU:82:C#");
    t0 = t_us;
    for (k = 0; k < 600UL && !charging(); k++) run_watched(100);
    INFO("seed %lu: %u causes; the SE slept %u times, the EV %u; charging %.1f s after everything was right", g_param, causes, slept[SE_N], slept[EV_N], charging() ? DT_MS(t_us, t0) / 1e3 : -1.0);
    CHECK(charging(), "a dead end: no charging within 60 s although nothing is against it");
    unplug(); run_watched(3000); plug_in(0x66); run_watched(9000);
    CHECK(charging(), "U1: a new plug-in does not charge");
}

/* The EV alone reads a CP level 0 (4 V: under 4.5 V, Table 9) while the pair charges. The argument: how long (ms). Up to Tglitch nothing happens; after it S2 opens and the EV starts over (9.4.1.3) */
/* REQ: J3068 9.4.1.3 */
static void sc_ev_reads_level_0(void) {
    unsigned long t0, t_s2;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(500);
    t0 = t_us;
    pl.ev_reads = 4.0; run_ms(g_param); pl.ev_reads = 0.0;
    run_ms(300);
    t_s2 = when('S', 'B', t0);
    INFO("CP level 0 at the EV for %lu ms: S2 opened after %.0f ms", g_param, DT_MS(t_s2, t0));
    if (g_param < 900UL) CHECK(t_s2 == 0 && wire_value_since("EvStatusOp", 0, t0) == 0, "9.7.2.7: the EV acted on a glitch of %lu ms", g_param);
    else CHECK(t_s2 >= t0 + MS(950) && t_s2 <= t0 + MS(1200), "6.3.2.1, Table 9: S2 did not open after Tglitch (1 s) of CP level 0");
    run_ms(8000);
    CHECK(both_charge(), "no charging within 8 s of the end");
}

/* An EV that writes its choice and keeps EvStatusVer = Incomplete (a variant of the EV). The SE returns the choice, with SeStatusVer = Incomplete, and stays in schedule Ver; it follows a changed choice; a version it does
   not support is an Error, as before; and without Complete Tver runs out (9.5.2.3, 10.3.2.1). The argument: the version the EV changes to after 1 s, 0: it does not change */
/* REQ: J3068 9.5.2.3, J3068 10.3.2.1 */
static void sc_choice_without_complete(void) {
    unsigned long n, i, t_change = 0, t_err, t_echo = 0, t_ev = 0, first;
    unsigned v0 = 0, wrong = 0, complete = 0;
    int e[4] = { 0, 0, 0, 0 };
    bench_start(200);
    while (t_us < MS(3000) && (v0 == 0U || v0 == 0xFFU)) { step(); nodes[EV_N]->own_status(e); v0 = (unsigned)e[3]; }
    CHECK(v0 != 0U && v0 != 0xFFU, "the EV chose no version");
    run_ms(1000);
    t_change = t_us;
    if (g_param) while (t_us < t_change + MS(1000)) { step(); nodes[EV_N]->poke_selected_version((uint8_t)g_param); }   /* in every step: the EV's own layer writes its choice again */
    else run_ms(4500);
    n = vb_frame_count(0);
    first = first_frame(0, 0, 0) ? frame_start_us(first_frame(0, 0, 0)) : 0;
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (!f || f->nbytes != 9U) continue;
        if (f->id == 1U && !t_ev && sig(f, "EvSelectedVersion") == v0) t_ev = frame_start_us(f);
        if (f->id != 0U) continue;
        if (!t_echo && sig(f, "SeSelectedVersion") == v0) t_echo = frame_start_us(f);
        if (sig(f, "SeStatusVer") == 1U) complete++;
        if (g_param && frame_start_us(f) > t_change + MS(200) && sig(f, "SeSelectedVersion") != ((g_param == 2UL || g_param == 3UL) ? g_param : 0xFFUL)) wrong++;
    }
    t_err = wire_value_since("SeStatusVer", 2, 0);
    INFO("the EV chose %02X; returned after %.0f ms; SeStatusVer = Error %.0f ms after the first header", v0, DT_MS(t_echo, t_ev), t_err ? DT_MS(t_err, first) : -1.0);
    CHECK(t_echo && t_echo <= t_ev + MS(200), "the SE did not return the EV's choice while EvStatusVer = Incomplete");
    CHECK(complete == 0, "9.5.2.3: %u frames with SeStatusVer = Complete although EvStatusVer never was", complete);
    CHECK(!when('P', 5, 0), "the SE left schedule Ver");
    CHECK(wrong == 0, "the SE did not follow the EV's new choice %02lX in %u frames", g_param, wrong);
    if (g_param == 0UL) CHECK(t_err >= first + MS(4900) && t_err <= first + MS(5300), "10.3.2.1: SeStatusVer = Error after %.0f ms, not after Tver", DT_MS(t_err, first));
    else if (g_param <= 3UL) CHECK(!t_err, "an Error although the new choice is supported");
    else CHECK(t_err != 0, "no Error after a version the SE does not support");
}

/* An EV that behaves as version 1's does (variants V1_EV and V1_EV_OLDER of test_pair_bench.py): EvStatusVer = Complete only after the SE has returned the choice; a stop opens S2 after 1 s, without Deny_V and
   without a lower current first; no LIN sleep and no CRC pages. One session: charging, a stop and a start by each side, a setting, an unplug */
/* REQ: J3068 9.7.4.2, J3068 9.7.5.3 */
static void sc_v1_ev_session(void) {
    unsigned long t0, t_s2, t_k;
    v1_ev_partner = 1;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(2000);
    t0 = t_us; console_send(EV_N, ">EU:82:S#"); run_ms(4000);
    t_s2 = when('S', 'B', t0); t_k = when('K', 0, t0);
    INFO("the EV stops: S2 open after %.0f ms, the contactor after %.0f ms", DT_MS(t_s2, t0), DT_MS(t_k, t0));
    CHECK(t_s2 >= t0 + MS(900) && t_s2 <= t0 + MS(1300), "this EV should open S2 1 s after its stop, not after %.0f ms", DT_MS(t_s2, t0));
    CHECK(wire_value_since("EvStatusOp", 0, t0) == 0 || wire_value_since("EvStatusOp", 0, t0) > t_s2, "this EV should not write Deny_V before S2 opens");
    CHECK(t_k >= t_s2 && t_k <= t_s2 + MS(3000), "9.7.4.2: the contactor opened %.0f ms after S2, not within TSEopen (3 s)", DT_MS(t_k, t_s2));
    console_send(EV_N, ">EU:82:C#"); run_ms(6000);
    CHECK(both_charge(), "no charging after the EV's stop");
    t0 = t_us; console_send(SE_N, ">EU:82:S#"); run_ms(12000);
    CHECK(when('K', 0, t0) != 0 && !nodes[SE_N]->hal->contactor[0], "9.7.5.3: the SE's stop did not open the contactor");
    console_send(SE_N, ">EU:82:C#"); run_ms(6000);
    CHECK(both_charge(), "no charging after the SE's stop");
    console_send(SE_N, ">SI:10#"); run_ms(1000);
    CHECK(both_charge() && nodes[EV_N]->avail_amps(0) == 16, "a setting of 16 A: the EV may draw %d A", nodes[EV_N]->avail_amps(0));
    t0 = t_us; unplug(); run_ms(3000);
    CHECK(when('K', 0, t0) && when('K', 0, t0) <= t0 + MS(100), "10.8.4.1: the contactor opened %.0f ms after the unplug", DT_MS(when('K', 0, t0), t0));
    plug_in(0x66); run_ms(6000);
    CHECK(both_charge(), "no charging after a new plug-in");
}

/* The SE is off the bus for so many ms (the argument / 10), from version selection (argument % 10 = 0) or Initialization (1) on: this EV times out, shows Error together with EvAwake = 0 and begins again, or, the
   older one, stays with EvAwake = 0 until the SE has let it sleep. The pair charges in the end, after the SE's one timed wake-up (60 s) at the latest */
/* REQ: J3068 10.3.1.1, J3068 10.4.1.1 */
static void sc_v1_ev_interrupted(void) {
    unsigned long d = g_param / 10UL, t0, k;
    unsigned want = g_param % 10UL ? 5U : 3U;
    v1_ev_partner = 1;
    bench_start(200);
    for (k = 0; k < 300000UL && nodes[SE_N]->schedule_picker(0) != want; k++) step();
    run_ms(30);
    vb_set_mute(SE_N, 1); run_ms(d); vb_set_mute(SE_N, 0);
    t0 = t_us;
    while (t_us < t0 + MS(90000) && !both_charge()) run_ms(100);
    INFO("the SE away for %lu ms: charging %.1f s after its return", d, both_charge() ? DT_MS(t_us, t0) / 1e3 : -1.0);
    CHECK(both_charge(), "no charging within 90 s of the SE's return");
    run_ms(5000);
    CHECK(both_charge(), "the charging did not last");
}

/* An SE that behaves as version 1's does (variant V1_SE): the choice and SeStatusVer = Complete go out together; a pause or a fault opens the contactor at once and nothing changes on the bus; it ignores EvAwake, never
   gives up and sends no CRC pages. Charging, a stop by each side, a fault, 0 A, 0 V, LIN gone, an unplug; and an EV that wants to sleep beside a station that does not know sleep */
/* REQ: J3068 9.5.3.2, J3068 10.5.1.1 */
static void sc_v1_se_session(void) {
    unsigned long t0;
    v1_se_partner = 1;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    CHECK(when('K', 1, 0) <= MS(200) + MS(700), "the contactor closed %.0f ms after the plug-in", DT_MS(when('K', 1, 0), MS(200)));
    run_ms(2000);
    t0 = t_us; console_send(SE_N, ">EU:82:S#"); run_ms(4000);
    CHECK(when('K', 0, t0) && when('K', 0, t0) <= t0 + MS(100) && wire_value_since("SeStatusOp", 0, t0) == 0, "this SE should open at once (%.0f ms) and say nothing", DT_MS(when('K', 0, t0), t0));
    console_send(SE_N, ">EU:82:C#"); run_ms(1000);
    CHECK(both_charge(), "no charging 1 s after the SE's pause");
    (void)nodes[SE_N]->report_fault(1); run_ms(3000); (void)nodes[SE_N]->report_fault(0); run_ms(1500);
    CHECK(both_charge(), "no charging after the SE's fault");
    console_send(SE_N, ">SI:00#"); run_ms(3000);
    CHECK(nodes[EV_N]->avail_amps(0) == 0, "0 A offered with the contactor closed: the EV may draw %d A", nodes[EV_N]->avail_amps(0));
    console_send(SE_N, ">SI:20#"); run_ms(3000);
    CHECK(both_charge() && nodes[EV_N]->avail_amps(0) == 32, "no charging with 32 A after 0 A");
    pl.cp_short = 1; run_ms(3000); pl.cp_short = 0; run_ms(3000);
    CHECK(both_charge(), "no charging after 3 s at 0 V");
    vb_set_mute(SE_N, 1); run_ms(3000); vb_set_mute(SE_N, 0); run_ms(3000);
    CHECK(both_charge(), "no charging after 3 s without LIN");
    unplug(); run_ms(3000); plug_in(0x66); run_ms(3000);
    CHECK(both_charge(), "no charging after a new plug-in");
    /* the EV wants to sleep: this station does not answer that, and the EV sleeps by itself 10 s after it has asked */
    nodes[EV_N]->hal->console_len = 0; nodes[EV_N]->hal->console[0] = '\0';
    console_send(EV_N, ">EU:82:S#"); run_ms(20000);
    CHECK(said(EV_N, "LIN sleep ch A: 04") == 1, "the EV does not sleep beside a station that never lets it");
    console_send(EV_N, ">EU:82:C#"); run_ms(3500);
    CHECK(both_charge(), "no charging 3.5 s after the EV's new wish");
}

/* The EV sends a minimum current that the SE cannot give for 60 s, longer than the SE's three restarts, and regards its own Initialization as complete (a variant). When its limits fit, the SE starts over once more,
   and the pair charges; as long as they do not fit it does not start over any more */
/* REQ: J3068 10.4.2.1 */
static void sc_limits_fit_late(void) {
    static const unsigned BAD[8] = { 2770, 4800, 1200, 2080, 60, 60, 60, 2 }, GOOD[8] = { 2770, 4800, 1200, 2080, 6, 6, 6, 2 };
    unsigned long k, starts = 0, last = 0, t0;
    int prev = 0, p;
    bench_start(200);
    for (k = 0; k < 6000000UL; k++) {
        step(); nodes[EV_N]->poke_limits(BAD);
        p = nodes[SE_N]->schedule_picker(0);
        if (p == PICKER_START_VER + 1 && prev != p) { starts++; last = t_us; }
        prev = p;
    }
    INFO("limits that do not fit for 60 s: %lu control sequences, the last from %.1f s on", starts, last / 1e6);
    CHECK(starts == 4UL, "10.4.2: %lu control sequences in 60 s, not the first and three more", starts);
    CHECK(!nodes[SE_N]->hal->contactor[0], "the contactor closed although the limits do not fit");
    t0 = t_us;
    while (t_us < t0 + MS(10000) && !both_charge()) { step(); nodes[EV_N]->poke_limits(GOOD); }
    CHECK(both_charge(), "the limits fit now, and the pair does not charge within 10 s");
}

/* An EV whose limits do not fit for the first so many ms (the argument) of every Initialization, and fit then: a limited number of control sequences, not one after the other for ever */
/* REQ: J3068 10.4.2 */
static void sc_limits_fit_late_every_time(void) {
    static const unsigned BAD[8] = { 2770, 4800, 1200, 2080, 60, 60, 60, 2 }, GOOD[8] = { 2770, 4800, 1200, 2080, 6, 6, 6, 2 };
    unsigned long k, starts = 0, last = 0, t_init = 0; int prev = 0, p;
    bench_start(200);
    for (k = 0; k < 9000000UL; k++) {
        step(); p = nodes[SE_N]->schedule_picker(0);
        if (p == PICKER_START_VER + 1 && prev != p) { starts++; last = t_us; }
        if (p == PICKER_START_VER + 3 && prev != p) t_init = t_us;
        prev = p;
        nodes[EV_N]->poke_limits((!t_init || p < PICKER_START_VER + 3 || t_us < t_init + MS(g_param)) ? BAD : GOOD);
    }
    INFO("%lu control sequences in 90 s, the last from %.1f s on", starts, last / 1e6);
    CHECK(starts >= 4UL && starts <= 7UL, "10.4.2: %lu control sequences in 90 s", starts);
}

/* Forty random events with this EV; the argument is the seed, and 1000 more for the older one: its session can stand still for good once the SE's one timed wake-up in a connection is used up, and then the
   next plug-in charges. From 2000 on: with the SE of version 1's behaviour */
/* REQ: J3068 9.7.4.2 */
static void sc_v1_random(void) {
    static const unsigned long WAIT[] = { 7, 40, 130, 400, 1100, 2300, 6500 };
    unsigned i;
    unsigned long t0, d;
    rnd_state = 15485863UL * (g_param + 1UL);
    if (g_param >= 2000UL) v1_se_partner = 1; else v1_ev_partner = 1;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    for (i = 0; i < 40U; i++) {
        d = 100UL + rnd(3500);
        switch (rnd(9)) {
            case 0: console_send(EV_N, ">EU:82:S#"); break;
            case 1: case 2: console_send(EV_N, ">EU:82:C#"); break;
            case 3: console_send(SE_N, ">EU:82:S#"); break;
            case 4: case 5: console_send(SE_N, ">EU:82:C#"); break;
            case 6: unplug(); run_ms(d); plug_in(0x66); break;
            case 7: pl.cp_short = 1; run_ms(d); pl.cp_short = 0; break;
            default: vb_set_mute(SE_N, 1); run_ms(d); vb_set_mute(SE_N, 0); break;
        }
        run_ms(WAIT[rnd(7)] + rnd(50));
    }
    console_send(SE_N, ">EU:82:C#"); run_ms(100); console_send(EV_N, ">EU:82:C#");
    t0 = t_us;
    while (t_us < t0 + MS(90000) && !both_charge()) run_ms(100);
    INFO("seed %lu: charging %.1f s after everything was right", g_param, both_charge() ? DT_MS(t_us, t0) / 1e3 : -1.0);
    CHECK(both_charge() || (g_param >= 1000UL && g_param < 2000UL), "a dead end: no charging within 90 s although nothing is against it");
    unplug(); run_ms(3000); plug_in(0x66); run_ms(8000);
    CHECK(both_charge(), "a new plug-in does not charge");
}

/* The EV comes onto the bus so late that its choice reaches the SE around the end of Tver (5 s), at twenty moments 6 ms apart: the SE completes the selection or writes Error, but does not go on with an Error */
/* REQ: J3068 9.5.2.4, J3068 10.3.2.1 */
static void sc_choice_at_tver(void) {
    unsigned k, bad = 0, before = 0, after = 0, same = 0;
    for (k = 0; k < 20U; k++) {
        unsigned long n, i, t_1, t_ver, t_done;
        bench_start(200);
        vb_attach(1, 1);
        run_ms(1000);
        t_1 = when('P', 3, 0);
        for (i = 0; i < 9000UL && !when('P', 3, t_1 + 1UL); i++) run_ms(1);
        t_ver = when('P', 3, t_1 + 1UL);         /* the SE has started over, by itself and so in a pass of its state machine: this Tver ends in the tick of a pass, right behind it */
        CHECK(t_ver != 0UL, "moment %u: the SE did not start over after its Error", k);
        if (!t_ver) return;
        t_ver += MS(5000);
        while (t_us < t_ver - MS(120) + 6000UL * k) step();
        vb_attach(1, 0);
        run_ms(1500);
        t_done = when('P', 4, 0);                /* the SE has completed the selection */
        if (t_done && t_done < t_ver + 1000UL && t_done + 1000UL > t_ver) same++;
        else if (t_done && t_done < t_ver) before++;
        else after++;
        n = vb_frame_count(0);
        for (i = 0; i < n; i++) {
            const vb_frame_t *f = vb_frame(0, i);
            if (f && f->nbytes == 9U && f->id == 2U && sig(f, "SeStatusVer") == 2U) { bad++; break; }     /* SeStatus is in Init and Op only */
        }
    }
    INFO("20 moments: %u times the selection was complete before the tick in which Tver ends, %u times in it, %u times not", before, same, after);
    CHECK(before >= 2U && same >= 2U && after >= 2U, "the moments do not lie around the end of Tver: %u before, %u in the same tick, %u after", before, same, after);
    CHECK(bad == 0U, "9.5.2.4: %u of 20 times the SE went on to Initialization with SeStatusVer = Error", bad);
}

/* 0 V with a dead bus, as in a short circuit of the pilot, around Tglitch (1 s). The argument: ms * 100 + stage * 10 + eye. Stage: 0 charging, 1 in Op with S2 open, 2 in Initialization, 3 in version selection after the
   EV's first answer, 4 before it. Eye: 0 the EV sees the 0 V as well, 1 it does not (another make: it reads 9 V, or 6 V while charging), so that nothing comes from the EV. Up to 1 s nothing happens: no opening, no Error, no
   new start. After more than 1.1 s the contactor is open, the SE waits, and a new control sequence begins within TSEstart (0.5 s) of the return, not before (project decisions, 2026-12-24) */
/* REQ: J3068 10.8.3.1, J3068 9.7.2.6 */
static void sc_cp_0_for_a_second(void) {
    unsigned long d = g_param / 100UL, t0, t_back, t_ver, t_k, n, i;
    unsigned stage = (unsigned)(g_param / 10UL % 10UL), k, errors = 0;
    int e[4] = { 0, 0, 0, 0 };
    bench_start(200);
    if (stage <= 1U) { CHECK(run_to_charging(8000), "no charging within 8 s"); run_ms(500); }
    if (stage == 1U) { console_send(EV_N, ">EU:85:S#"); run_ms(3000); }
    if (stage == 2U) for (k = 0; k < 300000U && nodes[SE_N]->schedule_picker(0) != 5; k++) step();
    if (stage == 3U) for (k = 0; k < 300000U && e[0] != 1; k++) { step(); nodes[EV_N]->own_status(e); }
    if (stage == 4U) for (k = 0; k < 300000U && nodes[SE_N]->schedule_picker(0) != 3; k++) step();
    t0 = t_us;
    if (g_param % 10UL) pl.ev_reads = stage == 0U ? 6.0 : 9.0;
    pl.cp_short = 1; vb_attach(1, 1);
    t_ver = 0;
    if (stage >= 3U) {   /* from schedule Ver to schedule Ver: the schedule state does not show it, a mark that goes with the old control sequence does. The bus is dead for 0.3 s more */
        (void)nodes[SE_N]->start_mark(1);
        for (t_back = t0 + MS(d); t_us < t_back + MS(300); ) {
            if (t_us >= t_back) pl.cp_short = 0;
            step();
            if (!t_ver && !nodes[SE_N]->start_mark(0)) t_ver = t_us;
        }
    } else {
        run_ms(d);
        t_back = t_us;
    }
    pl.cp_short = 0; vb_attach(1, 0);
    t_k = when('K', 0, t0);
    run_ms(100);
    pl.ev_reads = 0.0;
    if (stage == 1U) console_send(EV_N, ">EU:85:C#");
    run_ms(900);
    if (stage < 3U) t_ver = when('P', 3, t0 + MS(20));
    n = vb_frame_count(0);
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (f && f->nbytes == 9U && (f->id == 0 || f->id == 2) && frame_start_us(f) > t0 && (sig(f, "SeStatusVer") == 2U || sig(f, "SeStatusInit") == 2U)) errors++;
    }
    INFO("0 V for %lu ms: the contactor open after %.0f ms, schedule Ver %.0f ms after the return", d, DT_MS(t_k, t0), t_ver ? DT_MS(t_ver, t_back) : -1.0);
    CHECK(errors == 0, "%u frames with an SE status Error because of 0 V for %lu ms", errors, d);
    if (d <= 950UL) {
        CHECK(t_k == 0, "10.8.3.1: 0 V for %lu ms opened the contactor", d);
        CHECK(t_ver == 0, "a dip of %lu ms made the SE start over", d);
    } else {
        if (stage == 0U) CHECK(t_k >= t0 + MS(1000) && t_k <= t0 + MS(1150), "10.8.3.1: the contactor opened after %.0f ms, not after 1 s", DT_MS(t_k, t0));
        CHECK(t_ver >= t_back && t_ver <= t_back + MS(500), "9.4.1.2: schedule Ver %.0f ms after the pilot's return, not within 0.5 s", t_ver ? DT_MS(t_ver, t_back) : -1.0);
        CHECK(!when('K', 1, t0) || when('K', 1, t0) > t_ver, "the contactor closed again in the old control sequence");
    }
    run_ms(8000);
    CHECK(both_charge(), "no charging within 9 s of the return");
}

/* 0 V with a dead bus, as in a short circuit of the pilot. The argument: ms * 100 + when * 10 + how CP returns. When: 0 charging, 1 in Op with S2 open, 2 in Initialization, 3 from 0.25 s after the
   plug-in. Return: 0 to 9 V, 1 to 6 V for 1 s, 2 to 12 V for 2 s (the connector is out), then 9 V. While CP is at level 0 the SE does not start schedule Ver, although no LIN answer comes for more than
   TnoLIN; the restart is put off until CP is back, and then comes within TSEstart (0.5 s) (project decisions, 2026-12-24). The contactor stays open until then, the pair charges in the end, and
   an EV that has started over says why (Table 15, 0x16) */
/* REQ: J3068 10.7.2.2, J3068 10.5.1.1, J3068 10.5.1.2 */
static void sc_dead_bus_at_level_0(void) {
    unsigned long d = g_param / 100UL, t0, t_back, t_ver, n, i;
    unsigned kind = (unsigned)(g_param / 10UL % 10UL), back = (unsigned)(g_param % 10UL), k, code = 0;
    bench_start(200);
    if (kind <= 1U) { CHECK(run_to_charging(8000), "no charging within 8 s"); run_ms(500); }
    if (kind == 1U) { console_send(EV_N, ">EU:85:S#"); run_ms(3000); console_send(EV_N, ">EU:85:C#"); run_ms(1); }
    if (kind == 2U) for (k = 0; k < 300000U && nodes[SE_N]->schedule_picker(0) != 5; k++) step();
    if (kind == 3U) run_ms(450);               /* the plug-in is at 200 ms */
    t0 = t_us;
    pl.cp_short = 1; vb_attach(1, 1);
    run_ms(d);
    t_back = t_us;
    CHECK(when('P', 3, t0 + MS(20)) == 0, "10.7.2.2, 10.8.3.1: the SE started schedule Ver %.0f ms after CP fell to level 0, with CP still there", DT_MS(when('P', 3, t0 + MS(20)), t0));
    pl.cp_short = 0; vb_attach(1, 0);
    if (back == 1U) { pl.force_on = 1; pl.force_volts = 6.0; run_ms(1000); pl.force_on = 0; }
    if (back == 2U) { pl.cp_open = 1; run_ms(2000); pl.cp_open = 0; t_back = t_us; }
    run_ms(8000);
    t_ver = when('P', 3, t_back);
    if (kind != 3U && d > 1150UL) CHECK(t_ver && t_ver <= t_back + MS(500), "9.4.1.2: schedule Ver began %.0f ms after the pilot's return, not within TSEstart (0.5 s)", DT_MS(t_ver, t_back));
    if (t_ver) CHECK(when('K', 1, t0) >= t_ver, "the contactor closed again in the old control sequence");
    CHECK(both_charge(), "no charging within 8 s of the pilot's return");
    n = vb_frame_count(0);
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (!f || f->id != 12 || f->nbytes != 9U || frame_start_us(f) < t_back) continue;
        for (k = 1; k < 8U; k++) if (f->bytes[k] == 0x16U) code++;
    }
    if (d > 1200UL && back == 0U) CHECK(code > 0, "10.5.1.1, Table 15: the EV did not report its restart after the outage (0x16)");
}

/* An EV that has used up its restarts, beside a station that knows no LIN sleep (a variant; the cause, a voltage range that does not fit, is gone by then). The argument: 0 the station is silent for 3 s,
   1 it loses its control power for 3 s, 2 it starts over. In each case the EV takes part again (10.7.1.2, 9.4.1.3, 10.2.2.3) */
/* REQ: J3068 10.7.1.2, J3068 10.2.2.3, J3068 9.4.1.3 */
static void sc_stopped_ev_takes_part_again(void) {
    unsigned long i;
    bench_start(200);
    for (i = 0; i < 40000UL; i++) { nodes[EV_N]->poke_max_volts(1000); run_ms(1); }
    CHECK(!both_charge(), "the pair charges although the voltages do not fit");
    if (g_param == 0UL) { vb_set_mute(SE_N, 1); run_ms(3000); vb_set_mute(SE_N, 0); }
    else if (g_param == 1UL) { pl.cp_short = 1; vb_attach(1, 1); run_ms(3000); pl.cp_short = 0; vb_attach(1, 0); }
    else nodes[SE_N]->restart();
    run_ms(9000);
    CHECK(both_charge(), "the EV, which had stopped, does not take part again");
}

/* ---- PWM charging: an SE and an EV built with PWM_CHARGE_ENABLE (variants) ------------------------------------------------------------------- */

static int pwm_duty(void) { return nodes[SE_N]->hal->pilot_mode[0] == HAL_PILOT_PWM ? (int)nodes[SE_N]->hal->pilot_duty[0] : -1; }
static int run_to_pwm_charging(unsigned long ms) {   /* an EV without LIN: PWM after Tpwm, then S2 and the contactor */
    unsigned long end = t_us + MS(ms);
    vb_attach(1, 1);
    while (t_us < end && !(both_charge() && pwm_duty() > 0)) run_ms(1);
    return t_us < end;
}
/* waits up to ms for the duty; returns how long it took (us), or 0 */
static unsigned long wait_duty(int duty, unsigned long ms) {
    unsigned long t0 = t_us;
    while (t_us < t0 + MS(ms) && pwm_duty() != duty) run_ms(1);
    return pwm_duty() == duty ? t_us - t0 + 1UL : 0UL;
}

/* A whole PWM session: every reason that lowers the current reaches the pilot while the pair charges, and the EV follows (6.2.3.1, B.1.4.1.1); pauses by either side; a setting of 0 A; a fault; an unplug,
   after which the SE tries LIN first again (5.3.1.4) */
/* REQ: J3068 6.2.3.1, J3068 5.3.1.4, J3068 B.1.4.1.1 */
static void sc_pwm_session(void) {
    unsigned long t0, t_k, t_s2, first;
    unsigned n = 0;
    bench_start(200);
    CHECK(run_to_pwm_charging(8000), "no PWM charging within 8 s");
    CHECK(pwm_duty() == 53, "the duty is %d %%, not 53 %% (32 A)", pwm_duty());
    run_ms(1000);
    CHECK(nodes[EV_N]->avail_amps(0) >= 30 && nodes[EV_N]->avail_amps(0) <= 32, "the EV may draw %d A at 53 %%", nodes[EV_N]->avail_amps(0));
    CHECK(nodes[SE_N]->set_coding(13) == 1 && wait_duty(21, 100) != 0, "6.2.3.1, B.1.4.1.1: a coding of 13 A does not reach the pilot while charging (%d %%)", pwm_duty());
    run_ms(1000);
    CHECK(nodes[EV_N]->avail_amps(0) <= 13, "the EV still draws up to %d A after the coding fell to 13 A", nodes[EV_N]->avail_amps(0));
    CHECK(nodes[SE_N]->set_coding(32) == 1 && wait_duty(53, 100) != 0, "the duty does not go back up with the coding");
    CHECK(nodes[SE_N]->set_safety_limit(10) == 1 && wait_duty(16, 100) != 0, "6.2.3.1: a safety limit of 10 A does not reach the pilot while charging (%d %%)", pwm_duty());
    CHECK(nodes[SE_N]->set_safety_limit(255) == 1 && wait_duty(53, 100) != 0, "the safety limit stays after it was removed");
    console_send(SE_N, ">SI:10#");
    CHECK(wait_duty(26, 200) != 0, "a setting of 16 A does not reach the pilot while charging (%d %%)", pwm_duty());
    CHECK(both_charge(), "a change of the current ended the supply");
    /* the EV pauses: S2 opens, then the contactor; the pilot goes on */
    t0 = t_us; console_send(EV_N, ">EU:82:S#"); run_ms(7000);   /* up to 5 s for the current to fall (9.7.4.1) */
    t_s2 = when('S', 'B', t0); t_k = when('K', 0, t0);
    CHECK(t_s2 && t_k && t_k >= t_s2 && t_k <= t_s2 + MS(100), "the contactor opened %.0f ms after S2", DT_MS(t_k, t_s2));
    CHECK(pwm_duty() == 26, "the pilot changed although only the EV paused");
    console_send(EV_N, ">EU:82:C#"); run_ms(4000);
    CHECK(both_charge(), "no charging after the EV's pause");
    /* the SE pauses: a steady pilot, S2 opens, then the contactor: not under load */
    t0 = t_us; console_send(SE_N, ">EU:82:S#"); run_ms(5000);
    t_s2 = when('S', 'B', t0); t_k = when('K', 0, t0);
    INFO("the SE pauses: S2 open after %.0f ms, the contactor after %.0f ms", DT_MS(t_s2, t0), DT_MS(t_k, t0));
    CHECK(t_s2 && t_s2 <= t0 + MS(3000) && t_k >= t_s2 && t_k <= t0 + MS(3200), "an ordinary stop: S2 opened after %.0f ms and the contactor after %.0f ms", DT_MS(t_s2, t0), DT_MS(t_k, t0));
    CHECK(pwm_duty() == -1 && nodes[SE_N]->hal->pilot_mode[0] == HAL_PILOT_HIGH, "the pilot is not steady after the SE's stop");
    console_send(SE_N, ">EU:82:C#"); run_ms(6000);
    CHECK(both_charge() && pwm_duty() == 26, "no charging after the SE's pause, or the setting is lost (%d %%)", pwm_duty());
    /* less than a duty cycle can say: a stop */
    console_send(SE_N, ">SI:00#"); run_ms(5000);
    CHECK(!nodes[SE_N]->hal->contactor[0] && pwm_duty() == -1, "a setting of 0 A: the contactor is closed or PWM goes on (%d %%)", pwm_duty());
    console_send(SE_N, ">SI:20#"); run_ms(5000);
    CHECK(both_charge() && pwm_duty() == 53, "no charging with a setting of 32 A after 0 A");
    /* an internal fault: at once */
    t0 = t_us; (void)nodes[SE_N]->report_fault(1); run_ms(4000);
    t_k = when('K', 0, t0);
    CHECK(t_k && t_k <= t0 + MS(100), "an internal fault: the contactor opened after %.0f ms", DT_MS(t_k, t0));
    (void)nodes[SE_N]->report_fault(0); run_ms(5000);
    CHECK(both_charge(), "no charging after the fault is gone");
    /* the connector out: CP level 12 */
    t0 = t_us; unplug(); run_ms(3000);
    t_k = when('K', 0, t0);
    CHECK(t_k && t_k <= t0 + MS(100), "the contactor opened %.0f ms after the unplug", DT_MS(t_k, t0));
    vb_attach(0, 0); t0 = t_us; plug_in(0x66); vb_attach(1, 1);
    for (n = 0; n < 1200U && pwm_duty() < 0; n++) run_ms(1);
    CHECK(headers_in(t0, t_us, &first) > 10U && n >= 1200U, "5.3.1.4: after a new plug-in the SE did not try LIN first");
    CHECK(run_to_pwm_charging(6000), "no charging after a new plug-in");
}

/* Both sides built with PWM: a pair that charges on LIN loses the bus for so many ms (the argument) and stays on LIN afterwards: PWM is for an EV with which LIN has not worked in this connection (5.3.1.4) */
/* REQ: J3068 5.3.1.4 */
static void sc_pwm_not_after_lin(void) {
    unsigned long t0;
    bench_start(200);
    CHECK(run_to_charging(8000) && pwm_duty() == -1, "no charging on LIN within 8 s");
    run_ms(1000);
    t0 = t_us;
    vb_attach(1, 1); run_ms(g_param); vb_attach(1, 0);       /* neither hears the other */
    run_ms(9000);
    CHECK(when('M', HAL_PILOT_PWM, t0) == 0, "5.3.1.4: PWM %.1f s after the loss of the bus, although LIN had worked", DT_MS(when('M', HAL_PILOT_PWM, t0), t0) / 1e3);
    CHECK(both_charge() && pwm_duty() == -1, "no charging on LIN after %lu ms without the EV's answers", g_param);
}

/* 0 V with a dead bus early in version selection, for so many ms (the argument), before the EV has answered: no PWM meanwhile and none before LIN has had its 1.3 s again after the return (5.3.1.4); the EV answers
   then, and the pair charges over LIN */
/* REQ: J3068 5.3.1.4 */
static void sc_pwm_not_after_a_dip(void) {
    unsigned k;
    bench_start(200);
    for (k = 0; k < 300000U && nodes[SE_N]->schedule_picker(0) != 3; k++) step();
    vb_attach(1, 1); run_ms(300);
    pl.cp_short = 1; run_ms(g_param); pl.cp_short = 0;
    run_ms(600); vb_attach(1, 0);          /* the EV needs a moment after the return */
    CHECK(when('M', HAL_PILOT_PWM, 0) == 0, "5.3.1.4: PWM although LIN has not been tried since the pilot's return");
    run_ms(6000);
    CHECK(both_charge() && pwm_duty() == -1, "no charging over LIN after 0 V for %lu ms in version selection", g_param);
}

/* An ordinary stop of the SE in a PWM session that is taken back after so many ms (the argument). The stop is finished all the same: the pilot stays steady for 3 s, because an EV may ignore a shorter pause of
   the PWM or not close S2 again after it (SAE J1772, Appendix E), and then the pair charges. Argument 0: the EV does not open S2, and the contactor opens after 6 s (Trampdown), not before */
/* REQ: J3068 9.5.4.2 */
static void sc_pwm_stop(void) {
    unsigned long t0, t_off, t_on, t_k, t_s2;
    bench_start(200);
    CHECK(run_to_pwm_charging(8000), "no PWM charging within 8 s");
    run_ms(1000);
    t0 = t_us;
    if (g_param == 0UL) { pl.force_on = 1; pl.force_volts = 6.0; }
    console_send(SE_N, ">EU:82:S#");
    if (g_param == 0UL) {
        run_ms(8000);
        t_k = when('K', 0, t0);
        INFO("the EV leaves S2 closed: the contactor opened after %.0f ms", DT_MS(t_k, t0));
        CHECK(t_k >= t0 + MS(6000) && t_k <= t0 + MS(6200), "9.7.5.3: the contactor opened after %.0f ms, not after Trampdown (6 s)", DT_MS(t_k, t0));
        pl.force_on = 0;
        console_send(SE_N, ">EU:82:C#"); run_ms(6000);
        CHECK(both_charge(), "no charging after the stop");
        return;
    }
    run_ms(g_param);
    console_send(SE_N, ">EU:82:C#");
    run_ms(9000);
    t_off = when('M', HAL_PILOT_HIGH, t0); t_on = when('M', HAL_PILOT_PWM, t0); t_k = when('K', 0, t0); t_s2 = when('S', 'B', t0);
    CHECK(t_off != 0, "the pilot never went steady");
    if (!t_off) return;
    INFO("steady after %.0f ms for %.0f ms; S2 open after %.0f ms, the contactor after %.0f ms", DT_MS(t_off, t0), DT_MS(t_on, t_off), DT_MS(t_s2, t0), DT_MS(t_k, t0));
    CHECK(t_on >= t_off + MS(2990) && t_on <= (g_param > 3000UL ? t0 + MS(g_param) : t_off + MS(3000)) + MS(200), "J1772 Appendix E: PWM began again after %.0f ms, not after 3 s", DT_MS(t_on, t_off));
    CHECK(t_s2 && t_k >= t_s2, "the contactor opened before S2");
    CHECK(both_charge(), "no charging within 9 s of the end of the stop");
}

/* The EV's diode shorts while the pair charges with PWM, for so many ms (the argument): the negative half no longer reads -12 V. Like a wrong voltage it is ridden through for 1 s; then the contactor opens, and it
   does not close again before the diode is back (J1772 E.1 e, f) */
/* REQ: J3068 9.7.2.6 */
static void sc_pwm_diode_lost(void) {
    unsigned long t0, t_k;
    bench_start(200);
    CHECK(run_to_pwm_charging(8000), "no PWM charging within 8 s");
    run_ms(1000);
    t0 = t_us;
    pl.no_diode = 1; run_ms(g_param);
    t_k = when('K', 0, t0);
    INFO("no diode for %lu ms: the contactor opened after %.0f ms", g_param, DT_MS(t_k, t0));
    if (g_param < 1000UL) CHECK(t_k == 0, "9.7.2.6: %lu ms without the diode opened the contactor", g_param);
    else CHECK(t_k >= t0 + MS(1000) && t_k <= t0 + MS(1200) && when('K', 1, t0) == 0, "J1772 E.1: the contactor opened after %.0f ms, or closed again without the diode", DT_MS(t_k, t0));
    pl.no_diode = 0; run_ms(5000);
    CHECK(both_charge(), "no charging with the diode back");
}

/* CP held at a voltage while the pair charges with PWM; the argument is in tenths of a volt. 12 V opens the contactor within 100 ms, everything else that is not CP level 6 after Tglitch, 0 V too; at CP level 0 the
   SE waits for the pilot, and the pair charges again after it is back */
/* REQ: J3068 10.8.3.1 */
static void sc_pwm_cp_level_held(void) {
    unsigned v = (unsigned)g_param;
    unsigned long t0, t_k;
    bench_start(200);
    CHECK(run_to_pwm_charging(8000), "no PWM charging within 8 s");
    run_ms(1000);
    t0 = t_us;
    pl.force_on = 1; pl.force_volts = v ? v / 10.0 : 0.01;
    run_ms(6000);
    t_k = when('K', 0, t0);
    INFO("%.1f V: the contactor opened after %.0f ms", v / 10.0, DT_MS(t_k, t0));
    if (v >= 50U && v <= 70U) CHECK(t_k == 0, "CP level 6 opened the contactor");
    else if (v >= 115U) CHECK(t_k && t_k <= t0 + MS(120), "10.8.4.1: %.1f V opened the contactor after %.0f ms", v / 10.0, DT_MS(t_k, t0));
    else CHECK((t_k >= t0 + MS(1000) || (v >= 80U && v <= 100U)) && t_k && t_k <= t0 + MS(1200), "%.1f V: the contactor opened after %.0f ms, not after Tglitch (1 s)", v / 10.0, DT_MS(t_k, t0));
    if (v < 45U) CHECK(pwm_duty() == -1, "the SE offers PWM at CP level 0 instead of waiting for the pilot");
    if (!(v >= 50U && v <= 70U)) CHECK(!nodes[SE_N]->hal->contactor[0], "the contactor closed again at %.1f V", v / 10.0);
    pl.force_on = 0;
    run_ms(9000);
    CHECK(both_charge(), "no charging within 9 s of the pilot's return");
}

/* An EV that answers on LIN and has not chosen a version after Tpwm (variants). The argument: 0 it does not list version 0: no PWM, at any time (J3068 5.3.1.4, J3068/1 4.2.2.1); 1 it lists version 0:
   LIN goes on until Tver, for it has answered and may still choose; the SE shows its Error for 2 s, and PWM takes the place of the restart */
/* REQ: J3068 9.5.2.2, J3068 5.3.1.4, J3068/1 4.2.2.1 */
static void sc_pwm_and_an_ev_on_lin(void) {
    unsigned long t_pwm;
    bench_start(200);
    run_ms(12000);
    t_pwm = when('M', HAL_PILOT_PWM, 0);
    if (g_param == 0UL) CHECK(t_pwm == 0, "5.3.1.4, J3068/1 4.2.2.1: PWM %.1f s after the start at an EV that answers on LIN and does not list version 0", t_pwm / 1e6);
    else {
        unsigned long t1 = first_frame(0, 0, 0) ? frame_start_us(first_frame(0, 0, 0)) : 0;
        CHECK(t_pwm >= t1 + MS(6900) && t_pwm <= t1 + MS(7300), "9.5.2.2, 10.3.2.1: PWM %.2f s after the first header, not after Tver (5 s) and the 2 s of the Error", (t_pwm - t1) / 1e6);
        CHECK(both_charge(), "no charging with PWM");
    }
}

/* An EV that shares no version but 0 with the SE, and chooses it (a variant): SeSelectedVersion = 0 with SeStatusVer = Complete goes out for at least a whole cycle of schedule Ver, then the schedule stops and
   the pair charges with PWM (9.5.2.5, 9.5.4) */
/* REQ: J3068 9.5.2.5, J3068 9.5.4.1, J3068 9.5.4.2 */
static void sc_ev_chooses_pwm(void) {
    unsigned long n, i, t_first = 0, t_last = 0, t_end = 0;
    unsigned lists = 0, infos = 0, errors = 0;
    bench_start(200);
    run_ms(6000);
    n = vb_frame_count(0);
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (!f) continue;
        t_end = frame_start_us(f);
        if (f->nbytes != 9U) continue;
        if (f->id == 0 && sig(f, "SeStatusVer") == 2U) errors++;
        if (f->id == 0 && sig(f, "SeSelectedVersion") == 0U && sig(f, "SeStatusVer") == 1U) { lists++; if (!t_first) t_first = frame_start_us(f); t_last = frame_start_us(f); }
        if (f->id == 11 && t_first && f->bytes[0] == 0U) infos++;
    }
    INFO("version 0 selected in %u SeVersionLists over %.0f ms; last header at %.3f s; duty %d %%", lists, DT_MS(t_last, t_first), t_end / 1e6, pwm_duty());
    CHECK(errors == 0, "9.5.2.5: the SE answered the choice of version 0 with SeStatusVer = Error");
    CHECK(lists >= 2U && infos >= 1U, "9.5.4.1: SeSelectedVersion = 0 went out in %u SeVersionLists and %u SeInfoLists, less than a cycle", lists, infos);
    CHECK(t_end <= t_last + MS(200), "9.5.4.2: schedule Ver goes on after the choice of PWM");
    CHECK(both_charge() && pwm_duty() == 53, "9.5.4.2: no PWM charging within 6 s (duty %d %%)", pwm_duty());
}

/* Disturbances of the pilot in a PWM session. The argument is kind * 1000 + strength: kinds 1 jitter of the edges (us), 2 missed edges (of 1000), 3 spikes (of 1000 periods), 4 noise on the samples (tenths of
   a volt), 5 wild samples (of 1000), 6 and 7 hum of 50 and 60 Hz (tenths of a volt); 8 some of everything (strength 1 to 10). For 20 s nothing may change: no opening, and the EV's limit stays
   between 30 and 32 A. Then the SE lowers its offer to 16 A: the EV follows within 0.5 s. An ordinary stop and a new start work; and the reactions with a time limit keep it: 0 V opens the contactor
   within 0.12 s and an unplug within TSE_12 (0.1 s). 100000 more: the disturbance begins only when the pair charges, and there is no pause in it */
static void set_noise(unsigned kind, unsigned k) {
    memset(&pl.noise, 0, sizeof pl.noise);
    switch (kind) {
        case 1: pl.noise.jitter_us = k; break;
        case 2: pl.noise.miss = k; break;
        case 3: pl.noise.spikes = k; break;
        case 4: pl.noise.volts = k / 10.0; break;
        case 5: pl.noise.hits = k; break;
        case 6: pl.noise.hum = k / 10.0; pl.noise.hum_hz = 50; break;
        case 7: pl.noise.hum = k / 10.0; pl.noise.hum_hz = 60; break;
        case 8: pl.noise.jitter_us = k; pl.noise.miss = 5U * k; pl.noise.spikes = 5U * k; pl.noise.volts = 0.05 * k; pl.noise.hits = 5U * k; pl.noise.hum = 0.03 * k; pl.noise.hum_hz = 50; break;
        default: break;
    }
}
static void sc_pwm_noise(void) {
    unsigned long seed = g_param / 1000000UL;
    unsigned late = g_param / 100000UL % 10UL != 0UL, kind = (unsigned)(g_param % 100000UL / 1000UL), k = (unsigned)(g_param % 1000UL), changes = 0, open_ms = 0;
    int amps, last, lo = 999, hi = 0, worst = 0;
    unsigned long ms, t0, t_follow = 0;
    if (seed) noise_state = 7919UL * seed;
    bench_start(200);
    if (!late) set_noise(kind, k);
    CHECK(run_to_pwm_charging(10000), "no PWM charging within 10 s");
    if (late) set_noise(kind, k);
    run_ms(1000);
    last = nodes[EV_N]->avail_amps(0);
    for (ms = 0; ms < 20000UL; ms++) {
        run_ms(1);
        amps = nodes[EV_N]->avail_amps(0);
        if (amps != last) changes++;
        last = amps;
        if (amps < lo) lo = amps;
        if (amps > hi) hi = amps;
        if (!both_charge()) open_ms++;
    }
    t0 = t_us;
    console_send(SE_N, ">SI:10#");
    for (ms = 0; ms < 3000UL; ms++) { run_ms(1); amps = nodes[EV_N]->avail_amps(0); if (amps > 16) { t_follow = 0; if (ms > 500UL && amps > worst) worst = amps; } else if (!t_follow) t_follow = t_us; }
    INFO("kind %u, strength %u: the EV's limit %d to %d A, %u changes in 20 s; not charging for %u ms; 16 A followed after %.0f ms; above it later than 0.5 s: %d A", kind, k, lo, hi, changes, open_ms, t_follow ? DT_MS(t_follow, t0) : -1.0, worst);
    CHECK(open_ms == 0, "the supply was interrupted for %u ms of 20 s", open_ms);
    CHECK(lo >= 30 && hi <= 32, "the EV's limit went from %d to %d A although the SE offers 32 A", lo, hi);
    CHECK(t_follow && t_follow <= t0 + MS(500), "the EV followed a lower offer after %.0f ms (up to %d A later than 0.5 s)", t_follow ? DT_MS(t_follow, t0) : -1.0, worst);
    t0 = t_us;
    if (!late) {
        console_send(SE_N, ">EU:82:S#"); run_ms(4000);
        CHECK(when('K', 0, t0) && when('K', 0, t0) <= t0 + MS(3300), "an ordinary stop: the contactor opened after %.0f ms", DT_MS(when('K', 0, t0), t0));
        console_send(SE_N, ">EU:82:C#"); run_ms(6000);
        CHECK(both_charge(), "no charging after the stop");
        t0 = t_us; pl.cp_short = 1; run_ms(1500); pl.cp_short = 0;
        CHECK(when('K', 0, t0) >= t0 + MS(950) && when('K', 0, t0) <= t0 + MS(1250), "10.8.3.1: 0 V opened the contactor after %.0f ms, not after 1 s", DT_MS(when('K', 0, t0), t0));
        run_ms(8000);
        CHECK(both_charge(), "no charging after a short of 1.5 s");
    }
    t0 = t_us; unplug(); run_ms(2000);
    INFO("an unplug opened the contactor after %.0f ms", DT_MS(when('K', 0, t0), t0));
    CHECK(when('K', 0, t0) && when('K', 0, t0) <= t0 + MS(100), "10.8.4.1: an unplug opened the contactor after %.0f ms, not within TSE_12 (100 ms)", DT_MS(when('K', 0, t0), t0));
}

/* Duty cycles at the ends of J1772's ranges, with 10 us of jitter and 1 of 100 edges missing. The argument is the duty in per cent: 5 (the digital one: no current from it), 8 and 10 (6 A), 85 and 96. For 20 s the EV's
   limit does not move by more than one step */
static void sc_pwm_duty_edges(void) {
    unsigned long ms;
    int amps, lo = 999, hi = -1;
    unsigned changes = 0;
    int last;
    bench_start(200);
    nodes[EV_N]->hal->prox_sample[0] = 0x38;   /* a 63 A cord: the EV reads the pilot, not the coding */
    CHECK(run_to_pwm_charging(10000), "no PWM charging within 10 s");
    pl.station_pwm = (unsigned)g_param * 10U;
    pl.noise.jitter_us = 10; pl.noise.miss = 10;
    run_ms(2500);
    last = nodes[EV_N]->avail_amps(0);
    for (ms = 0; ms < 20000UL; ms++) { run_ms(1); amps = nodes[EV_N]->avail_amps(0); if (amps != last) changes++; last = amps; if (amps < lo) lo = amps; if (amps > hi) hi = amps; }
    INFO("%lu %%: the EV's limit %d to %d A, %u changes", g_param, lo, hi, changes);
    if (g_param == 5UL) CHECK(hi == 0, "the EV takes a duty of 5 %% for %d A", hi);
    else CHECK(lo > 0 && hi - lo <= 3 && changes <= 4U, "the EV's limit jumps at %lu %%: %d to %d A, %u changes", g_param, lo, hi, changes);
}

/* The offer drifts from 53 to 27 % by 1 % in 0.5 s and back, with 5 us of jitter: the EV's limit is never more than 1 A above the offer of 0.4 s before */
static void sc_pwm_drift(void) {
    unsigned long ms;
    unsigned duty = 530;
    int worst = -99, over;
    bench_start(200);
    CHECK(run_to_pwm_charging(10000), "no PWM charging within 10 s");
    pl.noise.jitter_us = 5;
    for (ms = 0; ms < 26000UL; ms++) {
        if (ms % 500UL == 0) { duty = ms < 13000UL ? 530U - (unsigned)(ms / 500UL) * 10U : 270U + (unsigned)((ms - 13000UL) / 500UL) * 10U; pl.station_pwm = duty; }
        run_ms(1);
        over = nodes[EV_N]->avail_amps(0) - (int)(duty * 6U / 100U);
        if (ms % 500UL >= 400UL && over > worst) worst = over;
    }
    CHECK(worst <= 1, "the EV's limit was %d A above the offer, 0.4 s after the offer had changed", worst);
    CHECK(both_charge(), "the supply was interrupted");
}

/* The EV's tick holds its interrupts off, and an edge that comes meanwhile is seen late; the two crystals differ by 50 ppm, so the edges move through the tick in about a second, every 20 s. The argument:
   offer in A * 1000 + how long the tick is in us; 1000000 more: a difference of 5 ppm only. 2000000 more: the same, and
   the falling edge begins in the middle of the tick; an offer that is lower by less than the tick's length comes 1 s later, and no measurement shows it. 3000000 more: no difference, and the falling edge stays in
   the tick for 120 s: the limit is at least 6 A, and S2 opens when the station ends its PWM. 4000000 more:
   no difference, and the station goes from its offer straight to 5 %, whose falling edge lies in the tick: a known limitation, 6 A after 3 s at the latest, and 0 A when the edge has moved on. The EV never takes more than 1 A above the offer, and the supply goes on. A lower offer in between is followed */
static unsigned offer_duty(unsigned amps) { return amps > 51U ? (amps * 4U + 640U + 9U) / 10U * 10U : ((amps * 100U + 5U) / 6U + 9U) / 10U * 10U; }      /* tenths of a per cent; the bench's step is 10 us */
static int offer_of(unsigned duty) { int a = duty > 850U ? (int)((duty / 10U - 64U) * 5U / 2U) : (int)(duty / 10U * 3U / 5U); return a > 48 ? 48 : a; }   /* J1772 Table 6; the EV is rated 48 A */
static void sc_pwm_edges_wait(void) {
    unsigned long ms, over_ms = 0, low_ms = 0, off_ms = 0, late_ms = 0, zero_ms = 0, zeros = 0, zero_now = 0, longest = 0, opened; int worst = -99, low = 99, slow = g_param >= 1000000UL;
    unsigned offer = (unsigned)(g_param % 1000000UL / 1000UL), duty = offer_duty(offer); unsigned long t_change = 0;
    bench_start(200); nodes[EV_N]->hal->prox_sample[0] = 0x38;      /* a cord for 63 A */
    CHECK(run_to_pwm_charging(10000), "no PWM charging within 10 s");
    pl.station_pwm = duty; run_ms(1000);
    pl.hold_us = (unsigned)(g_param % 1000UL); pl.drift = slow ? 2000U : 200U;
    if (g_param >= 4000000UL) {
        int first = 0, then = 0, a;
        pl.drift = 0; run_ms(1); pl.next_rise_us += (1000UL + pl.hold_us / 2UL / 10UL * 10UL - (pl.next_rise_us + 50UL - pl.hold_from_us) % 1000UL) % 1000UL;
        run_ms(500); pl.station_pwm = 50U;
        for (ms = 0; ms < 10000UL; ms++) { run_ms(1); a = nodes[EV_N]->avail_amps(0); if (ms >= 200UL && ms < 3500UL && a > first) first = a; if (ms >= 3500UL && a > then) then = a; }
        pl.next_rise_us += 400UL; run_ms(1000);
        INFO("from %u A straight to 5 %%: up to %d A in the first 3.5 s, then %d A; %d A a second after the edge has moved on", offer, first, then, nodes[EV_N]->avail_amps(0));
        CHECK(then <= 6, "the limit was still %d A 3.5 s after the station had gone to 5 %%", then);
        CHECK(nodes[EV_N]->avail_amps(0) == 0, "the limit is %d A at 5 %% although no edge waits", nodes[EV_N]->avail_amps(0));
        return;
    }
    if (g_param >= 3000000UL) {
        unsigned long t0 = t_us; unsigned c, n = 0; int least = 99, most = 0;
        pl.drift = 0; run_ms(1); pl.next_rise_us += (1000UL + pl.hold_us / 2UL / 10UL * 10UL - (pl.next_rise_us + duty - pl.hold_from_us) % 1000UL) % 1000UL;
        opened = nchg;
        for (ms = 0; ms < 120000UL; ms++) { int a; run_ms(1); a = nodes[EV_N]->avail_amps(0); if (a < least) least = a; if (a > most) most = a; }
        for (c = opened; c < nchg; c++) if (chg[c].what == 'S') n++;
        INFO("an edge that stays in the tick for 120 s: the limit %d to %d A at an offer of %u A; S2 moved %u times", least, most, offer, n);
        CHECK(least >= 6 && most <= (int)offer && n == 0U, "the limit went from %d to %d A, and S2 moved %u times", least, most, n);
        t0 = t_us; pl.station_pwm = 0; pl.force_on = 0; CHECK(nodes[SE_N]->set_safety_limit(0) == 1, "the limit was refused"); run_ms(5000);
        CHECK(when('S', 'B', t0) && when('S', 'B', t0) <= t0 + MS(3000), "J1772: the station has ended its PWM, and S2 is not open 3 s later");
        return;
    }
    if (g_param >= 2000000UL) {
        run_ms(1); pl.next_rise_us += (1000UL + pl.hold_us / 2UL / 10UL * 10UL - (pl.next_rise_us + duty - pl.hold_from_us) % 1000UL) % 1000UL;
        run_ms(1000); pl.station_pwm = duty - 40U; t_change = 0;
        for (ms = 0; ms < 8000UL; ms++) { run_ms(1); if (nodes[EV_N]->avail_amps(0) > offer_of(pl.station_pwm) + 1) late_ms++; }
        INFO("a lower offer that no measurement shows is followed after %lu ms", late_ms);
        CHECK(late_ms <= 3500UL, "9.7.3.6: a lower offer was followed only after %lu ms", late_ms);
        CHECK(both_charge(), "the supply was interrupted");
        return;
    }
    opened = nchg;
    for (ms = 0; ms < (slow ? 210000UL : 42000UL); ms++) {
        int a, now = offer_of(pl.station_pwm);
        if (!slow && ms == 30000UL && offer > 6U) { pl.station_pwm = duty - 40U; t_change = ms; }          /* about 2.4 A less */
        run_ms(1); a = nodes[EV_N]->avail_amps(0);
        if (t_change && ms - t_change < 5000UL) { if (a > now + 1) late_ms++; continue; }
        if (a - now > worst) worst = a - now;
        if (a - now > 1) over_ms++;
        if (a < low) low = a;
        if (a < now - 1) low_ms++;
        if (!both_charge()) off_ms++;
        if (a == 0) { zero_ms++; if (!zero_now++) zeros++; if (zero_now > longest) longest = zero_now; } else zero_now = 0;
    }
    { unsigned long c, n = 0; for (c = opened; c < nchg; c++) if (chg[c].what == 'S' && chg[c].value == 'B') n++; INFO("0 A in %lu times, %lu ms in all, %lu ms at the longest, in %lu s; S2 opened %lu times", zeros, zero_ms, longest, ms / 1000UL, n); }
    INFO("offer %u A, tick %u us: at most %d A above the offer (more than 1 A for %lu ms), at least %d A (more than 1 A below it for %lu ms), no supply for %lu ms; a lower offer followed after %lu ms", offer, pl.hold_us, worst, over_ms, low, low_ms, off_ms, late_ms);
    CHECK(worst <= 1, "J1772 Table 6: the EV took up to %d A more than the station offered, for %lu ms", worst, over_ms);
    {   /* the longest wait is twice the tick, a LIN tick and what the port adds, and the limit may be lower by no more than that */
        int bound = duty > 2U * pl.hold_us + 86U + 40U ? offer_of(duty - 40U - 2U * pl.hold_us - 46U) - 1 : 6;
        CHECK(low >= (bound > 6 ? bound : 6), "the limit fell to %d A at an offer of %u A, not to %d A at the least", low, offer, bound > 6 ? bound : 6);
    }
    CHECK(off_ms == 0, "the supply was interrupted for %lu ms", off_ms);
    CHECK(late_ms <= 3500UL, "9.7.3.6: a lower offer was followed only after %lu ms", late_ms);
}

/* Every phase between the EV's tick and the station's pilot, 100 of them, 10 us apart, 0.35 s each, at offers of 6, 16, 32, 57 and 80 A. The argument: how long the tick holds the interrupts off, in us (every 21st
   tick twice as long); 1000 more: at random between 50 us and that. The EV's limit is never above the offer, whatever edge waits */
static void sc_pwm_all_phases(void) {
    static const unsigned OFFER[] = { 6, 16, 32, 57, 80 };
    unsigned o, phase, ms; int over_all = -99, least_all = 99;
    bench_start(200);
    nodes[EV_N]->hal->prox_sample[0] = 0x38;                 /* a cord for 63 A, so that it is not the cord that limits */
    CHECK(run_to_pwm_charging(10000), "no PWM charging within 10 s");
    pl.hold_us = (unsigned)(g_param % 1000UL); pl.hold_varies = g_param >= 1000UL; noise_state = 4711UL;
    for (o = 0; o < 5U; o++) {
        int worst = -99, low = 99; unsigned at = 0, over = 0, below = 0;
        pl.station_pwm = offer_duty(OFFER[o]); run_ms(5000);
        for (phase = 0; phase < 100U; phase++) {
            int now = offer_of(pl.station_pwm), is_over = 0, is_low = 0;
            pl.next_rise_us += 10UL;
            for (ms = 0; ms < 350U; ms++) {
                int a;
                run_ms(1); a = nodes[EV_N]->avail_amps(0);
                if (a - now > worst) { worst = a - now; at = phase; }
                if (a > now) is_over = 1;
                if (a < now - 1) is_low = 1;
                if (a < low) low = a;
            }
            over += (unsigned)is_over; below += (unsigned)is_low;
        }
        INFO("tick %u us, offer %u A: at most %d A above it (step %u), above it in %u of 100 phases; at least %d A, more than 1 A below it in %u phases", pl.hold_us, OFFER[o], worst, at, over, low, below);
        if (worst > over_all) over_all = worst;
        if (low < least_all) least_all = low;
    }
    CHECK(over_all <= 0, "J1772 Table 6: the EV's limit was %d A above the offer", over_all);
    CHECK(least_all >= 6, "the limit fell to %d A at an offer of 6 A or more", least_all);
    CHECK(both_charge(), "the supply was interrupted");
}

/* Edges that are not seen, together with edges that wait: a tick of 130 us, crystals 50 ppm apart, 42 s. The argument: of 1000 edges so many are missed * 100 + the offer in A, 1000000 more for each
   other pattern; 10000000 more: jitter of so many us instead; 20000000 more: jitter, and crystals 5 ppm apart, 210 s; 30000000 more: the
   same jitter without a tick that holds anything off, to compare: that much jitter alone can give 1 A too much for a moment. With missed edges the limit is never above the offer. Known
   limitations (docs/TIMING.md): with 30 us of jitter it can be up to 2 A above it, and at 75 A and more missed edges can take it down for a moment */
static void sc_pwm_missed_and_late(void) {
    unsigned long ms, zero_ms = 0, over_ms = 0; int worst = -99, low = 99, offer = (int)(g_param % 100UL);
    bench_start(200); nodes[EV_N]->hal->prox_sample[0] = 0x38;
    CHECK(run_to_pwm_charging(10000), "no PWM charging within 10 s");
    pl.station_pwm = offer_duty((unsigned)offer); run_ms(1000);
    pl.hold_us = 130U; pl.drift = 200U; noise_state = 4711UL + g_param / 1000000UL % 10UL;
    if (g_param >= 10000000UL) pl.noise.jitter_us = (unsigned)(g_param % 1000000UL / 100UL); else pl.noise.miss = (unsigned)(g_param % 1000000UL / 100UL);
    if (g_param >= 20000000UL) pl.drift = 2000U;
    if (g_param >= 30000000UL) pl.hold_us = 0;
    for (ms = 0; ms < (g_param >= 20000000UL ? 210000UL : 42000UL); ms++) {
        int a; run_ms(1); a = nodes[EV_N]->avail_amps(0);
        if (a - offer_of(pl.station_pwm) > worst) worst = a - offer_of(pl.station_pwm);
        if (a < low) low = a;
        if (a == 0) zero_ms++;
        if (a > offer_of(pl.station_pwm)) over_ms++;
    }
    INFO("%u of 1000 edges missed, jitter %u us, offer %d A: at most %d A above it, for %lu ms, at least %d A, 0 A for %lu ms", pl.noise.miss, pl.noise.jitter_us, offer, worst, over_ms, low, zero_ms);
    if (pl.noise.jitter_us) CHECK(worst <= 2 && over_ms <= ms / 20UL, "J1772 Table 6: the EV's limit was up to %d A above the offer, for %lu ms: more than the known limitation", worst, over_ms);
    else CHECK(worst <= 0, "J1772 Table 6: the EV's limit was %d A above the offer", worst);
    CHECK(low >= 6, "a missed edge was taken for a pulse that is no offer: the limit fell to %d A, 0 A for %lu ms", low, zero_ms);
    CHECK(both_charge(), "the supply was interrupted");
}

/* A plug-in at every phase between the EV's tick and the pilot, 50 of them, with no difference between the crystals. The argument: the offer in A * 1000 + how long the tick is in us;
   1000000 more: at random between 50 us and that, so that an edge waits in some measurements only. At 16 A and more the EV
   starts within 5 s after the PWM has begun, whatever the phase. At 6 A it cannot tell the pilot from the 5 % of a station that asks for digital communication while an edge lies in the tick */
static void sc_pwm_plug_in_phases(void) {
    unsigned k, no = 0; unsigned long worst = 0; unsigned offer = (unsigned)(g_param % 1000000UL / 1000UL);
    noise_state = 4711UL;
    for (k = 0; k < 50U; k++) {
        unsigned long t0 = 0, t_s2 = 0, ms;
        bench_start(200); vb_set_mute(EV_N, 1); nodes[EV_N]->hal->prox_sample[0] = 0x38; pl.hold_us = (unsigned)(g_param % 1000UL); pl.hold_varies = g_param >= 1000000UL;
        for (ms = 0; ms < 5000UL && !pl.pwm_on; ms++) run_ms(1);
        t0 = t_us; pl.station_pwm = offer_duty(offer); pl.next_rise_us += 20UL * k;
        for (ms = 0; ms < 8000UL && !t_s2; ms++) { run_ms(1); t_s2 = when('S', 'C', t0); }
        if (!t_s2) no++; else if (t_s2 - t0 > worst) worst = t_s2 - t0;
    }
    INFO("offer %u A, tick %lu us: no start within 8 s in %u of 50 phases; otherwise after %.1f s at the latest", offer, g_param % 1000UL, no, worst / 1e6);
    if (offer >= 16U) CHECK(no == 0U && worst <= MS(5000), "the EV did not start in %u of 50 phases, or only after %.1f s", no, worst / 1e6);
    else CHECK(no <= 15U, "the EV did not start in %u of 50 phases", no);
}

/* A pilot of 5 %: the station asks for digital communication, and offers no current. The argument: 0 at the plug-in: S2 stays open; 1 after an offer: S2 opens, and closes when there is an offer again */
static void sc_pwm_digital(void) {
    unsigned long t0;
    bench_start(200); nodes[EV_N]->hal->prox_sample[0] = 0x38;
    if (g_param == 0UL) {
        vb_attach(1, 1); while (t_us < MS(5000) && !pl.pwm_on) run_ms(1);
        t0 = t_us; pl.station_pwm = 50U; run_ms(8000);
        CHECK(!when('S', 'C', 0) && !when('K', 1, 0), "J1772 4.3: S2 closed %.1f s after the plug-in at a pilot of 5 %%", DT_MS(when('S', 'C', 0), t0) / 1000.0);
    } else {
        CHECK(run_to_pwm_charging(10000), "no PWM charging within 10 s"); pl.station_pwm = 270U; run_ms(2000);
        t0 = t_us; pl.station_pwm = 50U; run_ms(5000);
        CHECK(when('S', 'B', t0) && when('S', 'B', t0) <= t0 + MS(3000), "J1772 4.3: S2 is still closed 3 s after the offer has changed to 5 %%");
    }
    t0 = t_us; pl.station_pwm = 270U; run_ms(6000);
    CHECK(nodes[EV_N]->hal->ev_state[0] == 'C' && nodes[EV_N]->avail_amps(0) == 16, "no S2 with an offer of 16 A after the 5 %%: %d A", nodes[EV_N]->avail_amps(0));
}

/* The inlet's lock at a station that offers only PWM. Built without PWM charging the EV cannot charge there, and does not hold the connector; built with it, it locks at an offer, before S2 closes, and not
   at 5 % (the argument: 0 no PWM charging, 1 with it, at an offer, 2 with it, at 5 %) */
static void sc_lock_at_a_pwm_station(void) {
    unsigned long t_l;
    bench_start(200); fit_the_lock(200); vb_attach(1, 1); run_ms(1500);
    pl.station_pwm = g_param == 2UL ? 50U : 530U; run_ms(20000);
    t_l = when('L', 1, 0);
    if (g_param == 1UL) CHECK(t_l && when('S', 'C', 0) > t_l, "9.7.2.1: at a PWM offer the inlet was not locked before S2 closed");
    else CHECK(!t_l && !pl.lock.locked && !when('S', 'C', 0), "the EV holds the connector at a station at which it cannot charge: locked %.2f s after the plug-in", DT_MS(t_l, MS(200)) / 1000.0);
}

/* LIN starts over while the pair charges: the inlet stays locked all the time, and is locked before the next EvStatusOp = Permit_V. The argument: 0 the SE starts over, 1 no headers for 4 s */
/* REQ: J3068 9.7.2.1 */
static void sc_lock_over_a_restart(void) {
    unsigned long t0; unsigned c, opened_n = 0;
    bench_start(200); fit_the_lock(200);
    CHECK(run_to_charging(9000), "no charging within 9 s"); CHECK(pl.lock.locked, "the pair charges, and the inlet is not locked");
    run_ms(1000); t0 = t_us;
    if (g_param == 0UL) nodes[SE_N]->poke_selected_version(0xFF); else { vb_set_mute(SE_N, 1); run_ms(4000); vb_set_mute(SE_N, 0); }
    run_ms(10000);
    for (c = 0; c < nchg; c++) if (chg[c].what == 'L' && chg[c].value == 0 && chg[c].t_us >= t0) opened_n++;
    CHECK(opened_n == 0 && pl.lock.locked, "the inlet opened %u times over a new start of LIN", opened_n);
    CHECK(charging(), "no charging after the new start");
}

/* A lower offer at every phase between the EV's tick and the pilot, 50 of them, with ticks that vary and crystals that are the same: an edge waits in some measurements and not in others, for as long as the
   phase stays. The argument: the longest tick in us; 1000 more for each other pattern.
   1000000 * N more: one phase only, the falling edge 100 us after a tick of 130 us began, one tick in N is 50 us long, so that few measurements are good; from 16 to 14 A, ten patterns. The EV follows within TEVadapt (5 s, J3068 9.7.3.6) */
/* REQ: J3068 9.7.3.6 */
static void sc_pwm_lower_offer(void) {
    static const unsigned STEPS[][2] = { { 57, 20 }, { 20, 6 }, { 18, 16 }, { 32, 13 }, { 48, 40 } };
    unsigned k, s, bad = 0, worst_step = 0, worst_phase = 0; unsigned long worst = 0;
    if (g_param >= 1000000UL) {
        for (k = 0; k < 10U; k++) {
            unsigned long ms, last = 0; unsigned duty = offer_duty(16);
            bench_start(200); nodes[EV_N]->hal->prox_sample[0] = 0x38;
            if (!run_to_pwm_charging(10000)) { bad++; continue; }
            noise_state = 4711UL + k; pl.station_pwm = duty; run_ms(1000);
            pl.hold_us = 130U; run_ms(1); pl.next_rise_us += (1000UL + 100UL - (pl.next_rise_us + duty - 40U - pl.hold_from_us) % 1000UL) % 1000UL; pl.hold_us = 0; run_ms(1000);
            pl.hold_us = 130U; pl.hold_rarely_short = (unsigned)(g_param / 1000000UL); pl.station_pwm = duty - 40U;
            for (ms = 0; ms < 12000UL; ms++) { run_ms(1); if (nodes[EV_N]->avail_amps(0) > offer_of(pl.station_pwm)) last = ms + 1UL; }
            if (last > worst) worst = last;
            if (last > 5000UL) bad++;
        }
        INFO("one tick in %lu is short: followed after %lu ms at the latest, later than 5 s in %u of 10 patterns", g_param / 1000000UL, worst, bad);
        CHECK(bad == 0, "9.7.3.6: a lower offer was not followed within 5 s in %u of 10 patterns", bad);
        return;
    }
    for (k = 0; k < 50U; k++) {
        bench_start(200); nodes[EV_N]->hal->prox_sample[0] = 0x38;
        if (!run_to_pwm_charging(10000)) { bad++; continue; }
        noise_state = 4711UL + g_param / 1000UL * 100UL + k;
        pl.next_rise_us += 20UL * k;
        for (s = 0; s < 5U; s++) {
            unsigned long ms, last = 0; int offer;
            pl.hold_us = 0; pl.station_pwm = offer_duty(STEPS[s][0]); run_ms(1000);        /* the higher offer is measured well ... */
            pl.hold_us = (unsigned)(g_param % 1000UL); pl.hold_varies = 1; run_ms(500);
            pl.station_pwm = offer_duty(STEPS[s][1]); offer = offer_of(pl.station_pwm);       /* ... and the lower one is not */
            for (ms = 0; ms < 9000UL; ms++) { run_ms(1); if (nodes[EV_N]->avail_amps(0) > offer + 1) last = ms + 1UL; }
            if (last > worst) { worst = last; worst_step = s; worst_phase = k; }
            if (last > 5000UL) bad++;
        }
    }
    INFO("ticks of 50 to %lu us, 50 phases, 5 changes each: followed after %lu ms at the latest (from %u to %u A, phase %u), later than 5 s in %u of 250", g_param % 1000UL, worst, STEPS[worst_step][0], STEPS[worst_step][1], worst_phase, bad);
    CHECK(bad == 0, "9.7.3.6: a lower offer was not followed within 5 s in %u of 250 cases", bad);
}

/* The EV sees no pilot edges for so many ms (the argument) while the pair charges. 150 ms change nothing. 1500 ms: its limit is 0 within 0.35 s, S2 opens within 3 s, and the pair charges again afterwards */
static void sc_pwm_pilot_lost(void) {
    unsigned long ms, t0, t_zero = 0;
    unsigned changes = 0;
    int last;
    bench_start(200);
    CHECK(run_to_pwm_charging(10000), "no PWM charging within 10 s");
    run_ms(1000);
    last = nodes[EV_N]->avail_amps(0);
    t0 = t_us;
    pl.noise.node = 2; pl.noise.miss = 1000;
    for (ms = 0; ms < 5000UL; ms++) {
        if (ms == g_param) pl.noise.miss = 0;
        run_ms(1);
        if (nodes[EV_N]->avail_amps(0) != last) changes++;
        last = nodes[EV_N]->avail_amps(0);
        if (last == 0 && !t_zero) t_zero = t_us;
    }
    INFO("no edges for %lu ms: the limit 0 A after %.0f ms, S2 open after %.0f ms", g_param, t_zero ? DT_MS(t_zero, t0) : -1.0, DT_MS(when('S', 'B', t0), t0));
    if (g_param <= 200UL) CHECK(changes == 0 && when('S', 'B', t0) == 0, "a gap of %lu ms in the pilot changed the EV's limit or opened S2", g_param);
    else CHECK(t_zero && t_zero <= t0 + MS(350) && when('S', 'B', t0) && when('S', 'B', t0) <= t0 + MS(3000), "the pilot is gone: the limit went to 0 A after %.0f ms, S2 opened after %.0f ms", t_zero ? DT_MS(t_zero, t0) : -1.0, DT_MS(when('S', 'B', t0), t0));
    run_ms(5000);
    CHECK(both_charge() && nodes[EV_N]->avail_amps(0) >= 30, "no charging after the pilot came back");
}

/* LIN sleep's rules for a PWM pilot (J1772 Appendix E), with this SE as the PWM station. The vehicle does not want to charge: after its delay the EV sleeps while the pilot oscillates. The station stops and starts its
   PWM: the EV wakes (B1 to B2) and does not close S2. The vehicle wants to charge: it does */
/* REQ: J3068 10.1.1.1 */
static void sc_pwm_sleep(void) {
    bench_start(200);
    CHECK(run_to_pwm_charging(8000), "no PWM charging within 8 s");
    console_send(EV_N, ">EU:82:S#");
    run_ms(9000);
    CHECK(said(EV_N, "LIN sleep ch A: 07") == 1 && pwm_duty() == 53, "N3: the EV does not sleep on an oscillating pilot");
    run_ms_open(5000, "asleep on PWM");
    console_send(SE_N, ">EU:82:S#"); run_ms_open(600, "PWM stops, for 3 s at least");
    console_send(SE_N, ">EU:82:C#"); run_ms_open(4400, "PWM is back");
    CHECK(said(EV_N, "LIN wake ch A: 05") == 1, "N4: PWM that begins again did not wake the EV");
    run_ms_open(7000, "the vehicle still does not want to charge");
    CHECK(said(EV_N, "LIN sleep ch A: 07") == 2, "the EV does not sleep again");
    console_send(EV_N, ">EU:82:C#"); run_ms(4000);
    CHECK(both_charge(), "no charging after the vehicle wanted to again");
}

/* Random events in PWM sessions (the argument is the seed): pauses, limits, faults, unplugging, CP level 0. The contactor is never closed for more than TSEopen with S2 open; the pair charges when everything is
   right again, and after a new plug-in */
/* REQ: J3068 9.5.4.2 */
static void sc_pwm_random(void) {
    static const unsigned long WAIT[] = { 7, 40, 130, 400, 1100, 2300, 5000 };
    unsigned i, open_s2 = 0, worst = 0;
    unsigned long k, d;
    rnd_state = 104729UL * (g_param + 1UL);
    bench_start(200);
    CHECK(run_to_pwm_charging(8000), "no PWM charging within 8 s");
    for (i = 0; i < 40U; i++) {
        d = 100UL + rnd(3500);
        switch (rnd(12)) {
            case 0: console_send(EV_N, ">EU:82:S#"); break;
            case 1: case 2: console_send(EV_N, ">EU:82:C#"); break;
            case 3: console_send(SE_N, ">EU:82:S#"); break;
            case 4: case 5: console_send(SE_N, ">EU:82:C#"); break;
            case 6: (void)nodes[SE_N]->report_fault((int)rnd(2)); break;
            case 7: (void)nodes[SE_N]->set_safety_limit(rnd(2) ? 255U : rnd(20)); break;
            case 8: (void)nodes[SE_N]->set_coding(rnd(2) ? 13U : 32U); break;
            case 9: unplug(); run_ms(d); plug_in(0x66); vb_attach(1, 1); break;
            case 10: pl.cp_short = 1; run_ms(d); pl.cp_short = 0; break;
            default: console_send(SE_N, rnd(2) ? ">SI:00#" : ">SI:10#"); break;
        }
        for (k = WAIT[rnd(7)] + rnd(30); k > 0; k--) {
            run_ms(1);
            open_s2 = (nodes[SE_N]->hal->contactor[0] && nodes[EV_N]->hal->ev_state[0] != 'C') ? open_s2 + 1U : 0U;
            if (open_s2 > worst) worst = open_s2;
        }
    }
    CHECK(worst <= 200U, "the contactor was closed for %u ms with S2 open", worst);
    (void)nodes[SE_N]->report_fault(0); (void)nodes[SE_N]->set_safety_limit(255); (void)nodes[SE_N]->set_coding(32);
    console_send(SE_N, ">EU:82:C#"); run_ms(50); console_send(SE_N, ">SI:20#"); run_ms(50); console_send(EV_N, ">EU:82:C#");
    run_ms(8000);
    CHECK(both_charge() && pwm_duty() == 53, "a dead end: no PWM charging within 8 s although nothing is against it (duty %d %%)", pwm_duty());
    unplug(); run_ms(3000); plug_in(0x66);
    CHECK(run_to_pwm_charging(6000), "a new plug-in does not charge");
}

/* An EV controller that has not been configured: it sends 0 for all eight limits of schedule Init. The argument: 0 all are 0 for 4 s, then valid; 1 to 8 one of them is valid all the time; 11 to 18 one of them is
   Not Available; 20 all are 0 for the first 0.5 s of Init only; 27, 28, 29 all are 0 and that limit frame does not reach the SE for 2 s; 30 the EV is built like that (a variant) and stays so. The SE
   says so once, only in the cases 0, 27 to 30, and only when it has read 0 in all three frames for 1 s; it keeps its Error and does not start over by itself any more; with valid values the pair charges */
/* REQ: J3068 10.4.2.1 */
static void sc_unconfigured_ev(void) {
    static const unsigned OK[8] = { 2770, 4800, 1200, 2080, 0, 0, 0, 3 }, SOUND[8] = { 2770, 4800, 1200, 2080, 6, 6, 6, 2 };
    unsigned v[8] = { 0, 0, 0, 0, 0, 0, 0, 0 }, p = (unsigned)g_param, k, told = 0, told_at = 0, ver = 0, is = p == 0U || p >= 27U;
    unsigned long t_init, ms;
    if (p >= 1U && p <= 8U) v[p - 1U] = SOUND[p - 1U];
    if (p >= 11U && p <= 18U) v[p - 11U] = p <= 14U ? 0xFFFFU : 0xFFU;
    bench_start(200);
    if (p >= 27U && p <= 29U) hear_wrong(p - 20U, SE_N, 10, 0x01U, -1);
    for (k = 0; k < 300000U && nodes[SE_N]->schedule_picker(0) != 5; k++) { step(); if (p != 30U) nodes[EV_N]->poke_limits(v); }
    t_init = t_us;
    for (ms = 0; ms < 4000UL; ms++) {
        run_ms(1);
        if (p != 30U) nodes[EV_N]->poke_limits(p == 20U && ms >= 500UL ? OK : v);
        if (ms == 2000UL) vb_clear_faults();
        if (!told && said(SE_N, "not configured")) { told = 1; told_at = (unsigned)ms; }
        if (nodes[SE_N]->schedule_picker(0) == 3 && (told || p < 27U || p == 30U)) ver = 1;   /* with a frame missing it cannot know yet, and starts over once as with any failed Initialization */
    }
    INFO("case %u: %s after %u ms of Init; SeStatusInit = Error %d", p, told ? "recognised" : "not taken for an unconfigured EV", told_at, wire_value_since("SeStatusInit", 2, t_init) != 0);
    CHECK(said(SE_N, "not configured") == is, "the SE says %u times that the EV is not configured, %u expected", said(SE_N, "not configured"), is);
    if (is) {
        CHECK(told_at >= (p >= 27U && p <= 29U ? 2900U : 1000U) && told_at <= (p >= 27U && p <= 29U ? 3400U : 1500U), "it was judged after %u ms, not when all three frames had shown 0 for 1 s", told_at);
        CHECK(!ver, "10.4.2: the SE started over although nothing can come of it");
        CHECK(nodes[SE_N]->schedule_picker(0) == 5 && !nodes[SE_N]->hal->contactor[0], "the SE has left schedule Init, or closed the contactor");
    }
    if (p == 30U) { run_ms(26000); CHECK(said(SE_N, "not configured") == 1 && !nodes[SE_N]->hal->contactor[0], "the SE says it %u times in one connection", said(SE_N, "not configured")); return; }
    for (ms = 0; ms < 9000UL; ms++) { run_ms(1); nodes[EV_N]->poke_limits(OK); }
    CHECK(both_charge(), "no charging within 9 s of valid values");
}

/* An EV controller of another make (variants; its description is the maker's own, of one software version): it lists version 2 only and looks at the first entry of the SE's list alone; it ignores SeStatusVer = Error;
   when the version selection or Initialization has taken 5 s it sets EvAwake = 0 and EvStatusVer = Error and stops; it asks for sleep when its charging ends. The argument: 0 configured: it charges on LIN at
   version 2, sleeps after its vehicle has stopped, and charges again. 1 not configured, an SE without PWM: the SE says so before the EV gives up, and lets it sleep; one timed wake-up, no endless round. 2 not
   configured, an SE with PWM: the pair charges with PWM before the EV has given up */
/* REQ: J3068 9.5.3.2, J3068 10.1.1.2 */
static void sc_another_makers_ev(void) {
    unsigned long t0, t_error, first;
    bench_start(200);
    if (g_param == 0UL) {
        CHECK(run_to_charging(8000), "no charging on LIN within 8 s: an EV that looks at the first version only");
        CHECK(wire_value_since("SeSelectedVersion", 2, 0) != 0 && pwm_duty() == -1, "the pair does not charge on LIN at version 2");
        run_ms(1000);
        t0 = t_us;
        console_send(EV_N, ">EU:82:S#"); run_ms(9000);
        CHECK(sleep_commands(t0, t_us, &first) == 1 && asleep_se(), "10.1.1.2: the SE does not let this EV sleep after its charging");
        console_send(EV_N, ">EU:82:C#"); run_ms(8000);
        CHECK(both_charge(), "no charging after the vehicle wanted to again");
        unplug(); run_ms(3000); plug_in(0x66); run_ms(6000);
        CHECK(both_charge(), "no charging after a new plug-in");
        return;
    }
    run_ms(12000);
    t_error = wire_value_since("EvStatusVer", 2, 0);
    CHECK(said(SE_N, "not configured") == 1, "the SE says %u times that the EV is not configured", said(SE_N, "not configured"));
    if (g_param == 2UL) {
        INFO("charging with PWM %.1f s after the plug-in", (when('K', 1, 0) - MS(200)) / 1e6);
        CHECK(both_charge() && pwm_duty() == 53, "no PWM charging within 12 s (duty %d %%)", pwm_duty());
        CHECK(t_error == 0, "the EV gave up (EvStatusVer = Error) before the SE changed to PWM");
        run_ms(20000);
        CHECK(both_charge(), "the PWM charging did not last");
        return;
    }
    CHECK(t_error != 0, "this EV did not give up after 5 s of Initialization: the model is wrong");
    CHECK(sleep_commands(t_error, t_us, &first) == 1 && first <= t_error + MS(1000), "10.1.1.2: EvAwake fell to 0 in the running control sequence, and the SE did not send its go-to-sleep command at once");
    run_ms(60000);                             /* one timed wake-up after 12 s on the bench, one more attempt */
    CHECK(said(SE_N, "LIN sleep") == 2 && said(SE_N, "LIN wake") == 1 && asleep_se(), "%u sleeps and %u wake-ups: the pair does not come to rest", said(SE_N, "LIN sleep"), said(SE_N, "LIN wake"));
    CHECK(said(SE_N, "not configured") == 1, "the SE says %u times in one connection that the EV is not configured", said(SE_N, "not configured"));
    CHECK(when('K', 1, 0) == 0, "the contactor closed");
}

/* The same EV at an SE built with PWM charging (a variant). The argument: 0 it lists version 0 or does not list version 3: LIN stops 1 s after the first values, PWM begins and the pair charges, with no way back to LIN
   before the connector is out, whatever happens; the coding counts as in any PWM session. 1 it lists version 3 and not 0: no PWM (J3068/1 4.2.2.1), and the SE says so */
/* REQ: J3068 10.4.2.1, J3068/1 4.2.2.1 */
static void sc_unconfigured_ev_pwm(void) {
    static const unsigned ZERO[8] = { 0, 0, 0, 0, 0, 0, 0, 0 }, OK[8] = { 2770, 4800, 1200, 2080, 0, 0, 0, 3 };
    unsigned long t_init, t_pwm, t0, first, ms;
    unsigned k;
    bench_start(200);
    for (k = 0; k < 300000U && nodes[SE_N]->schedule_picker(0) != 5; k++) { step(); nodes[EV_N]->poke_limits(ZERO); }
    t_init = t_us;
    for (ms = 0; ms < 9000UL; ms++) { run_ms(1); nodes[EV_N]->poke_limits(ZERO); }
    t_pwm = when('M', HAL_PILOT_PWM, 0);
    CHECK(said(SE_N, "not configured") == 1, "the SE says %u times that the EV is not configured", said(SE_N, "not configured"));
    if (g_param) {
        CHECK(t_pwm == 0 && !nodes[SE_N]->hal->contactor[0], "J3068/1 4.2.2.1: PWM at an EV that lists version 3 and not version 0");
        CHECK(said(SE_N, "PWM: not for") == 1, "the SE does not say why it offers no PWM");
        for (ms = 0; ms < 9000UL; ms++) { run_ms(1); nodes[EV_N]->poke_limits(OK); }
        CHECK(when('M', HAL_PILOT_PWM, 0) == 0, "PWM after all");
        return;
    }
    INFO("PWM %.0f ms after schedule Init began, charging after %.0f ms", DT_MS(t_pwm, t_init), DT_MS(when('K', 1, t_init), t_init));
    CHECK(t_pwm >= t_init + MS(1000) && t_pwm <= t_init + MS(1500), "PWM began %.0f ms after schedule Init, not when the EV had sent 0 for 1 s", DT_MS(t_pwm, t_init));
    CHECK(both_charge() && pwm_duty() == 53, "no PWM charging within 9 s (duty %d %%)", pwm_duty());
    CHECK(nodes[SE_N]->set_coding(13) == 1 && wait_duty(21, 100) != 0, "6.2.3.1: the cable's coding does not count (%d %%)", pwm_duty());
    CHECK(nodes[SE_N]->set_coding(32) == 1, "the coding was refused");
    t0 = t_us;
    console_send(EV_N, ">EU:82:S#"); run_ms(3000); console_send(EV_N, ">EU:82:C#"); run_ms(4000);
    CHECK(both_charge(), "no charging after the EV's pause");
    console_send(SE_N, ">EU:82:S#"); run_ms(4000); console_send(SE_N, ">EU:82:C#"); run_ms(4000);
    CHECK(both_charge(), "no charging after the SE's pause");
    pl.cp_short = 1; run_ms(3000); pl.cp_short = 0; run_ms(5000);
    CHECK(both_charge(), "no charging after 3 s of CP level 0");
    CHECK(headers_in(t0, t_us, &first) == 0, "LIN headers again before the connector was out");
    unplug(); run_ms(3000); t0 = t_us; plug_in(0x66);
    for (ms = 0; ms < 6000UL; ms++) { run_ms(1); nodes[EV_N]->poke_limits(OK); }
    CHECK(headers_in(t0, t_us, &first) > 10U && both_charge() && pwm_duty() == -1, "a new plug-in with a configured EV does not charge on LIN");
}

/* An EV that comes onto the bus only after the SE's Tver: its choice (a variant: our own EV makes none while the SE shows an Error) does not shorten the time for which the SE shows SeStatusVer = Error (1.5 to 2.5 s), and the pair charges after the restart */
/* REQ: J3068 10.3.2.1 */
static void sc_late_choice_keeps_the_error(void) {
    unsigned long n, i, since = 0;
    unsigned v, prev = 0, holds = 0;
    double hold = 0;
    bench_start(200);
    vb_attach(1, 1);
    for (i = 0; i < 900UL && wire_value_since("SeStatusVer", 2, 0) == 0; i++) run_ms(10);
    run_ms(200);
    vb_attach(1, 0);
    run_ms(9000);
    n = vb_frame_count(0);
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (!f || f->id != 0 || f->nbytes != 9U) continue;
        v = sig(f, "SeStatusVer");
        if (v == 2U && prev != 2U) since = frame_start_us(f);
        if (v != 2U && prev == 2U && !holds++) hold = (frame_start_us(f) - since) / 1e6;
        prev = v;
    }
    INFO("the SE showed its Error for %.2f s", hold);
    CHECK(holds > 0 && hold >= 1.5 && hold <= 2.5, "10.3.2.1: the SE held SeStatusVer = Error for %.2f s, not 1.5 to 2.5 s, after an EV had chosen late", hold);
    CHECK(both_charge(), "no charging after the restart");
}

/* The SE restarts while the EV holds the Error of a failed Initialization (a variant makes it fail): the EV starts over at once and takes part again (10.2.2.3) */
/* REQ: J3068 10.2.2.3 */
static void sc_se_restart_ends_the_hold(void) {
    unsigned long t0, t_choice = 0;
    int e[4] = { 0, 0, 0, 0 };
    unsigned k;
    bench_start(200);
    for (k = 0; k < 9000U && e[1] != 2; k++) { run_ms(1); nodes[EV_N]->own_status(e); }
    CHECK(e[1] == 2, "the EV's Initialization did not fail: this shows nothing");
    run_ms(200);
    t0 = t_us;
    nodes[SE_N]->restart();
    for (k = 0; k < 1500U && !t_choice; k++) { run_ms(1); nodes[EV_N]->own_status(e); if (e[0] == 1 && e[1] == 0) t_choice = t_us; }
    INFO("the EV has chosen a version again %.0f ms after the SE's restart", DT_MS(t_choice, t0));
    CHECK(t_choice && t_choice <= t0 + MS(300), "10.2.2.3: the EV went on with its Error after the SE's restart");
}

/* An internal fault of the SE that begins in version selection and lasts 40 s, longer than the EV's restarts: the EV stops and the pair sleeps meanwhile. When the fault is gone the pair charges without an unplug */
/* REQ: J3068 10.8.2.1, J3068 10.1.3.1 */
static void sc_long_fault(void) {
    unsigned long t0;
    bench_start(200);
    run_ms(210);
    CHECK(nodes[SE_N]->report_fault(1) == 1, "the call was refused");
    run_ms_open(40000, "a fault of the SE");
    t0 = t_us;
    (void)nodes[SE_N]->report_fault(0);
    run_ms(8000);
    INFO("charging %.1f s after the end of the fault", DT_MS(when('K', 1, t0), t0) / 1e3);
    CHECK(both_charge(), "no charging within 8 s of the end of a long fault");
}

/* A trip of the residual-current device is not an internal fault: the supply stops at once with Deny_V, and no status shows Error */
/* REQ: J3068 10.8.2.2 */
static void sc_rcd_trip(void) {
    unsigned long t0;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(1000);
    t0 = t_us;
    console_send(SE_N, ">EU:84:S#");
    run_ms(5000);
    CHECK(when('K', 0, t0) && when('K', 0, t0) <= t0 + MS(100), "the contactor did not open at once");
    CHECK(wire_value_since("SeStatusOp", 0, t0) != 0 && wire_value_since("SeStatusOp", 2, t0) == 0, "a residual-current trip shows as SeStatusOp = Error, or without Deny_V");
}

/* The setting per contact: L2 and L3 at 0 A, L1 and N at 16 A. An EV that needs nothing on them goes on, single-phase; one that needs 10 A there (a variant, argument 1) gets an ordinary stop */
/* REQ: J3068 9.6.2.5 */
static void sc_setting_per_contact(void) {
    unsigned long t0;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(500);
    t0 = t_us;
    console_send(SE_N, ">SI:10:00:00:10#");
    run_ms(9500);
    if (g_param) { CHECK(both_charge() && nodes[EV_N]->avail_amps(0) == 0, "no pause at 0 A although one line that the EV needs is at 0: it may draw %d A", nodes[EV_N]->avail_amps(0)); run_ms(15000); }
    if (g_param == 0UL) CHECK(both_charge() && nodes[EV_N]->avail_amps(0) == 16 && nodes[EV_N]->avail_amps(1) == 0, "9.7.3.1: no single-phase supply (L1 %d A, L2 %d A)", nodes[EV_N]->avail_amps(0), nodes[EV_N]->avail_amps(1));
    else CHECK(when('K', 0, t0) >= t0 + MS(6000) && !nodes[SE_N]->hal->contactor[0], "9.6.2.5: 0 A is offered on a contact on which the EV needs 10 A, and the SE does not stop");
    run_ms(15000);                             /* the SE sleeps meanwhile, and must not take its stop back because it no longer knows what the EV needs */
    if (g_param) CHECK(said(SE_N, "LIN wake") == 0, "the SE woke the EV although it has nothing to offer");
    console_send(SE_N, ">SI:10#");
    run_ms(8000);
    CHECK(both_charge() && nodes[EV_N]->avail_amps(1) == 16, "9.7.5.4: no three-phase supply after a setting of 16 A");
}

/* A CP voltage that stays while the contactor is closed; the argument is the voltage in tenths. CP level 12 opens the contactor within TSE_12, and everything else that is
   not level 6 after Tglitch (1 s), whether it lies in a band of the layer or between two, 0 V too (9.7.2.6, 9.7.4.2, 10.8.3.1, 10.8.4.1, Table 9; project decision, 2026-12-24). Deny_V goes out with the opening, not before. After
   CP level 0, which is anything under 4.5 V, the SE waits for the pilot, and within TSEstart of its return it starts over with start values and schedule Ver (project decision, 2026-12-24).
   When CP is right again, the pair charges again */
/* REQ: J3068 9.7.2.6, J3068 9.7.4.2, J3068 10.8.3.1, J3068 10.8.4.1 */
static void sc_cp_level_held(void) {
    unsigned v = (unsigned)g_param;
    int level6 = v >= 50U && v <= 70U, low = v < 45U;
    unsigned long t0, t_open, t_deny, t_ver, t_back;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(500);
    t0 = t_us;
    pl.force_on = 1; pl.force_volts = v / 10.0;
    run_ms(6000);
    t_open = when('K', 0, t0);
    t_deny = wire_value_since("SeStatusOp", 0, t0);
    t_ver = when('P', PICKER_START_VER, t0);
    if (!t_ver) t_ver = when('P', PICKER_START_VER + 1, t0);      /* StartVer may last for less than one look at it */
    INFO("CP held at %.1f V: the contactor open after %.0f ms, Deny_V on the wire after %.0f ms, schedule Ver after %.0f ms", v / 10.0, DT_MS(t_open, t0), DT_MS(t_deny, t0), DT_MS(t_ver, t0));
    if (level6) {
        CHECK(!t_open && !t_deny && !t_ver, "CP level 6 stopped the supply");
    } else {
        CHECK(t_open != 0, "the contactor stays closed with CP at %.1f V", v / 10.0);
        if (!t_open) return;
        if (v == 120U) CHECK(t_open <= t0 + MS(100), "10.8.4.1: the contactor opened after TSE_12 (100 ms)");
        else CHECK(t_open >= t0 + MS(1000) && t_open <= t0 + MS(1300), "9.7.2.6: the contactor opened %.0f ms after CP left level 6, not after Tglitch (1 s)", DT_MS(t_open, t0));
        CHECK(!t_deny || t_deny + MS(20) >= t_open, "Deny_V went out %.0f ms before the contactor opened", DT_MS(t_open, t_deny));
        if (v < 80U || v > 100U) CHECK(v == 120U || (t_deny != 0 && t_deny <= t_open + MS(300)), "9.7.5: no Deny_V with the opening");
        CHECK(!t_ver, "%s", low ? "10.8.3.1: the SE started over with CP still at level 0" : "a restart although CP was not at level 0");
    }
    CHECK(!t_open || when('K', 1, t0) == 0, "the contactor closed again with CP at %.1f V", v / 10.0);
    t_back = t_us;
    pl.force_on = 0;
    run_ms(10000);
    CHECK(nodes[SE_N]->hal->contactor[0] && nodes[EV_N]->hal->ev_state[0] == 'C', "no charging within 10 s of CP being right again");
    t_ver = when('P', PICKER_START_VER, t_back);
    if (!t_ver) t_ver = when('P', PICKER_START_VER + 1, t_back);
    if (low) CHECK(t_ver != 0 && t_ver <= t_back + MS(500) && when('K', 1, t_back) > t_ver, "10.8.3.1, 9.4.1.2: no new control sequence within 0.5 s of the pilot's return, before the contactor closed again");
}

/* The same voltages for 0.8 s, less than Tglitch, and 0, 3 and 9 V one after the other within 0.8 s: nothing happens, not even a Deny_V, which would make the EV stop. Only CP level 12 is not ridden through */
/* REQ: J3068 9.7.2.6 */
static void sc_cp_level_glitch(void) {
    static const unsigned V[] = { 0, 15, 20, 30, 43, 78, 90, 102, 105, 999 };   /* 999: 0, 3 and 9 V in turn */
    unsigned i;
    unsigned long t0;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    for (i = 0; i < sizeof V / sizeof V[0]; i++) {
        run_ms(1000);
        t0 = t_us;
        pl.force_on = 1; pl.force_volts = V[i] == 999U ? 0.0 : V[i] / 10.0;
        if (V[i] == 999U) { run_ms(270); pl.force_volts = 3.0; run_ms(270); pl.force_volts = 9.0; run_ms(260); }
        else run_ms(800);
        pl.force_on = 0;
        run_ms(1500);
        CHECK(when('P', 3, t0) == 0, "10.8.3.1: 0.8 s at %.1f V restarted the control sequence", V[i] / 10.0);
        CHECK(when('K', 0, t0) == 0 && when('S', 'B', t0) == 0, "9.7.2.6: 0.8 s at %.1f V opened the contactor or S2", V[i] / 10.0);
        CHECK(wire_value_since("SeStatusOp", 0, t0) == 0, "9.7.2.6: Deny_V on the wire after 0.8 s at %.1f V", V[i] / 10.0);
    }
}

/* every SeAvailableCurrentX on the wire in [from, to) against the values expected on L1, L2, L3 and N; `most`: only that none is above them. Returns the frames looked at */
static unsigned offers_are(unsigned long from_us, unsigned long to_us, const unsigned want[4], int most, const char *what) {
    static const char *const X[4] = { "SeAvailableCurrentL1", "SeAvailableCurrentL2", "SeAvailableCurrentL3", "SeAvailableCurrentN" };
    unsigned long n = vb_frame_count(0), i;
    unsigned k, frames = 0, bad = 0, got = 0, where = 0;
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (!f || f->id != 2 || f->nbytes != 9U || frame_start_us(f) < from_us || frame_start_us(f) >= to_us) continue;
        frames++;
        for (k = 0; k < 4U; k++) { unsigned v = sig(f, X[k]); if (v > 250U || (most ? v > want[k] : v != want[k])) { if (!bad) { got = v; where = k; } bad++; } }
    }
    CHECK(frames > 0, "%s: no SeStatus frame", what);
    CHECK(bad == 0, "%s: %s went out as %u, %s%u expected (%u values wrong)", what, X[where], got, most ? "at most " : "", want[where], bad);
    return frames;
}

/* What the SE offers for an EvMinCurrentX of any kind (8.3.21.1, 9.6.2.5, 9.7.3.5): always a number, never above the rating, the coding where it counts, or a safety limit; a setting under a valid
   EvMinCurrentX is raised to it first. The argument: the EV's EvMinCurrentL1 (255: Not Available), 1000 more when the connection types do not match, so that every coding counts; 2000 more
   when the EV gives Not Available on L2 and L3 only */
/* REQ: J3068 8.3.21.1, J3068 9.7.3.1, J3068 9.7.3.5, J3068 9.6.2.5 */
static void sc_offer_limits(void) {
    static const unsigned CODING[5] = { 32, 13, 20, 63, 32 }, SAFETY[2] = { 255, 10 }, SETTING[2] = { 48, 6 };
    unsigned min1 = (unsigned)(g_param % 1000UL), counts = (unsigned)(g_param / 1000UL) & 1U, min23 = ((unsigned)(g_param / 1000UL) & 2U) ? 255U : min1;
    unsigned c, s, r, k, want[4], first[4] = { 32, 32, 32, 32 };
    char what[120], cmd[16];
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    if (counts) (void)offers_are(0, t_us, first, 1, "from the first SeStatus on, with a 32 A coding that counts");
    for (c = 0; c < 5U; c++) for (s = 0; s < 2U; s++) for (r = 0; r < 2U; r++) {
        unsigned lim = (counts || CODING[c] < 32U) ? CODING[c] : 255U;
        unsigned long t0;
        if (SAFETY[s] < lim) lim = SAFETY[s];
        CHECK(nodes[SE_N]->set_coding(CODING[c]) == 1 && nodes[SE_N]->set_safety_limit(SAFETY[s]) == 1, "a limit was refused");
        snprintf(cmd, sizeof cmd, ">SI:%02X#", SETTING[r]);
        console_send(SE_N, cmd);
        for (k = 0; k < 4U; k++) {
            unsigned m = (k == 1U || k == 2U) ? min23 : min1;
            want[k] = SETTING[r];
            if (m <= 250U && want[k] < m) want[k] = m;
            if (want[k] > lim) want[k] = lim;
        }
        run_ms(400);
        t0 = t_us;
        run_ms(400);
        snprintf(what, sizeof what, "EvMinCurrentL1 %u, L2 and L3 %u, coding %u A, safety limit %u, setting %u A", min1, min23, CODING[c], SAFETY[s], SETTING[r]);
        (void)offers_are(t0, t_us, want, 0, what);
    }
    CHECK(nodes[SE_N]->hal->contactor[0], "the supply was interrupted");
}

/* The energy management's setting stays until the management changes it (9.7.3.2, 9.7.3.1): it belongs to the station. 10 A set before the plug-in outlasts the plug-in, the closing of the
   contactor, a pause by either side, a restart by either side, and an unplug with a new plug-in */
/* REQ: J3068 9.7.3.2, J3068 9.7.3.1 */
static void sc_setting_stays(void) {
    static const unsigned TEN[4] = { 10, 10, 10, 10 }, MORE[4] = { 32, 32, 32, 32 };
    unsigned long t0;
    bench_start(1000);
    run_ms(500);
    console_send(SE_N, ">SI:0A#");
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(2000);
    (void)offers_are(0, t_us, TEN, 1, "10 A set before the plug-in");
    CHECK(nodes[EV_N]->avail_amps(0) == 10, "the EV may draw %d A after 10 A were set before the plug-in", nodes[EV_N]->avail_amps(0));
#define STEP(name, act, wait) do { t0 = t_us; act; run_ms(wait); (void)offers_are(t0, t_us, TEN, 1, name); \
        CHECK(nodes[SE_N]->hal->contactor[0] && nodes[EV_N]->avail_amps(0) == 10, "%s: charging %d, the EV may draw %d A, 10 A are set", name, nodes[SE_N]->hal->contactor[0], nodes[EV_N]->avail_amps(0)); } while (0)
    STEP("a pause by the EV", (console_send(EV_N, ">EU:82:S#"), run_ms(2500), console_send(EV_N, ">EU:82:C#")), 3000);
    STEP("a pause by the SE", (console_send(SE_N, ">EU:82:S#"), run_ms(8000), console_send(SE_N, ">EU:82:C#")), 3000);
    STEP("a restart by the EV", nodes[EV_N]->poke_selected_version(0xFF), 5000);
    STEP("a restart by the SE", nodes[SE_N]->poke_selected_version(0xFF), 5000);
    STEP("an unplug and a new plug-in", (unplug(), run_ms(2000), plug_in(0x66)), 6000);
#undef STEP
    console_send(SE_N, ">SI:20#");
    run_ms(1000);
    t0 = t_us;
    run_ms(500);
    (void)offers_are(t0, t_us, MORE, 0, "a later setting of 32 A");
}

/* ---- the control sequence after something has gone wrong ------------------------------------------------------------------------------------- */

/* After its last restart the EV stays stopped only until the connector is out: a new connection begins with every restart (10.4.1). A variant makes the first cord too small for this EV;
   the second one fits. The argument: how long the connector is out (ms) */
/* REQ: J3068 10.4.1, J3068 9.4.1.3 */
static void sc_new_connection_after_failure(void) {
    bench_start(200);
    run_ms(40000);
    CHECK(!both_charge(), "the first cord fits: this shows nothing");
    unplug();
    run_ms(g_param ? g_param : 3000);
    plug_in(0x38);
    run_ms(10000);
    CHECK(both_charge(), "9.4.1.3, 10.4.1: after a new plug-in with a cord that fits the pair does not charge within 10 s");
}

/* The SE falls silent while S2 is open. The argument: 0 in Init, 1 in Ver after the EV's first answer, 2 in Op while the EV pauses. The EV is back at its start values more than TnoLIN and at most
   3 s after the last header, and the pair charges when the SE goes on (10.7.1.2) */
/* REQ: J3068 10.7.1.2 */
static void sc_headers_stop_s2_open(void) {
    unsigned long t_mute, t_reset = 0, end;
    int e[4];
    if (g_param == 2UL) {
        bench_start(200);
        CHECK(run_to_charging(8000), "no charging within 8 s");
        console_send(EV_N, ">EU:82:S#");
        run_ms(3000);
        console_send(EV_N, ">EU:82:C#");
        vb_set_mute(SE_N, 1);
    } else {
        bench_start(200);
        for (end = MS(3000); t_us < end; ) {
            step();
            nodes[EV_N]->own_status(e);
            if (g_param == 0UL && nodes[SE_N]->schedule_picker(0) == 5 && e[0] == 1 && first_frame(2, 0, 1)) break;
            if (g_param == 1UL && nodes[SE_N]->schedule_picker(0) == 3 && e[3] != 0xFF) break;   /* the EV has chosen: from its start values it could not be seen to restart */
        }
        CHECK(t_us < MS(3000), "the moment never came");
        vb_set_mute(SE_N, 1);
    }
    t_mute = t_us;
    while (t_us < t_mute + MS(6000) && !t_reset) {
        run_ms(5);
        nodes[EV_N]->own_status(e);
        if (e[0] == 0 && e[1] == 0 && e[2] == 0 && e[3] == 0xFF) t_reset = t_us;
    }
    INFO("the EV's signals are at their start values %.0f ms after the SE fell silent", DT_MS(t_reset, t_mute));
    CHECK(t_reset >= t_mute + MS(1950) && t_reset <= t_mute + MS(3000), "10.7.1.2: the EV restarted %.0f ms after the last header, not between TnoLIN (2 s) and 3 s", DT_MS(t_reset, t_mute));
    run_ms(4000);
    vb_set_mute(SE_N, 0);
    run_ms(12000);
    CHECK(both_charge(), "no charging within 12 s of the headers' return");
}

/* The SE restarts from Op and takes longer than TnoLIN for the new selection, with headers on the bus all the time (a variant): no timer of the old sequence resets the EV in it (10.2.2.4, 10.7.1.2) */
/* REQ: J3068 10.2.2.3 */
static void sc_old_timer_ends_with_the_sequence(void) {
    unsigned long t0, t_first = 0, end;
    unsigned resets = 0;
    int e[4];
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(500);
    t0 = t_us;
    nodes[SE_N]->poke_selected_version(0xFF);
    for (end = t0 + MS(9000); t_us < end; ) {
        run_ms(5);
        nodes[EV_N]->own_status(e);
        if (!t_first && t_us > t0 + MS(100) && e[0] == 1 && e[1] == 0) t_first = t_us;   /* the new choice */
        if (t_first && e[3] == 0xFF) { resets++; t_first = 0; t0 = t_us; }
    }
    CHECK(resets == 0, "10.7.1.2: the EV went back to its start values %u times during the new selection, with headers on the bus", resets);
    CHECK(both_charge(), "the new control sequence did not reach charging");
}

/* An Initialization that fails for the SE at once (a variant): the SE holds its Error for 1.5 to 2.5 s, restarts, at most three times, and keeps the Error then. The EV, which had completed, writes
   Error at Tinit because the SE has not (10.4.1.1, 10.4.2, 10.4.2.1; project decisions, 2026-12-23). Nobody goes on for ever, and nobody waits for ever */
/* REQ: J3068 10.4.2.1, J3068 10.4.1.1 */
static void sc_init_fails_at_the_se(void) {
    unsigned long n, i, since = 0, last_ver = 0;
    unsigned holds = 0, bad = 0, prev = 0, ev_error = 0, v;
    double lo = 1e9, hi = 0;
    bench_start(200);
    run_ms(42000);
    n = vb_frame_count(0);
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (!f || f->nbytes != 9U) continue;
        if (f->id == 3 && sig_get(f, "EvStatusInit", &v) && v == 2U) ev_error++;
        if (f->id != 0 && f->id != 2) continue;
        v = sig(f, "SeStatusInit");
        if (f->id == 0) last_ver = frame_start_us(f);
        if (v == 2U && prev != 2U) since = frame_start_us(f);
        if (v != 2U && prev == 2U) { double h = (frame_start_us(f) - since) / 1e6; holds++; if (h < lo) lo = h; if (h > hi) hi = h; if ((h < 1.5 || h > 2.5) && holds <= 3U) bad++; }
        prev = v;
    }
    INFO("the SE held its Error %u times, %.2f to %.2f s; the last SeVersionList at %.1f s; EvStatusInit = Error in %u EvStatus frames", holds, lo, hi, last_ver / 1e6, ev_error);
    CHECK(holds >= 3U, "10.4.2: the SE restarted only %u times after a failed Initialization", holds);
    CHECK(bad == 0, "10.4.2.1: the SE held its Error for %.2f to %.2f s, not 1.5 to 2.5 s", lo, hi);
    CHECK(ev_error > 0, "10.4.1.1: the EV never wrote EvStatusInit = Error although the SE did not complete");
    CHECK(last_ver < MS(38000), "10.4.1, 10.4.2: the pair is still restarting after 38 s");
    CHECK(!nodes[SE_N]->hal->contactor[0], "charging after a failed Initialization");
}

/* The SE goes back to Ver while its first Init frames are on the wire. Whether the EV reads the last of them together with the new SeVersionList depends on how the frame slots lie against the 20 ms
   passes. They move by about 0.2 ms in 20 ms, so the time in Op before is swept over 1.2 s, and the restart comes at two moments. The old Init frames do not count in the new control sequence: in Ver the EV shows
   EvStatusInit = Incomplete */
/* REQ: J3068 9.4.1.3 */
static void sc_old_init_frames(void) {
    unsigned round, k, stale = 0;
    unsigned long end;
    int e[4];
    bench_start(200);
    for (round = 0; round < 80U; round++) {
        for (end = t_us + MS(12000); t_us < end && nodes[SE_N]->schedule_picker(0) != 7; ) step();   /* in Op */
        run_ms(100UL + 30UL * (round / 2U));
        nodes[SE_N]->restart();
        run_ms(20);
        for (; t_us < end && nodes[SE_N]->schedule_picker(0) != 5; ) step();                        /* in Init */
        CHECK(t_us < end, "round %u: the SE does not come to Init", round);
        run_ms(25UL + 10UL * (round % 2U));
        nodes[SE_N]->restart();
        for (k = 0; k < 95U; k++) {            /* the SE's pass, the new SeVersionList and the EV's pass take 60 ms at most */
            run_ms(1);
            nodes[EV_N]->own_status(e);
            if (k >= 60U && nodes[SE_N]->schedule_picker(0) == 3 && e[1] != 0) stale++;
        }
    }
    CHECK(stale == 0, "9.4.1.3: in Ver the EV shows an EvStatusInit away from its start value, for %u ms in all: it has counted Init frames of the old control sequence", stale);
    run_ms(8000);
    CHECK(both_charge(), "no charging after the restarts");
}

/* The SE starts over in Op at swept moments, with a page of the identification on its way: in the new schedule Op every paged exchange begins with its control page, on both sides (J3068/1 7.2.2.1, 7.3.1) */
/* REQ: J3068 9.4.1.2 */
static void sc_first_pages_after_a_restart(void) {
    static const unsigned ID[] = { 16U, 15U };          /* SeID, EvID */
    unsigned round, k, late[2] = { 0, 0 }, seen = 0;
    unsigned long end, t0, n, i;
    bench_start(200);
    for (round = (unsigned)g_param * 15U; round < (unsigned)g_param * 15U + 15U; round++) {   /* the log of frames holds 4096 */
        for (end = t_us + MS(12000); t_us < end && nodes[SE_N]->schedule_picker(0) != 7; ) step();
        run_ms(300UL + 13UL * round);
        nodes[SE_N]->restart(); t0 = t_us;
        run_ms(100);
        for (; t_us < end && nodes[SE_N]->schedule_picker(0) != 7; ) step();
        CHECK(t_us < end, "round %u: the SE does not come back to Op", round);
        t0 = t_us;
        run_ms(400);
        n = vb_frame_count(0);
        for (k = 0; k < 2U; k++) {
            for (i = 0; i < n; i++) {
                const vb_frame_t *f = vb_frame(0, i);
                if (f && f->id == ID[k] && f->nbytes == 9U && frame_start_us(f) >= t0) { seen++; if (f->bytes[0] != 0U) late[k]++; break; }
            }
        }
    }
    INFO("%u first pages seen; not the control page: SeID %u, EvID %u", seen, late[0], late[1]);
    CHECK(seen >= 26U, "only %u first pages of 30 seen", seen);
    CHECK(late[0] == 0U && late[1] == 0U, "the new exchange began without its control page: SeID %u times, EvID %u times of 15", late[0], late[1]);
}

/* The EV falls silent and the SE starts over, at swept moments: responses of the old control sequence do not count in the new one, so TnoLIN (2 s) does not run in it; the SE writes Error at Tver (5 s) */
/* REQ: J3068 10.7.2.2, J3068 10.3.2.1 */
static void sc_old_responses_after_a_restart(void) {
    unsigned round, early = 0;
    bench_start(200);
    for (round = 0; round < 40U; round++) {
        unsigned long end;
        for (end = t_us + MS(12000); t_us < end && nodes[SE_N]->schedule_picker(0) != 7; ) step();
        run_ms(300UL + 7UL * round);
        nodes[SE_N]->restart();
        for (; t_us < end && nodes[SE_N]->schedule_picker(0) == 2; ) step();
        run_ms(8);                        /* a response that was on its way comes in; the first EvVersionList of the new schedule is not due yet */
        vb_set_mute(EV_N, 1);
        (void)nodes[SE_N]->start_mark(1);
        run_ms(3000);
        if (!nodes[SE_N]->start_mark(0)) early++;
        vb_set_mute(EV_N, 0);
        run_ms(6000);
    }
    CHECK(early == 0, "10.7.2.2: %u of 40 times the SE started over within 3 s although the EV had not answered in the new control sequence", early);
    CHECK(both_charge(), "no charging after the restarts");
}

/* What the vehicle tells the EV (lincp_vehicle.h) arrives at the SE: every group in its fields, a pair of values that belong together never mixed although it changes every 90 ms, and Not Available
   again once the group is cleared. The inlet's own state goes out without the vehicle: here an inlet with neither lock nor latch */
static const struct { const char *name; unsigned long v, none; } VEHICLE_FIELDS[] = {
    { "EvOdometer", 0x01020304UL, 0xFFFFFFFFUL }, { "EvHVESSDschCapacity", 0x112233UL, 0xFFFFFFUL }, { "EvHVESSChargeCapacity", 0x445566UL, 0xFFFFFFUL }, { "EvFuelRange", 0x0777UL, 0xFFFFUL },
    { "EvHVESSVoltage", 0x1B58UL, 0xFFFFUL }, { "EvHVESSCurrent", 0x84D0UL, 0xFFFFUL }, { "EvHVESSHealth", 0xFAUL, 0xFFUL }, { "EvHVESSUserSOC", 0xAFUL, 0xFFUL }, { "EvAmbientTemp", 0x2491UL, 0xFFFFUL },
    { "EvCabinTemp", 0x2580UL, 0xFFFFUL }, { "EvMaxHVESSTemp", 0x2701UL, 0xFFFFUL }, { "EvMinHVESSTemp", 0x2602UL, 0xFFFFUL }, { "EvHVESSCellTemp", 0x2680UL, 0xFFFFUL }, { "EvHVESSElecTemp", 0x41UL, 0xFFUL },
    { "EvHVESSTemp", 0x42UL, 0xFFUL }, { "EvMaxHVESSCellVolt", 0x0E74UL, 0xFFFFUL }, { "EvMinHVESSCellVolt", 0x0E10UL, 0xFFFFUL }, { "EvStatusCellVoltDiff", 4UL, 0x0FUL },
    { "EvNumHVESSCellBalancing", 0x0123UL, 0xFFFFUL }, { "EvStatusCellBal", 1UL, 3UL }, { "EvActiveCellBal", 1UL, 3UL } };
static unsigned vehicle_fields_wrong(int none, const char **first) {
    unsigned i, wrong = 0;
    for (i = 0; i < sizeof VEHICLE_FIELDS / sizeof VEHICLE_FIELDS[0]; i++) {
        unsigned long v = 0, want = none ? VEHICLE_FIELDS[i].none : VEHICLE_FIELDS[i].v;
        if (nodes[SE_N]->rx_field(VEHICLE_FIELDS[i].name, &v) && (v & VEHICLE_FIELDS[i].none) == want) continue;
        if (wrong++ == 0) *first = VEHICLE_FIELDS[i].name;
    }
    return wrong;
}
/* REQ: J3068/1 6.2.3 */
static void sc_vehicle_values(void) {
    static const lincp_vehicle_odometer_t odometer = { 0x01020304UL };
    static const lincp_vehicle_capacity_t capacity = { 0x112233UL, 0x445566UL };
    static const lincp_vehicle_fuel_range_t fuel = { 0x0777U };
    static const lincp_vehicle_health_t health = { 0xFAU };
    static const lincp_vehicle_soc_t soc = { 0xAFU };
    static const lincp_vehicle_air_t air = { 0x2491U, 0x2580U };
    static const lincp_vehicle_battery_temp_t temp = { 0x2701U, 0x2602U, 0x2680U };
    static const lincp_vehicle_coarse_temp_t coarse = { 0x41U, 0x42U };
    static const lincp_vehicle_cell_volt_t volt = { 0x0E74U, 0x0E10U, 4U };
    static const lincp_vehicle_balancing_t cells = { 0x0123U };
    static const lincp_vehicle_balance_state_t state = { 1U, 1U };
    lincp_vehicle_battery_t battery = { 0x1B58U, 0x84D0U };
    const void *all[LINCP_VEHICLE_GROUPS] = { &odometer, &capacity, &fuel, &battery, &health, &soc, &air, &temp, &coarse, &volt, &cells, &state };
    const char *first = "-";
    unsigned long v = 0, i_now = 0, last = 0;
    unsigned k, wrong, mixed = 0, changes = 0, mixed_pages = 0;
    lincp_vehicle_coarse_temp_t two_pages;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(12000);
    wrong = vehicle_fields_wrong(1, &first);
    CHECK(wrong == 0, "%u fields are not Not Available although the vehicle has said nothing: %s", wrong, first);
    CHECK(nodes[SE_N]->rx_field("EvStatusInletLatch", &v) && v == 3UL, "6.1.50: latch %lu, not 3 (this inlet has none)", v);
    CHECK(nodes[SE_N]->rx_field("EvStatusInletOverride", &v) && v == 3UL, "6.1.52: override %lu, not 3 (no switch)", v);
    CHECK(nodes[SE_N]->rx_field("EvStatusInletLock", &v) && v == 5UL, "6.1.51: lock %lu, not 5 (no lock on this inlet)", v);
    for (k = 0; k < LINCP_VEHICLE_GROUPS; k++) (void)nodes[EV_N]->vehicle_set(k, all[k]);
    run_ms(8000);
    wrong = vehicle_fields_wrong(0, &first);
    CHECK(wrong == 0, "%u fields did not arrive as the vehicle gave them: %s", wrong, first);
    for (k = 0; k < 20000U; k++) {           /* voltage and current of one moment: here the current is the voltage with every bit turned */
        if (k % 90U == 0) { battery.voltage = (uint16_t)(0x1000U + k / 90U); battery.current = (uint16_t)~battery.voltage; (void)nodes[EV_N]->vehicle_set(LINCP_VEHICLE_BATTERY, &battery);
            two_pages.electronics = (uint8_t)(k / 90U); two_pages.battery = (uint8_t)~two_pages.electronics; (void)nodes[EV_N]->vehicle_set(LINCP_VEHICLE_COARSE_TEMP, &two_pages); }   /* pages 108 and 110 */
        run_ms(1);
        (void)nodes[SE_N]->rx_field("EvHVESSVoltage", &v); (void)nodes[SE_N]->rx_field("EvHVESSCurrent", &i_now);
        if (v >= 0x1000UL && v < 0x1100UL) { if (((v ^ i_now) & 0xFFFFUL) != 0xFFFFUL) mixed++; if (v != last) changes++; last = v; }
        (void)nodes[SE_N]->rx_field("EvHVESSElecTemp", &v); (void)nodes[SE_N]->rx_field("EvHVESSTemp", &i_now);
        if (k > 8000U && ((v ^ i_now) & 0xFFUL) != 0xFFUL) mixed_pages++;
    }
    INFO("%u pairs of voltage and current arrived", changes);
    CHECK(changes >= 3U && mixed == 0, "6.1.22, 6.1.29: %u pairs arrived, %u ms with a voltage and a current of different moments", changes, mixed);
    CHECK(mixed_pages == 0, "7.2.4: for %u ms the SE held two values of one group, on pages 108 and 110, of different moments", mixed_pages);
    (void)nodes[EV_N]->vehicle_set(LINCP_VEHICLE_BATTERY, NULL);
    run_ms(8000);
    CHECK(nodes[SE_N]->rx_field("EvHVESSVoltage", &v) && v == 0xFFFFUL && nodes[SE_N]->rx_field("EvHVESSCurrent", &v) && v == 0xFFFFUL, "the cleared values are still sent: %04lX", v);
    CHECK(nodes[SE_N]->rx_field("EvOdometer", &v) && v == 0x01020304UL, "another group went with them: the odometer reads %lX", v);
    for (k = 0; k < LINCP_VEHICLE_GROUPS; k++) (void)nodes[EV_N]->vehicle_set(k, NULL);
    run_ms(8000);
    wrong = vehicle_fields_wrong(1, &first);
    CHECK(wrong == 0, "%u cleared fields are still sent: %s", wrong, first);
    CHECK(both_charge(), "the charging was disturbed");
}

/* What the EV tells the vehicle (lincp_ev_status_get()): before the plug-in, while it charges, while the user has stopped it, and after the unplug */
static void sc_vehicle_status(void) {
    lincp_ev_status_t s;
    unsigned k;
    bench_start(0);
    unplug(); run_ms(2000);
    (void)nodes[EV_N]->ev_status(&s);
    CHECK(!s.supply_present && !s.supply_permitted && s.limit_a[0] == 0 && s.connector == LINCP_CONNECTOR_NONE, "nothing plugged in: supply %d, permitted %d, %u A, connector %u",
          s.supply_present, s.supply_permitted, s.limit_a[0], s.connector);
    CHECK(s.nom_volt_ln == 0xFFFFU && s.nom_volt_ll == 0xFFFFU && s.frequency == 0xFFU, "nothing plugged in: %u, %u, %u, not Not Available", s.nom_volt_ln, s.nom_volt_ll, s.frequency);
    plug_in(0x66);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(1000);
    (void)nodes[EV_N]->ev_status(&s);
    CHECK(s.supply_present && !s.supply_pwm && s.supply_permitted && s.connector == LINCP_CONNECTOR_IN, "charging: supply %d, PWM %d, permitted %d, connector %u", s.supply_present, s.supply_pwm,
          s.supply_permitted, s.connector);
    for (k = 0; k < 3U; k++) CHECK(s.limit_a[k] == last_wire_value(k == 0 ? "SeAvailableCurrentL1" : (k == 1 ? "SeAvailableCurrentL2" : "SeAvailableCurrentL3")), "charging: %u A on L%u, not what the SE offers", s.limit_a[k], k + 1U);
    CHECK(s.nom_volt_ln == last_wire_value("SeNomVoltageL1N") && s.nom_volt_ll == last_wire_value("SeNomVoltageLL") && s.frequency == last_wire_value("SeFrequency"),
          "charging: %u, %u, frequency %u, not the SE's", s.nom_volt_ln, s.nom_volt_ll, s.frequency);
    CHECK(s.inlet_latch == 3U && s.inlet_lock == 5U && s.inlet_override == 3U, "latch %u, lock %u, override %u of an inlet that has none of them", s.inlet_latch, s.inlet_lock, s.inlet_override);
    console_send(EV_N, ">EU:82:S#"); run_ms(5600);   /* S2 has opened, and the link is still awake (it sleeps after 6 s here) */
    (void)nodes[EV_N]->ev_status(&s);
    CHECK(s.supply_present && !s.supply_permitted && s.limit_a[0] == 0 && s.connector == LINCP_CONNECTOR_IN, "stopped: supply %d, permitted %d, %u A, connector %u", s.supply_present, s.supply_permitted,
          s.limit_a[0], s.connector);
    run_ms(6000);
    CHECK(asleep_se(), "the pair does not sleep: this shows nothing");
    (void)nodes[EV_N]->ev_status(&s);
    CHECK(s.supply_present && !s.supply_permitted && s.limit_a[0] == 0 && s.connector == LINCP_CONNECTOR_IN && s.nom_volt_ln == 0xFFFFU, "asleep: supply %d, permitted %d, %u A, connector %u, %u: the vehicle must still hear of the station",
          s.supply_present, s.supply_permitted, s.limit_a[0], s.connector, s.nom_volt_ln);
    unplug(); run_ms(3000);
    (void)nodes[EV_N]->ev_status(&s);
    CHECK(!s.supply_present && !s.supply_permitted && s.connector == LINCP_CONNECTOR_NONE && s.nom_volt_ln == 0xFFFFU, "unplugged: supply %d, permitted %d, connector %u, %u", s.supply_present,
          s.supply_permitted, s.connector, s.nom_volt_ln);
    nodes[EV_N]->hal->prox_sample[0] = 0xFF; run_ms(500);
    (void)nodes[EV_N]->ev_status(&s);
    CHECK(s.connector == LINCP_CONNECTOR_PROX_ERROR, "the proximity circuit is open: connector %u, not 2", s.connector);
}

/* The station has sent the EV to sleep, and the vehicle goes on wanting to charge. Then it says no (argument ms) or nothing (10000 + ms) for so long, and yes again: only what ends the wish makes the yes
   a new one, which wakes the station, once. 20000 + ms: it says no for 3 s, yes for so long, and no again. "No" ends it after 1 s, silence after EV_SLEEP_DELAY (60 s, 6 s on the bench) */
/* REQ: J3068 10.1.2.1 */
static void sc_vehicle_wish_blip(void) {
    int says = (int)(g_param / 10000UL) + 1;
    unsigned long ms = g_param % 10000UL, woke;
    int new_wish = says == 2 ? ms >= 6000UL : ms >= 1000UL;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    console_send(SE_N, ">EU:82:S#");            /* the station has nothing to offer: it sleeps after 10 s here */
    run_ms(25000);
    CHECK(asleep_se() && said(EV_N, "LIN sleep") == 1, "the station did not put the EV to sleep: this shows nothing");
    woke = said(EV_N, "LIN wake ch A: 03");
    CHECK(woke == 0, "L2: the EV woke the station with a wish that had only gone on");
    if (says == 3) { (void)nodes[EV_N]->set_vehicle(1); run_ms(3000); (void)nodes[EV_N]->set_vehicle(0); run_ms(ms); (void)nodes[EV_N]->set_vehicle(1); }
    else { (void)nodes[EV_N]->set_vehicle(says); run_ms(ms); (void)nodes[EV_N]->set_vehicle(0); }
    run_ms(15000);
    woke = said(EV_N, "LIN wake ch A: 03");
    CHECK(woke == (new_wish ? 1UL : 0UL), "the vehicle said %s for %lu ms: %lu wake-ups by the EV, not %d", says == 1 ? "no" : (says == 2 ? "nothing" : "yes"), ms, woke, new_wish);
}

/* The vehicle's yes comes at swept moments around the go-to-sleep command: it is never lost */
static void sc_vehicle_wish_crosses(void) {
    unsigned k;
    for (k = 0; k < 30U; k++) {
        bench_start(200);
        CHECK(run_to_charging(8000), "no charging within 8 s");
        (void)nodes[EV_N]->set_vehicle(1);
        run_ms(4900UL + 50UL * k);              /* with the second in which the yes has to last: up to 0.9 s before and 0.5 s after the EV asks */
        (void)nodes[EV_N]->set_vehicle(0);
        run_ms(12000);
        CHECK(charging(), "8.3.1.1: a yes %lu ms after the no is lost: no charging", 4900UL + 50UL * k);
    }
}

/* A vehicle that changes its mind every so many ms (the argument), for ten minutes. Faster than EV_SLEEP_DELAY (6 s here) the link stays awake; slower, every sleep and every wake-up belongs to one change */
static void sc_vehicle_flickers(void) {
    unsigned k, n = (unsigned)(600000UL / (2UL * g_param)), sleeps = 0, wakes = 0;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    for (k = 0; k < n; k++) { (void)nodes[EV_N]->set_vehicle(1); run_ms(g_param); (void)nodes[EV_N]->set_vehicle(0); run_ms(g_param);
        sleeps += said(EV_N, "LIN sleep"); wakes += said(EV_N, "LIN wake"); nodes[EV_N]->hal->console_len = 0; nodes[EV_N]->hal->console[0] = 0; }   /* it holds a few rounds only */
    INFO("%u changes of mind: %u sleeps, %u wake-ups", n, sleeps, wakes);
    CHECK(sleeps == (g_param < 5000UL ? 0U : n) && wakes == sleeps, "%u changes of mind: %u sleeps and %u wake-ups", n, sleeps, wakes);
}

/* A build that asks for the vehicle's consent. Without it nothing charges; withdrawn, the EV stops in order; a vehicle that only does not want any more is charged for EV_SLEEP_DELAY more, so that a short change
   of its mind does no harm, and then the stop is in order, too, and the link sleeps. Argument 1: a vehicle that allows it before it has said whether it wants it. 2, 3: the vehicle does not
   want any more, the consent stays, and S2 opens meanwhile for another reason (2 a short fault of the station, 3 its restart): S2 does not close again before the vehicle says yes */
/* REQ: J3068 9.7.4.1 */
static void sc_vehicle_consent(void) {
    unsigned long t0, t_deny, t_s2;
    unsigned round;
    bench_start(200);
    pl.tell = 1;
    run_ms(4000);
    CHECK(!when('S', 'C', 0) && !charging(), "the EV charges before the vehicle has said anything");
    if (g_param == 1UL) {
        (void)nodes[EV_N]->consent(1); run_ms(4000);
        CHECK(!when('S', 'C', 0) && !charging(), "the EV charges with consent alone: the vehicle has never said that it wants it");
        (void)nodes[EV_N]->set_vehicle(0); run_ms(5000);
        CHECK(charging(), "no charging with consent and the first wish");
        return;
    }
    if (g_param >= 2UL) {
        (void)nodes[EV_N]->consent(1); (void)nodes[EV_N]->set_vehicle(0); run_ms(5000);
        CHECK(charging(), "no charging with consent and wish"); t0 = t_us;
        (void)nodes[EV_N]->set_vehicle(1); run_ms(300);
        if (g_param == 2UL) { (void)nodes[SE_N]->report_fault(1); run_ms(1300); (void)nodes[SE_N]->report_fault(0); } else nodes[SE_N]->poke_selected_version(0xFF);
        run_ms(4000); t_s2 = when('S', 'B', t0);
        INFO("S2 opened %.0f ms after the vehicle's no", DT_MS(t_s2, t0));
        CHECK(t_s2 && t_s2 < t0 + MS(5000), "S2 did not open for the other reason: this shows nothing");
        CHECK(!when('S', 'C', t_s2), "S2 closed again %.0f ms after it had opened, on the consent alone", DT_MS(when('S', 'C', t_s2), t_s2));
        (void)nodes[EV_N]->set_vehicle(0); run_ms(8000);
        CHECK(charging(), "no charging after the next yes");
        return;
    }
    (void)nodes[EV_N]->set_vehicle(0); run_ms(1500);
    CHECK(!when('S', 'C', 0), "the EV charges without consent: the vehicle wants it, and has never allowed it");
    (void)nodes[EV_N]->set_vehicle(1); (void)nodes[EV_N]->consent(1); run_ms(1500);
    CHECK(!when('S', 'C', 0), "the EV charges a vehicle that allows it and does not want it");
    (void)nodes[EV_N]->consent(0); (void)nodes[EV_N]->set_vehicle(0); run_ms(1000);
    CHECK(!when('S', 'C', 0), "the EV charges without consent");
    (void)nodes[EV_N]->consent(1); run_ms(4000);
    CHECK(charging(), "no charging with consent and wish");
    for (round = 0; round < 2U; round++) {
        t0 = t_us;
        if (round == 0) (void)nodes[EV_N]->consent(0); else (void)nodes[EV_N]->set_vehicle(1);
        run_ms(round == 0 ? 4000UL : 8000UL);
        t_deny = wire_value_since("EvStatusOp", 0, t0); t_s2 = when('S', 'B', t0);
        INFO("%s: Deny_V after %.0f ms, S2 open after %.0f ms", round == 0 ? "the consent is withdrawn" : "the vehicle does not want any more", DT_MS(t_deny, t0), DT_MS(t_s2, t0));
        CHECK(t_deny && t_s2 >= t_deny, "9.7.4: S2 opened %.0f ms before Deny_V went out", DT_MS(t_deny, t_s2));
        if (round == 0) {
            CHECK(t_s2 <= t0 + MS(2500), "the consent was withdrawn, and S2 opened after %.0f ms", DT_MS(t_s2, t0));
            (void)nodes[EV_N]->consent(1); run_ms(4000);
            CHECK(charging() && said(EV_N, "LIN sleep") == 0, "no charging after the consent has come back");
            t0 = t_us; (void)nodes[EV_N]->set_vehicle(1); run_ms(5000); (void)nodes[EV_N]->set_vehicle(0); run_ms(3000);
            CHECK(!when('S', 'B', t0) && charging(), "a no of 5 s interrupted the charging, although the consent stood");
        } else {
            CHECK(t_s2 >= t0 + MS(6000), "the vehicle's no opened S2 after %.0f ms, not after EV_SLEEP_DELAY", DT_MS(t_s2, t0));
        }
    }
    run_ms(3000);
    CHECK(asleep_se(), "E1: the pair does not sleep although the vehicle does not want to charge");
    (void)nodes[EV_N]->set_vehicle(0); run_ms(6000);
    CHECK(charging() && said(EV_N, "LIN wake") == 1, "W1: no charging after a new wish, or %u wake-ups", said(EV_N, "LIN wake"));
}

/* A build that asks for consent, restarted while the pair sleeps. The vehicle says yes so many ms after the start (the argument), or never (0): one wake-up, or none */
/* REQ: J3068 10.1.2.1 */
static void sc_vehicle_first_word_after_a_reset(void) {
    unsigned before;
    bench_start(200);
    pl.tell = 1;
    (void)nodes[EV_N]->set_vehicle(0); run_ms(300); (void)nodes[EV_N]->consent(1); (void)nodes[EV_N]->set_vehicle(0);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    (void)nodes[EV_N]->set_vehicle(1); (void)nodes[EV_N]->consent(0); run_ms(12000);
    CHECK(asleep_se(), "the pair does not sleep: this shows nothing");
    CHECK(watchdog_reset(EV_N) > 0, "this build cannot clear a node's RAM");
    before = said(EV_N, "LIN wake") + said(SE_N, "LIN wake");
    if (g_param) { run_ms(g_param); (void)nodes[EV_N]->consent(1); (void)nodes[EV_N]->set_vehicle(0); }
    run_ms(15000);
    if (g_param) CHECK(charging() && said(SE_N, "LIN wake") == before + 1U, "a yes %lu ms after the start: charging %d, %u wake-ups of the SE", g_param, charging(), said(SE_N, "LIN wake") - before);
    else CHECK(asleep_se() && said(SE_N, "LIN wake") + said(EV_N, "LIN wake") == before, "L3: the vehicle has said nothing, and somebody woke the station");
}

/* A build that asks the vehicle for its VIN. The answer comes so many ms after the question (the argument; 0: none, 9999: "there is none", at once; 9998: 300 ms in the first connection, "none" in the second). Until then the control page says not ready with its three
   counters Not Available, and no other page goes out; then every ID page, with the vehicle's VIN or else the product's, and it never changes again. A restart of the control sequence does not ask again,
   a new connection does */
static unsigned vin_bytes_on_wire(unsigned long from_us, char out[18], unsigned *changes) {
    unsigned long n = vb_frame_count(0), i;
    unsigned k, pages = 0;
    char now[18];
    memset(now, 0, sizeof now); *changes = 0;
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (!f || f->id != 15U || f->nbytes != 9U || frame_start_us(f) < from_us || f->bytes[0] < 1U || f->bytes[0] > 3U) continue;
        for (k = 0; k < (f->bytes[0] == 3U ? 3U : 7U); k++) {
            unsigned at = (f->bytes[0] - 1U) * 7U + k;
            if ((pages >> (f->bytes[0] - 1U)) & 1U) { if (now[at] != (char)f->bytes[1U + k]) (*changes)++; }
            now[at] = (char)f->bytes[1U + k];
        }
        pages |= 1U << (f->bytes[0] - 1U);
    }
    memcpy(out, now, sizeof now); out[17] = 0;
    return pages;
}
/* REQ: J3068/1 7.2.2.2, J3068/1 7.2.2.4, J3068/1 7.2.2.5 */
static void sc_vin_from_vehicle(void) {
    unsigned round, changes, bad_not_ready, not_ready, other;
    unsigned long i, n, t0, t_ready, asked;
    char vin[18];
    const char *want;
    unsigned long answer;
    bench_start_with(200, set_identity);
    for (round = 0; round < 2U; round++) {
        const char *mine = round ? "WF0NXXGBBNWT49221" : "JS3MS37A";
        if (round) { unplug(); run_ms(4000); CHECK(!nodes[EV_N]->vin_wanted(), "the EV asks for a VIN with nothing plugged in"); plug_in(0x66); }
        answer = g_param == 9998UL ? (round ? 9999UL : 300UL) : g_param;
        t0 = t_us;
        for (asked = 0; asked < 5000UL && !nodes[EV_N]->vin_wanted(); asked++) run_ms(1);
        CHECK(nodes[EV_N]->vin_wanted(), "connection %u: the EV does not ask for the VIN", round + 1U);
        asked = t_us;
        if (answer && answer != 9999UL) {
            run_ms(answer);
            CHECK(!nodes[EV_N]->vin_answer("SHORT") && !nodes[EV_N]->vin_answer("EIGHTEEN-CHARACTER") && !nodes[EV_N]->vin_answer("JS3MS37\x1f") && !nodes[EV_N]->vin_answer("JS3MS37\x7f") && nodes[EV_N]->vin_wanted(), "a VIN of 5 or of 18 characters, or with a control character, was taken");
            CHECK(nodes[EV_N]->vin_answer(mine), "the VIN was not taken");
        } else if (answer) (void)nodes[EV_N]->vin_answer(NULL);
        CHECK(!answer || !nodes[EV_N]->vin_wanted(), "the EV goes on asking after the answer");
        run_ms(12000);
        CHECK(charging(), "connection %u: no charging", round + 1U);
        CHECK(!nodes[EV_N]->vin_wanted() && !nodes[EV_N]->vin_answer("LATEVIN0123456789"), "a VIN that came too late was taken");
        n = vb_frame_count(0); t_ready = 0; bad_not_ready = not_ready = other = 0;
        for (i = 0; i < n; i++) {
            const vb_frame_t *f = vb_frame(0, i);
            if (!f || f->id != 15U || f->nbytes != 9U || frame_start_us(f) < t0) continue;
            if (f->bytes[0] == 0U && f->bytes[1] == 0U) { not_ready++; if (t_ready || f->bytes[2] != 0xFFU || f->bytes[3] != 0xFFU || f->bytes[4] != 0xFFU) bad_not_ready++; }
            else if (!t_ready) { t_ready = frame_start_us(f); if (f->bytes[0] != 0U || f->bytes[1] != 1U) other++; }
        }
        INFO("connection %u: %u control pages \"not ready\", ready %.0f ms after the question", round + 1U, not_ready, DT_MS(t_ready, asked));
        CHECK(bad_not_ready == 0 && other == 0, "7.2.2.2, 7.2.2.4: %u pages \"not ready\" with counters or after the first ready one, %u other pages before the control page that announces them", bad_not_ready, other);
        CHECK(t_ready && t_ready <= asked + MS(answer ? (answer == 9999UL ? 600UL : answer + 400UL) : 6400UL), "the identification went on %.0f ms after the question", DT_MS(t_ready, asked));
        want = (answer && answer != 9999UL) ? mine : "1EVVINNUMBER00001";
        CHECK(vin_bytes_on_wire(t0, vin, &changes) == 7U && strcmp(vin, want) == 0 && changes == 0, "7.2.2.5: the VIN on the wire is '%s' (%u changes), not '%s'", vin, changes, want);
        CHECK(strstr(nodes[SE_N]->hal->console, want) != NULL, "the SE did not read %s", want);
        nodes[SE_N]->restart(); run_ms(300);
        CHECK(!nodes[EV_N]->vin_wanted(), "a restart of the control sequence asks for the VIN again");
        nodes[SE_N]->hal->console_len = 0; nodes[SE_N]->hal->console[0] = 0;
        run_ms(9000);
        CHECK(strstr(nodes[SE_N]->hal->console, want) != NULL, "after a restart the SE did not read %s", want);
    }
}

/* The station wakes the EV, and the vehicle says yes for a moment before the EV asks for sleep again: while the EV is awake every yes counts, so it waits EV_SLEEP_DELAY from the end of that yes */
/* REQ: J3068 10.1.1.1 */
static void sc_vehicle_short_yes_after_a_wake_up(void) {
    static const unsigned YES_MS[] = { 200, 500, 900, 1100, 1500 };
    unsigned k, early = 0, late = 0, lost = 0;
    for (k = 0; k < 10U; k++) {
        unsigned long t_no, t_ask;
        bench_start(200);
        if (!run_to_charging(8000)) { lost++; continue; }
        (void)nodes[EV_N]->set_vehicle(1); run_ms(9000); console_send(SE_N, ">EU:82:S#"); run_ms(3000);
        if (!asleep_se()) { lost++; continue; }
        console_send(SE_N, ">EU:82:C#"); run_ms(60);          /* the station wakes the EV; the yes comes before the EV asks for sleep again */
        (void)nodes[EV_N]->set_vehicle(0); run_ms(YES_MS[k % 5U]); (void)nodes[EV_N]->set_vehicle(k < 5U ? 1 : 2); t_no = t_us;
        run_ms(9000); t_ask = wire_value_since("EvAwake", 0, t_no);
        INFO("a yes of %u ms, then %s: the EV asks for sleep %.0f ms after it", YES_MS[k % 5U], k < 5U ? "no" : "silence", DT_MS(t_ask, t_no));
        if (t_ask && t_ask < t_no + MS(5900)) early++;
        if (!t_ask || t_ask > t_no + MS(7500)) late++;
    }
    CHECK(lost == 0, "%u rounds show nothing", lost);
    CHECK(early == 0 && late == 0, "10.1.1.1: not EV_SLEEP_DELAY (6 s) after the last yes: %u of 10 too early, %u too late", early, late);
}

/* The vehicle's yes counts at once while the EV is awake. It comes (the argument)
   0: in the last second before the EV would ask for sleep, while the station pauses, so that S2 cannot close: the EV does not ask
   1: 300 ms before the station, which can supply again, wakes the sleeping EV: the EV does not ask again
   2: in the last second in which a station that does not let the EV sleep (a variant) has its headers answered: S2 closes, and stays closed under load */
/* REQ: J3068 8.3.1.1, J3068 10.1.1.1 */
static void sc_vehicle_yes_counts_at_once(void) {
    unsigned k, asked = 0, slept = 0, opened = 0, lost = 0;
    for (k = 0; k < 10U; k++) {
        unsigned long t_yes, sleeps;
        bench_start(200); charge_with_load(30.0, 60.0);
        if (!run_to_charging(8000)) { lost++; continue; }
        if (g_param == 0UL) { console_send(SE_N, ">EU:82:S#"); (void)nodes[EV_N]->set_vehicle(1); run_ms(5050UL + 90UL * k); }
        else if (g_param == 1UL) { (void)nodes[EV_N]->set_vehicle(1); run_ms(9000); console_send(SE_N, ">EU:82:S#"); run_ms(3000UL + 11UL * k); if (!asleep_se()) { lost++; continue; } }
        else { (void)nodes[EV_N]->set_vehicle(1); run_ms(6200UL + 9000UL + 90UL * k); }
        sleeps = said(EV_N, "LIN sleep"); t_yes = t_us;
        (void)nodes[EV_N]->set_vehicle(0);
        if (g_param == 1UL) { run_ms(300); console_send(SE_N, ">EU:82:C#"); }
        run_ms(4000);
        if (g_param != 2UL && wire_value_since("EvAwake", 0, t_yes + MS(150))) asked++;
        if (said(EV_N, "LIN sleep") != sleeps) slept++;
        if (when('S', 'C', t_yes) && when('S', 'B', when('S', 'C', t_yes))) opened++;
        if (g_param == 0UL) { console_send(SE_N, ">EU:82:C#"); run_ms(3000); }
        if (!charging()) lost++;
    }
    CHECK(asked == 0 && slept == 0, "8.3.1.1: after the vehicle's yes the EV asked for sleep in %u of 10 rounds and slept in %u", asked, slept);
    CHECK(opened == 0, "9.7.4.1: S2 closed and opened again in %u of 10 rounds", opened);
    CHECK(lost == 0, "%u rounds without charging", lost);
}

/* The ways in which a connection ends (a build that asks for the VIN). The argument: so many ms between the pilot contact and the proximity contact; 9999: the station loses its power for 3 s, and the connector
   comes out afterwards. In the next connection no ID page goes out before the vehicle has answered, and then its new VIN does */
/* REQ: J3068/1 7.2.2.2, J3068/1 7.2.2.5 */
static void sc_vin_after_a_slow_unplug(void) {
    unsigned long t0, i, n, early = 0;
    unsigned changes; char vin[18];
    bench_start_with(200, set_identity);
    for (i = 0; i < 5000UL && !nodes[EV_N]->vin_wanted(); i++) run_ms(1);
    CHECK(nodes[EV_N]->vin_answer("JS3MS37A") && run_to_charging(8000), "no first connection");
    run_ms(6000);
    if (g_param == 9999UL) { pl.cp_short = 1; vb_set_mute(SE_N, 1); run_ms(3000); }
    else { pl.unplugged = 1; vb_attach(1, 1); run_ms(g_param); }
    unplug(); pl.cp_short = 0; run_ms(4000); vb_set_mute(SE_N, 0);
    plug_in(0x66); t0 = t_us;
    for (i = 0; i < 5000UL && !nodes[EV_N]->vin_wanted(); i++) run_ms(1);
    CHECK(nodes[EV_N]->vin_wanted(), "the EV does not ask for the VIN in the next connection");
    run_ms(2500);
    n = vb_frame_count(0);
    for (i = 0; i < n; i++) { const vb_frame_t *f = vb_frame(0, i); if (f && f->id == 15U && f->nbytes == 9U && frame_start_us(f) >= t0 && !(f->bytes[0] == 0U && f->bytes[1] == 0U)) early++; }
    CHECK(early == 0, "7.2.2.2: %lu pages went out before the vehicle had answered", early);
    CHECK(nodes[EV_N]->vin_answer("WF0NXXGBBNWT49221"), "the answer was not taken");
    run_ms(8000);
    CHECK(vin_bytes_on_wire(t0, vin, &changes) == 7U && strcmp(vin, "WF0NXXGBBNWT49221") == 0 && changes == 0, "7.2.2.5: the VIN on the wire is '%s' (%u changes)", vin, changes);
}

/* The proximity circuit is open for 3 s while the pilot and LIN go on: the station does not come and go for the vehicle, and nobody is asked for the VIN again */
static void sc_vehicle_prox_fails(void) {
    unsigned k, edges = 0, asked = 0; int last = 1;
    lincp_ev_status_t s;
    bench_start(200);
    for (k = 0; k < 5000U && !nodes[EV_N]->vin_wanted(); k++) run_ms(1);
    (void)nodes[EV_N]->vin_answer("JS3MS37A");
    CHECK(run_to_charging(8000), "no charging within 8 s"); run_ms(2000);
    nodes[EV_N]->hal->prox_sample[0] = 0xE5;
    for (k = 0; k < 6000U; k++) {
        if (k == 3000U) nodes[EV_N]->hal->prox_sample[0] = 0x66;
        run_ms(1); (void)nodes[EV_N]->ev_status(&s);
        if (s.supply_present != last) { edges++; last = s.supply_present; }
        if (nodes[EV_N]->vin_wanted()) asked++;
    }
    CHECK(edges == 0 && asked == 0, "supply_present changed %u times, and the VIN was asked for during %u ms", edges, asked);
    pl.cp_short = 1; run_ms(3000); (void)nodes[EV_N]->ev_status(&s);
    CHECK(!s.supply_present, "the pilot is at 0 V for 3 s, and the station still counts as present");
}

/* The EV restarts while the pair sleeps. The argument: 0 the vehicle says nothing from 0.5 s after the start, 1 it says no from 1.5 s after it: nobody wakes the station. 2: a build that asks for consent, and the
   vehicle says nothing at all; 8 s later the station wakes the EV, which gives the vehicle EV_SLEEP_DELAY (6 s here) from then on. In all three the station is still there for the vehicle */
/* REQ: J3068 10.1.2.1, J3068 10.1.3.2 */
static void sc_vehicle_reset_beside_a_sleeper(void) {
    lincp_ev_status_t s;
    unsigned before; unsigned long t0;
    bench_start(200);
    if (g_param == 2UL) { run_ms(400); (void)nodes[EV_N]->consent(1); (void)nodes[EV_N]->set_vehicle(0); }
    CHECK(run_to_charging(8000), "no charging within 8 s");
    (void)nodes[EV_N]->set_vehicle(1); (void)nodes[EV_N]->consent(0);
    run_ms(g_param == 2UL ? 13000UL : 9000UL);
    CHECK(asleep_se(), "the pair does not sleep: this shows nothing");
    CHECK(watchdog_reset(EV_N) > 0, "this build cannot clear a node's RAM");
    before = said(SE_N, "LIN wake");
    if (g_param == 0UL) { run_ms(500); (void)nodes[EV_N]->set_vehicle(2); } else if (g_param == 1UL) { run_ms(1500); (void)nodes[EV_N]->set_vehicle(1); }
    run_ms(8000);
    CHECK(asleep_se() && said(SE_N, "LIN wake") == before, "L3: the EV woke the station after its restart, although the vehicle does not say that it wants to charge");
    (void)nodes[EV_N]->ev_status(&s);
    CHECK(s.supply_present && s.connector == LINCP_CONNECTOR_IN, "the vehicle does not hear of the sleeping station after the EV's restart: %d, %u", s.supply_present, s.connector);
    if (g_param != 2UL) return;
    console_send(SE_N, ">EU:82:S#"); run_ms(300); t0 = t_us; console_send(SE_N, ">EU:82:C#");
    run_ms(5000);
    CHECK(!asleep_se() && !wire_value_since("EvAwake", 0, t0) && nodes[EV_N]->hal->vmu_wakeup, "W5: the EV did not give the silent vehicle its time after the station had woken it (SE asleep %d, EvAwake = 0 after %.0f ms, wake line %d)", asleep_se(),
          DT_MS(wire_value_since("EvAwake", 0, t0), t0), nodes[EV_N]->hal->vmu_wakeup);
    run_ms(4000);
    CHECK(asleep_se(), "W5: no sleep although the vehicle did not answer");
}

/* What the vehicle hears from a PWM station (a build with PWM): present, on PWM, what it may draw; 0 A while S2 is open; still present after the pilot has gone steady */
static void sc_vehicle_status_pwm(void) {
    lincp_ev_status_t s;
    bench_start(200);
    CHECK(run_to_pwm_charging(8000), "no PWM charging within 8 s");
    run_ms(1000); (void)nodes[EV_N]->ev_status(&s);
    CHECK(s.supply_present && s.supply_pwm && s.supply_permitted && s.limit_a[0] >= 30U && s.limit_a[0] <= 32U, "PWM at 53 %%: present %d, PWM %d, permitted %d, %u A", s.supply_present, s.supply_pwm, s.supply_permitted, s.limit_a[0]);
    CHECK(s.nom_volt_ln == 0xFFFFU && s.nom_volt_ll == 0xFFFFU && s.frequency == 0xFFU, "PWM: voltages %u, %u, frequency %u: nobody has said them", s.nom_volt_ln, s.nom_volt_ll, s.frequency);
    (void)nodes[EV_N]->set_vehicle(1); run_ms(5600); (void)nodes[EV_N]->ev_status(&s);
    CHECK(s.supply_present && s.supply_pwm && !s.supply_permitted && s.limit_a[0] == 0, "PWM, S2 open: present %d, PWM %d, permitted %d, %u A", s.supply_present, s.supply_pwm, s.supply_permitted, s.limit_a[0]);
}

/* A J1772 inlet tells its latch (a variant): engaged, released with the button pressed, unknown with nothing plugged in */
static void sc_vehicle_latch(void) {
    static const struct { uint8_t sample; unsigned code; } AT[] = { { 0x4E, 1 }, { 0x86, 0 }, { 0xE5, 2 }, { 0x4E, 1 } };
    unsigned k; lincp_ev_status_t s;
    bench_start(0); unplug();
    for (k = 0; k < 4U; k++) {
        nodes[EV_N]->hal->prox_sample[0] = AT[k].sample; run_ms(1000); (void)nodes[EV_N]->ev_status(&s);
        CHECK(s.inlet_latch == AT[k].code, "6.1.50: proximity code %02X: latch %u, not %u", AT[k].sample, s.inlet_latch, AT[k].code);
    }
}

/* The stop button at the inlet is the override switch of 6.1.52: active until the stop ends, for the vehicle and for the SE */
static void sc_vehicle_override(void) {
    lincp_ev_status_t s; unsigned long v = 9; unsigned k;
    bench_start(200); fit_the_lock(300); pl.tell = 1;
    CHECK(run_to_charging(10000), "no charging within 10 s"); run_ms(8000);
    (void)nodes[EV_N]->ev_status(&s);
    CHECK(s.inlet_override == 0U && nodes[SE_N]->rx_field("EvStatusInletOverride", &v) && v == 0UL, "nobody has pressed the button: override %u, the SE reads %lu", s.inlet_override, v);
    press(200); run_ms(500); (void)nodes[EV_N]->ev_status(&s);
    CHECK(s.inlet_override == 1U, "6.1.52: the button is pressed, and the override reads %u", s.inlet_override);
    for (k = 0; k < 5500U && v != 1UL; k++) { run_ms(1); (void)nodes[SE_N]->rx_field("EvStatusInletOverride", &v); }
    CHECK(v == 1UL, "6.1.52: the SE does not hear of the override: %lu", v);
}

/* The proximity circuit is open for a moment while the pair sleeps, the pilot at CP level 9 all the time. The EV takes that for an unplug, but the station still sleeps: a new wish of the vehicle wakes it */
/* The argument: so many ms longer than 1.5 s; from 10000 on: open for 4 s, and the wish begins so many ms less 10000 after the opening */
/* REQ: J3068 10.1.2.1 */
static void sc_sleep_prox_opens(void) {
    unsigned wakes;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s"); run_ms(1000);
    (void)to_sleep(); run_ms(2000);
    if (g_param >= 10000UL) {
        nodes[EV_N]->hal->prox_sample[0] = 0xE5; run_ms(g_param - 10000UL); console_send(EV_N, ">EU:82:C#"); run_ms(14000UL - g_param); nodes[EV_N]->hal->prox_sample[0] = 0x66;
        run_ms(8000);
        CHECK(charging(), "10.1.2.1: no charging after a wish that began while the proximity circuit was open");
        return;
    }
    nodes[EV_N]->hal->prox_sample[0] = 0xE5; run_ms(1500UL + g_param); nodes[EV_N]->hal->prox_sample[0] = 0x66;
    run_ms(6000); wakes = said(SE_N, "LIN wake");
    CHECK(asleep_se() && wakes == 0, "nobody wanted anything, and the station woke %u times", wakes);
    console_send(EV_N, ">EU:82:C#"); run_ms(8000);
    CHECK(charging() && said(SE_N, "LIN wake") == 1, "10.1.2.1: no charging after a new wish, or %u wake-ups: the EV has forgotten the station", said(SE_N, "LIN wake"));
}

/* A station with a steady pilot and no LIN, as a PWM station that waits: the EV has never been asleep beside it, and does not know whether it speaks LIN. A wish that ends and begins again puts no edge on
   the line, and the station does not count as present. The argument: 0 the first plug-in, 1 after a connection with LIN, 2 after one that slept, 3 the proximity circuit opens for 3 s at that station.
   The bus model shows a wake-up signal only to a node that sleeps, so the signals are seen in 2 alone; in the others supply_present shows whether the EV takes the station for a sleeper */
/* REQ: J3068 10.1.2.1 */
static void sc_no_signal_at_a_silent_station(void) {
    lincp_ev_status_t s; unsigned k, present = 0; unsigned long signals;
    bench_start(200);
    if (g_param == 1UL || g_param == 2UL) {
        CHECK(run_to_charging(8000), "no charging within 8 s"); run_ms(1000);
        if (g_param == 2UL) { (void)to_sleep(); run_ms(2000); }
    } else vb_set_mute(SE_N, 1);                /* no header from the start; the EV starts with nothing plugged in, else it looks for a station that sleeps (after_boot()) */
    unplug(); run_ms(3000); vb_set_mute(SE_N, 1); console_send(EV_N, ">EU:82:C#"); plug_in(0x66);
    run_ms(200); signals = vb_events(SE_N)->count[LIN_WAKEUP_SIGNAL];
    if (g_param == 3UL) { run_ms(3000); nodes[EV_N]->hal->prox_sample[0] = 0xE5; run_ms(3000); nodes[EV_N]->hal->prox_sample[0] = 0x66; }
    for (k = 0; k < 20000U; k++) {
        if (k == 6000U) console_send(EV_N, ">EU:82:S#");
        if (k == 9000U) console_send(EV_N, ">EU:82:C#");
        run_ms(1); (void)nodes[EV_N]->ev_status(&s); if (s.supply_present) present++;
    }
    CHECK(vb_events(SE_N)->count[LIN_WAKEUP_SIGNAL] == signals, "10.1.2.1: %lu wake-up signals at a station that has never slept beside this EV", (unsigned long)vb_events(SE_N)->count[LIN_WAKEUP_SIGNAL] - signals);
    CHECK(present == 0, "the station counts as present for %u ms, and has shown neither LIN nor PWM", present);
}

/* A product without identity texts: every byte of them goes out as FF, Not Available, not as 00, which would be an error (J3068/1 6.1.58, 6.1.59, 6.1.77, J3068/2 7.3.6) */
/* REQ: J3068/1 6.2.3 */
static void no_identity(void) { unsigned i; for (i = 0; i < HAL_IDENTITY_COUNT; i++) { nodes[SE_N]->hal->identity[i] = NULL; nodes[EV_N]->hal->identity[i] = NULL; } }
static void sc_identity_missing(void) {
    unsigned long n, i; unsigned k, pages[2] = { 0, 0 }, wrong[2] = { 0, 0 }, inverter = 0, zeros = 0;
    bench_start_with(200, no_identity);
    CHECK(run_to_charging(8000), "no charging within 8 s"); run_ms(9000);
    n = vb_frame_count(0);
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        unsigned who = f && f->id == 15U;
        if (f && f->nbytes == 9U && f->id == 23U && f->bytes[0] >= 8U && f->bytes[0] <= 12U) {
            inverter++;
            for (k = 1; k < 8U; k++) if (f->bytes[k] != 0xFFU) { zeros++; break; }
        }
        if (!f || f->nbytes != 9U || (f->id != 15U && f->id != 16U) || f->bytes[0] < 1U || f->bytes[0] > 38U) continue;
        pages[who]++;
        for (k = 1; k < 8U; k++) if (f->bytes[k] != 0xFFU) { wrong[who]++; break; }
    }
    CHECK(inverter >= 5U && zeros == 0, "J3068/2 7.3.6: %u of %u pages of the inverter's text are not Not Available although there is none", zeros, inverter);
    CHECK(pages[0] > 30U && pages[1] > 20U, "only %u and %u ID pages: this shows nothing", pages[0], pages[1]);
    CHECK(wrong[0] == 0 && wrong[1] == 0, "6.1.59, 6.1.77: %u of %u pages of the SE and %u of %u of the EV are not Not Available although there is no text", wrong[0], pages[0], wrong[1], pages[1]);
}

/* An inlet with a lock tells the SE its state: locked while it charges, unlocked after the stop */
static void sc_vehicle_lock_state(void) {
    unsigned long v = 0;
    unsigned k;
    lincp_ev_status_t s;
    bench_start(200);
    fit_the_lock(300); pl.tell = 1;
    CHECK(run_to_charging(10000), "no charging within 10 s");
    run_ms(12000);
    (void)nodes[EV_N]->ev_status(&s);
    CHECK(nodes[SE_N]->rx_field("EvStatusInletLock", &v) && v == 1UL && s.inlet_lock == 1U, "6.1.51: charging, and the SE reads lock %lu, the vehicle %u, not 1", v, s.inlet_lock);
    console_send(EV_N, ">EU:82:S#");
    for (k = 0; k < 16000U && !(nodes[SE_N]->rx_field("EvStatusInletLock", &v) && v == 0UL); k++) run_ms(1);
    (void)nodes[EV_N]->ev_status(&s);
    CHECK(v == 0UL && s.inlet_lock == 0U, "6.1.51: the inlet is open, and the SE reads lock %lu, the vehicle %u, not 0", v, s.inlet_lock);
}

/* Two full lists of information codes that have nothing in common, one after the other: the console names every change once, and none of it is printed by the tick, which would take many times its time
   (docs/TIMING.md) */
/* REQ: J3068 11.1 */
static void sc_many_code_changes(void) {
    hal_host_t *h;
    unsigned k, lines;
    bench_start(200);
    h = nodes[SE_N]->hal;
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(1000);
    for (k = 0; k < 2U; k++) {
        h->console_len = 0; h->console[0] = '\0';
        max_tick_print = 0;
        send_info_lists(k ? 0x60U : 0x40U);
        run_ms(100);
        lines = count_of(h->console, ">IA:E:");
        INFO("list %u: %u lines, at most %lu characters printed in one tick", k, lines, max_tick_print);
        CHECK(lines == (k ? 34U : 17U), "list %u: %u changes on the console, not %u", k, lines, k ? 34U : 17U);
        CHECK(max_tick_print <= 100UL, "the tick printed %lu characters at once", max_tick_print);   /* one line of another kind may be among them */
    }
}

/* The user ends the session at the EV (9.8.2.1), and the SE restarts the control sequence 1.5 s later: the request stands until the connector is out. The next plug-in charges */
/* REQ: J3068 9.8.2.1 */
static void sc_user_stop_outlasts_a_restart(void) {
    unsigned long t0;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(1000);
    console_send(EV_N, ">EU:85:S#");
    run_ms(1500);
    t0 = t_us;
    nodes[SE_N]->poke_selected_version(0xFF);
    run_ms(8000);
    CHECK(when('K', 1, t0) == 0 && when('S', 'C', t0) == 0, "9.8.2.1: the EV charges again although the user ended the session and the connector is still in");
    vb_set_mute(SE_N, 1); pl.cp_short = 1;     /* the SE loses its control power for 3 s (10.5.1.3): the request still stands */
    run_ms(3000);
    vb_set_mute(SE_N, 0); pl.cp_short = 0;
    run_ms(8000);
    CHECK(when('S', 'C', t0) == 0, "10.5.1.3: the EV charges again after an outage of the SE's control power, with the connector still in");
    unplug();
    run_ms(3000);
    plug_in(0x66);
    run_ms(8000);
    CHECK(both_charge(), "9.8: the next session does not charge");
}

/* The pilot state machine runs more than once in a tick (the LIN code calls it too): the times it measures must not depend on that. The argument: 0 the SE, CP at 9 V for 0.5 s while charging;
   1 the EV, CP at 0 V for 0.5 s while it pauses. Eight times each, with the clock 1 ms further against the pilot samples every time, as on a part
   whose tick is not exactly 1 ms: shorter than Tglitch, so nothing may change */
/* REQ: J3068 9.7.2.6 */
static void sc_state_passes_in_one_tick(void) {
    unsigned long end;
    unsigned i, gone = 0;
    int e[4];
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(1000);
    if (g_param) { console_send(EV_N, ">EU:85:S#"); run_ms(3000); }   /* a request to unlock is no reason to sleep */
    for (i = 0; i < 8U; i++) {
        if (g_param) pl.cp_short = 1; else { pl.force_on = 1; pl.force_volts = 9.0; }
        for (end = t_us + MS(500); t_us < end; ) {
            step();
            nodes[g_param ? EV_N : SE_N]->state_pass();   /* also between a pilot sample and the next tick, where the main loop's calls come */
            nodes[EV_N]->own_status(e);
            if (g_param ? (e[3] == 0xFF || e[0] != 1) : !nodes[SE_N]->hal->contactor[0]) gone++;
        }
        pl.cp_short = 0; pl.force_on = 0;
        run_ms(500);
        nodes[g_param ? EV_N : SE_N]->clock_step();
    }
    CHECK(gone == 0, "Tglitch: 0.5 s of another CP level was taken for more than 1 s (seen in %u passes)", gone);
}

/* The energy management sets 0 A. The argument:
   0: while charging, for 9 s: a pause. 0 A on every contact, SeStatusOp = Permit_V, code 0x19, the contactor and S2 closed all the time; a setting of 16 A ends it, and nothing has switched
   1: before the plug-in: no supply
   2: while charging, for longer than SE_ZERO_PAUSE (15 min, 15 s on the bench): then an ordinary stop, Deny_V at once, as the zeros have been out for longer than Trampdown (9.7.5.1)
   3: while charging, and the EV reports a fixed load: the ordinary stop at once
   4: for 2 s, and the user stops the charging at the SE meanwhile: that stop is no pause, and the end of the user's request, within the 15 s, does not close the contactor at 0 A
   A setting above 0 A ends a stop, too (9.7.5.4) */
/* REQ: J3068 9.6.2.5, J3068 9.7.5.1, J3068 9.7.3.1 */
static void sc_setting_of_zero(void) {
    unsigned long t0, n, i, t_zero = 0, t_deny = 0, t_k, amps_out = 0;
    unsigned code = 0, stop = g_param == 2UL || g_param == 3UL;
    bench_start(g_param == 1UL ? 1000 : 200);
    if (g_param == 1UL) { run_ms(500); console_send(SE_N, ">SI:00#"); t0 = t_us; run_ms(8000); }
    else {
        CHECK(run_to_charging(8000), "no charging within 8 s");
        if (g_param == 3UL) CHECK(nodes[EV_N]->set_fixed_load(1) == 1, "this layer has no fixed load");
        run_ms(1000);
        t0 = t_us;
        console_send(SE_N, ">SI:00#");
        run_ms(g_param == 2UL ? 26000 : (g_param == 4UL ? 2000 : 9000));
    }
    n = vb_frame_count(0);
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        unsigned k;
        if (!f || f->nbytes != 9U || frame_start_us(f) < t0) continue;
        if (f->id == 11) for (k = 1; k < 8U; k++) if (f->bytes[k] == 0x19U) code++;
        if (f->id != 2) continue;
        if (!t_zero && sig(f, "SeAvailableCurrentL1") == 0U) t_zero = frame_start_us(f);
        if (t_zero && (sig(f, "SeAvailableCurrentL1") || sig(f, "SeAvailableCurrentL2") || sig(f, "SeAvailableCurrentL3") || sig(f, "SeAvailableCurrentN"))) amps_out++;
        if (!t_deny && t_zero && sig(f, "SeStatusOp") == 0U) t_deny = frame_start_us(f);
    }
    t_k = when('K', 0, t0);
    INFO("0 A set: zeros on the wire after %.0f ms, Deny_V after %.0f ms, the contactor open after %.0f ms; code 19h in %u places", DT_MS(t_zero, t0), DT_MS(t_deny, t0), DT_MS(t_k, t0), code);
    CHECK(code > 0, "Table 16: the SE does not say that its energy management delays charging (0x19)");
    CHECK(amps_out == 0, "9.7.3.1: a current was offered in %lu frames at a setting of 0 A", amps_out);
    if (g_param == 0UL || g_param == 4UL) {
        CHECK(t_zero && t_zero <= t0 + MS(1000), "9.7.3.2: no 0 A on the wire after a setting of 0 A");
        CHECK(!t_deny && !t_k && both_charge() && !when('S', 'B', t0), "a pause at 0 A ended the supply: Deny_V after %.0f ms, the contactor open after %.0f ms", DT_MS(t_deny, t0), DT_MS(t_k, t0));
        CHECK(nodes[EV_N]->avail_amps(0) == 0, "9.7.3.3: the EV may draw %d A in the pause", nodes[EV_N]->avail_amps(0));
    } else CHECK(!nodes[SE_N]->hal->contactor[0], "the contactor is closed with a setting of 0 A that is no pause");
    if (stop) CHECK(t_zero && t_k >= t_deny && t_deny >= t0 + MS(g_param == 2UL ? 15000UL : 6000UL) && t_deny <= t0 + MS(g_param == 2UL ? 15500UL : 7500UL),
                    "9.7.5.1: not an ordinary stop with zeros for Trampdown (6 s) or longer: Deny_V after %.0f ms", DT_MS(t_deny, t0));
    if (g_param == 4UL) {
        t0 = t_us; console_send(SE_N, ">EU:82:S#"); run_ms(8000);
        CHECK(when('K', 0, t0), "the user's stop did not open the contactor in the pause");
        console_send(SE_N, ">EU:82:C#"); run_ms(4000);
        CHECK(!nodes[SE_N]->hal->contactor[0], "the SE closed the contactor for a pause at 0 A");
    }
    t0 = t_us; console_send(SE_N, ">SI:10#");
    run_ms(6000);
    { unsigned long t_new = t0; unsigned old = 0;
      for (i = vb_frame_count(0); i-- > 0;) { const vb_frame_t *f = vb_frame(0, i); unsigned k; if (!f || f->nbytes != 9U || frame_start_us(f) < t_new + MS(1000)) continue; if (f->id == 11) for (k = 2; k < 8U; k++) if (f->bytes[k] == 0x19U || f->bytes[k] == 0x22U) old++; }
      CHECK(old == 0, "Table 16: the SE still says 0x19 or 0x22 in %u places after the setting of 16 A", old); }
    CHECK(both_charge() && nodes[EV_N]->avail_amps(0) == 16, "9.7.5.4: a setting of 16 A after 0 A: charging %d, the EV may draw %d A", both_charge(), nodes[EV_N]->avail_amps(0));
    if (g_param == 0UL) CHECK(!when('K', 0, MS(8000)) && !when('S', 'B', MS(8000)), "the contactor or S2 has switched in the pause");
}

/* The setting of 0 A comes at one of 140 moments, 1 ms apart, after S2 has closed: the contactor never closes after it, and if it was closed before, that is a pause */
/* REQ: J3068 9.7.5.4 */
static void sc_zero_as_it_closes(void) {
    unsigned k, after = 0, before = 0, lost = 0;
    for (k = 0; k < 140U; k++) {
        unsigned long t0, t_s2 = 0; unsigned m;
        bench_start(200);
        for (m = 0; m < 8000U && !t_s2; m++) { run_ms(1); t_s2 = when('S', 'C', 0); }
        run_ms(k); t0 = t_us;
        if (nodes[SE_N]->hal->contactor[0]) before++;
        console_send(SE_N, ">SI:00#"); run_ms(400);
        if (when('K', 1, t0 + 1UL)) after++;
        console_send(SE_N, ">SI:10#"); run_ms(3000);
        if (!both_charge()) lost++;
    }
    INFO("140 moments: the contactor was closed already at %u", before);
    CHECK(before > 10U && before < 130U, "the moments do not lie around the closing: %u", before);
    CHECK(after == 0, "the contactor closed after a setting of 0 A at %u of 140 moments", after);
    CHECK(lost == 0, "no charging after the setting of 16 A in %u cases", lost);
}

/* Two pauses, one after the other: the second has its whole time. And a fixed load that the EV reports in a pause ends it (the argument: 0, 1) */
/* REQ: J3068 9.7.5.1 */
static void sc_zero_pause_again(void) {
    unsigned long t0, t_d, t_k;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s"); run_ms(1000);
    console_send(SE_N, ">SI:00#"); run_ms(g_param ? 3000 : 10000);
    if (!g_param) { console_send(SE_N, ">SI:10#"); run_ms(2000); console_send(SE_N, ">SI:00#"); t0 = t_us; run_ms(13000); CHECK(both_charge() && !when('K', 0, t0), "the second pause ended with the time of the first"); run_ms(4000); }
    else { t0 = t_us; CHECK(nodes[EV_N]->set_fixed_load(1) == 1, "this layer has no fixed load"); run_ms(11000); }
    t_d = wire_value_since("SeStatusOp", 0, t0); t_k = when('K', 0, t0);
    INFO("Deny_V after %.0f ms, the contactor open after %.0f ms", DT_MS(t_d, t0), DT_MS(t_k, t0));
    if (g_param) CHECK(t_d && t_d >= t0 + MS(5900) && t_d <= t0 + MS(7500) && t_k >= t_d, "9.7.5.1: a fixed load reported in the pause: no ordinary stop within Trampdown");
    else CHECK(t_d >= t0 + MS(15000) && t_d <= t0 + MS(15500) && t_k >= t_d, "the second pause did not end after its 15 s");
    CHECK(!nodes[SE_N]->hal->contactor[0], "the contactor is closed after the stop");
}

static unsigned code_since(unsigned code, unsigned long from_us) {
    unsigned long n = vb_frame_count(0), i; unsigned k, c = 0;
    for (i = 0; i < n; i++) { const vb_frame_t *f = vb_frame(0, i); if (f && f->nbytes == 9U && f->id == 11 && frame_start_us(f) >= from_us) for (k = 2; k < 8U; k++) if (f->bytes[k] == code) c++; }
    return c;
}

/* A vehicle that goes on drawing current in a pause at 0 A, by its own report (EvPresentCurrentX). The argument:
   0: 30 A on L1   1: 3 A on L3 only   2: 2 A on every line, which may be a rounded-up 1.01 A: no overcurrent   3: Not Available: it cannot be judged   4: 30 A, one report of 0 A after 4 s: the time starts again
   5: 30 A and a fixed load: that stop comes first, without the code   6: 30 A on N only: not a line contact   7: 30 A, stopped, then LIN starts over: the code is said again; 16 A clears it
   8: 30 A, stopped, unplugged: the next vehicle does not read the code   9: 30 A reported once, then no frame for 3 s, again and again: the time starts again each time
   Deny_V and code 22h after 6.2 s; the contactor opens with S2, at most 3.2 s later */
/* REQ: J3068 9.7.3.5 */
static void sc_zero_pause_load(void) {
    static const unsigned char A30[4] = { 30, 0, 0, 0 }, L3[4] = { 0, 0, 3, 0 }, A2[4] = { 2, 2, 2, 2 }, NA[4] = { 255, 255, 255, 255 }, N30[4] = { 0, 0, 0, 30 }, A0[4] = { 0, 0, 0, 0 };
    const unsigned char *a = g_param == 1UL ? L3 : g_param == 2UL ? A2 : g_param == 3UL ? NA : g_param == 6UL ? N30 : A30;
    unsigned long t0, t_d, t_k, from = 6100, to = 6700;
    unsigned stop = !(g_param == 2UL || g_param == 3UL || g_param == 6UL || g_param == 9UL), k;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    (void)nodes[EV_N]->present_current(a); run_ms(1000);
    console_send(SE_N, ">SI:00#"); t0 = t_us;
    if (g_param == 4UL) { run_ms(4000); (void)nodes[EV_N]->present_current(A0); run_ms(300); (void)nodes[EV_N]->present_current(A30); from = 10300; to = 11000; }
    if (g_param == 5UL) { run_ms(2000); (void)nodes[EV_N]->set_fixed_load(1); from = 8000; to = 9500; }
    if (g_param == 9UL) for (k = 0; k < 4U; k++) { hear_wrong(4U, SE_N, 10, 0xFFU, -1); run_ms(2600); vb_clear_faults(); run_ms(400); }   /* EvPresentCurrents */
    else run_ms(13000);
    t_d = wire_value_since("SeStatusOp", 0, t0); t_k = when('K', 0, t0);
    INFO("Deny_V after %.0f ms, the contactor open after %.0f ms, code 22h in %u places", DT_MS(t_d, t0), DT_MS(t_k, t0), code_since(0x22U, t0));
    if (stop) {
        CHECK(t_d >= t0 + MS(from) && t_d <= t0 + MS(to), "9.7.3.5: Deny_V after %.0f ms", DT_MS(t_d, t0));
        CHECK(t_k >= t_d && t_k <= t_d + MS(3200), "the contactor opened %.0f ms after Deny_V", DT_MS(t_k, t_d));
        CHECK((code_since(0x22U, t0) > 0) == (g_param != 5UL), "Table 16: code 22h in %u places", code_since(0x22U, t0));
        CHECK(!nodes[SE_N]->hal->contactor[0], "the contactor is closed after the stop");
    } else CHECK(!t_d && !t_k && !code_since(0x22U, t0), "a pause without an overcurrent ended after %.0f ms", DT_MS(t_d, t0));
    if (g_param == 7UL) {
        t0 = t_us; vb_set_mute(EV_N, 1); run_ms(4000); vb_set_mute(EV_N, 0); run_ms(4000);
        CHECK(code_since(0x22U, t0 + MS(2500)) > 0, "the code is not said again after LIN has started over");
    }
    if (g_param == 8UL) {
        unplug(); run_ms(3000); plug_in(0x66); t0 = t_us; run_ms(4000);
        CHECK(code_since(0x22U, t0) == 0, "9.4.1.2: the next vehicle reads the code of the one before in %u places", code_since(0x22U, t0));
    }
    (void)nodes[EV_N]->present_current(A0); if (g_param == 5UL) (void)nodes[EV_N]->set_fixed_load(0);
    console_send(SE_N, ">SI:10#"); t0 = t_us; run_ms(6000);
    CHECK(both_charge() && code_since(0x22U, t0 + MS(1000)) == 0, "9.7.5.4: a setting of 16 A: charging %d, code 22h in %u places", both_charge(), code_since(0x22U, t0 + MS(1000)));
}

static unsigned ev_code_since(unsigned code, unsigned long from_us);

/* The product says before the plug-in that its load needs EvMinCurrentX: the EV says so (0x25) in this connection, after a new start by the SE and after LIN sleep, and no more when the product takes it back */
/* REQ: J3068 9.7.5.1 */
static void sc_fixed_load_told_before(void) {
    unsigned long t0;
    bench_start(1000); CHECK(nodes[EV_N]->set_fixed_load(1) == 1, "this layer has no fixed load");
    CHECK(run_to_charging(9000), "no charging within 9 s"); run_ms(1000);
    CHECK(ev_code_since(0x25U, 0) > 0, "Table 15: the EV does not say 0x25, although the product has told it before the plug-in");
    t0 = t_us; nodes[SE_N]->poke_selected_version(0xFF); run_ms(6000);
    CHECK(charging() && ev_code_since(0x25U, t0 + MS(3000)) > 0, "Table 15: the EV does not say 0x25 any more after a new start by the SE");
    (void)to_sleep(); console_send(EV_N, ">EU:82:C#"); t0 = t_us; run_ms(8000);
    CHECK(charging() && ev_code_since(0x25U, t0 + MS(3000)) > 0, "Table 15: the EV does not say 0x25 any more after LIN sleep");
    (void)nodes[EV_N]->set_fixed_load(0); run_ms(500); t0 = t_us; run_ms(2000);
    CHECK(ev_code_since(0x25U, t0) == 0, "the EV still says 0x25 after the product has taken it back");
}

static int danger(int on) { return g_param >= 10UL ? nodes[SE_N]->set_coding(on ? 0xFEU : 32U) : nodes[SE_N]->set_safety_limit(on ? 0U : 255U); }

/* A safety limit of 0 A, such as for a connector that is too hot. The argument: 0 while charging: an ordinary stop, and the pair charges again when it is gone; 1 in a pause at a setting of 0 A, 8 s old: Deny_V
   at once; 2 before the plug-in: the contactor never closes; 3 the pair falls asleep, and the end of the limit wakes the EV; 4 at one of 100 moments around the closing: it never closes after the limit.
   10 more: the same with the 0 A plug coding (480 ohm), which counts as a stop after 1 s; 20: that coding for 0.9 s only: the offer goes to 0 A, and nothing opens;
   21: the same in a pause at a setting of 0 A, 8 s old, in which a stop would begin with Deny_V */
/* REQ: J3068 9.7.5.1, J3068 9.7.3.5 */
static void sc_safety_limit_of_zero(void) {
    unsigned long t0, t_d, t_k, later = g_param >= 10UL ? MS(1000) : 0; unsigned k, after = 0, what = (unsigned)(g_param % 10UL);
    if (g_param >= 20UL) {
        bench_start(200); CHECK(run_to_charging(8000), "no charging within 8 s"); run_ms(2000);
        if (g_param == 21UL) { console_send(SE_N, ">SI:00#"); run_ms(8000); }
        t0 = t_us;
        CHECK(danger(1) == 1, "the coding was refused"); run_ms(900); CHECK(danger(0) == 1, "the coding was refused"); run_ms(g_param == 21UL ? 3000 : 8000);
        CHECK(wire_value_since("SeAvailableCurrentL1", 0, t0) != 0, "the offer did not go to 0 A with the 0 A coding");
        CHECK(!wire_value_since("SeStatusOp", 0, t0) && !when('K', 0, t0) && !when('S', 'B', t0) && both_charge(), "a disturbance of 0.9 s was taken for the 0 A coding");
        return;
    }
    if (what == 4U) {
        for (k = 0; k < 100U; k++) {
            unsigned long t_s2 = 0; unsigned m;
            bench_start(200);
            for (m = 0; m < 8000U && !t_s2; m++) { run_ms(1); t_s2 = when('S', 'C', 0); }
            run_ms(k); t0 = t_us; (void)danger(1); run_ms(500);
            if (when('K', 1, t0 + 1UL)) after++;
        }
        CHECK(after == 0, "the contactor closed after a safety limit of 0 A at %u of 100 moments", after);
        return;
    }
    if (what == 2U) {
        bench_start(1000); CHECK(danger(1) == 1, "the limit was refused"); run_ms(9000);
        CHECK(!when('K', 1, 0), "the contactor closed although the limit is 0 A");
    } else {
        bench_start(200); charge_with_load(30.0, 8.0);
        CHECK(run_to_charging(8000), "no charging within 8 s"); run_ms(5000);
        if (what == 1U) { console_send(SE_N, ">SI:00#"); run_ms(8000); CHECK(both_charge(), "no pause at a setting of 0 A"); }
        t0 = t_us; CHECK(danger(1) == 1, "the limit was refused");
        run_ms(what == 3U ? 30000 : 10000);
        t_d = wire_value_since("SeStatusOp", 0, t0); t_k = when('K', 0, t0);
        INFO("a safety limit of 0 A: Deny_V after %.0f ms, the contactor open after %.0f ms, at %.1f A", DT_MS(t_d, t0), DT_MS(t_k, t0), pl.load_at_contactor_open);
        if (what == 1U) CHECK(t_d && t_d <= t0 + later + MS(500), "Deny_V came only %.0f ms after the limit, although the zeros had been out for 8 s", DT_MS(t_d, t0));
        else CHECK(t_d >= t0 + MS(6000) && t_d <= t0 + later + MS(7000), "9.7.5.1: no ordinary stop: Deny_V after %.0f ms", DT_MS(t_d, t0));
        CHECK(t_k >= t_d && t_k <= t_d + MS(3200) && pl.load_at_contactor_open <= 1.0, "the contactor opened %.0f ms after Deny_V, at %.1f A", DT_MS(t_k, t_d), pl.load_at_contactor_open);
        if (what == 3U) CHECK(asleep_se(), "the pair does not sleep");
    }
    t0 = t_us; if (what == 1U) console_send(SE_N, ">SI:10#");
    CHECK(danger(0) == 1, "the limit was not taken back"); run_ms(8000);
    CHECK(both_charge(), "9.7.5.4: no charging after the end of the limit");
}

/* A product whose pause is shorter than Trampdown (2 s, layer variant): the zeros count for Trampdown all the same, and the EV, a slow one, has no load when Deny_V comes */
/* REQ: J3068 9.7.5.1 */
static void sc_zero_pause_short(void) {
    unsigned long t0, t_z, t_d;
    bench_start(200); charge_with_load(30.0, 8.0);
    CHECK(run_to_charging(8000), "no charging within 8 s"); run_ms(5000);
    console_send(SE_N, ">SI:00#"); t0 = t_us; run_ms(14000);
    t_z = wire_value_since("SeAvailableCurrentL1", 0, t0); t_d = wire_value_since("SeStatusOp", 0, t0);
    INFO("zeros after %.0f ms, Deny_V after %.0f ms, %.1f A when the contactor opened", DT_MS(t_z, t0), DT_MS(t_d, t0), pl.load_at_contactor_open);
    CHECK(t_z && t_d >= t_z + MS(6000) && t_d <= t_z + MS(9500), "9.7.5.1: Deny_V %.0f ms after the first zeros, not after Trampdown", DT_MS(t_d, t_z));
    CHECK(!nodes[SE_N]->hal->contactor[0] && pl.load_at_contactor_open <= 1.0, "the contactor opened at %.1f A", pl.load_at_contactor_open);
}

static unsigned ev_code_since(unsigned code, unsigned long from_us) {
    unsigned long n = vb_frame_count(0), i; unsigned k, c = 0;
    for (i = 0; i < n; i++) { const vb_frame_t *f = vb_frame(0, i); if (f && f->nbytes == 9U && f->id == 12 && frame_start_us(f) >= from_us) for (k = 2; k < 8U; k++) if (f->bytes[k] == code) c++; }
    return c;
}

/* The first list of information codes in a new control sequence holds the codes that are valid then, not the page written last. The argument: 0 the EV has reported a fixed load (0x25), and the next vehicle has none;
   1 the same EV after LIN sleep, in which the fixed load has ended; 2 the SE has said 0x22 and 0x19, and a new setting comes while the pair sleeps */
/* REQ: J3068 9.4.1.2, J3068 9.4.1.3 */
static void sc_first_code_list(void) {
    static const unsigned char A30[4] = { 30, 0, 0, 0 }, A0[4] = { 0, 0, 0, 0 };
    unsigned long t0;
    bench_start(200);
    if (g_param < 2UL) CHECK(nodes[EV_N]->set_fixed_load(1) == 1, "this layer has no fixed load");
    CHECK(run_to_charging(8000), "no charging within 8 s"); run_ms(2000);
    if (g_param == 0UL) {
        CHECK(ev_code_since(0x25U, 0) > 0, "the EV has not said 0x25: this shows nothing");
        unplug(); run_ms(8000); (void)nodes[EV_N]->set_fixed_load(0); run_ms(100); plug_in(0x66); t0 = t_us;
    } else if (g_param == 1UL) {
        (void)to_sleep(); run_ms(1000); (void)nodes[EV_N]->set_fixed_load(0); run_ms(500); console_send(EV_N, ">EU:82:C#"); t0 = t_us;
    } else {
        (void)nodes[EV_N]->present_current(A30); console_send(SE_N, ">SI:00#"); run_ms(24000);
        CHECK(asleep_se() && code_since(0x22U, 0) > 0, "the pair does not sleep, or 0x22 was not said: this shows nothing");
        (void)nodes[EV_N]->present_current(A0); console_send(SE_N, ">SI:10#"); t0 = t_us;
    }
    run_ms(8000);
    CHECK(charging(), "no charging in the new control sequence");
    if (g_param < 2UL) CHECK(ev_code_since(0x25U, t0) == 0, "9.4.1.3: the EV still says 0x25 in %u places of the new control sequence", ev_code_since(0x25U, t0));
    else CHECK(code_since(0x22U, t0) == 0 && code_since(0x19U, t0) == 0, "9.4.1.2: the SE still says 0x22 or 0x19 in the new control sequence");
}

/* An internal fault, reported by the product (lincp_report_fault). The argument: 0 at the SE while charging, 1 at the EV while charging; 2, 3 the same before the first header is answered; 4, 5 in Init; 6, 7 after a
   restart by the SE, when the EV has just chosen its version and the SE has not completed the selection: both are still in Ver.
   The supply is interrupted first, Deny_V included; then the status of the task in progress is Error for as long as the fault lasts, S2 and the contactor stay open, and the pair charges again when
   the fault is gone (10.8.1.1, 10.8.1.2, 10.8.2.1, 10.8.2.2) */
/* REQ: J3068 10.8.1.1, J3068 10.8.1.2, J3068 10.8.2.1, J3068 10.8.2.2 */
static void sc_internal_fault(void) {
    static const char *const SE_S[3] = { "SeStatusVer", "SeStatusInit", "SeStatusOp" }, *const EV_S[3] = { "EvStatusVer", "EvStatusInit", "EvStatusOp" };
    unsigned who = (g_param & 1UL) ? EV_N : SE_N, phase = (unsigned)(g_param >> 1), task = phase == 0U ? 2U : (phase == 2U ? 1U : 0U), closed_ms = 0, k;
    const char *const *S = who == EV_N ? EV_S : SE_S;
    unsigned long t0, t_err, t_open, t_deny;
    int now[4];
    bench_start(200);
    if (phase == 0U) { CHECK(run_to_charging(8000), "no charging within 8 s"); run_ms(1000); }
    else if (phase == 1U) { while (!pl.ev_present) step(); run_ms(10); }   /* the EV has just started */
    else if (phase == 3U) { CHECK(run_to_charging(8000), "no charging within 8 s"); run_ms(1000); nodes[SE_N]->poke_selected_version(0xFF); for (k = 0, now[0] = 0; k < 300000U && !(now[0] == 1 && now[1] == 0); k++) { step(); nodes[EV_N]->own_status(now); } CHECK(nodes[SE_N]->schedule_picker(0) == 3, "the SE is not in Ver any more: this shows nothing"); }
    else { for (k = 0; k < 300000U && nodes[SE_N]->schedule_picker(0) != 5; k++) step(); run_ms(40); }   /* the EV has read a header of schedule Init */
    t0 = t_us;
    CHECK(nodes[who]->report_fault(1) == 1, "the call was refused");
    run_ms(8000);
    t_err = wire_value_since(S[task], 2, t0);
    t_open = phase == 0U ? (who == EV_N ? when('S', 'B', t0) : when('K', 0, t0)) : t0;
    t_deny = wire_value_since(S[2], 0, t0);
    INFO("a fault at the %s: open after %.0f ms, Deny_V after %.0f ms, %s = Error after %.0f ms", who == EV_N ? "EV" : "SE", DT_MS(t_open, t0), DT_MS(t_deny, t0), S[task], DT_MS(t_err, t0));
    CHECK(t_err != 0 && t_err <= t0 + MS(4000), "10.8.1.1, 10.8.2.1: no %s = Error within 4 s of an internal fault", S[task]);
    if (phase == 0U && who == SE_N) CHECK(when('S', 'B', t0) && t_err >= when('S', 'B', t0), "10.8.2.2, 9.7.5.2: SeStatusOp = Error went out before the EV had opened S2 on Deny_V");
    if (phase == 0U) CHECK(t_open && t_deny && t_err > t_deny && t_err > t_open, "10.8.1.2, 10.8.2.2: the supply was not interrupted, with Deny_V, before the Error");
    for (k = 0; k < 6000U; k++) { run_ms(1); if (nodes[SE_N]->hal->contactor[0] || nodes[EV_N]->hal->ev_state[0] == 'C') closed_ms++; }
    CHECK(closed_ms == 0, "S2 or the contactor was closed for %u ms while the fault lasted", closed_ms);
    nodes[who]->own_status(now);
    CHECK(now[0] == 2 || now[1] == 2 || now[2] == 2 || said(who, "LIN sleep"), "the Error is gone although the fault is not, and the node does not sleep (%d %d %d)", now[0], now[1], now[2]);
    CHECK(nodes[who]->report_fault(0) == 1, "the call was refused");
    run_ms(14000);
    CHECK(both_charge(), "no charging within 14 s of the end of the fault");
}

/* REQ: J3068 10.5.1.1 */
static void sc_se_power_outage(void) {
    unsigned long t0, t_open, t_back;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    t0 = t_us;
    pl.cp_short = 1;               /* the SE's control power is gone: the pilot reads 0 V and nothing sends LIN headers */
    vb_set_mute(0, 1);
    run_ms(4000);
    t_open = when('S', 'B', t0);
    INFO("the EV opened S2 %.1f ms after the SE's control power went", DT_MS(t_open, t0));
    CHECK(t_open != 0, "the EV did not open S2 while the pilot read 0 V and no header came");
    pl.cp_short = 0;               /* the control power returns: the pilot is back, the SE sends headers again (its own state was kept: the bench cannot reset it) */
    vb_set_mute(0, 0);
    t_back = t_us;
    run_ms(15000);
    INFO("EV state after the power returned: %c; contactor %d", nodes[EV_N]->hal->ev_state[0], nodes[SE_N]->hal->contactor[0]);
    CHECK(when('K', 1, t_back) != 0 && nodes[SE_N]->hal->contactor[0] && nodes[EV_N]->hal->ev_state[0] == 'C', "charging did not resume within 15 s after the SE's control power returned (EV %c, contactor %d)",
          nodes[EV_N]->hal->ev_state[0], nodes[SE_N]->hal->contactor[0]);
}

/* the LIN driver's own counters after a clean session (the real driver build only: the bus model's driver keeps none) */
#ifdef PAIR_REAL_DRIVER
static unsigned hex_field(const char *line, const char *key, int *found) {
    const char *p = strstr(line, key);
    if (!p) { *found = 0; return 0; }
    *found = 1;
    return (unsigned)strtoul(p + strlen(key), NULL, 16);
}
#endif

static void sc_driver_counters(void) {
#ifdef PAIR_REAL_DRIVER
    static const char *const clean[] = { "fe=", "ovr=", "nf=", "cs=", "rb=", "be=", "hd=", "sh=", "mg=", "ls=" };
    unsigned n, k;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(10000);
    for (n = 0; n < 2; n++) {
        const char *c;
        hal_host_t *h = nodes[n]->hal;
        int f;
        char *line;
        h->console_len = 0; h->console[0] = '\0';
        console_send(n, ">D:A#");
        run_ms(200);
        c = h->console;
        line = strstr(h->console, ">D:A ");
        CHECK(line != NULL, "%s: no counters on the console: \"%s\"", nodes[n]->name, c);
        if (!line) continue;
        INFO("%s driver: %.*s", nodes[n]->name, (int)strcspn(line, "\r\n"), line);
        for (k = 0; k < sizeof clean / sizeof clean[0]; k++) {
            unsigned v = hex_field(line, clean[k], &f);
            CHECK(f, "%s: counter %s not printed", nodes[n]->name, clean[k]);
            CHECK(!f || v == 0, "%s: %s%u after a clean session", nodes[n]->name, clean[k], v);
        }
        CHECK(hex_field(line, "brk=", &f) > 100U, "%s: too few breaks counted", nodes[n]->name);
        CHECK(hex_field(line, "tick=", &f) > 10000U, "%s: the driver's tick counter did not run (%u)", nodes[n]->name, hex_field(line, "tick=", &f));
    }
#else
    bench_start(200);
    INFO("the bus model's driver keeps no counters: nothing to check");
#endif
}

/* Every command in the command table of docs/CONSOLE.md (the section before "Commands of a port") is sent to the node(s) of its role, with example values for
   its fields, and no reply may say ">E:01#" (unknown command) or ">E:02#" (malformed): the document and the console's parser cannot drift apart. Channel-B
   forms are left out (a one-channel build), and so are a port's own commands (the XET256 loader command would restart the part). */
static void sc_console_commands(void) {
    FILE *fh = fopen("docs/CONSOLE.md", "r");
    char line[512];
    unsigned sent = 0, in_table = 0;
    CHECK(fh != NULL, "docs/CONSOLE.md not found (the bench runs from the workspace root)");
    if (!fh) return;
    bench_start(200);
    run_ms(500);
    while (fgets(line, sizeof line, fh)) {
        char *col2, *p;
        unsigned to_se, to_ev;
        if (strncmp(line, "## Command format", 17) == 0) { in_table = 1; continue; }
        if (strncmp(line, "## ", 3) == 0 && in_table) break;
        if (!in_table || strncmp(line, "| `>", 4) != 0) continue;
        col2 = strchr(line + 1, '|');
        if (!col2) continue;
        *col2++ = '\0';
        to_se = strstr(col2, "both") != NULL || strstr(col2, " SE ") != NULL;
        to_ev = strstr(col2, "both") != NULL || strstr(col2, " EV ") != NULL;
        CHECK(to_se || to_ev, "no role in the table row of %s", line);
        for (p = strchr(line, '`'); p; p = strchr(p, '`')) {
            char cmd[64], out[64];
            const char *q, *val, *start = p + 1;
            size_t len, o = 0;
            unsigned n;
            q = strchr(start, '`');
            if (!q) break;
            len = (size_t)(q - start);
            p = (char *)q + 1;
            if (len == 0 || len >= sizeof cmd || *start != '>') continue;
            memcpy(cmd, start, len); cmd[len] = '\0';
            if (strstr(cmd, ":B#")) continue;   /* channel B: a two-channel build only */
            val = strncmp(cmd, ">EU:", 4) == 0 ? "82" : strncmp(cmd, ">SI:", 4) == 0 ? "20" : strncmp(cmd, ">IC:", 4) == 0 ? "15" : "01";
            for (q = cmd; *q && o + 12 < sizeof out; ) {
                if (strncmp(q, "h1:h2:h3:h4", 11) == 0) { memcpy(out + o, "20:20:20:20", 11); o += 11; q += 11; }
                else if (q[0] == 'h' && q[1] == 'h') { memcpy(out + o, val, 2); o += 2; q += 2; }
                else out[o++] = *q++;
            }
            out[o] = '\0';
            for (n = 0; n < 2; n++) {
                hal_host_t *h = nodes[n]->hal;
                if (!(n == SE_N ? to_se : to_ev)) continue;
                h->console_len = 0; h->console[0] = '\0';
                console_send(n, out);
                run_ms(30);
                sent++;
                CHECK(strstr(h->console, ">E:01#") == NULL && strstr(h->console, ">E:02#") == NULL, "%s: the documented command %s (sent as %s) was refused: \"%.*s\"",
                      nodes[n]->name, cmd, out, (int)strcspn(h->console, "\r\n"), h->console);
                if (strncmp(out, ">E:", 3) == 0) CHECK(strstr(h->console, "Error:01") != NULL, "%s: %s did not answer Error:01", nodes[n]->name, out);
                if (strcmp(out, ">D:A#") == 0) CHECK(strstr(h->console, ">D:A ") != NULL || strstr(h->console, ">D:N#") != NULL, "%s: %s printed no counters", nodes[n]->name, out);
            }
        }
    }
    fclose(fh);
    CHECK(sent >= 15, "only %u documented commands found and sent: the table in docs/CONSOLE.md was not read", sent);
    INFO("%u documented commands sent", sent);
}

/* How long may the application's periodic pass (lincp_tick() in the RTI interrupt) hold the interrupts off before the LIN driver loses bytes? The pass is given a length (argument, us:
   each node's tick keeps the CPU busy that long, on its register model) and the whole session runs; what the engine counted is reported. Real-driver build only. This is the
   BUDGET the real pass must stay within, not its length: the bench has no HC12 cycles. Arguments after the length: which nodes (1 SE, 2 EV, 3 both), the EV's tick phase in us, and 1 to run
   the tick's work at the END of the hold-off instead of at its start. */
static void sc_rti_pass_budget(void) {
#ifdef PAIR_REAL_DRIVER
    unsigned n;
    int f;
    unsigned ovr[2] = {0, 0}, mg[2] = {0, 0}, ls[2] = {0, 0}, bad[2] = {0, 0}, failed;
    g_pass_us = (unsigned)g_param;
    bench_start(200);
    run_ms(9000);
    /* Since the SE holds a Ver Error for 2 s and then restarts (project decision, 2026-12-21), a pass that breaks the first control sequence can still charge
       in a later one; the budget is what lets the FIRST sequence through, so a sequence that failed (an SE Error status on the wire) is counted */
    failed = (wire_signal_time("SeStatusVer", 2, 0) != 0) + (wire_signal_time("SeStatusInit", 2, 0) != 0);
    for (n = 0; n < 2; n++) {
        hal_host_t *h = nodes[n]->hal;
        const char *line;
        h->console_len = 0; h->console[0] = '\0';
        console_send(n, ">D:A#");
        g_pass_us = 0;   /* the reading itself is not part of the test */
        run_ms(200);
        line = strstr(h->console, ">D:A ");
        CHECK(line != NULL, "%s: no counters", nodes[n]->name);
        if (!line) continue;
        ovr[n] = hex_field(line, "ovr=", &f);
        mg[n] = hex_field(line, "mg=", &f);
        ls[n] = hex_field(line, "ls=", &f);
        bad[n] = hex_field(line, "fe=", &f) + hex_field(line, "cs=", &f) + hex_field(line, "rb=", &f) + hex_field(line, "hd=", &f) + hex_field(line, "sh=", &f);
        g_pass_us = (unsigned)g_param;
    }
    INFO("pass %lu us: SE overruns %u merged ticks %u lost %u other errors %u | EV overruns %u merged %u lost %u other errors %u | contactor %d EV state %c failed sequences %u", g_param,
         ovr[0], mg[0], ls[0], bad[0], ovr[1], mg[1], ls[1], bad[1], nodes[SE_N]->hal->contactor[0], nodes[EV_N]->hal->ev_state[0], failed);
    if (g_param <= 400UL) {
        CHECK(ovr[0] + ovr[1] + mg[0] + mg[1] + ls[0] + ls[1] + bad[0] + bad[1] == 0, "a pass of %lu us (less than a byte time, 521 us) disturbed the driver", g_param);
        CHECK(nodes[SE_N]->hal->contactor[0] && nodes[EV_N]->hal->ev_state[0] == 'C' && failed == 0, "a pass of %lu us stopped the session (failed sequences %u)", g_param, failed);
    }
#else
    bench_start(200);
    INFO("needs the real driver build");
#endif
}

/* REQ: J3068 9.4.1.3 */
static void sc_replug(void) {
    unsigned long t0, t1, n, i, first_header = 0, unanswered = 0;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    t0 = t_us;
    unplug();                       /* the connector comes out: the pilot reads +12 V at the SE, and 0 V at the EV */
    run_ms(3000);
    t1 = t_us;
    plug_in(0x66);                  /* and goes in again: CP changes from 12 to 9 */
    run_ms(12000);
    n = vb_frame_count(0);
    for (i = 0; i < n && !first_header; i++) { const vb_frame_t *f = vb_frame(0, i); if (frame_start_us(f) >= t1) first_header = frame_start_us(f); }
    CHECK(first_header != 0, "the SE sent no header after the connector went in again");
    {   /* J3068 9.4.1.2: the SE begins schedule Ver on a change from CP level 12 to 9 (or in a situation of Section 10, all of which belong to a running
           control sequence). With CP at 12 V the sequence is over, so no TnoLIN restart is due (until 2026-12-20 the Op timeout, left running, restarted Ver
           about 2 s after CP level 12 appeared). Headers in state A are reported, not judged: no clause forbids them. */
        unsigned long t_hdr = 0, t_rs = when('P', 2, t0 + 100000UL);
        for (i = 0; i < n && !t_hdr; i++) { const vb_frame_t *f = vb_frame(0, i); if (frame_start_us(f) > t0 + 100000UL && frame_start_us(f) < t1) t_hdr = frame_start_us(f); }
        if (t_hdr) INFO("headers on the bus again %.1f ms after CP level 12 appeared, with CP still at 12 V", (t_hdr - t0) / 1e3);
        CHECK(t_rs == 0 || t_rs >= t1, "the SE restarted schedule Ver %.1f ms after CP level 12 appeared, with CP still at 12 V (9.4.1.2: Ver begins on CP 12 to 9)", (t_rs - t0) / 1e3);
    }
    for (i = 0; i < n; i++) {   /* the EV answers its frames within TEVstart of the restart */
        const vb_frame_t *f = vb_frame(0, i);
        if (first_header && publisher_of(f->id) == 'E' && frame_start_us(f) >= first_header + 1000000UL && !f->nbytes) unanswered++;
    }
    CHECK(unanswered == 0, "%lu EV frames were not answered more than 1 s after the restart began (TEVstart)", unanswered);
    CHECK(when('K', 1, t1) != 0 && nodes[SE_N]->hal->contactor[0] && nodes[EV_N]->hal->ev_state[0] == 'C', "charging did not resume within 12 s after the connector went in again");
    (void)t0;
}

/* ---- bus faults at random --------------------------------------------------------------------------------------------------------------- */

static unsigned long rng_state;
static unsigned rng(void) { rng_state = rng_state * 6364136223846793005ULL + 1442695040888963407ULL; return (unsigned)(rng_state >> 33); }

/* What the layer and the engine do under every kind of damage the bus model can put on a frame (a flipped bit in any byte, a byte that never arrives, a framing error, a
   receive overrun, a missing break), at random, to one node or both, for 20 s from the start of a session, and 15 s without: the sanitizers stay quiet, the nodes do not hang, and
   once the damage stops the session establishes again. The argument is the seed. */
static void sc_bus_fuzz(void) {
    unsigned long t_stop, hits = 0;
    unsigned long last_hits[32];
    int slot, j;
    memset(last_hits, 0, sizeof last_hits);
    rng_state = g_param * 2654435761UL + 12345UL;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    t_stop = t_us + MS(20000);
    while (t_us < t_stop) {
        vb_fault_t f;
        static const unsigned kinds[] = { VB_FAULT_NONE, VB_FAULT_NONE, VB_FAULT_DROP, VB_FAULT_FRAMING, VB_FAULT_OVERRUN };
        memset(&f, 0, sizeof f);
        f.bus = 0; f.frame_no = -1; f.id = (rng() % 2U == 0U) ? -1 : (int)(rng() % 26U);
        f.byte_index = (int)(rng() % 12U) - 1;     /* -1: the break, 0: sync, 1: PID, 2..9: data, 10: checksum, 11: beyond */
        f.xor_mask = (l_u8)(1U << (rng() % 8U)); f.and_mask = 0xFF;
        f.drop = (int)kinds[rng() % 5U];
        f.listeners = (rng() % 3U == 0U) ? 0xFFFFFFFFU : (1U << (rng() % 2U));
        f.remaining = 1;
        slot = vb_add_fault(&f);
        if (slot < 0) { for (j = 0; j < 32; j++) { unsigned long h = vb_fault_hits(j); if (h > last_hits[j]) hits += h - last_hits[j]; } memset(last_hits, 0, sizeof last_hits); vb_clear_faults(); }
        run_ms(20 + rng() % 60U);
        for (j = 0; j < 32; j++) { unsigned long h = vb_fault_hits(j); if (h > last_hits[j]) { hits += h - last_hits[j]; last_hits[j] = h; } else last_hits[j] = h; }
    }
    vb_clear_faults();
    run_ms(15000);
    INFO("seed %lu: faults hit %lu times in 20 s; after 15 s without: contactor %d, EV state %c, SE picker %u", g_param, hits, nodes[SE_N]->hal->contactor[0], nodes[EV_N]->hal->ev_state[0],
         nodes[SE_N]->schedule_picker(0));
    CHECK(nodes[SE_N]->hal->contactor[0] && nodes[EV_N]->hal->ev_state[0] == 'C' && nodes[SE_N]->schedule_picker(0) == PICKER_RUN_OP,
          "seed %lu: 15 s after the damage stopped the session is not charging again (contactor %d, EV %c, picker %u)", g_param, nodes[SE_N]->hal->contactor[0],
          nodes[EV_N]->hal->ev_state[0], nodes[SE_N]->schedule_picker(0));
    CHECK(nodes[SE_N]->hal->irq_depth == 0 && nodes[EV_N]->hal->irq_depth == 0, "interrupt mask not balanced after the run (SE %u, EV %u)", nodes[SE_N]->hal->irq_depth, nodes[EV_N]->hal->irq_depth);
}

/* REQ: J3068 8.3.19.1, J3068 8.3.33.1, J3068 9.5.1.4, J3068 8.3.1.1, J3068 9.5.2.3, J3068 9.5.3.2 */
static void sc_signal_values(void) {
    unsigned long n, i;
    unsigned se_has[256], ev_has[256], k, bad_awake = 0, awake_frames = 0, bad_sel = 0, sel_frames = 0;
    unsigned long t_ev_complete = 0, t_se_complete = 0, t_ev_selected = 0;
    unsigned ev_sel = 0xFFU;
    static const char *const se_names[] = { "SeSupportedVersion1", "SeSupportedVersion2", "SeSupportedVersion3", "SeSupportedVersion4", "SeSupportedVersion5" };
    static const char *const ev_names[] = { "EvSupportedVersion1", "EvSupportedVersion2", "EvSupportedVersion3", "EvSupportedVersion4", "EvSupportedVersion5" };
    unsigned se_valid = 0, ev_valid = 0;
    memset(se_has, 0, sizeof se_has); memset(ev_has, 0, sizeof ev_has);
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(3000);
    n = vb_frame_count(0);
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        unsigned v;
        if (!f->nbytes) continue;
        if (f->id == 0) for (k = 0; k < 5; k++) { v = sig(f, se_names[k]); se_has[v & 0xFFU] = 1; }
        if (f->id == 1) for (k = 0; k < 5; k++) { v = sig(f, ev_names[k]); ev_has[v & 0xFFU] = 1; }
        if (f->id == 1 || f->id == 3) { awake_frames++; if (sig(f, "EvAwake") != 1U) bad_awake++; }
        if (f->id == 1 || f->id == 3) {
            if (sig(f, "EvSelectedVersion") != 0xFFU && !t_ev_selected) { t_ev_selected = frame_start_us(f); ev_sel = sig(f, "EvSelectedVersion"); }
            if (sig(f, "EvStatusVer") == 1U && !t_ev_complete) t_ev_complete = frame_start_us(f);
        }
        if (f->id == 0 || f->id == 2) {
            if (sig(f, "SeStatusVer") == 1U && !t_se_complete) t_se_complete = frame_start_us(f);
            if (t_se_complete) { sel_frames++; if (sig(f, "SeSelectedVersion") != ev_sel) bad_sel++; }
        }
    }
    for (k = 0; k < 256; k++) { if (se_has[k] && k != 0xFFU && k != 0U) se_valid++; if (ev_has[k] && k != 0xFFU && k != 0U) ev_valid++; }
    CHECK(se_valid >= 1U, "the SE's version list has no valid non-zero entry (8.3.33.1)");
    CHECK(ev_valid >= 1U, "the EV's version list has no valid non-zero entry (8.3.19.1)");
    CHECK(se_has[2] && ev_has[2], "Protocol Version 2 is not in both lists (SE %u, EV %u): the SE and the EV shall support it (9.5.1.4)", se_has[2], ev_has[2]);
    CHECK(awake_frames > 20U && bad_awake == 0U, "%u of %u EV status frames did not carry EvAwake = 1 although the EV never asked to sleep (8.3.1.1)", bad_awake, awake_frames);
    CHECK(t_ev_complete != 0 && t_se_complete != 0 && t_se_complete >= t_ev_complete, "the SE's SeStatusVer = Complete (%.3f s) does not follow the EV's (%.3f s): 9.5.2.3 has the SE act when it reads EvStatusVer = Complete", t_se_complete / 1e6, t_ev_complete / 1e6);
    CHECK(t_ev_selected != 0 && t_ev_selected >= t_ev_complete, "the EV wrote EvSelectedVersion (%.3f s) before EvStatusVer = Complete (%.3f s): 9.5.3.2 has the EV write the selection and Complete together", t_ev_selected / 1e6, t_ev_complete / 1e6);
    CHECK(sel_frames > 20U && bad_sel == 0U, "after SeStatusVer = Complete, %u of %u SE frames did not carry the version the EV selected (%02X) in SeSelectedVersion (9.5.2.3)", bad_sel, sel_frames, ev_sel);
    INFO("version lists: SE has %u valid entries, EV %u; EV selected %02X at %.3f s and wrote Complete at %.3f s, SE wrote Complete at %.3f s", se_valid, ev_valid, ev_sel, t_ev_selected / 1e6, t_ev_complete / 1e6, t_se_complete / 1e6);
}

/* REQ: J3068 9.6.2.3, J3068 9.6.3.1 */
static void sc_init_handshake(void) {
    unsigned long t_se_ok, t_ev_ok, t_volt = 0, i, n;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(1000);
    t_se_ok = wire_signal_time("SeStatusInit", 1, 0);
    t_ev_ok = wire_signal_time("EvStatusInit", 1, 0);
    n = vb_frame_count(0);
    for (i = 0; i < n && !t_volt; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (f->id == 5 && f->nbytes && (sig(f, "SeNomVoltageL1N") != 0xFFFFU || sig(f, "SeNomVoltageLL") != 0xFFFFU)) t_volt = frame_start_us(f);
    }
    INFO("SeNomVoltages with a valid voltage at %.3f s; EvStatusInit Complete at %.3f s; SeStatusInit Complete at %.3f s", t_volt / 1e6, t_ev_ok / 1e6, t_se_ok / 1e6);
    CHECK(t_se_ok && t_ev_ok && t_volt, "a step of the initialisation handshake never happened");
    CHECK(!t_ev_ok || !t_volt || t_ev_ok >= t_volt, "the EV wrote EvStatusInit = Complete (%.3f s) before the SE's nominal voltage was on the wire (%.3f s) (9.6.3.1)", t_ev_ok / 1e6, t_volt / 1e6);
    CHECK(!t_se_ok || !t_ev_ok || t_se_ok >= t_ev_ok, "the SE wrote SeStatusInit = Complete (%.3f s) before the EV's EvStatusInit = Complete (%.3f s) (9.6.2.3)", t_se_ok / 1e6, t_ev_ok / 1e6);
}

/* REQ: J3068 9.7.1.3, J3068/1 5.3, J3068/2 6.3 */
static void sc_op_frames_by_version(void) {
    /* the frames of the Op schedule follow the version the EV chose: J3068 Table 13 for 2; with 3 the ID frames (15, 16) are added (J3068/1 5.3); with 252 the ID frames, the
       certification frames and the control frames (J3068/2 6.3) */
    unsigned long n, i, t_op;
    unsigned seen[64], version = 0, k, extra = 0;
    static const unsigned base[] = { 2, 3, 4, 11, 12 };
    memset(seen, 0, sizeof seen);
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    run_ms(4000);
    t_op = when('P', 7, 0) + 500000UL;
    n = vb_frame_count(0);
    for (i = 0; i < n; i++) {
        const vb_frame_t *f = vb_frame(0, i);
        if (f->nbytes && f->id == 3 && sig(f, "EvStatusVer") == 1U) version = sig(f, "EvSelectedVersion");
        if (frame_start_us(f) >= t_op && f->id < 64) seen[f->id]++;
    }
    INFO("the EV selected version %u", version);
    for (k = 0; k < 64; k++) if (seen[k]) {
        unsigned allowed = 0, j;
        for (j = 0; j < sizeof base / sizeof base[0]; j++) if (base[j] == k) allowed = 1;
        if (version == 3U && (k == 15U || k == 16U)) allowed = 1;
        if (version == 252U && (k == 15U || k == 16U || (k >= 21U && k <= 25U))) allowed = 1;
        if (!allowed) { extra++; INFO("frame %u is on the wire in Op with Protocol Version %u", k, version); }
    }
    for (k = 0; k < sizeof base / sizeof base[0]; k++) CHECK(seen[base[k]] > 0, "frame %u of Table 13's Op schedule never came", base[k]);
    CHECK(version == 2U || version == 3U || version == 252U, "the EV selected version %u", version);
    if (g_param) CHECK(version == (unsigned)g_param, "the EV selected version %u, expected %u", version, (unsigned)g_param);
    CHECK(extra == 0, "%u frames outside the Op schedule of Protocol Version %u were on the wire", extra, version);
    if (version == 3U) CHECK(seen[15] > 0 && seen[16] > 0, "version 3 selected and the ID frames did not come");
    if (version == 252U) CHECK(seen[15] > 0 && seen[16] > 0 && seen[21] > 0 && seen[22] > 0 && seen[23] > 0 && seen[24] > 0 && seen[25] > 0, "version 252 selected and one of the frames 15, 16, 21 to 25 did not come");
}

/* REQ: J3068 8.3.3.1, J3068 8.3.23.2, J3068 8.3.2, J3068 8.3.22, J3068 8.3.7.1, J3068 8.3.7.2, J3068 8.3.8.1, J3068 8.3.8.2, J3068 8.3.10.2, J3068 8.3.11.2, J3068 8.3.28.1 */
static void sc_init_values_are_valid(void) {
    /* the values the two nodes put in the Init frames are values the signal tables define (frequency bits, connection type numbers, voltages in range) */
    const vb_frame_t *f5, *f6, *f7, *f8;
    unsigned v;
    bench_start(200);
    CHECK(run_to_charging(8000), "no charging within 8 s");
    f5 = first_frame(5, 0, 1); f6 = first_frame(6, 0, 1); f7 = first_frame(7, 0, 1); f8 = first_frame(8, 0, 1);
    CHECK(f5 && f6 && f7 && f8, "an Init frame never came");
    if (!(f5 && f6 && f7 && f8)) return;
    v = sig(f5, "SeFrequency");
    CHECK(v == 1U || v == 2U || v == 4U || v == 0xFFU, "SeFrequency %02X is not a value of 8.3.23 (01 50 Hz, 02 60 Hz, 04 400 Hz, FF)", v);
    v = sig(f7, "EvFrequencies");
    CHECK(v != 0U && (v == 0xFFU || (v & ~7U) == 0U), "EvFrequencies %02X has a bit that 8.3.3 does not define (01, 02, 04 or their sum, FF)", v);
    v = sig(f6, "SeConnectionType");
    CHECK(v <= 6U || v == 0xFEU || v == 0xFFU, "SeConnectionType %u is not a value of 8.3.22", v);
    v = sig(f8, "EvConnectionType");
    CHECK(v <= 6U || v == 0xFEU || v == 0xFFU, "EvConnectionType %u is not a value of 8.3.2", v);
    {
        unsigned ln = sig(f5, "SeNomVoltageL1N"), ll = sig(f5, "SeNomVoltageLL"), emax = sig(f7, "EvMaxVoltageL1N"), emaxll = sig(f7, "EvMaxVoltageLL"), emin = sig(f8, "EvMinVoltageL1N"), eminll = sig(f8, "EvMinVoltageLL");
        CHECK((ln == 0xFFFFU || ln <= 10000U) && (ll == 0xFFFFU || ll <= 10000U), "an SE nominal voltage (%u, %u) is above 1000.0 V and not Not Available", ln, ll);
        CHECK((emax == 0xFFFFU || emax <= 10000U) && (emaxll == 0xFFFFU || emaxll <= 10000U), "an EV maximum voltage (%u, %u) is above 1000.0 V and not Not Available", emax, emaxll);
        CHECK((emin == 0xFFFFU || emin <= 10000U) && (eminll == 0xFFFFU || eminll <= 10000U), "an EV minimum voltage (%u, %u) is above 1000.0 V and not Not Available", emin, eminll);
        INFO("the SE states %.1f V line-neutral, %.1f V line-line, frequency code %u, connection type %u; the EV accepts %.1f..%.1f V and %.1f..%.1f V, frequencies %02X, connection type %u",
             ln / 10.0, ll / 10.0, sig(f5, "SeFrequency"), sig(f6, "SeConnectionType"), emin / 10.0, emax / 10.0, eminll / 10.0, emaxll / 10.0, sig(f7, "EvFrequencies"), sig(f8, "EvConnectionType"));
        {   /* where a voltage does not apply the signal says Not Available, in the pair of signals (maximum and minimum) of the EV and in the SE's line-line voltage when it supplies one contact only */
            unsigned se_l2 = sig(f6, "SeMaxCurrentL2"), se_l3 = sig(f6, "SeMaxCurrentL3");
            const vb_frame_t *f9 = first_frame(9, 0, 1);   /* a contact the EV does not wire is one whose EvMaxCurrent is Not Available (8.3.6.3) */
            unsigned ev_n, ev_l23;
            CHECK(f9 != NULL, "the frame with the EV's maximum currents never came");
            if (!f9) return;
            ev_n = sig(f9, "EvMaxCurrentN") != 0xFFU;
            ev_l23 = sig(f9, "EvMaxCurrentL2") != 0xFFU || sig(f9, "EvMaxCurrentL3") != 0xFFU;
            if (ev_n) CHECK(emax != 0xFFFFU && emax != 0U, "8.3.7.1: the EV wires contact 4 (EvMaxCurrentN is a value) but EvMaxVoltageL1N = %u", emax);
            if (ev_l23) CHECK(emaxll != 0xFFFFU && emaxll != 0U, "8.3.8.1: the EV wires contact 2 or 3 (EvMaxCurrentL2 or L3 is a value) but EvMaxVoltageLL = %u", emaxll);
            CHECK((emax == 0xFFFFU) == (emin == 0xFFFFU), "8.3.7.2 and 8.3.10.2: EvMaxVoltageL1N (%u) and EvMinVoltageL1N (%u) are not both Not Available or both a value (contact 4 wired or not)", emax, emin);
            CHECK((emaxll == 0xFFFFU) == (eminll == 0xFFFFU), "8.3.8.2 and 8.3.11.2: EvMaxVoltageLL (%u) and EvMinVoltageLL (%u) are not both Not Available or both a value (contacts 2 and 3 wired or not)", emaxll, eminll);
            CHECK(emax != 0U && emin != 0U && emaxll != 0U && eminll != 0U, "8.3.7 to 8.3.11: an EV voltage limit is zero (a valid value is non-zero, a limit that does not apply is Not Available)");
            if (se_l2 == 0U && se_l3 == 0U) CHECK(ll == 0xFFFFU, "8.3.28.1: the SE supplies contact 1 only (SeMaxCurrentL2 and L3 are 0) but SeNomVoltageLL = %u, not Not Available", ll);
        }
    }
}

static void sc_bringup(void) {
    unsigned s;
    bench_start(0);
    for (s = 0; s < 20; s++) {
        run_ms(500);
        printf("t=%5.1f s  SE pilot mode %d duty %u contactor %d picker %u | EV state %c | frames %lu\n", t_us / 1e6, (int)nodes[SE_N]->hal->pilot_mode[0],
               nodes[SE_N]->hal->pilot_duty[0], nodes[SE_N]->hal->contactor[0], nodes[SE_N]->schedule_picker(0), nodes[EV_N]->hal->ev_state[0], vb_frame_count(0));
    }
    dump_changes();
    print_console("SE", nodes[SE_N]->hal);
    print_console("EV", nodes[EV_N]->hal);
}

typedef struct { const char *name; void (*fn)(void); } scenario_t;
static const scenario_t SCENARIOS[] = {
    { "session", sc_session }, { "se_starts_ver_in_time", sc_se_starts_ver_in_time }, { "ev_ready_in_time", sc_ev_ready_in_time },
    { "wire_is_valid", sc_wire_is_valid }, { "publishers", sc_publishers }, { "ev_never_sends_headers", sc_ev_never_sends_headers },
    { "status_signals", sc_status_signals }, { "schedule_frames", sc_schedule_frames },
    { "ev_no_headers_s2_closed", sc_ev_no_headers_s2_closed }, { "se_no_responses_contactor_closed", sc_se_no_responses_contactor_closed },
    { "se_no_responses_contactor_open", sc_se_no_responses_contactor_open }, { "se_silent_ev_from_plug_in", sc_se_silent_ev_from_plug_in }, { "ev_no_headers_s2_open", sc_ev_no_headers_s2_open },
    { "cp_level_12_while_charging", sc_cp_level_12_while_charging }, { "cp_level_0_while_charging", sc_cp_level_0_while_charging },
    { "identity_arrives", sc_identity_arrives }, { "checksum_faults", sc_checksum_faults }, { "ver_outcome", sc_ver_outcome }, { "init_outcome", sc_init_outcome },
    { "se_restarts_on_ev_not_available", sc_se_restarts_on_ev_not_available }, { "se_init_restart_storm", sc_se_init_restart_storm }, { "ev_restarts_on_se_not_available", sc_ev_restarts_on_se_not_available },
    { "schedule_repetition", sc_schedule_repetition }, { "sleep_ev_wakes", sc_sleep_ev_wakes }, { "sleep_se_own_reason", sc_sleep_se_own_reason }, { "sleep_s2_toggle", sc_sleep_s2_toggle },
    { "sleep_power_loss", sc_sleep_power_loss }, { "sleep_stuck_request", sc_sleep_stuck_request }, { "sleep_vehicle_silent", sc_sleep_vehicle_silent }, { "sleep_on_pwm", sc_sleep_on_pwm },
    { "sleep_battery_full", sc_sleep_battery_full }, { "sleep_user_unlocks", sc_sleep_user_unlocks }, { "lock_session", sc_lock_session }, { "lock_wanted_while_it_opens", sc_lock_wanted_while_it_opens }, { "lock_jammed", sc_lock_jammed }, { "lock_opened_by_hand", sc_lock_opened_by_hand }, { "stop_button", sc_stop_button }, { "sleep_random", sc_sleep_random }, { "sleep_se_wakes", sc_sleep_se_wakes }, { "sleep_command_lost", sc_sleep_command_lost }, { "sleep_without_consent", sc_sleep_without_consent },
    { "sleep_never_let", sc_sleep_never_let }, { "sleep_unasked", sc_sleep_unasked }, { "sleep_wish_crosses", sc_sleep_wish_crosses }, { "sleep_asked_while_supplying", sc_sleep_asked_while_supplying },
    { "sleep_unplugged", sc_sleep_unplugged }, { "sleep_after_failure", sc_sleep_after_failure }, { "sleep_early_signal", sc_sleep_early_signal }, { "sleep_supply_returns", sc_sleep_supply_returns },
    { "sleep_reset_ev", sc_sleep_reset_ev }, { "id_protocol", sc_id_protocol }, { "crc_pages", sc_crc_pages }, { "crc_faults", sc_crc_faults }, { "crc_data_stage", sc_crc_data_stage }, { "id_content", sc_id_content }, { "data_values", sc_data_values }, { "current_signals", sc_current_signals }, { "j3068_2_values", sc_j3068_2_values }, { "j3072_pages_on_wire", sc_j3072_pages_on_wire }, { "data_pages_on_wire", sc_data_pages_on_wire }, { "j3072_protocol", sc_j3072_protocol }, { "se_power_outage", sc_se_power_outage }, { "driver_counters", sc_driver_counters }, { "console_commands", sc_console_commands }, { "replug", sc_replug }, { "signal_values", sc_signal_values }, { "op_frames_by_version", sc_op_frames_by_version }, { "init_values_are_valid", sc_init_values_are_valid }, { "init_handshake", sc_init_handshake }, { "bus_fuzz", sc_bus_fuzz }, { "rti_pass_budget", sc_rti_pass_budget }, { "ev_follows_deny_v", sc_ev_follows_deny_v }, { "closing_times", sc_closing_times }, { "ev_stops_and_resumes", sc_ev_stops_and_resumes }, { "se_stops", sc_se_stops }, { "current_adaptation", sc_current_adaptation }, { "se_ramp_down", sc_se_ramp_down }, { "se_resumes_during_ramp_down", sc_se_resumes_during_ramp_down }, { "se_fault_stop", sc_se_fault_stop }, { "se_keeps_ev_minimum", sc_se_keeps_ev_minimum }, { "current_coding", sc_current_coding }, { "coding_tracks", sc_coding_tracks }, { "plug_codings", sc_plug_codings }, { "se_limits_below_ev_minimum", sc_se_limits_below_ev_minimum }, { "pwm_duty_cap", sc_pwm_duty_cap }, { "j1772_proximity", sc_j1772_proximity }, { "ev_init_failure_retries", sc_ev_init_failure_retries }, { "ev_waits_for_tver", sc_ev_waits_for_tver }, { "ev_ramp_down", sc_ev_ramp_down }, { "session_end_by_user", sc_session_end_by_user }, { "watchdog_reset_se", sc_watchdog_reset_se }, { "watchdog_reset_se_nothing_connected", sc_watchdog_reset_se_nothing_connected }, { "watchdog_reset_ev", sc_watchdog_reset_ev },
    { "cp_glitch_is_ignored", sc_cp_glitch_is_ignored }, { "cp_level_9_stays", sc_cp_level_9_stays }, { "cp_level_held", sc_cp_level_held }, { "cp_level_glitch", sc_cp_level_glitch },
    { "offer_limits", sc_offer_limits }, { "new_connection_after_failure", sc_new_connection_after_failure }, { "headers_stop_s2_open", sc_headers_stop_s2_open },
    { "old_timer_ends_with_the_sequence", sc_old_timer_ends_with_the_sequence }, { "init_fails_at_the_se", sc_init_fails_at_the_se }, { "user_stop_outlasts_a_restart", sc_user_stop_outlasts_a_restart },
    { "setting_of_zero", sc_setting_of_zero }, { "zero_as_it_closes", sc_zero_as_it_closes }, { "zero_pause_again", sc_zero_pause_again }, { "zero_pause_load", sc_zero_pause_load }, { "safety_limit_of_zero", sc_safety_limit_of_zero }, { "first_code_list", sc_first_code_list }, { "fixed_load_told_before", sc_fixed_load_told_before }, { "zero_pause_short", sc_zero_pause_short }, { "old_init_frames", sc_old_init_frames }, { "ev_reads_level_0", sc_ev_reads_level_0 }, { "dead_bus_at_level_0", sc_dead_bus_at_level_0 },
    { "unconfigured_ev", sc_unconfigured_ev }, { "pwm_session", sc_pwm_session }, { "pwm_stop", sc_pwm_stop }, { "pwm_not_after_a_dip", sc_pwm_not_after_a_dip }, { "pwm_not_after_lin", sc_pwm_not_after_lin }, { "pwm_diode_lost", sc_pwm_diode_lost }, { "pwm_cp_level_held", sc_pwm_cp_level_held }, { "pwm_and_an_ev_on_lin", sc_pwm_and_an_ev_on_lin },
    { "ev_chooses_pwm", sc_ev_chooses_pwm }, { "pwm_sleep", sc_pwm_sleep }, { "pwm_random", sc_pwm_random }, { "stopped_ev_takes_part_again", sc_stopped_ev_takes_part_again },
    { "late_choice_keeps_the_error", sc_late_choice_keeps_the_error }, { "se_restart_ends_the_hold", sc_se_restart_ends_the_hold }, { "rcd_trip", sc_rcd_trip }, { "setting_per_contact", sc_setting_per_contact },
    { "state_passes_in_one_tick", sc_state_passes_in_one_tick }, { "internal_fault", sc_internal_fault }, { "setting_stays", sc_setting_stays }, { "j3072_times", sc_j3072_times },
    { "no_power_control_offered", sc_no_power_control_offered }, { "info_code_pages", sc_info_code_pages }, { "pwm_fallback", sc_pwm_fallback }, { "cp_0_for_a_second", sc_cp_0_for_a_second },
    { "first_pages_after_a_restart", sc_first_pages_after_a_restart }, { "old_responses_after_a_restart", sc_old_responses_after_a_restart }, { "many_code_changes", sc_many_code_changes }, { "vehicle_values", sc_vehicle_values }, { "vehicle_status", sc_vehicle_status },
    { "vehicle_lock_state", sc_vehicle_lock_state }, { "vehicle_wish_blip", sc_vehicle_wish_blip }, { "vehicle_wish_crosses", sc_vehicle_wish_crosses },
    { "vehicle_flickers", sc_vehicle_flickers }, { "vin_from_vehicle", sc_vin_from_vehicle },
    { "vehicle_yes_counts_at_once", sc_vehicle_yes_counts_at_once }, { "vehicle_short_yes_after_a_wake_up", sc_vehicle_short_yes_after_a_wake_up }, { "vin_after_a_slow_unplug", sc_vin_after_a_slow_unplug }, { "vehicle_prox_fails", sc_vehicle_prox_fails },
    { "vehicle_reset_beside_a_sleeper", sc_vehicle_reset_beside_a_sleeper }, { "vehicle_status_pwm", sc_vehicle_status_pwm }, { "vehicle_latch", sc_vehicle_latch }, { "vehicle_override", sc_vehicle_override }, { "identity_missing", sc_identity_missing }, { "sleep_prox_opens", sc_sleep_prox_opens }, { "no_signal_at_a_silent_station", sc_no_signal_at_a_silent_station }, { "vehicle_consent", sc_vehicle_consent }, { "vehicle_first_word_after_a_reset", sc_vehicle_first_word_after_a_reset }, { "choice_without_complete", sc_choice_without_complete },
    { "choice_at_tver", sc_choice_at_tver }, { "limits_fit_late", sc_limits_fit_late }, { "limits_fit_late_every_time", sc_limits_fit_late_every_time },
    { "lock_switch_fails", sc_lock_switch_fails }, { "lock_switch_says_locked", sc_lock_switch_says_locked }, { "lock_without_a_connector", sc_lock_without_a_connector }, { "stop_button_and_more", sc_stop_button_and_more }, { "stop_button_before_the_plug_in", sc_stop_button_before_the_plug_in },
    { "ev_tells_its_current", sc_ev_tells_its_current }, { "ev_stop_taken_back", sc_ev_stop_taken_back }, { "ev_stops_after_the_se", sc_ev_stops_after_the_se }, { "ev_stops_by_itself", sc_ev_stops_by_itself }, { "v1_ev_session", sc_v1_ev_session }, { "v1_ev_interrupted", sc_v1_ev_interrupted }, { "v1_random", sc_v1_random },
    { "v1_se_session", sc_v1_se_session },
    { "unconfigured_ev_pwm", sc_unconfigured_ev_pwm },
    { "another_makers_ev", sc_another_makers_ev },
    { "pwm_noise", sc_pwm_noise }, { "pwm_duty_edges", sc_pwm_duty_edges }, { "pwm_drift", sc_pwm_drift }, { "pwm_edges_wait", sc_pwm_edges_wait }, { "pwm_all_phases", sc_pwm_all_phases }, { "pwm_plug_in_phases", sc_pwm_plug_in_phases }, { "pwm_missed_and_late", sc_pwm_missed_and_late }, { "pwm_lower_offer", sc_pwm_lower_offer }, { "pwm_digital", sc_pwm_digital }, { "lock_at_a_pwm_station", sc_lock_at_a_pwm_station }, { "lock_over_a_restart", sc_lock_over_a_restart }, { "pwm_pilot_lost", sc_pwm_pilot_lost }, { "long_fault", sc_long_fault },
    { "bringup", sc_bringup },
};

int main(int argc, char **argv) {
#ifdef PAIR_RAM_SECTIONS
    setvbuf(stdout, NULL, _IONBF, 0);   /* a node reset that goes wrong must not take the output with it */
#endif
    const char *which = argc > 1 ? argv[1] : "session";
    unsigned i;
#ifdef PAIR_REAL_DRIVER
    vb_ext_set_reset_hook(combined_reset);
    vb_ext_set_tick_hook(combined_tick);
#endif
    if (argc > 2 && strcmp(which, "tick_phases") != 0) g_param = strtoul(argv[2], NULL, 10);
    if (argc > 3 && strcmp(which, "tick_phases") != 0) g_pass_mask = (unsigned)strtoul(argv[3], NULL, 10);
    if (argc > 5 && strcmp(which, "tick_phases") != 0) g_pass_end = (unsigned)strtoul(argv[5], NULL, 10);
    if (argc > 4 && strcmp(which, "tick_phases") != 0) ev_tick_phase_us = (unsigned)strtoul(argv[4], NULL, 10);   /* the EV's tick phase against the SE's, in us (multiples of 10) */
    if (strcmp(which, "list") == 0) {
        for (i = 0; i < sizeof SCENARIOS / sizeof SCENARIOS[0]; i++) printf("%s\n", SCENARIOS[i].name);
        return 0;
    }
    if (strcmp(which, "tick_phases") == 0 && argc >= 4) {
        sc_tick_phases((unsigned)atoi(argv[2]), (unsigned)atoi(argv[3]));
    } else {
        for (i = 0; i < sizeof SCENARIOS / sizeof SCENARIOS[0]; i++) {
            if (strcmp(which, SCENARIOS[i].name) == 0) { SCENARIOS[i].fn(); break; }
        }
        if (i == sizeof SCENARIOS / sizeof SCENARIOS[0]) { fprintf(stderr, "unknown scenario %s\n", which); return 2; }
    }
    if (getenv("PAIR_FRAMES_FROM_MS")) {   /* the frames of the log from that time on, with the status bytes of 0..3 */
        unsigned long from = MS(strtoul(getenv("PAIR_FRAMES_FROM_MS"), NULL, 10)), n = vb_frame_count(0), j;
        for (j = 0; j < n; j++) {
            const vb_frame_t *f = vb_frame(0, j);
            unsigned k;
            if (!f || frame_start_us(f) < from) continue;
            printf("  #%lu %9.3f ms id %2u:", j, frame_start_us(f) / 1e3, f->id);
            for (k = 0; k < f->nbytes; k++) printf(" %02X", f->bytes[k]);
            printf("%s\n", f->nbytes ? "" : " (no response)");
        }
    }
    if (getenv("PAIR_VERBOSE")) {   /* what the nodes did, when, and what they said: for working out why a check failed */
        dump_changes();
        print_console("SE", nodes[SE_N]->hal);
        print_console("EV", nodes[EV_N]->hal);
    }
    if (strcmp(which, "list") != 0 && strcmp(which, "rti_pass_budget") != 0) {   /* an invariant of every scenario: the contactor is not closed long while S2 is open (the pass-length scenario breaks the session on purpose) */
    CHECK(unsafe_unlock_ms == 0, "the EV drove the inlet open for %u ms while the contactor was closed", unsafe_unlock_ms);
        CHECK(max_exposed_us <= 3000000UL, "the SE's contactor stayed closed for %.3f s while the EV's S2 was open (TSEopen is 3 s)", max_exposed_us / 1e6);
        if (max_exposed_us > 100000UL) INFO("the contactor was closed with S2 open for up to %.3f s", max_exposed_us / 1e6);
    }
    if (strcmp(which, "list") != 0 && strcmp(which, "bus_fuzz") != 0) {   /* invariants of every scenario but the fuzzed bus */
        (void)audit_first_pages(which);
        audit_sequence(which);
    }
    printf("pair %s: %d checks, %d failures\n", which, checks, failures);
    return failures ? 1 : 0;
}
