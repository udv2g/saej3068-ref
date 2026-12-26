/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * Host test of the XET256 port's HAL (ports/s12xet256/src): the HAL is compiled against a register file (a byte array the test owns), the functions are
 * called, and the register contents are judged. Expected values are derived from the registers by the S12XE manual's formulas (clock, RTI, COP, PWM, ATD,
 * counter) or are the board's pin list written out here again as plain numbers, not read back from the implementation's own constants.
 *
 * The program is started by the board's loader, not by a reset, so every test starts from a register file full of leftovers (a pattern, every interrupt
 * enable of an earlier program on) and judges what the start-up made of it: what it must set, what it must switch off, and what it must leave alone.
 *
 * What this cannot show: that the registers do what the manual says on a part (flag clearing, PLL lock), or what the loader really leaves: that is the bench's job.
 */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include "hal.h"
#include "lincp.h"
#include "s12xet256_regs.h"
#include "s12xet256_bits.h"
#include "s12xet256_port.h"

extern volatile uint8_t s12xet256_host_handshake[16];
extern volatile uint8_t s12xet256_host_guard[8];
extern uint8_t s12xet256_host_i_masked;
extern uint32_t s12xet256_host_delay_us;
extern void (*s12xet256_host_write_hook)(const volatile uint8_t *reg, uint8_t value);
extern void (*s12xet256_host_int_hook)(uint8_t cfaddr, uint8_t index, uint8_t data);
extern volatile bool s12xet256_contactor_closed;
extern volatile uint8_t s12xet256_copctl;

static int checks, failures;
#define CHECK(cond, ...) do { checks++; if (!(cond)) { failures++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

#ifdef BOARD_PILOT_DETECT_PP2
#define DET 2U          /* PP2: the reworked board */
#else
#define DET 1U          /* PP1 */
#endif

/* ---- what the HAL calls back --------------------------------------------------------------------------------------------------------- */
static unsigned tick_calls, window_calls, edge_calls, rx_calls;
static struct { uint8_t ch; bool rising; uint16_t counter, late; } edges[8];
static char rx_chars[128];
static bool in_op;
bool lincp_in_operation(void) { return in_op; }
static uint16_t tick_takes;   /* counts of the timer that the stand-in for the tick takes */
void lincp_tick(void) { tick_calls++; S12XE_TCNT = (uint16_t)(S12XE_TCNT + tick_takes); }
void lincp_pilot_window_expired(void) { window_calls++; }
void lincp_pilot_edge(uint8_t ch, bool rising, uint16_t counter, uint16_t late) {
    if (edge_calls < 8) { edges[edge_calls].ch = ch; edges[edge_calls].rising = rising; edges[edge_calls].counter = counter; edges[edge_calls].late = late; }
    edge_calls++;
}
void lincp_console_rx(uint8_t c) { if (rx_calls < sizeof rx_chars) rx_chars[rx_calls] = (char)c; rx_calls++; }

static struct { uint8_t cfaddr, index, data; } routes[16];
static unsigned route_n;
static void int_hook(uint8_t cfaddr, uint8_t index, uint8_t data) {
    if (route_n < 16) { routes[route_n].cfaddr = cfaddr; routes[route_n].index = index; routes[route_n].data = data; }
    route_n++;
}

#define R(reg) (S12XE_##reg)
#define BIT(n) ((uint8_t)(1U << (n)))

static uint8_t before[0x400];
static uint8_t handshake_before[16];

/* the register file as an earlier program might leave it: a pattern in every byte, every interrupt enable of interest on */
static void leftovers(void) {
    unsigned i;
    for (i = 0; i < 0x400; i++) s12xet256_regfile[i] = (uint8_t)(i * 37U + 11U);
    R(CRGINT) = 0xFFU; R(TIE) = 0xFFU; R(PIEP) = 0xFFU; R(PIEH) = 0xFFU; R(PIEJ) = 0xFFU; R(PITINTE) = 0xFFU; R(PITCE) = 0xFFU; R(ATDCTL2) = 0xFFU;
    R(SCI0CR2) = 0xFFU; R(SCI1CR2) = 0xFFU; R(SCI2CR2) = 0xFFU; R(SCI4CR2) = 0xFFU; R(SCI4SR2) = 0x80U;  /* AMAP left on */
    R(IVBR) = 0x3FU;                                     /* the loader's own base */
    R(CLKSEL) = S12XE_CLKSEL_PLLSEL;                     /* the PLL selected, with whatever dividers */
    R(CRGFLG) = S12XE_CRGFLG_LOCK;                       /* what the part reports once the PLL has locked */
    for (i = 0; i < 16; i++) s12xet256_host_handshake[i] = (uint8_t)(0xA4U + i);
}

static void fresh(void) {
    leftovers();
    s12xet256_host_i_masked = 1;                         /* the entry masks interrupts first */
    s12xet256_host_delay_us = 0;
    s12xet256_host_write_hook = 0;
    s12xet256_host_int_hook = int_hook;
    route_n = 0;
    tick_calls = window_calls = edge_calls = rx_calls = 0;
    memset(rx_chars, 0, sizeof rx_chars);
}

static void after_init(void) {
    fresh();
    memcpy(before, (const void *)s12xet256_regfile, sizeof before);
    memcpy(handshake_before, (const void *)s12xet256_host_handshake, sizeof handshake_before);
    s12xet256_hw_init();
    s12xet256_host_int_hook = 0;
    s12xet256_host_i_masked = 0;                         /* as main does after lincp_init */
}

#define WAS(reg) (before[S12XE_##reg##_ADDR])

static uint32_t bus_hz_from_registers(void) {
    uint32_t syndiv = R(SYNR) & S12XE_SYNR_SYNDIV_MASK, refdiv = R(REFDV) & S12XE_REFDV_REFDIV_MASK, postdiv = R(POSTDIV) & S12XE_POSTDIV_POSTDIV_MASK;
    uint32_t fvco = 2UL * 12000000UL * (syndiv + 1UL) / (refdiv + 1UL);          /* 11.3.2.1, a 12 MHz crystal */
    uint32_t fpll = postdiv ? fvco / (2UL * postdiv) : fvco;                       /* 11.3.2.3: POSTDIV 0 divides by one */
    return fpll / 2UL;                                                             /* fBUS = fPLL / 2 */
}

static void test_clock_and_timebase(void) {
    uint32_t fref, fvco, bus;
    unsigned reffrq, vcofrq, i;
    after_init();
    fref = 12000000UL / ((uint32_t)(R(REFDV) & S12XE_REFDV_REFDIV_MASK) + 1UL);
    fvco = 2UL * 12000000UL * ((uint32_t)(R(SYNR) & S12XE_SYNR_SYNDIV_MASK) + 1UL) / ((uint32_t)(R(REFDV) & S12XE_REFDV_REFDIV_MASK) + 1UL);
    bus = bus_hz_from_registers();
    CHECK(bus == 48000000UL, "bus clock from the divider registers is %lu Hz", (unsigned long)bus);
    reffrq = (R(REFDV) & S12XE_REFDV_REFFRQ_MASK) >> S12XE_REFDV_REFFRQ_SHIFT;
    CHECK(reffrq == (fref > 12000000UL ? 3U : fref > 6000000UL ? 2U : fref > 2000000UL ? 1U : 0U), "REFFRQ %u does not fit fREF %lu (Table 11-3)", reffrq, (unsigned long)fref);
    vcofrq = (R(SYNR) & S12XE_SYNR_VCOFRQ_MASK) >> S12XE_SYNR_VCOFRQ_SHIFT;
    CHECK(vcofrq == (fvco > 80000000UL ? 3U : fvco > 48000000UL ? 1U : 0U), "VCOFRQ %u does not fit fVCO %lu (Table 11-2)", vcofrq, (unsigned long)fvco);
    CHECK((R(CLKSEL) & S12XE_CLKSEL_PLLSEL) != 0, "the PLL is not selected");
    CHECK(R(PLLCTL) == (S12XE_PLLCTL_CME | S12XE_PLLCTL_PLLON | S12XE_PLLCTL_SCME), "PLLCTL %02x: clock monitor, PLL on, self-clock mode, no modulation", R(PLLCTL));
    /* the RTI: Table 11-11, RTDEC = 1, RTR[6:4] = 000 (x 1000), RTR[3:0] + 1 */
    CHECK((R(RTICTL) & S12XE_RTICTL_RTDEC) != 0 && (R(RTICTL) & 0x70U) == 0, "RTI not decimal with the 10^3 base");
    {
        uint32_t cycles = ((uint32_t)(R(RTICTL) & 0x0FU) + 1UL) * 1000UL;
        CHECK(cycles * 1000000UL / 12000000UL == 1000UL, "RTI period is %lu us", (unsigned long)(cycles * 1000000UL / 12000000UL));
        CHECK(hal_tick_period_us() == cycles * 1000000UL / 12000000UL, "hal_tick_period_us() disagrees with the register");
    }
    CHECK(R(CRGINT) == S12XE_CRGINT_RTIE, "CRGINT %02x: the RTI's interrupt alone", R(CRGINT));
    /* the watchdog: Table 11-13, CR = 110: 2^23 cycles of the 12 MHz oscillator */
    CHECK((R(COPCTL) & 0x07U) == 6U && (R(COPCTL) & S12XE_COPCTL_WCOP) == 0, "COPCTL %02x: CR 110, no window", R(COPCTL));
    CHECK(s12xet256_copctl == R(COPCTL), "COPCTL not read back");
    /* the counter: TSCR2 PR = 1, bus / 2 */
    CHECK((R(TSCR1) & (S12XE_TSCR1_TEN | S12XE_TSCR1_PRNT)) == S12XE_TSCR1_TEN, "TSCR1 %02x: counting, legacy prescaler", R(TSCR1));
    CHECK(bus / (1UL << ((R(TSCR2) & S12XE_TSCR2_PR_MASK) >> S12XE_TSCR2_PR_SHIFT)) == 24000000UL, "counter not at 24 MHz");
    CHECK(hal_counter_hz() == 24000000UL, "hal_counter_hz() %lu", (unsigned long)hal_counter_hz());
    /* the tick: 12 000 oscillator cycles = 1000 us. The HAL computes in uint32_t, so this host run wraps where the part would (finding T1, 2026-12-20: 284) */
    CHECK(hal_tick_period_us() == 1000UL, "hal_tick_period_us() %lu, not 1000", (unsigned long)hal_tick_period_us());
    CHECK((R(TSCR2) & S12XE_TSCR2_TOI) == 0, "overflow interrupt on");
    /* vectors and routing: IVBR 0x7F; the port's four vectors to the CPU at level 1 (RTI 0xF0, port P 0x8E, ECT channel 3 0xE8, SCI4 0x86: Table 1-14) */
    CHECK(R(IVBR) == 0x7FU, "IVBR %02x", R(IVBR));
    {
        static const uint8_t want[4][2] = { {0xF0U, 0}, {0x80U, 7}, {0xE0U, 4}, {0x80U, 3} };
        fresh();
        s12xet256_hw_init();
        CHECK(route_n == 4, "%u routes written", route_n);
        for (i = 0; i < 4 && i < route_n; i++) {
            CHECK(routes[i].cfaddr == want[i][0] && routes[i].index == want[i][1] && routes[i].data == 0x01U,
                  "route %u: CFADDR %02x CFDATA%u = %02x", i, routes[i].cfaddr, routes[i].index, routes[i].data);
        }
        s12xet256_host_int_hook = 0;
    }
}

static void test_leftover_interrupt_sources_are_off(void) {
    after_init();
    CHECK(R(TIE) == 0 && R(PIEP) == 0 && R(PIEH) == 0 && R(PIEJ) == 0, "timer or port interrupts left on: TIE %02x PIEP %02x PIEH %02x PIEJ %02x", R(TIE), R(PIEP), R(PIEH), R(PIEJ));
    CHECK(R(PITINTE) == 0 && R(PITCE) == 0, "PIT left on: PITINTE %02x PITCE %02x", R(PITINTE), R(PITCE));
    CHECK(R(ATDCTL2) == 0, "ATD interrupts left on");
    CHECK(R(SCI0CR2) == 0 && R(SCI1CR2) == 0 && R(SCI2CR2) == 0, "SCI0-2 left on: %02x %02x %02x", R(SCI0CR2), R(SCI1CR2), R(SCI2CR2));
    CHECK(R(SCI4CR2) == (S12XE_SCI_CR2_TE | S12XE_SCI_CR2_RE | S12XE_SCI_CR2_RIE), "SCI4CR2 %02x", R(SCI4CR2));
    CHECK((R(SCI4SR2) & S12XE_SCI_SR2_AMAP) == 0, "SCI4 left on its alternative registers");
}

static void test_io_safe_state(void) {
    after_init();
    /* port K: PK5 on, the LEDs PK3..PK0 off and outputs, PK7 an input, the pull-ups on */
    CHECK((R(PORTK) & BIT(5)) != 0 && (R(DDRK) & BIT(5)) != 0, "3.3 V rail not on");
    CHECK((R(PORTK) & 0x0FU) == 0 && (R(DDRK) & 0x0FU) == 0x0FU, "LEDs: PORTK %02x DDRK %02x", R(PORTK), R(DDRK));
    CHECK((R(DDRK) & BIT(7)) == 0, "PK7 not an input");
    CHECK((R(PUCR) & S12XE_PUCR_PUPKE) != 0, "port K pull-ups off");
    /* port E: PE2 on; PE3 as found (no BOARD_PE3_DRIVE_HIGH) */
    CHECK((R(PORTE) & BIT(2)) != 0 && (R(DDRE) & BIT(2)) != 0, "pilot supply not on");
#ifdef BOARD_PE3_DRIVE_HIGH
    CHECK((R(PORTE) & BIT(3)) != 0 && (R(DDRE) & BIT(3)) != 0, "PE3 not driven high");
#else
    CHECK((R(PORTE) & BIT(3)) == (WAS(PORTE) & BIT(3)) && (R(DDRE) & BIT(3)) == (WAS(DDRE) & BIT(3)), "PE3 changed: the loader's setting must stay");
#endif
    /* port A: PA2, PA3 low outputs; PA0, PA1 inputs; the rest as found */
    CHECK((R(PORTA) & (BIT(2) | BIT(3))) == 0 && (R(DDRA) & (BIT(2) | BIT(3))) == (BIT(2) | BIT(3)), "EV state pins not low outputs");
    CHECK((R(DDRA) & (BIT(0) | BIT(1))) == 0, "PA0/PA1 not inputs");
    CHECK((R(DDRA) & 0xF0U) == (WAS(DDRA) & 0xF0U) && (R(PORTA) & 0xF3U) == (WAS(PORTA) & 0xF3U), "port A: other pins changed");
    /* port T all inputs; port B not touched */
    CHECK(R(DDRT) == 0, "DDRT %02x: every port T pin an input", R(DDRT));
    CHECK(R(PORTB) == WAS(PORTB) && R(DDRB) == WAS(DDRB), "port B changed");
    /* port P */
#ifdef EV_CONFIG
    CHECK(R(DDRP) == 0, "EV: DDRP %02x, every port P pin an input", R(DDRP));
#else
    CHECK(R(DDRP) == BIT(6) && (R(PTP) & BIT(6)) != 0, "SE: PP6 high, the only output (DDRP %02x)", R(DDRP));
#endif
    CHECK((R(PWME) & BIT(6)) == 0, "the pilot PWM runs at start");
    CHECK(R(PERP) == 0, "pull devices on port P");
    /* port H: PH0, PH1, PH4 inputs with pull-ups; PH3 as found */
    CHECK((R(DDRH) & (BIT(0) | BIT(1) | BIT(4))) == 0 && (R(PERH) & (BIT(0) | BIT(1) | BIT(4))) == (BIT(0) | BIT(1) | BIT(4)), "port H inputs");
    /* PH3 drives the prox pull-up (low = on): on in the EV, off in the SE, unless the build says otherwise */
#if defined(BOARD_PROX_PULLUP_ON) || (defined(EV_CONFIG) && !defined(BOARD_PROX_PULLUP_OFF))
    CHECK((R(DDRH) & BIT(3)) != 0 && (R(PTH) & BIT(3)) == 0, "PH3 not driven low (pull-up on)");
#else
    CHECK((R(DDRH) & BIT(3)) != 0 && (R(PTH) & BIT(3)) != 0, "PH3 not driven high (pull-up off)");
#endif
    CHECK((R(DDRH) & 0xC4U) == (WAS(DDRH) & 0xC4U), "port H: other pins changed");
    CHECK((R(PERJ) & BIT(0)) != 0, "no pull-up on the LIN receive pin");
    /* port AD0: AN15 an input with its pull-up; PAD08 (the loader's DIP1) untouched; AN0 and AN3 inputs */
    CHECK((R(DDR0AD0) & BIT(7)) == 0 && (R(PER0AD0) & BIT(7)) != 0, "LIN enable not held by its pull-up");
    CHECK((R(DDR0AD0) & BIT(0)) == (WAS(DDR0AD0) & BIT(0)) && (R(PER0AD0) & BIT(0)) == (WAS(PER0AD0) & BIT(0)) && R(PT0AD0) == WAS(PT0AD0), "PAD08 touched");
    CHECK((R(DDR1AD0) & (BIT(0) | BIT(3))) == 0, "AN0/AN3 not inputs");
    /* the loader's handshake bytes: never touched by the start-up */
    CHECK(memcmp((const void *)s12xet256_host_handshake, handshake_before, 16) == 0, "the handshake bytes changed");
}

static void test_adc_pwm_console_configuration(void) {
    uint32_t bus;
    after_init();
    bus = bus_hz_from_registers();
    CHECK(((R(ATDCTL1) & S12XE_ATDCTL1_SRES_MASK) >> S12XE_ATDCTL1_SRES_SHIFT) == 0 && (R(ATDCTL1) & S12XE_ATDCTL1_SMP_DIS) != 0, "ATD not 8 bit with discharge");
    CHECK(R(ATDCTL3) == S12XE_ATDCTL3_S1C, "ATDCTL3 %02x", R(ATDCTL3));
    CHECK(((R(ATDCTL4) & S12XE_ATDCTL4_SMP_MASK) >> S12XE_ATDCTL4_SMP_SHIFT) == 7, "sample time not the longest");
    {
        uint32_t atd = bus / (2UL * ((R(ATDCTL4) & S12XE_ATDCTL4_PRS_MASK) + 1UL));   /* 13.3.2.5: fATDCLK = fBUS / (2 (PRS + 1)) */
        CHECK(atd >= 250000UL && atd <= 8300000UL && atd == 4000000UL, "ATD clock %lu Hz", (unsigned long)atd);
    }
#ifndef EV_CONFIG
    {
        uint32_t b = bus >> ((R(PWMPRCLK) & S12XE_PWMPRCLK_PCKB_MASK) >> S12XE_PWMPRCLK_PCKB_SHIFT);   /* clock B = bus / 2^PCKB */
        uint32_t sb = b / (2UL * R(PWMSCLB));                                                          /* SB = B / (2 SCLB) */
        CHECK(R(PWMPER6) == 100 && sb / R(PWMPER6) == 1000UL, "pilot frequency %lu Hz, period %u", (unsigned long)(sb / R(PWMPER6)), R(PWMPER6));
        CHECK((R(PWMCLK) & BIT(6)) != 0 && (R(PWMPOL) & BIT(6)) != 0 && (R(PWMCAE) & BIT(6)) == 0, "channel 6: SB, high first, left aligned");
        CHECK((R(PWMPRCLK) & S12XE_PWMPRCLK_PCKA_MASK) == (WAS(PWMPRCLK) & S12XE_PWMPRCLK_PCKA_MASK), "clock A changed");
    }
#endif
    CHECK((R(TIOS) & BIT(3)) != 0 && (R(OCPD) & BIT(3)) != 0 && (R(TCTL2) & (S12XE_TCTL2_OM3 | S12XE_TCTL2_OL3)) == 0, "window channel: compare, pin disconnected");
    CHECK((R(TIOS) & (BIT(1) | BIT(2))) == (WAS(TIOS) & (BIT(1) | BIT(2))), "ECT channels 1 and 2 (on the detector's net) touched");
    CHECK(R(SCI4BDH) == 0 && R(SCI4BDL) == 26, "console divisor %u: 48 MHz / (16 x 115200) = 26.04", R(SCI4BDL));
}

static void test_pilot_drive(void) {
    after_init();
    R(PTP) = 0xFFU;
    R(DDRP) = 0;
    hal_pilot_drive(0, HAL_PILOT_LOW, 0);
#ifdef EV_CONFIG
    CHECK(R(PTP) == 0xFFU && R(DDRP) == 0 && (R(PWME) & BIT(6)) == 0, "EV: the pilot drive changed port P");
    hal_pilot_drive(0, HAL_PILOT_PWM, 50);
    CHECK((R(PWME) & BIT(6)) == 0, "EV: the pilot PWM started");
#else
    CHECK((R(PTP) & BIT(6)) == 0 && (R(DDRP) & BIT(6)) != 0 && (R(PWME) & BIT(6)) == 0, "LOW");
    CHECK((R(PTP) & (uint8_t)~BIT(6)) == (uint8_t)~BIT(6), "LOW touched another pin");
    hal_pilot_drive(0, HAL_PILOT_HIGH, 0);
    CHECK((R(PTP) & BIT(6)) != 0 && (R(PWME) & BIT(6)) == 0, "HIGH");
    hal_pilot_drive(0, HAL_PILOT_PWM, 30);
    CHECK(R(PWMDTY6) == 30 && (R(PWME) & BIT(6)) != 0, "PWM 30 %%: duty %u", R(PWMDTY6));
    hal_pilot_drive(0, HAL_PILOT_OFF, 0);
    CHECK((R(PWME) & BIT(6)) == 0 && R(PWMDTY6) == 30, "OFF");
    hal_pilot_drive(1, HAL_PILOT_PWM, 40);
    CHECK((R(PWME) & BIT(6)) == 0 && R(PWMDTY6) == 30, "a second channel does not exist");
#endif
    CHECK(s12xet256_host_i_masked == 0, "interrupt mask left unbalanced");
}

static void test_ev_state_contactor_led_lock(void) {
    after_init();
    R(PORTA) = 0xA5U;
    hal_ev_state_set(0, 'C');
    CHECK((R(PORTA) & 0x0CU) == 0x08U, "state C: PA3 alone (J3068 6.2.1.2, Table 6)");
    hal_ev_state_set(0, 'B');
    CHECK((R(PORTA) & 0x0CU) == 0x04U, "state B");
    hal_ev_state_set(0, 'A');
    CHECK((R(PORTA) & 0x0CU) == 0, "state A");
    CHECK((R(PORTA) & 0xF3U) == (0xA5U & 0xF3U), "the state touched other pins: %02x", R(PORTA));
    hal_ev_state_set(1, 'C');
    CHECK((R(PORTA) & 0x0CU) == 0, "a second channel does not exist");
    /* no relay output: the command is kept, no register changes */
    memcpy(before, (const void *)s12xet256_regfile, sizeof before);
    hal_contactor_set(0, true);
    CHECK(s12xet256_contactor_closed && memcmp(before, (const void *)s12xet256_regfile, sizeof before) == 0, "contactor closed: a register changed");
    hal_contactor_set(0, false);
    CHECK(!s12xet256_contactor_closed, "contactor open");
    hal_vmu_wakeup_set(true);
    hal_lock_drive(0, HAL_LOCK_LOCK);
    CHECK(memcmp(before, (const void *)s12xet256_regfile, sizeof before) == 0, "the wake line or the lock touched a register: the board has neither");
    CHECK(hal_lock_sense(0) == HAL_LOCK_NOT_KNOWN && !hal_stop_button(0), "no lock and no button on this board");
    /* the charge indicator: none unless the build names an LED */
    R(PORTK) = BIT(5);
    hal_charge_led_set(0, true);
#ifdef BOARD_CHARGE_LED
    CHECK(R(PORTK) == (BIT(5) | BIT(BOARD_CHARGE_LED)), "LED on: PORTK %02x", R(PORTK));
    hal_charge_led_set(0, false);
    CHECK(R(PORTK) == BIT(5), "LED off: PORTK %02x", R(PORTK));
#else
    CHECK(R(PORTK) == BIT(5), "an LED was driven: PORTK %02x", R(PORTK));
#endif
}

/* the board's reading of a level, from its divider (8 bits of 3.3 V); and the reference board's count for it (adc_constants.h) */
static uint8_t an00_of(double v_pilot) { double c = (0.09919 * v_pilot + 1.6906) / 3.3 * 256.0; return (uint8_t)(c > 255.0 ? 255 : (int)(c + 0.5)); }
static uint8_t an03_of(double v_prox) { double c = 0.648 * v_prox / 3.3 * 256.0; return (uint8_t)(c > 255.0 ? 255 : (int)(c + 0.5)); }

static void test_adc_sample(void) {
    static const struct { double v; uint8_t lo, hi; } pilot[] = {   /* the reference's bands: state A, B, C, D, E (0 V), F (-12 V) */
        { 12.0, 0xD7, 0xE7 }, { 9.0, 0xC0, 0xCF }, { 6.0, 0xA5, 0xBA }, { 3.0, 0x90, 0xA0 }, { 0.0, 0x77, 0x8A }, { -12.0, 0x17, 0x29 } };
    static const struct { double v; uint8_t lo, hi; } prox[] = {     /* nothing on PP (disconnected), J1772 480 ohm (S3 pressed), 150 ohm (latched) */
        { 4.90, 0xBD, 0xFF }, { 2.92, 0x6D, 0xB0 }, { 1.54, 0x38, 0x65 } };
    unsigned i;
    uint8_t v;
    after_init();
    R(ATDSTAT0) = S12XE_ATDSTAT0_SCF;
    for (i = 0; i < sizeof pilot / sizeof pilot[0]; i++) {
        uint8_t c = an00_of(pilot[i].v);
        int nominal = (int)(128.0 + pilot[i].v * 95.0 / 12.0 + (pilot[i].v < 0 ? -0.5 : 0.5));
        S12XE_ATDDR0 = (uint16_t)(c << 8);
        v = hal_pilot_sample(0);
        CHECK(R(ATDCTL5) == 0, "pilot channel %u", R(ATDCTL5));
#ifdef BOARD_ANALOG_RAW
        CHECK(v == c && nominal >= 0, "raw build: %02x, read %02x", v, c);
#else
        CHECK(v >= pilot[i].lo && v <= pilot[i].hi && v >= nominal - 1 && v <= nominal + 1, "pilot %+.0f V: read %u, gave %u, the reference's %d", pilot[i].v, c, v, nominal);
#endif
    }
    for (i = 0; i < sizeof prox / sizeof prox[0]; i++) {
        uint8_t c = an03_of(prox[i].v);
        int nominal = (int)(prox[i].v * 255.0 / 5.0 + 0.5);
        S12XE_ATDDR0 = (uint16_t)(c << 8);
        v = hal_prox_sample(0);
        CHECK(R(ATDCTL5) == 3, "prox channel %u", R(ATDCTL5));
#ifdef BOARD_ANALOG_RAW
        CHECK(v == c && nominal >= 0, "raw build: %02x, read %02x", v, c);
#else
        CHECK(v >= prox[i].lo && v <= prox[i].hi && v >= nominal - 1 && v <= nominal + 1, "prox %.2f V: read %u, gave %u, the reference's %d", prox[i].v, c, v, nominal);
#endif
    }
#ifndef BOARD_ANALOG_RAW
    S12XE_ATDDR0 = 0x0000U;
    CHECK(hal_pilot_sample(0) == 0, "the bottom of the scale");
    S12XE_ATDDR0 = 0xFF00U;
    CHECK(hal_prox_sample(0) == 255, "the top of the scale");
#endif
    R(ATDSTAT0) = 0;
    (void)hal_pilot_sample(0);
    CHECK(true, "bounded");
}

static void test_edge_and_window(void) {
    after_init();
    R(PPSP) = 0;
    R(PIEP) = 0;
    R(PIFP) = 0;
    hal_pilot_edge_arm(0, true);
    CHECK((R(PPSP) & BIT(DET)) != 0 && R(PIEP) == BIT(DET), "arm rising on PP%u: PPSP %02x PIEP %02x", DET, R(PPSP), R(PIEP));
    CHECK(R(PIFP) == BIT(DET), "stale flag not cleared with a write of its own bit: %02x", R(PIFP));
    hal_pilot_edge_arm(0, false);
    CHECK((R(PPSP) & BIT(DET)) == 0 && R(PIEP) == BIT(DET), "arm falling");
    hal_pilot_edge_disarm(0);
    CHECK(R(PIEP) == 0, "disarm");
    R(TIE) = 0;
    S12XE_TCNT = 40000U;
    hal_pilot_window_restart();
    CHECK(S12XE_TC3 == (uint16_t)(40000U + 31200U), "window compare %u", S12XE_TC3);
    CHECK(R(TFLG1) == BIT(3) && R(TIE) == BIT(3), "window flag and enable: TFLG1 %02x TIE %02x", R(TFLG1), R(TIE));
    CHECK(((uint32_t)31200UL * 1000000UL) / hal_counter_hz() == 1300UL, "window is not 1.3 ms of the counter");
    hal_delay_us(6);
    CHECK(s12xet256_host_delay_us == 6, "delay");
}

static void test_services(void) {
    after_init();
    R(CRGFLG) = 0;
    {   /* the longest run of the tick, over a wrap of the timer too; a shorter one does not lower it */
        extern uint16_t port_tick_run_max, port_tick_run_max_op;
        unsigned calls = tick_calls;
        port_tick_run_max = 0;
        S12XE_TCNT = 65000U; tick_takes = 1000U; s12xet256_rti_service();
        CHECK(port_tick_run_max == 1000U, "the tick took 1000 counts, measured %u", (unsigned)port_tick_run_max);
        tick_takes = 10U; s12xet256_rti_service();
        CHECK(port_tick_run_max == 1000U, "a shorter tick changed the longest one to %u", (unsigned)port_tick_run_max);
        CHECK(port_tick_run_max_op == 0U, "a tick outside Operation counted as one in it: %u", (unsigned)port_tick_run_max_op);
        in_op = true; tick_takes = 300U; s12xet256_rti_service(); in_op = false;
        CHECK(port_tick_run_max_op == 300U && port_tick_run_max == 1000U, "in Operation %u, overall %u", (unsigned)port_tick_run_max_op, (unsigned)port_tick_run_max);
        tick_takes = 0U; tick_calls = calls;
    }
    s12xet256_rti_service();
    CHECK(tick_calls == 1 && R(CRGFLG) == S12XE_CRGFLG_RTIF, "rti: flag write %02x", R(CRGFLG));
    R(TFLG1) = 0;
    s12xet256_window_service();
    CHECK(window_calls == 1 && R(TFLG1) == BIT(3), "window service");
    R(PIEP) = BIT(DET);
    R(PIFP) = (uint8_t)(BIT(DET) | BIT(0) | BIT(4));
    R(PPSP) = BIT(DET);
    S12XE_TCNT = 777;
    s12xet256_portp_service();
    CHECK(edge_calls == 1 && edges[0].ch == 0 && edges[0].rising && edges[0].counter == 777, "edge: %u calls", edge_calls);
    CHECK(R(PIFP) == BIT(DET), "cleared more or less than it handled: %02x", R(PIFP));
    R(PIEP) = 0;
    R(PIFP) = BIT(DET);
    edge_calls = 0;
    s12xet256_portp_service();
    CHECK(edge_calls == 0, "an edge reported while disarmed");
}

/* What the edge's service says about how long the edge may have waited. All times in us; the LIN driver's tick is due every 500 us from `lin_us` on */
static void now_is(unsigned long us, unsigned long lin_us) {
    R(PITCNT0) = (uint16_t)(23999UL - (us - lin_us) % 500UL * 48UL);
    R(TCNT) = (uint16_t)(us * 24UL);
}
static uint16_t late_at(unsigned long us, unsigned long lin_us) {
    now_is(us, lin_us); R(PIEP) = R(PIFP) = R(PPSP) = BIT(DET);
    edge_calls = 0; s12xet256_portp_service();
    CHECK(edge_calls == 1 && edges[0].counter == (uint16_t)(us * 24UL), "the edge's time is not the counter's");
    return edges[0].late;
}
static void test_late_edges(void) {
    uint16_t late;
    after_init();
    tick_takes = 60U * 24U;
    now_is(1000, 700); s12xet256_rti_service();                 /* our tick from 1000 to 1060 */
    late = late_at(1063, 700);  CHECK(late == 66U * 24U, "right after the tick: %u counts, not from its start on", late);
    late = late_at(1099, 700);  CHECK(late == 102U * 24U, "the LIN tick may have run between the tick and the edge: %u counts", late);
    late = late_at(1101, 700);  CHECK(late == 0U, "long after the tick, no LIN tick near: %u counts", late);
    late = late_at(1220, 700);  CHECK(late == 23U * 24U, "20 us after a LIN tick was due: %u counts", late);
    late = late_at(1241, 700);  CHECK(late == 0U, "41 us after a LIN tick was due: %u counts", late);
    now_is(2000, 1470); s12xet256_rti_service();                /* a LIN tick at 1970, ours right after it */
    late = late_at(2063, 1470); CHECK(late == 96U * 24U, "a LIN tick and then ours, without a gap: %u counts, not from the LIN tick on", late);
    now_is(2700, 1300); s12xet256_window_service(); CHECK(late_at(2712, 1300) != 0U, "after the window's service");
    tick_takes = 0;
}

extern void (*s12xet256_host_before_mask)(void);
static void tick_prints(void) { s12xet256_host_before_mask = NULL; (void)hal_console_putc('T'); }
/* the tick prints just before the main loop queues a character: both go out, in that order */
static void test_console_from_the_tick(void) {
    char out[8];
    unsigned n = 0;
    after_init();
    s12xet256_host_before_mask = tick_prints;
    CHECK(hal_console_putc('m'), "queue refuses early");
    while (n < sizeof out && (R(SCI4CR2) & S12XE_SCI_CR2_TIE) != 0) {
        R(SCI4SR1) |= S12XE_SCI_SR1_TDRE;
        s12xet256_sci4_service();
        if (R(SCI4CR2) & S12XE_SCI_CR2_TIE) out[n++] = (char)R(SCI4DRL);
    }
    CHECK(n == 2U && out[0] == 'T' && out[1] == 'm', "the tick's text and the main loop's: %u characters", n);
}

static void test_console(void) {
    unsigned i;
    after_init();
    CHECK(hal_console_putc('h') && hal_console_putc('i'), "queue refuses early");
    CHECK((R(SCI4CR2) & S12XE_SCI_CR2_TIE) != 0, "transmit interrupt not enabled");
    R(SCI4SR1) = S12XE_SCI_SR1_TDRE;
    s12xet256_sci4_service();
    CHECK(R(SCI4DRL) == 'h', "first byte");
    s12xet256_sci4_service();
    CHECK(R(SCI4DRL) == 'i', "second byte");
    s12xet256_sci4_service();
    CHECK((R(SCI4CR2) & S12XE_SCI_CR2_TIE) == 0, "transmit interrupt left on");
    R(SCI4SR1) = S12XE_SCI_SR1_RDRF;
    R(SCI4DRL) = 'x';
    s12xet256_sci4_service();
    CHECK(rx_calls == 1 && rx_chars[0] == 'x', "receive");
    after_init();
    for (i = 0; i < 255; i++) CHECK(hal_console_putc('a'), "queue refused %u", i);
    CHECK(!hal_console_putc('!'), "a full queue accepted a character");
}

static void test_atomics_and_identity(void) {
    volatile uint8_t flags = 0;
    int i;
    after_init();
    CHECK(hal_test_and_set(&flags, 0x04) && !hal_test_and_set(&flags, 0x04) && flags == 0x04, "test and set");
    hal_set_bits(&flags, 0x80);
    CHECK(flags == 0x84 && s12xet256_host_i_masked == 0, "set bits");
    for (i = 0; i < (int)HAL_IDENTITY_COUNT; i++) CHECK(hal_identity_string((hal_identity_t)i) != 0, "identity %d", i);
    CHECK(hal_identity_string(HAL_IDENTITY_COUNT) == 0, "out of range");
    for (i = 0; i < (int)HAL_TIME_COUNT; i++) {   /* the reference identity has no times: Not Available in all seven bytes */
        uint8_t t[HAL_CERT_TIME_BYTES + 1], k, set = 0;
        for (k = 0; k <= HAL_CERT_TIME_BYTES; k++) t[k] = 0x5A;
        hal_certification_time((hal_cert_time_t)i, t);
        for (k = 0; k < HAL_CERT_TIME_BYTES; k++) if (t[k] == 0xFF) set++;
        CHECK(set == HAL_CERT_TIME_BYTES && t[HAL_CERT_TIME_BYTES] == 0x5A, "certification time %d", i);
    }
}

static void test_trap(void) {
    after_init();
    hal_ev_state_set(0, 'C');
    hal_pilot_drive(0, HAL_PILOT_PWM, 50);
    s12xet256_cop_feed();
    CHECK(R(ARMCOP) == 0xAAU, "the watchdog was just serviced");
    memcpy(before, (const void *)s12xet256_regfile, sizeof before);
    s12xet256_trap_service();
#ifdef EV_CONFIG
    CHECK((R(PORTA) & (BIT(2) | BIT(3))) == 0, "EV state pins not low after the trap");
#else
    CHECK((R(PWME) & BIT(6)) == 0 && (R(DDRP) & BIT(6)) == 0, "SE: the pilot not released (PWME %02x DDRP %02x)", R(PWME), R(DDRP));
#endif
    CHECK(R(PORTK) == WAS(PORTK) && R(PORTE) == WAS(PORTE) && R(DDRE) == WAS(DDRE) && R(DDRK) == WAS(DDRK), "the trap touched the rails");
    CHECK(R(ARMCOP) != 0x55U && R(ARMCOP) != 0xAAU, "the last watchdog write %02x does not reset the part", R(ARMCOP));
}

static void test_enter_loader(void) {
    after_init();
    memcpy(handshake_before, (const void *)s12xet256_host_handshake, 16);
    s12xet256_host_handshake[0] = 0xA4U;
    R(CRGFLG) = 0;
    s12xet256_enter_loader();
    CHECK(s12xet256_host_handshake[0] == 0x09U, "0x37F0: %02x, want 0x09 (stay in the loader, its menu on SCI4)", s12xet256_host_handshake[0]);
    CHECK(R(CRGFLG) == S12XE_CRGFLG_PORF, "PORF not cleared (alone) first: CRGFLG write %02x", R(CRGFLG));
    CHECK(memcmp((const void *)&s12xet256_host_handshake[1], &handshake_before[1], 15) == 0, "other handshake bytes changed");
    CHECK(s12xet256_host_i_masked == 1, "interrupts not masked");
    CHECK(R(ARMCOP) != 0x55U && R(ARMCOP) != 0xAAU, "no watchdog reset requested");
}

/* ---- the console command back to the loader ---------------------------------------------------------------------------------------- */
static void feed(const char *s) {
    while (*s) {
        R(SCI4SR1) = S12XE_SCI_SR1_RDRF;
        R(SCI4DRL) = (uint8_t)*s++;
        s12xet256_sci4_service();
    }
}

static unsigned drain(char *out, unsigned max) {             /* what the console sends, by its transmit interrupt */
    unsigned n = 0;
    while ((R(SCI4CR2) & S12XE_SCI_CR2_TIE) != 0 && n + 1 < max) {
        R(SCI4SR1) = S12XE_SCI_SR1_TDRE;
        s12xet256_sci4_service();
        if ((R(SCI4CR2) & S12XE_SCI_CR2_TIE) != 0 || R(SCI4DRL) != 0) out[n++] = (char)R(SCI4DRL);
        R(SCI4DRL) = 0;
    }
    out[n] = 0;
    return n;
}

static void loader_fresh(void) {
    after_init();
    s12xet256_host_handshake[0] = 0;
    R(ARMCOP) = 0xAAU;
    rx_calls = 0;
    memset(rx_chars, 0, sizeof rx_chars);
}

static bool restarted(void) { return s12xet256_host_handshake[0] == 0x09U && R(ARMCOP) == 0x00U; }

static void test_loader_command(void) {
    char out[256];
    unsigned i;
    /* other lines pass to the application's console whole and in order, and say nothing */
    loader_fresh();
    feed(">D:A#\r\n>LOADX#\r\n>LOADER:YESS#\r\n\r\n");
    CHECK(rx_calls == 33 && memcmp(rx_chars, ">D:A#\r\n>LOADX#\r\n>LOADER:YESS#\r\n\r\n", 33) == 0, "the application got %u bytes: %.33s", rx_calls, rx_chars);
    CHECK(drain(out, sizeof out) == 0, "a reply to another command: %s", out);
    /* armed, then confirmed: neither line reaches the application; the restart waits for the reply to leave */
    loader_fresh();
    feed(">LOADER#\r\n");
    CHECK(rx_calls == 0, "the arming line reached the application");
    drain(out, sizeof out);
    CHECK(strstr(out, ">LOADER:ARMED#") != 0, "arming reply: %s", out);
    feed(">LOADER:YES#\r\n");
    CHECK(rx_calls == 0, "the confirming line reached the application");
    R(SCI4SR1) = S12XE_SCI_SR1_TC;
    s12xet256_main_service();
    CHECK(!restarted(), "restarted before the reply was sent");
    drain(out, sizeof out);
    CHECK(strstr(out, ">LOADER:GO#") != 0, "confirmation reply: %s", out);
    R(SCI4SR1) = 0;
    s12xet256_main_service();
    CHECK(!restarted(), "restarted before the last byte left (TC clear)");
    R(SCI4SR1) = S12XE_SCI_SR1_TC;
    s12xet256_main_service();
    CHECK(restarted(), "no restart into the loader: 0x37F0 %02x ARMCOP %02x", s12xet256_host_handshake[0], R(ARMCOP));
    /* without the '#' too */
    loader_fresh();
    feed(">LOADER\r\n>LOADER:YES\r\n");
    drain(out, sizeof out);
    R(SCI4SR1) = S12XE_SCI_SR1_TC;
    s12xet256_main_service();
    CHECK(restarted() && rx_calls == 0, "the two lines without '#'");
    /* confirmation alone, or after another line, or after 10 s: refused */
    loader_fresh();
    feed(">LOADER:YES#\r\n");
    drain(out, sizeof out);
    CHECK(strstr(out, ">LOADER:NOT ARMED#") != 0, "unarmed reply: %s", out);
    feed(">LOADER#\r\n>D:A#\r\n>LOADER:YES#\r\n");
    drain(out, sizeof out);
    CHECK(strstr(out, ">LOADER:NOT ARMED#") != 0 && rx_calls == 7, "a line in between must disarm: %s", out);
    feed(">LOADER#\r\n");
    for (i = 0; i < 10000U; i++) s12xet256_rti_service();
    feed(">LOADER:YES#\r\n");
    drain(out, sizeof out);
    CHECK(strstr(out, ">LOADER:NOT ARMED#") != 0, "10 s must disarm: %s", out);
    feed(">LOADER#\r\n");
    for (i = 0; i < 9999U; i++) s12xet256_rti_service();
    feed(">LOADER:YES#\r\n");
    drain(out, sizeof out);
    CHECK(strstr(out, ">LOADER:GO#") != 0, "within 10 s: %s", out);
    R(SCI4SR1) = S12XE_SCI_SR1_TC;
    s12xet256_main_service();
    CHECK(restarted(), "no restart after a confirmation within 10 s");
    /* finding T4 (2026-12-21): an application that floods the console. The confirmation drops the queued output and refuses more, so the reply goes out
       first; the restart comes when it has left, or 100 ms after the confirmation even if the last byte is never seen to leave */
    loader_fresh();
    feed(">LOADER#\r\n");
    drain(out, sizeof out);
    for (i = 0; i < 300U; i++) (void)hal_console_putc('x');      /* the queue full of the application's text */
    feed(">LOADER:YES#\r\n");
    CHECK(!hal_console_putc('y'), "the application's output was taken after the confirmation");
    drain(out, sizeof out);
    CHECK(strncmp(out, ">LOADER:GO#", 11) == 0 && strchr(out, 'x') == 0 && strchr(out, 'y') == 0, "the reply must go out first and alone: %.40s", out);
    R(SCI4SR1) = 0;                                             /* TC never seen */
    for (i = 0; i < 99U; i++) { s12xet256_rti_service(); s12xet256_main_service(); }
    CHECK(!restarted(), "restarted before 100 ms with the last byte not yet gone");
    s12xet256_rti_service();
    s12xet256_main_service();
    CHECK(restarted(), "no restart 100 ms after the confirmation: the wait must be bounded");
}

/* ---- the start guard ------------------------------------------------------------------------------------------------------------------ */
static void start_as(uint8_t crgflg) {               /* the reset flags as the loader passes them on, then main's order: the cause, then the start-up */
    fresh();
    R(CRGFLG) = crgflg;
    (void)s12xet256_reset_cause();
    after_init();
}

static bool handed_back(void) { return s12xet256_host_handshake[0] == 0x09U && R(ARMCOP) == 0x00U; }

static bool record_is(uint8_t n) {
    return s12xet256_host_guard[0] == 0x5AU && s12xet256_host_guard[1] == 0xC3U && s12xet256_host_guard[2] == n && s12xet256_host_guard[3] == (uint8_t)(n ^ 0xFFU);
}

#ifndef BOARD_START_GUARD_OFF
static void run_ms(unsigned ms) {
    unsigned i;
    for (i = 0; i < ms; i++) {
        s12xet256_rti_service();
        s12xet256_main_service();
    }
}

static void test_start_guard(void) {
    unsigned i;
    memset((void *)s12xet256_host_guard, 0xEEU, 8);
    /* a power-on start: one failed start so far (this one), whatever the bytes held */
    start_as(S12XE_CRGFLG_PORF);
    CHECK(record_is(1) && !handed_back(), "power-on start: record %02x %02x %02x %02x", s12xet256_host_guard[0], s12xet256_host_guard[1], s12xet256_host_guard[2], s12xet256_host_guard[3]);
    CHECK(s12xet256_host_guard[4] == 0xEEU && s12xet256_host_guard[7] == 0xEEU, "the guard's unused bytes were written");
    /* three starts in a row that never reach 2 s, by watchdog or trap resets: the fourth start goes back to the loader, before the clock is touched */
    start_as(0);
    CHECK(record_is(2) && !handed_back(), "second start");
    start_as(S12XE_CRGFLG_ILAF);
    CHECK(record_is(3) && !handed_back(), "third start");
    start_as(0);
    CHECK(handed_back(), "fourth start not handed back: 0x37F0 %02x ARMCOP %02x", s12xet256_host_handshake[0], R(ARMCOP));
    CHECK(R(CLKSEL) == S12XE_CLKSEL_PLLSEL && R(SCI4CR2) == 0, "the start went on after the hand-back (CLKSEL %02x SCI4CR2 %02x)", R(CLKSEL), R(SCI4CR2));
    CHECK(s12xet256_host_guard[0] != 0x5AU, "the record not forgotten at the hand-back");
    /* the loader then starts the program again (its timeout, or a new image): a clean count */
    start_as(0);
    CHECK(record_is(1) && !handed_back(), "start after the loader");
    /* a power-on between failed starts resets the count, and so does low voltage */
    start_as(0);
    start_as(0);
    CHECK(record_is(3), "two more failed starts");
    start_as(S12XE_CRGFLG_LVRF);
    CHECK(record_is(1) && !handed_back(), "low-voltage start");
    /* 2 s of main loop clear it: not at 1999 ms, at 2000 ms; the next system start is then a first failure again */
    start_as(0);
    CHECK(record_is(2), "before the main loop");
    run_ms(1999U);
    CHECK(record_is(2), "cleared before 2 s");
    run_ms(1U);
    CHECK(record_is(0), "not cleared at 2 s");
    run_ms(5000U);
    CHECK(record_is(0), "the record changed later on");
    start_as(0);
    CHECK(record_is(1) && !handed_back(), "a reset after a good run");
    /* a damaged record counts as none: wrong magic, wrong complement */
    for (i = 0; i < 2; i++) {
        s12xet256_host_guard[0] = 0x5AU; s12xet256_host_guard[1] = 0xC3U; s12xet256_host_guard[2] = 9U; s12xet256_host_guard[3] = (uint8_t)(9U ^ 0xFFU);
        s12xet256_host_guard[i == 0 ? 1 : 3] ^= 0x10U;
        start_as(0);
        CHECK(record_is(1) && !handed_back(), "damaged record %u", i);
    }
    /* the console's own way back forgets the record too */
    start_as(0);
    s12xet256_enter_loader();
    CHECK(s12xet256_host_guard[0] != 0x5AU, "record kept over >LOADER");
    start_as(S12XE_CRGFLG_PORF);                         /* leave the next tests a power-on state */
}
#else
static void test_start_guard(void) {
    memset((void *)s12xet256_host_guard, 0xEEU, 8);
    start_as(0); start_as(0); start_as(0); start_as(0);
    CHECK(!handed_back() && s12xet256_host_guard[0] == 0xEEU && s12xet256_host_guard[7] == 0xEEU, "BOARD_START_GUARD_OFF: the guard acted");
    (void)record_is;
}
#endif

static void test_reset_cause(void) {
    static const struct { uint8_t flags, want; } cases[] = {
        { 0x40U, LINCP_RESET_POWER_ON }, { 0x20U, LINCP_RESET_POWER_ON }, { 0x00U, LINCP_RESET_SYSTEM }, { 0x04U, LINCP_RESET_SYSTEM }, { 0x88U, LINCP_RESET_SYSTEM },
    };
    unsigned i;
    for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        R(CRGFLG) = cases[i].flags;
        CHECK(s12xet256_reset_cause() == cases[i].want, "CRGFLG %02x", cases[i].flags);
        CHECK(R(CRGFLG) == (uint8_t)(S12XE_CRGFLG_PORF | S12XE_CRGFLG_LVRF | S12XE_CRGFLG_ILAF), "CRGFLG write %02x: the three reset flags alone", R(CRGFLG));
    }
}

int main(void) {
    test_clock_and_timebase();
    test_leftover_interrupt_sources_are_off();
    test_io_safe_state();
    test_adc_pwm_console_configuration();
    test_pilot_drive();
    test_late_edges();
    test_ev_state_contactor_led_lock();
    test_adc_sample();
    test_edge_and_window();
    test_services();
    test_console();
    test_console_from_the_tick();
    test_atomics_and_identity();
    test_trap();
    test_enter_loader();
    test_loader_command();
    test_start_guard();
    test_reset_cause();
    printf("XET256 HAL: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
