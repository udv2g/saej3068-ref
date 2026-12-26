/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * Host tests of the seam: lincp (the ported LIN-CP layer, one role per build) driven through the stub HAL (ports/host/hal_host.c).
 * Built per role by tools/build_host.sh; ROLE_EV selects the EV checks, otherwise the SE ones. Exit status 0 = all passed.
 *
 * What these show: lincp reaches the machine only through hal.h, time is kept in true milliseconds from the tick period, the
 * interrupt mask is balanced, the pilot and lock outputs follow from the samples the HAL reports, and the generated names the
 * handlers use exist for the role. They are characterization tests of the reference behaviour that was ported, not conformance
 * tests: the clause-derived tests come with the oracle.
 */
#include <stdio.h>
#include <string.h>
#include "hal_host.h"
#include "lincp.h"
#include "globals.h"
#include "scheduler.h"
#include "pilot.h"
#include "lock.h"
#include "protocol_version_handler.h"
#include "utils.h"
#include "ids_handler.h"

static int failures, checks;
#define CHECK(cond, ...) do { checks++; if (!(cond)) { failures++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* ---- scheduler -------------------------------------------------------------------------------------------------------- */

static unsigned runs_a, runs_b;
static uint32_t fn_once(void *p) { (void)p; runs_a++; return 0; }
static uint32_t fn_every3(void *p) { (void)p; runs_b++; return 3; }

static unsigned runs_c;
static uint32_t fn_cancels(void *p) { (void)p; runs_c++; unschedule(fn_once); return 0; }

static void run_ticks(unsigned n) {
    unsigned i;
    unsigned k;
    for (i = 0; i < n; i++) { update_delay_count(); process_delay_table(); for (k = 0; k < 26U; k++) run_due_function(); }
}

static unsigned filler_runs;
#define FILLER(n) static uint32_t filler_##n(void *p) { (void)p; filler_runs++; return 0; }
FILLER(0) FILLER(1) FILLER(2) FILLER(3) FILLER(4) FILLER(5) FILLER(6) FILLER(7) FILLER(8) FILLER(9) FILLER(10) FILLER(11) FILLER(12)
FILLER(13) FILLER(14) FILLER(15) FILLER(16) FILLER(17) FILLER(18) FILLER(19) FILLER(20) FILLER(21) FILLER(22) FILLER(23) FILLER(24) FILLER(25)
static sfp filler_fns[26] = { filler_0, filler_1, filler_2, filler_3, filler_4, filler_5, filler_6, filler_7, filler_8, filler_9, filler_10,
    filler_11, filler_12, filler_13, filler_14, filler_15, filler_16, filler_17, filler_18, filler_19, filler_20, filler_21, filler_22,
    filler_23, filler_24, filler_25 };

static void test_scheduler(void) {
    /* the main loop only counts; the tick runs the functions, one a time, and not one that has been cancelled or started again since its time was over */
    hal_host_reset(); init_delay_table(); runs_a = runs_b = runs_c = 0;
    schedule_and_reset(2, fn_cancels, NULL);
    schedule_and_reset(2, fn_once, NULL);
    schedule_and_reset(2, fn_every3, NULL);
    update_delay_count(); update_delay_count(); update_delay_count(); process_delay_table();
    CHECK(runs_a + runs_b + runs_c == 0, "the main loop ran a scheduled function");
    schedule_and_reset(2, fn_every3, NULL);
    run_due_function();
    CHECK(runs_c == 1 && runs_a + runs_b == 0, "the tick runs one function (%u, %u, %u)", runs_c, runs_a, runs_b);
    run_due_function(); run_due_function(); run_due_function();
    CHECK(runs_a == 0, "a function that was cancelled after its time was over ran");
    CHECK(runs_b == 0, "a function that was started again after its time was over ran");
    run_ticks(2);
    CHECK(runs_b == 1 && runs_a == 0 && runs_c == 1, "the one started again runs in its new time (%u, %u, %u)", runs_b, runs_a, runs_c);
    CHECK(hal_host.irq_depth == 0, "interrupt mask balanced");
    hal_host_reset(); init_delay_table(); runs_a = runs_b = 0;
    schedule_and_reset(5, fn_once, NULL);
    schedule_and_reset(3, fn_every3, NULL);
    run_ticks(4);
    CHECK(runs_a == 0, "fn_once ran before 5 ms (%u)", runs_a);
    CHECK(runs_b == 1, "fn_every3 should have run once by 4 ms (%u)", runs_b);
    run_ticks(1);
    CHECK(runs_a == 1, "fn_once should run at 5 ms (%u)", runs_a);
    run_ticks(100);
    CHECK(runs_a == 1, "fn_once must run once (%u)", runs_a);
    CHECK(runs_b >= 33, "fn_every3 repeats (%u)", runs_b);
    unschedule(fn_every3);
    run_ticks(1);
    { unsigned before = runs_b; run_ticks(30); CHECK(runs_b == before, "unscheduled function ran again"); }
    CHECK(hal_host.irq_depth == 0, "interrupt mask left raised (%u)", hal_host.irq_depth);

    /* schedule_and_reset restarts a running timer; schedule_if_unscheduled does not */
    init_delay_table(); runs_a = 0;
    schedule_and_reset(10, fn_once, NULL);
    run_ticks(6);
    schedule_and_reset(10, fn_once, NULL);
    run_ticks(6);
    CHECK(runs_a == 0, "reset should have restarted the timer (%u)", runs_a);
    run_ticks(5);
    CHECK(runs_a == 1, "after the restarted 10 ms it runs (%u)", runs_a);
    init_delay_table(); runs_a = 0;
    schedule_and_reset(10, fn_once, NULL);
    run_ticks(6);
    schedule_if_unscheduled(10, fn_once, NULL);
    run_ticks(5);
    CHECK(runs_a == 1, "schedule_if_unscheduled must not restart the timer (%u)", runs_a);

    /* table full: the 26th distinct request is lost with a console message, nothing is corrupted */
    init_delay_table(); hal_host.console_len = 0; hal_host.console[0] = '\0'; filler_runs = 0;
    {
        unsigned i;
        for (i = 0; i < 26; i++) schedule_and_reset(2, filler_fns[i], NULL);
    }
    CHECK(strstr(hal_host.console, "Schedule Overflow") != NULL, "the 26th request must report an overflow");
    run_ticks(3);
    CHECK(filler_runs == 25, "25 table slots run, the 26th request is dropped (%u ran)", filler_runs);
    CHECK(hal_host.irq_depth == 0, "interrupt mask balanced after overflow");
}

static void test_scheduler_time_accuracy(void) {
    unsigned i;
    hal_host_reset(); init_delay_table();
    hal_host.tick_period_us = 1000;
    for (i = 0; i < 5000; i++) update_delay_count();
    CHECK(GetCurrentRTITime() == 5000, "1 ms tick: 5000 ticks = %lu ms", (unsigned long)GetCurrentRTITime());
    hal_host_reset(); init_delay_table();
    hal_host.tick_period_us = 1083; /* the reference's RTI tick, 1.083 ms: time must still be true time */
    for (i = 0; i < 1000; i++) update_delay_count();
    CHECK(GetCurrentRTITime() == 1083, "1083 us tick: 1000 ticks = %lu ms, want 1083", (unsigned long)GetCurrentRTITime());
}

static void test_tick_period_warning(void) {
    hal_host_reset(); lincp_init();
    CHECK(strstr(hal_host.console, "tick period") == NULL, "a 1 ms tick must not draw the warning");
    hal_host_reset(); hal_host.tick_period_us = 1083; lincp_init();
    CHECK(strstr(hal_host.console, "tick period") != NULL, "a 1.083 ms tick must draw the warning");
}

/* ---- helpers: sizes above 255 bytes ---------------------------------------------------------------------------------------- */

/* The reference's mem_* helpers took a one-byte size and a one-byte loop counter, so a structure of 256 bytes or more was cleared only up
   to its size modulo 256 (the EV's SE-strings buffer is 270 bytes: 14 were cleared). */
extern void clear_ids_rcv_buff(
#ifdef ROLE_EV
    se_ids_t
#else
    ev_ids_t
#endif
    * ids_rcv_buff);

static void test_large_sizes(void) {
    static uint8_t a[300], b[300];
    unsigned i, bad = 0;
    for (i = 0; i < sizeof a; i++) { a[i] = 0xAA; b[i] = 0x55; }
    mem_init(a, 300, 0x11);
    for (i = 0; i < sizeof a; i++) if (a[i] != 0x11) bad++;
    CHECK(bad == 0, "mem_init of 300 bytes left %u bytes untouched", bad);
    mem_copy(a, b, 300);
    CHECK(mem_compare(a, b, 300), "mem_copy/mem_compare of 300 bytes");
    b[299] ^= 1;
    CHECK(!mem_compare(a, b, 300), "mem_compare must see a difference in the last byte of 300");
    {
        static
#ifdef ROLE_EV
        se_ids_t
#else
        ev_ids_t
#endif
        buf;
        uint8_t *raw = (uint8_t *)&buf.s;
        unsigned n = (unsigned)sizeof buf.s;
        memset(raw, 0xAA, n);
        clear_ids_rcv_buff(&buf);
        for (i = 0, bad = 0; i < n; i++) if (raw[i] != 0) bad++;
        CHECK(bad == 0, "clear_ids_rcv_buff left %u of %u string bytes uncleared", bad, n);
    }
}

/* ---- console ----------------------------------------------------------------------------------------------------------- */

static void test_console(void) {
    hal_host_reset();
    PrintConsoleString("ab", 0); PrintConsoleHex(0x2A); PrintConsoleChar(':'); PrintConsoleDec(1234); PrintConsoleChar(':');
    PrintConsoleHex(0x1F2E); PrintConsoleChar(':'); PrintConsoleLongHex(0xDEADBEEFUL); PrintConsoleChar(':'); PrintConsoleHexFixedW(0x0A);
    CHECK(strcmp(hal_host.console, "ab2A:1234:1F2E:DEADBEEF:000A") == 0, "console formats: '%s'", hal_host.console);
    /* the receive line buffer is bounded: a line with no terminator cannot run past it */
    {
        unsigned i;
        console_rx_flag = FALSE;
        for (i = 0; i < 1000; i++) lincp_console_rx('x');
        lincp_console_rx('\r'); lincp_console_rx('\n');
        CHECK(console_rx_flag == TRUE, "line end after overlong input");
        console_rx_flag = FALSE; console_rx_pointer = 0;
    }
}

/* ---- the LIN driver's counters on the console ------------------------------------------------------------------------------- */

static void console_line(const char *line) {
    const char *c;
    for (c = line; *c; c++) lincp_console_rx((uint8_t)*c);
    lincp_console_rx('\r'); lincp_console_rx('\n');
    lincp_main_step();
}

static void test_lin_diag_command(void) {
    hal_lin_diag_t d;
    hal_host_reset();
    memset(&d, 0, sizeof d);
    d.tick = 0x1234; d.brk = 0x00010002UL; d.rx_ok = 7; d.tx_ok = 9; d.fe = 1; d.ovr = 2; d.nf = 3; d.csum = 4; d.rdbk = 5; d.berr = 6; d.hdr = 8;
    d.shrt = 10; d.wake = 11; d.tick_merged = 12; d.tick_lost = 13; d.thr_max = 0x0400; d.dec_max = 0x0020; d.node_state = 2; d.tick_run_max = 0x0ABC; d.tick_run_max_op = 0x0DEF;
    hal_host.lin_diag[0] = d;
    hal_host.lin_diag_valid[0] = true;
    console_line(">D:A#");
    CHECK(strstr(hal_host.console, ">D:A tick=1234 brk=00010002 rx=00000007 tx=00000009 fe=01 ovr=02 nf=03 cs=04 rb=05 be=06 hd=08 sh=0A wk=0B mg=0C ls=0D tk=0ABC to=0DEF thr=0400 dec=20 st=02\r\n") != NULL,
          "the counters line: '%s'", hal_host.console);
    /* a port without counters says so in one line; a malformed command is refused */
    hal_host.lin_diag_valid[0] = false;
    hal_host.console_len = 0; hal_host.console[0] = '\0';
    console_line(">D:A#");
    CHECK(strstr(hal_host.console, ">D:N#No LIN driver counters") != NULL, "no counters: '%s'", hal_host.console);
    hal_host.console_len = 0; hal_host.console[0] = '\0';
    console_line(">D:Z#");
    CHECK(strstr(hal_host.console, ">E:02#Malformed Command 27") != NULL, "bad channel: '%s'", hal_host.console);
#ifdef CH_A_ONLY
    hal_host.console_len = 0; hal_host.console[0] = '\0';
    console_line(">D:B#");
    CHECK(strstr(hal_host.console, ">E:02#Malformed Command 27") != NULL, "channel B in a one-channel build: '%s'", hal_host.console);
#endif
}

/* ---- pilot and outputs through the HAL ----------------------------------------------------------------------------------- */

#define SAMPLE_STATE_A 0xDF
#define SAMPLE_STATE_B 0xC8
#define SAMPLE_STATE_C 0xB0

/* drive lincp for n ms: the tick, the sample-timeout window when the port has an edge capture armed, the main loop */
static void run_ms(unsigned n) {
    unsigned i;
    for (i = 0; i < n; i++) {
        hal_host.ticks++;
        lincp_tick();
        if (hal_host.edge_armed[0]) lincp_pilot_window_expired();
        lincp_main_step();
    }
}

#ifdef ROLE_EV
static void test_ev_pilot(void) {
    hal_host_reset(); lincp_init();
    hal_host.pilot_sample[0] = SAMPLE_STATE_A; hal_host.prox_sample[0] = 0xF0;
    run_ms(400);
    /* characterization of the ported reference behaviour: an EV that sees a steady +12 V pilot presents state B (connected, S2 open) */
    CHECK(hal_host.ev_state[0] == 'B', "EV sees +12 V steady: presents state B (got %c)", hal_host.ev_state[0]);
    CHECK(!hal_host.contactor[0], "an EV in state B has no contactor to close");
    CHECK(hal_host.pilot_drive_calls[0] == 0, "an EV never drives the pilot");
    CHECK(hal_host.irq_depth == 0, "interrupt mask balanced");
    printf("info: EV after 400 ms of +12 V: state %c, ev_state_calls %u, window restarts %u\n", hal_host.ev_state[0], hal_host.ev_state_calls[0], hal_host.window_restarts);
}
#else
static void test_se_pilot(void) {
    hal_host_reset(); lincp_init();
    hal_host.pilot_sample[0] = SAMPLE_STATE_A; hal_host.prox_sample[0] = 0xF0;
    run_ms(400);
    CHECK(hal_host.pilot_mode[0] == HAL_PILOT_HIGH, "SE with no vehicle: pilot must be held at +12 V (mode %d duty %u calls %u)",
          (int)hal_host.pilot_mode[0], hal_host.pilot_duty[0], hal_host.pilot_drive_calls[0]);
    CHECK(!hal_host.contactor[0], "contactor must be open with no vehicle");
    CHECK(hal_host.irq_depth == 0, "interrupt mask balanced");
    printf("info: SE after 400 ms with no vehicle: pilot mode %d duty %u, contactor %d, edge arms %u\n", (int)hal_host.pilot_mode[0], hal_host.pilot_duty[0], hal_host.contactor[0], hal_host.edge_arm_calls[0]);
}
#endif

/* ---- edge measurement ------------------------------------------------------------------------------------------------------ */

static void test_edge_measurement(void) {
    /* a 1 kHz pilot at 24 MHz counter: period 24000 counts, 50 % high; the routine samples after each edge and disarms after a full period */
    hal_host_reset(); lincp_init();
    hal_host.pilot_sample[0] = SAMPLE_STATE_B;
    lincp_tick();                                    /* phase 1: no arm yet */
    {
        unsigned k;
        for (k = 0; k < 4 && !hal_host.edge_armed[0]; k++) lincp_tick();
    }
    CHECK(hal_host.edge_armed[0] && hal_host.edge_rising[0], "a tick must arm channel A for a rising edge");
    lincp_pilot_edge(0, true, 1000, 0);                 /* first rising edge: nothing to measure yet */
    CHECK(hal_host.edge_armed[0] && !hal_host.edge_rising[0], "after a rising edge the falling edge is awaited");
    lincp_pilot_edge(0, false, 13000, 0);               /* falling edge: negative level sampled */
    CHECK(hal_host.edge_armed[0] && hal_host.edge_rising[0], "after the falling edge the next rising edge is awaited");
    CHECK(hal_host.delay_us_total >= 6, "a settling delay must precede each sample (got %u us)", hal_host.delay_us_total);
    lincp_pilot_edge(0, true, 25000, 0);                /* second rising edge: a full period measured, then disarmed */
    CHECK(!hal_host.edge_armed[0], "after a full period the capture is disarmed");
    CHECK(hal_host.irq_depth == 0, "interrupt mask balanced");
}

#ifdef ROLE_EV
/* 120 measurements of a pilot, half a second (24 counts a us), each a rising edge that was served `rise_late` us after it came, then a falling and a rising edge so many us after it; `level` is the line 6 us after the
   falling edge. Returns whether the pilot counts as there */
static bool pilot_seen(unsigned rise_late, unsigned fall, unsigned fall_late, unsigned next, uint8_t level) {
    unsigned k, n; uint16_t t = 5000;
    hal_host_reset(); lincp_init();
    for (n = 0; n < 120U; n++) {
        for (k = 0; k < 8U && !hal_host.edge_armed[0]; k++) lincp_tick();
        lincp_main_step();
        hal_host.pilot_sample[0] = SAMPLE_STATE_B;
        lincp_pilot_edge(0, true, t, (uint16_t)(rise_late * 24U));
        hal_host.pilot_sample[0] = level;
        lincp_pilot_edge(0, false, (uint16_t)(t + fall * 24U), (uint16_t)(fall_late * 24U));
        hal_host.pilot_sample[0] = SAMPLE_STATE_B;
        lincp_pilot_edge(0, true, (uint16_t)(t + next * 24U), 0);
        t = (uint16_t)(t + 4000U);
    }
    lincp_main_step();
    return pilot_in_range[0];
}
static void test_edges_that_wait(void) {
    CHECK(pilot_seen(0, 530, 0, 1000, 33), "an ordinary pilot is not seen");
    CHECK(pilot_seen(120, 990, 0, 1980, 33), "a pulse that was over before its rising edge was served is no pilot");
    CHECK(pilot_seen(0, 1010, 60, 2010, SAMPLE_STATE_B), "a gap that was over before its falling edge was served is no pilot");
    CHECK(!pilot_seen(33, 1260, 0, 1990, 33), "a pulse whose falling edge was missed counts as one that is shorter than the wait");
    CHECK(!pilot_seen(0, 990, 0, 1980, 33), "two periods count as one although no edge was late");
}
#endif

/* ---- the LIN names the handlers use, per role ----------------------------------------------------------------------------- */

static void set_peer_version_page(uint8_t page, uint8_t v1, uint8_t v2, uint8_t v3, uint8_t v4, uint8_t v5) {
#ifdef ROLE_EV
    l_u8_wr_LI0_SeVersionPageNumber(page);
    l_u8_wr_LI0_SeSupportedVersion1(v1); l_u8_wr_LI0_SeSupportedVersion2(v2); l_u8_wr_LI0_SeSupportedVersion3(v3);
    l_u8_wr_LI0_SeSupportedVersion4(v4); l_u8_wr_LI0_SeSupportedVersion5(v5);
#else
    l_u8_wr_LI0_EvVersionPageNumber(page);
    l_u8_wr_LI0_EvSupportedVersion1(v1); l_u8_wr_LI0_EvSupportedVersion2(v2); l_u8_wr_LI0_EvSupportedVersion3(v3);
    l_u8_wr_LI0_EvSupportedVersion4(v4); l_u8_wr_LI0_EvSupportedVersion5(v5);
#endif
}

static void test_protocol_version_page(void) {
    uint8_t got;
    hal_host_reset(); lincp_init();
    /* the peer lists versions 2, 3 and 252, last entry not available: one complete page */
    set_peer_version_page(0, 2, 252, 3, 0xFF, 0xFF);
    got = rcv_protocol_version_page(A);
#ifdef ROLE_EV
#ifdef SUPPORT_PVERSION_252
    CHECK(got == 252, "EV: peer offers 2, 252 and 3, the EV prefers 252 (got %u)", got);
#else
    CHECK(got == 3, "EV: peer offers 2, 252 and 3, the EV, which does not offer 252, prefers 3 (got %u)", got);
#endif
#else
    CHECK(got == 0, "SE: a complete page of the EV's list is recognised (got %u)", got);
#endif
    /* the page this node publishes carries its own list in the names of its role */
    xmit_protocol_version_page(A);
#ifdef ROLE_EV
    CHECK(l_u8_rd_LI0_EvSupportedVersion1() != 0, "EV publishes its first supported version");
#else
    CHECK(l_u8_rd_LI0_SeSupportedVersion1() != 0, "SE publishes its first supported version");
#endif
}

/* mem_init(): every length around the eight that it writes at a time, and nothing beside the object */
static void test_mem_init(void) {
    uint8_t b[64];
    unsigned n, i, bad = 0;
    for (n = 0; n <= 40U; n++) {
        memset(b, 0x11, sizeof b);
        mem_init(b + 3, (uint16_t)n, 0xA5);
        for (i = 0; i < sizeof b; i++) if (b[i] != ((i >= 3U && i < 3U + n) ? 0xA5 : 0x11)) bad++;
    }
    CHECK(bad == 0, "mem_init wrote %u bytes wrong", bad);
}

int main(void) {
    test_scheduler();
    test_mem_init();
    test_scheduler_time_accuracy();
    test_tick_period_warning();
    test_console();
    test_lin_diag_command();
    test_large_sizes();
#ifdef ROLE_EV
    test_ev_pilot();
#else
    test_se_pilot();
#endif
    test_edge_measurement();
#ifdef ROLE_EV
    test_edges_that_wait();
#endif
    test_protocol_version_page();
    printf("%s: %d checks, %d failures\n",
#ifdef ROLE_EV
           "EV",
#else
           "SE",
#endif
           checks, failures);
    return failures ? 1 : 0;
}
