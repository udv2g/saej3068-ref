/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * Host test of the S12G96 port's HAL (ports/s12g96/src): the HAL is compiled against a register file (a byte array the test owns), the
 * functions are called, and the register contents are judged. Expected values are derived from the registers by the manual's formulas
 * (clock, tick, PWM and ADC-clock arithmetic) or are the wiring of board_ref.h written out here again as plain numbers, not read back from
 * the implementation's own constants where a mistake could cancel.
 *
 * What this cannot show: that the registers do what the manual says on a part (flag clearing, PLL lock): that is the bench's job.
 */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include "hal.h"
#include "lincp.h"
#include "s12g96_regs.h"
#include "s12g96_bits.h"
#include "s12g96_port.h"

extern uint8_t s12g96_host_i_masked;
extern uint32_t s12g96_host_delay_us;
extern void (*s12g96_host_write_hook)(const volatile uint8_t *reg, uint8_t value);

static int checks, failures;
#define CHECK(cond, ...) do { checks++; if (!(cond)) { failures++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* ---- what the HAL calls back --------------------------------------------------------------------------------------------------------- */
static unsigned tick_calls, window_calls, edge_calls, rx_calls;
static struct { uint8_t ch; bool rising; uint16_t counter, late; } edges[8];
static char rx_chars[32];
static bool in_op;
bool lincp_in_operation(void) { return in_op; }
static uint16_t tick_takes;   /* counts of the timer that the stand-in for the tick takes */
void lincp_tick(void) { tick_calls++; S12G_TCNT = (uint16_t)(S12G_TCNT + tick_takes); }
void lincp_pilot_window_expired(void) { window_calls++; }
void lincp_pilot_edge(uint8_t ch, bool rising, uint16_t counter, uint16_t late) {
    if (edge_calls < 8) { edges[edge_calls].ch = ch; edges[edge_calls].rising = rising; edges[edge_calls].counter = counter; edges[edge_calls].late = late; }
    edge_calls++;
}
void lincp_console_rx(uint8_t c) { if (rx_calls < sizeof rx_chars) rx_chars[rx_calls] = (char)c; rx_calls++; }

static void fresh(void) {
    memset((void *)s12g96_regfile, 0, 0x400);
    s12g96_host_i_masked = 0;
    s12g96_host_delay_us = 0;
    s12g96_host_write_hook = 0;
    tick_calls = window_calls = edge_calls = rx_calls = 0;
    memset(rx_chars, 0, sizeof rx_chars);
}

#define R(reg) (S12G_##reg)
#define BIT(n) ((uint8_t)(1U << (n)))

static void after_init(void) {
    fresh();
    R(CPMUFLG) = S12G_CPMUFLG_LOCK | S12G_CPMUFLG_UPOSC;   /* what the part reports once it has locked and the oscillator is qualified */
    R(CPMUCLKS) = S12G_CPMUCLKS_PLLSEL;                      /* its reset value */
    s12g96_hw_init();
}

static uint32_t bus_hz_from_registers(void) {
    uint32_t fref = 12000000UL / ((uint32_t)(R(CPMUREFDIV) & S12G_CPMUREFDIV_REFDIV_MASK) + 1UL);     /* 10.3.2.2: crystal of 12 MHz */
    uint32_t fvco = 2UL * fref * ((uint32_t)(R(CPMUSYNR) & S12G_CPMUSYNR_SYNDIV_MASK) + 1UL);          /* 10.3.2.1 */
    uint32_t fpll = fvco / ((uint32_t)(R(CPMUPOSTDIV) & S12G_CPMUPOSTDIV_POSTDIV_MASK) + 1UL);          /* 10.3.2.3 */
    return fpll / 2UL;                                                                                  /* Table 10-5: fbus = fPLL / 2 */
}

static void test_clock_and_timebase(void) {
    uint32_t fref, fvco, bus;
    unsigned reffrq, vcofrq;
    after_init();
    fref = 12000000UL / ((uint32_t)(R(CPMUREFDIV) & S12G_CPMUREFDIV_REFDIV_MASK) + 1UL);
    fvco = 2UL * fref * ((uint32_t)(R(CPMUSYNR) & S12G_CPMUSYNR_SYNDIV_MASK) + 1UL);
    bus = bus_hz_from_registers();
    CHECK(bus == 24000000UL, "bus clock from the divider registers is %lu Hz", (unsigned long)bus);
    CHECK(bus <= 25000000UL, "bus clock above the part's limit");
    reffrq = (R(CPMUREFDIV) & S12G_CPMUREFDIV_REFFRQ_MASK) >> S12G_CPMUREFDIV_REFFRQ_SHIFT;
    CHECK(reffrq == (fref > 6000000UL && fref <= 12000000UL ? 2U : fref > 2000000UL ? 1U : fref >= 1000000UL ? 0U : 3U), "REFFRQ %u does not fit fREF %lu (Table 10-2)", reffrq, (unsigned long)fref);
    vcofrq = (R(CPMUSYNR) & S12G_CPMUSYNR_VCOFRQ_MASK) >> S12G_CPMUSYNR_VCOFRQ_SHIFT;
    CHECK(fvco >= 32000000UL && fvco <= 48000000UL && vcofrq == 0, "VCOFRQ %u does not fit fVCO %lu (Table 10-1)", vcofrq, (unsigned long)fvco);
    CHECK((R(CPMUOSC) & S12G_CPMUOSC_OSCE) != 0, "external oscillator not enabled");
    CHECK((R(CPMUCLKS) & S12G_CPMUCLKS_PLLSEL) != 0, "PLLSEL was cleared");
    CHECK((R(CPMUCLKS) & S12G_CPMUCLKS_RTIOSCSEL) != 0, "RTI not on the oscillator");
    /* the real-time interrupt: Table 10-11, RTDEC = 1: (RTR[3:0] + 1) * 1000 * prescale(RTR[6:4] = 0 -> 1) cycles of the oscillator */
    CHECK((R(CPMURTI) & S12G_CPMURTI_RTDEC) != 0 && (R(CPMURTI) & 0x70U) == 0, "RTI not in decimal mode with the base prescale");
    {
        uint32_t cycles = ((uint32_t)(R(CPMURTI) & 0x0FU) + 1UL) * 1000UL;
        CHECK(cycles * 1000000UL / 12000000UL == 1000UL, "RTI period is %lu us", (unsigned long)(cycles * 1000000UL / 12000000UL));
        CHECK(hal_tick_period_us() == 1000UL, "hal_tick_period_us() %lu, not 1000 (it computes in uint32_t, so this host run wraps where the part would)", (unsigned long)hal_tick_period_us());
    }
    CHECK((R(CPMUINT) & S12G_CPMUINT_RTIE) != 0, "RTI interrupt not enabled");
    CHECK((R(CPMUCOP) & 0x07U) != 0, "watchdog not enabled");
    CHECK((R(CPMUPROT)) == 0x26U, "clock registers not unprotected");
    CHECK(s12g96_host_i_masked == 0, "interrupt mask left unbalanced");
    CHECK(hal_counter_hz() == bus, "counter frequency is not the bus clock");
}

static void test_io_safe_state(void) {
    after_init();
    CHECK(R(PTT) == 0 && R(DDRT) == 0xFFU, "port T: all low outputs (EV state A / contactors open): PTT %02x DDRT %02x", R(PTT), R(DDRT));
#ifdef EV_CONFIG
    CHECK((R(DDRP) & (BIT(5) | BIT(4))) == 0, "EV: the pilot pins must be inputs, DDRP %02x", R(DDRP));
#else
    CHECK((R(PTP) & (BIT(5) | BIT(4))) == (BIT(5) | BIT(4)), "SE: pilot pins not driven high");
    CHECK((R(DDRP) & (BIT(5) | BIT(4))) == (BIT(5) | BIT(4)), "SE: pilot pins not outputs");
#endif
    CHECK((R(DDRP) & (BIT(2) | BIT(3) | BIT(7))) == 0, "pilot detect / over-temperature pins not inputs");
    CHECK((R(PTJ) & 0x0FU) == (BIT(0) | BIT(1)), "port J: LIN enables on, wake and shutdown off: PTJ %02x", R(PTJ));
#ifdef EV_CONFIG
    CHECK(R(DDRJ) == 0x0FU, "EV: the four lock sense pins must be inputs, DDRJ %02x", R(DDRJ));
#else
    CHECK(R(DDRJ) == 0xFFU, "SE: port J all outputs, DDRJ %02x", R(DDRJ));
#endif
#ifdef EV_CONFIG
    CHECK(R(PT0AD) == (BIT(1) | BIT(2)) && R(DDR0AD) == 0xFFU, "EV: port 0AD: lock coasting, both pilot switches off (enables high): PT0AD %02x", R(PT0AD));
#else
    CHECK(R(PT0AD) == 0 && R(DDR0AD) == 0xFFU, "SE: port 0AD: lock coasting, PWM switches enabled: PT0AD %02x", R(PT0AD));
#endif
    CHECK((R(DDR1AD) & 0x0FU) == 0 && (R(ATDDIENL) & 0x0FU) == 0, "analog pins AN0..AN3: inputs with the digital buffers off");
    CHECK(R(PWME) == 0, "PWM running at start");
    CHECK((R(PERS) & (BIT(0) | BIT(2))) == (BIT(0) | BIT(2)), "LIN receive pull-ups missing");
}

static void test_adc_pwm_timer_configuration(void) {
    uint32_t bus, a, sa;
    after_init();
    bus = bus_hz_from_registers();
    CHECK(((R(ATDCTL1) & S12G_ATDCTL1_SRES_MASK) >> S12G_ATDCTL1_SRES_SHIFT) == 0, "ADC not at 8 bit");
    CHECK((R(ATDCTL1) & S12G_ATDCTL1_SMP_DIS) != 0, "no discharge before sampling");
    CHECK(R(ATDCTL3) == S12G_ATDCTL3_S1C, "ATDCTL3 %02x: one conversion per sequence, left justified, no FIFO expected", R(ATDCTL3));
    CHECK(((R(ATDCTL4) & S12G_ATDCTL4_SMP_MASK) >> S12G_ATDCTL4_SMP_SHIFT) == 7, "sample time not the longest");
    CHECK(bus / (2UL * ((R(ATDCTL4) & S12G_ATDCTL4_PRS_MASK) + 1UL)) == 6000000UL, "ADC clock is not 6 MHz (the converter takes at most 8 MHz)");   /* bus / (2 * (PRS + 1)) */
#ifdef EV_CONFIG
    (void)a; (void)sa;
    CHECK(R(PWME) == 0, "EV: a PWM channel is on");
#else
    /* PWM: clock A = bus / 2^PCKA; scaled clock SA = A / (2 * SCLA); channel period = PER steps of SA */
    a = bus >> ((R(PWMPRCLK) & S12G_PWMPRCLK_PCKA_MASK) >> S12G_PWMPRCLK_PCKA_SHIFT);
    CHECK(R(PWMSCLA) != 0, "scale register zero");
    sa = a / (2UL * R(PWMSCLA));
    CHECK(R(PWMPER4) == 100 && R(PWMPER5) == 100, "period not 100 steps");
    CHECK(sa / R(PWMPER4) == 1000UL && sa / R(PWMPER5) == 1000UL, "pilot frequency is %lu Hz", (unsigned long)(sa / R(PWMPER4)));
    CHECK((R(PWMCLK) & (BIT(4) | BIT(5))) == (BIT(4) | BIT(5)), "channels 4 and 5 not on the scaled clock");
    CHECK((R(PWMPOL) & (BIT(4) | BIT(5))) == (BIT(4) | BIT(5)), "pilot pulse not high first");
    CHECK((R(PWMCAE) & (BIT(4) | BIT(5))) == 0, "not left aligned");
#endif
    CHECK((R(TSCR1) & S12G_TSCR1_TEN) != 0 && (R(TSCR2) & S12G_TSCR2_PR_MASK) == 0, "timer counter not running at the bus clock");
    CHECK((R(TIOS) & BIT(1)) != 0 && (R(TIE) & BIT(1)) == 0, "window channel not an idle output compare");
    CHECK(R(SCI2BDL) == 13 && R(SCI2BDH) == 0, "console baud divisor %d: bus / (16 * 115200) is 13.02", R(SCI2BDL));
    CHECK((R(SCI2CR2) & (S12G_SCI_CR2_TE | S12G_SCI_CR2_RE | S12G_SCI_CR2_RIE)) == (S12G_SCI_CR2_TE | S12G_SCI_CR2_RE | S12G_SCI_CR2_RIE), "console not enabled");
}

static void test_pilot_drive(void) {
    uint8_t ch;
#ifdef EV_CONFIG
    static const hal_pilot_mode_t modes[] = { HAL_PILOT_LOW, HAL_PILOT_HIGH, HAL_PILOT_PWM, HAL_PILOT_OFF };
    unsigned i;
    for (ch = 0; ch < 2; ch++) {
        for (i = 0; i < sizeof modes / sizeof modes[0]; i++) {
            uint8_t ptp, ddrp;
            after_init();
            ptp = R(PTP); ddrp = R(DDRP);
            hal_pilot_drive(ch, modes[i], 30);
            CHECK(R(PTP) == ptp && R(DDRP) == ddrp && R(PWME) == 0, "EV ch %u mode %u: the pilot output changed (PTP %02x DDRP %02x PWME %02x)", ch, i, R(PTP), R(DDRP), R(PWME));
        }
    }
#else
    for (ch = 0; ch < 2; ch++) {
        uint8_t pin = ch ? BIT(4) : BIT(5);              /* channel A is PP5 = PWM5, channel B is PP4 = PWM4 */
        volatile uint8_t *dty = ch ? &R(PWMDTY4) : &R(PWMDTY5);
        after_init();
        R(PTP) = 0xFFU;
        hal_pilot_drive(ch, HAL_PILOT_LOW, 0);
        CHECK((R(PTP) & pin) == 0 && (R(PWME) & pin) == 0, "ch %u LOW: level low, PWM stopped", ch);
        CHECK((R(PTP) & (uint8_t)~pin) == (uint8_t)~pin, "ch %u LOW touched another pin", ch);
        hal_pilot_drive(ch, HAL_PILOT_HIGH, 0);
        CHECK((R(PTP) & pin) != 0 && (R(PWME) & pin) == 0, "ch %u HIGH", ch);
        hal_pilot_drive(ch, HAL_PILOT_PWM, 30);
        CHECK(*dty == 30 && (R(PWME) & pin) != 0, "ch %u PWM 30 %%: duty register %u", ch, *dty);
        CHECK((R(PWME) & (uint8_t)~pin) == 0, "ch %u PWM started the other channel", ch);
        hal_pilot_drive(ch, HAL_PILOT_OFF, 0);
        CHECK((R(PWME) & pin) == 0, "ch %u OFF left the PWM running", ch);
        CHECK(*dty == 30, "OFF changed the duty");
        CHECK(s12g96_host_i_masked == 0, "interrupt mask left unbalanced");
    }
#endif
}

static void test_ev_state_and_contactor(void) {
    uint8_t ch;
    for (ch = 0; ch < 2; ch++) {
        uint8_t b = ch ? BIT(4) : BIT(2), c = ch ? BIT(5) : BIT(3), rest = (uint8_t)~(b | c);
        after_init();
        R(PTT) = 0xA5U;
        hal_ev_state_set(ch, 'C');
        CHECK((R(PTT) & (b | c)) == (b | c), "ch %u state C: both pins high", ch);
        hal_ev_state_set(ch, 'B');
        CHECK((R(PTT) & (b | c)) == b, "ch %u state B: state-B pin high, state-C pin low", ch);
        hal_ev_state_set(ch, 'A');
        CHECK((R(PTT) & (b | c)) == 0, "ch %u state A: both low", ch);
        CHECK((R(PTT) & rest) == (0xA5U & rest), "ch %u state change touched other pins: %02x", ch, R(PTT));
        /* the supply equipment's contactor is the channel's first pin (the same pin as the EV's state-B pin) */
        R(PTT) = 0;
        hal_contactor_set(ch, true);
        CHECK(R(PTT) == b, "ch %u contactor closed: %02x", ch, R(PTT));
        hal_contactor_set(ch, false);
        CHECK(R(PTT) == 0, "ch %u contactor open: %02x", ch, R(PTT));
        hal_charge_led_set(ch, true);
#ifdef EV_CONFIG
        CHECK(R(PTT) == 0 && R(PTP) == 0, "the charge LED has no pin on this board");
#else
        CHECK(R(PTT) == 0 && R(PTP) == (BIT(4) | BIT(5)), "the charge LED has no pin on this board");
#endif
    }
}

static uint8_t lock_seq[16];
static unsigned lock_seq_n;
static void lock_hook(const volatile uint8_t *reg, uint8_t value) {
    if (reg == &R(PT0AD) && lock_seq_n < sizeof lock_seq) lock_seq[lock_seq_n++] = value;
}

static void test_lock_drive_and_sense(void) {
    uint8_t ch;
    for (ch = 0; ch < 2; ch++) {
        uint8_t plus = ch ? BIT(7) : BIT(5), minus = ch ? BIT(6) : BIT(4);
        hal_lock_drive_t seq[] = { HAL_LOCK_LOCK, HAL_LOCK_UNLOCK, HAL_LOCK_COAST, HAL_LOCK_UNLOCK, HAL_LOCK_LOCK, HAL_LOCK_COAST };
        uint8_t want[] = { plus, minus, 0, minus, plus, 0 };
        unsigned i, k;
        after_init();
        R(PT0AD) = 0x0FU;                                 /* bits that are not the lock's must survive */
        s12g96_host_write_hook = lock_hook;
        for (i = 0; i < sizeof seq / sizeof seq[0]; i++) {
            lock_seq_n = 0;
            hal_lock_drive(ch, seq[i]);
            CHECK((R(PT0AD) & (plus | minus)) == want[i], "ch %u step %u: bridge %02x, want %02x", ch, i, R(PT0AD) & (plus | minus), want[i]);
            CHECK((R(PT0AD) & 0x0FU) == 0x0FU, "ch %u step %u: other pins disturbed", ch, i);
            for (k = 0; k < lock_seq_n; k++) {
                CHECK((lock_seq[k] & (plus | minus)) != (plus | minus), "ch %u step %u: both bridge sides on at once (write %u)", ch, i, k);
            }
        }
        s12g96_host_write_hook = 0;
        /* sense: the pin reads low when the lock's own switch says locked */
        R(PTIJ) = 0xFFU;
        CHECK(hal_lock_sense(ch) == HAL_LOCK_UNLOCKED, "ch %u sense high reads locked", ch);
        R(PTIJ) = (uint8_t)~(ch ? BIT(6) : BIT(4));
        CHECK(hal_lock_sense(ch) == HAL_LOCK_LOCKED, "ch %u sense low reads unlocked", ch);
        R(PTIJ) = (uint8_t)(0xFFU & ~(ch ? BIT(4) : BIT(6)));   /* the other channel's pin low: no effect */
        CHECK(hal_lock_sense(ch) == HAL_LOCK_UNLOCKED, "ch %u reads the other channel's pin", ch);
    }
    after_init();
    hal_vmu_wakeup_set(true);
    CHECK((R(PTJ) & BIT(2)) != 0 && (R(PTJ) & (BIT(0) | BIT(1))) == (BIT(0) | BIT(1)), "wake line on, LIN enables kept");
    hal_vmu_wakeup_set(false);
    CHECK((R(PTJ) & BIT(2)) == 0, "wake line off");
}

static void test_adc_sample(void) {
    struct { uint8_t (*fn)(uint8_t); uint8_t ch; uint8_t an; } cases[] = {
        { hal_pilot_sample, 0, 0 }, { hal_pilot_sample, 1, 1 }, { hal_prox_sample, 0, 2 }, { hal_prox_sample, 1, 3 } };
    unsigned i;
    after_init();
    for (i = 0; i < 4; i++) {
        uint8_t v;
        R(ATDSTAT0) = S12G_ATDSTAT0_SCF;
        S12G_ATDDR0 = (uint16_t)(0x1000U + i * 0x0100U + 0x34U);   /* left justified: the 8-bit result is the high byte */
        v = cases[i].fn(cases[i].ch);
        CHECK(R(ATDCTL5) == cases[i].an, "case %u: channel written %u, want %u", i, R(ATDCTL5), cases[i].an);
        CHECK(v == (uint8_t)(0x10U + i), "case %u: result %02x", i, v);
    }
    /* no conversion complete: the wait ends anyway (a bounded wait), it does not hang */
    R(ATDSTAT0) = 0;
    (void)hal_pilot_sample(0);
    CHECK(true, "bounded");
}

static void test_edge_and_window(void) {
    after_init();
    R(PPSP) = 0;
    R(PIEP) = 0;
    hal_pilot_edge_arm(0, true);
    CHECK((R(PPSP) & BIT(2)) != 0 && (R(PIEP) & BIT(2)) != 0 && (R(PIEP) & BIT(3)) == 0, "arm A rising");
    CHECK(R(PIFP) == (BIT(2) | BIT(3)), "stale flags of both channels not cleared (write 1): %02x", R(PIFP));
    hal_pilot_edge_arm(1, false);
    CHECK((R(PPSP) & BIT(3)) == 0 && (R(PIEP) & BIT(3)) != 0 && (R(PIEP) & BIT(2)) != 0, "arm B falling leaves A armed");
    CHECK((R(PPSP) & BIT(2)) != 0, "arming B changed A's polarity");
    hal_pilot_edge_disarm(0);
    CHECK((R(PIEP) & BIT(2)) == 0 && (R(PIEP) & BIT(3)) != 0, "disarm A");
    hal_pilot_edge_disarm(1);
    CHECK(R(PIEP) == 0, "disarm B");
    /* the 1.3 ms window: 31200 counts at 24 MHz */
    R(TIE) = 0;
    S12G_TCNT = 40000U;
    hal_pilot_window_restart();
    CHECK(S12G_TC1 == (uint16_t)(40000U + 31200U), "window compare value %u", S12G_TC1);
    CHECK(R(TFLG1) == BIT(1), "window flag not cleared with a write of 1 to its own bit only: %02x", R(TFLG1));
    CHECK((R(TIE) & BIT(1)) != 0, "window interrupt not enabled");
    CHECK(((uint32_t)31200UL * 1000000UL) / hal_counter_hz() == 1300UL, "window is not 1.3 ms of the counter");
    hal_delay_us(6);
    CHECK(s12g96_host_delay_us == 6, "delay");
}

static void test_services(void) {
    after_init();
    /* periodic interrupt */
    R(CPMUFLG) = 0;
    {   /* the longest run of the tick, over a wrap of the timer too; a shorter one does not lower it */
        extern uint16_t port_tick_run_max, port_tick_run_max_op;
        unsigned calls = tick_calls;
        port_tick_run_max = 0;
        S12G_TCNT = 65000U; tick_takes = 1000U; s12g96_rti_service();
        CHECK(port_tick_run_max == 1000U, "the tick took 1000 counts, measured %u", (unsigned)port_tick_run_max);
        tick_takes = 10U; s12g96_rti_service();
        CHECK(port_tick_run_max == 1000U, "a shorter tick changed the longest one to %u", (unsigned)port_tick_run_max);
        CHECK(port_tick_run_max_op == 0U, "a tick outside Operation counted as one in it: %u", (unsigned)port_tick_run_max_op);
        in_op = true; tick_takes = 300U; s12g96_rti_service(); in_op = false;
        CHECK(port_tick_run_max_op == 300U && port_tick_run_max == 1000U, "in Operation %u, overall %u", (unsigned)port_tick_run_max_op, (unsigned)port_tick_run_max);
        tick_takes = 0U; tick_calls = calls;
    }
    s12g96_rti_service();
    CHECK(tick_calls == 1 && R(CPMUFLG) == S12G_CPMUFLG_RTIF, "rti: tick %u, flag write %02x (only the RTI flag, written as 1)", tick_calls, R(CPMUFLG));
    /* window compare */
    s12g96_tim1_service();
    CHECK(window_calls == 1 && R(TFLG1) == BIT(1), "window service");
    /* pilot edges: both flagged and enabled, A armed for rising, B for falling */
    R(PIEP) = BIT(2) | BIT(3);
    R(PIFP) = BIT(2) | BIT(3);
    R(PPSP) = BIT(2);
    S12G_TCNT = 777;
    edge_calls = 0;
    s12g96_portp_service();
    CHECK(edge_calls == 2, "edges reported: %u", edge_calls);
    CHECK(edges[0].ch == 0 && edges[0].rising && edges[0].counter == 777, "edge 0: ch %u rising %d counter %u", edges[0].ch, edges[0].rising, edges[0].counter);
    CHECK(edges[1].ch == 1 && !edges[1].rising && edges[1].counter == 777, "edge 1: ch %u rising %d", edges[1].ch, edges[1].rising);
    CHECK(R(PIFP) == (BIT(2) | BIT(3)), "handled flags not cleared by writing 1 to them: %02x", R(PIFP));
    /* a flag whose interrupt is not enabled is not reported and not cleared */
    R(PIEP) = BIT(2);
    R(PIFP) = BIT(2) | BIT(3) | BIT(5);
    edge_calls = 0;
    s12g96_portp_service();
    CHECK(edge_calls == 1 && edges[0].ch == 0, "only the enabled channel is reported");
    CHECK(R(PIFP) == BIT(2), "cleared more than it handled: %02x", R(PIFP));
}

/* What the edge's service says about how long the edge may have waited. All times in us; the LIN driver's tick is due every 500 us from `lin_us` on */
static void now_is(unsigned long us, unsigned long lin_us) {
    R(TC0) = (uint16_t)((lin_us + ((us - lin_us) / 500UL + 1UL) * 500UL) * 24UL);      /* the driver has set it to the next one */
    R(TCNT) = (uint16_t)(us * 24UL);
}
static uint16_t late_at(unsigned long us, unsigned long lin_us) {
    now_is(us, lin_us); R(PIEP) = R(PIFP) = R(PPSP) = BIT(2);
    edge_calls = 0; s12g96_portp_service();
    CHECK(edge_calls == 1 && edges[0].counter == (uint16_t)(us * 24UL), "the edge's time is not the counter's");
    return edges[0].late;
}
static void test_late_edges(void) {
    uint16_t late;
    after_init();
    tick_takes = 60U * 24U;
    now_is(1000, 700); s12g96_rti_service();                 /* our tick from 1000 to 1060 */
    late = late_at(1063, 700);  CHECK(late == 66U * 24U, "right after the tick: %u counts, not from its start on", late);
    late = late_at(1099, 700);  CHECK(late == 102U * 24U, "the LIN tick may have run between the tick and the edge: %u counts", late);
    late = late_at(1101, 700);  CHECK(late == 0U, "long after the tick, no LIN tick near: %u counts", late);
    late = late_at(1220, 700);  CHECK(late == 23U * 24U, "20 us after a LIN tick was due: %u counts", late);
    late = late_at(1241, 700);  CHECK(late == 0U, "41 us after a LIN tick was due: %u counts", late);
    now_is(2000, 1470); s12g96_rti_service();                /* a LIN tick at 1970, ours right after it */
    late = late_at(2063, 1470); CHECK(late == 96U * 24U, "a LIN tick and then ours, without a gap: %u counts, not from the LIN tick on", late);
    now_is(2700, 1300); s12g96_tim1_service(); CHECK(late_at(2712, 1300) != 0U, "after the window's service");
    tick_takes = 0;
}

extern void (*s12g96_host_before_mask)(void);
static void tick_prints(void) { s12g96_host_before_mask = NULL; (void)hal_console_putc('T'); }
/* the tick prints just before the main loop queues a character: both go out, in that order */
static void test_console_from_the_tick(void) {
    char out[8];
    unsigned n = 0;
    after_init();
    s12g96_host_before_mask = tick_prints;
    CHECK(hal_console_putc('m'), "queue refuses early");
    while (n < sizeof out && (R(SCI2CR2) & S12G_SCI_CR2_TIE) != 0) {
        R(SCI2SR1) |= S12G_SCI_SR1_TDRE;
        s12g96_sci2_service();
        if (R(SCI2CR2) & S12G_SCI_CR2_TIE) out[n++] = (char)R(SCI2DRL);
    }
    CHECK(n == 2U && out[0] == 'T' && out[1] == 'm', "the tick's text and the main loop's: %u characters", n);
}

static void test_console(void) {
    unsigned i;
    after_init();
    CHECK(hal_console_putc('h') && hal_console_putc('i'), "queue refuses early");
    CHECK((R(SCI2CR2) & S12G_SCI_CR2_TIE) != 0, "transmit interrupt not enabled by a queued character");
    R(SCI2SR1) = S12G_SCI_SR1_TDRE;
    s12g96_sci2_service();
    CHECK(R(SCI2DRL) == 'h', "first byte sent: %02x", R(SCI2DRL));
    s12g96_sci2_service();
    CHECK(R(SCI2DRL) == 'i', "second byte sent: %02x", R(SCI2DRL));
    s12g96_sci2_service();
    CHECK((R(SCI2CR2) & S12G_SCI_CR2_TIE) == 0, "transmit interrupt left on with an empty queue");
    /* receive */
    R(SCI2SR1) = S12G_SCI_SR1_RDRF;
    R(SCI2DRL) = 'x';
    s12g96_sci2_service();
    CHECK(rx_calls == 1 && rx_chars[0] == 'x', "receive: %u calls", rx_calls);
    /* the queue holds 255 and then refuses (and does not overwrite) */
    after_init();
    for (i = 0; i < 255; i++) CHECK(hal_console_putc((char)('a' + i % 26)), "queue refused character %u", i);
    CHECK(!hal_console_putc('!'), "a full queue accepted a character");
    R(SCI2SR1) = S12G_SCI_SR1_TDRE;
    s12g96_sci2_service();
    CHECK(R(SCI2DRL) == 'a', "oldest character first");
    CHECK(s12g96_host_i_masked == 0, "interrupt mask left unbalanced");
}

static void test_atomics(void) {
    volatile uint8_t flags = 0;
    after_init();
    CHECK(hal_test_and_set(&flags, 0x04) && flags == 0x04, "first claim");
    CHECK(!hal_test_and_set(&flags, 0x04) && flags == 0x04, "second claim fails");
    CHECK(hal_test_and_set(&flags, 0x08) && flags == 0x0C, "other bit");
    hal_set_bits(&flags, 0x80);
    CHECK(flags == 0x8C, "set bits");
    CHECK(s12g96_host_i_masked == 0, "mask restored");
    {
        hal_irq_state_t outer = hal_irq_save();
        hal_irq_state_t inner = hal_irq_save();
        CHECK(outer == 0 && inner == 1 && s12g96_host_i_masked == 1, "nested save");
        hal_irq_restore(inner);
        CHECK(s12g96_host_i_masked == 1, "inner restore must leave interrupts masked");
        hal_irq_restore(outer);
        CHECK(s12g96_host_i_masked == 0, "outer restore unmasks");
    }
}

static void test_identity(void) {
    int i;
    for (i = 0; i < (int)HAL_IDENTITY_COUNT; i++) {
        const char *s = hal_identity_string((hal_identity_t)i);
        CHECK(s != 0 && s[0] != 0, "identity string %d missing", i);
    }
    CHECK(hal_identity_string(HAL_IDENTITY_COUNT) == 0, "out of range must be none");
    for (i = 0; i < (int)HAL_TIME_COUNT; i++) {   /* the reference identity has no times: Not Available in all seven bytes */
        uint8_t t[HAL_CERT_TIME_BYTES + 1], k, set = 0;
        for (k = 0; k <= HAL_CERT_TIME_BYTES; k++) t[k] = 0x5A;
        hal_certification_time((hal_cert_time_t)i, t);
        for (k = 0; k < HAL_CERT_TIME_BYTES; k++) if (t[k] == 0xFF) set++;
        CHECK(set == HAL_CERT_TIME_BYTES && t[HAL_CERT_TIME_BYTES] == 0x5A, "certification time %d", i);
    }
}

/* the trap: every output at the level a reset leaves it, then a watchdog reset requested at once */
static void test_trap(void) {
#ifdef EV_CONFIG
    const uint8_t driving = 0;                             /* the EV has no pilot output */
#else
    const uint8_t driving = BIT(4) | BIT(5);
#endif
    after_init();
    /* a part that is driving everything: contactors closed / state C, lock driven, both pilots in PWM */
    hal_contactor_set(0, true);
    hal_contactor_set(1, true);
    hal_ev_state_set(0, 'C');
    hal_ev_state_set(1, 'C');
    hal_lock_drive(0, HAL_LOCK_LOCK);
    hal_lock_drive(1, HAL_LOCK_UNLOCK);
    hal_pilot_drive(0, HAL_PILOT_PWM, 50);
    hal_pilot_drive(1, HAL_PILOT_PWM, 30);
#ifdef EV_CONFIG
    R(PT0AD) = (uint8_t)(R(PT0AD) & ~(BIT(1) | BIT(2)));  /* whatever the enables are, the EV's trap switches both pilot switches off (high) */
#else
    R(PT0AD) = (uint8_t)(R(PT0AD) | BIT(1) | BIT(2));     /* in the SE the two pilot-switch enable pins are not the trap's to change */
#endif
    s12g96_cop_feed();
    CHECK(R(PTT) != 0 && (R(PT0AD) & 0xF0U) != 0 && (R(PWME) & (BIT(4) | BIT(5))) == driving, "the trap test must start from a driving part (PTT %02x PT0AD %02x PWME %02x)", R(PTT), R(PT0AD), R(PWME));
    CHECK(R(CPMUARMCOP) == 0xAAU, "the watchdog was just serviced (CPMUARMCOP %02x)", R(CPMUARMCOP));
    s12g96_trap_service();
    CHECK(R(PTT) == 0, "port T not low after the trap: PTT %02x", R(PTT));
    CHECK((R(PT0AD) & 0xF0U) == 0, "the lock bridge is not coasting after the trap: PT0AD %02x", R(PT0AD));
    CHECK((R(PT0AD) & (BIT(1) | BIT(2))) == (BIT(1) | BIT(2)), "after the trap the pilot-switch enables are not high (EV: off; SE: as they were): PT0AD %02x", R(PT0AD));
    CHECK((R(PWME) & (BIT(4) | BIT(5))) == 0, "a pilot PWM still runs after the trap: PWME %02x", R(PWME));
    CHECK((R(PTP) & (BIT(4) | BIT(5))) == driving && (R(DDRP) & (BIT(4) | BIT(5))) == driving, "after the trap the SE's pilot pins are high and the EV's are inputs: PTP %02x DDRP %02x", R(PTP), R(DDRP));
    CHECK(R(CPMUARMCOP) != 0x55U && R(CPMUARMCOP) != 0xAAU, "the last watchdog write is %02x: only a value other than $55 and $AA resets the part", R(CPMUARMCOP));
    CHECK(s12g96_host_i_masked == 0, "the trap must not touch the interrupt mask bookkeeping");
}

static void test_reset_cause(void) {
    /* PORF or LVRF set: a power-on or low-voltage reset; neither: a system reset (watchdog, clock monitor, illegal address, pin). The function writes 1 to the
       three reset flags alone (write-1-to-clear: writing 0 to RTIF, LOCKIF and OSCIF leaves them; the register file keeps what was written) */
    static const struct { uint8_t flags, want; } cases[] = {
        { 0x40U, LINCP_RESET_POWER_ON }, { 0x20U, LINCP_RESET_POWER_ON }, { 0x60U, LINCP_RESET_POWER_ON }, { 0x00U, LINCP_RESET_SYSTEM },
        { 0x04U, LINCP_RESET_SYSTEM }, { 0x88U, LINCP_RESET_SYSTEM }, { 0xC8U, LINCP_RESET_POWER_ON },
    };
    unsigned i;
    for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        uint8_t got;
        R(CPMUFLG) = cases[i].flags;
        got = s12g96_reset_cause();
        CHECK(got == cases[i].want, "CPMUFLG %02x: cause %u, want %u", cases[i].flags, got, cases[i].want);
        CHECK(R(CPMUFLG) == (uint8_t)(S12G_CPMUFLG_PORF | S12G_CPMUFLG_LVRF | S12G_CPMUFLG_ILAF), "CPMUFLG %02x: the write was %02x, want the three reset flags alone", cases[i].flags, R(CPMUFLG));
    }
}

int main(void) {
    test_clock_and_timebase();
    test_io_safe_state();
    test_adc_pwm_timer_configuration();
    test_pilot_drive();
    test_late_edges();
    test_ev_state_and_contactor();
    test_lock_drive_and_sense();
    test_adc_sample();
    test_edge_and_window();
    test_services();
    test_console();
    test_console_from_the_tick();
    test_atomics();
    test_identity();
    test_trap();
    test_reset_cause();
    printf("S12G96 HAL: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
