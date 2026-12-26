/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * hal_s12xet256.c - hal.h on the MC9S12XET256 of the XET256 board (board_xet256.h).
 *
 * Written from the S12XE family reference manual (registers: s12xet256_regs.h, bits: s12xet256_bits.h, both checked against it) and the board's pin
 * list; no vendor header or runtime source is used. One interrupt level: every vector this port and the LIN port use runs at level 1, no routine here is
 * entered from another, and the read-modify-write helpers mask interrupts. Flag registers (write 1 to clear) are only ever written with the exact mask.
 *
 * The program is started by the board's resident loader with a jump, not by a reset: no register may be assumed at its reset value. s12xet256_hw_init()
 * sets every register it relies on and switches off the interrupt sources an earlier program may have left enabled, before anything is unmasked.
 */
#include <stdint.h>
#include <stdbool.h>
#include "hal.h"
#include "lincp.h"
#include "s12xet256_regs.h"
#include "s12xet256_bits.h"
#include "s12xet256_device.h"
#include "board_xet256.h"
#include "s12xet256_port.h"

uint16_t port_tick_run_max_op;   /* the same, of the ticks that began and ended in Operation */
uint16_t port_tick_run_max;   /* the longest lincp_tick() so far, in counts of the timer: hal_lin_diag_get() */

#ifndef CH_A_ONLY
#error "the XET256 board has one charging channel: build with CH_A_ONLY"
#endif

#define BIT8(n) ((uint8_t)(1U << (n)))
#define CH_A 0U
#define WINDOW_BIT BIT8(BOARD_WINDOW_ECT_CH)
typedef char hal_check_window_channel[(BOARD_WINDOW_ECT_CH == 3U) ? 1 : -1];   /* the registers below are channel 3's by name (TC3) */
#define PILOT_PIN BIT8(BOARD_PTP_PILOT_PWM)
#define DETECT_PIN BIT8(BOARD_PTP_PILOT_DET)
#define STATE_PINS ((uint8_t)(BIT8(BOARD_PORTA_STATE_B) | BIT8(BOARD_PORTA_STATE_C)))
#define LED_PINS ((uint8_t)(BIT8(BOARD_PORTK_LED1) | BIT8(BOARD_PORTK_LED2) | BIT8(BOARD_PORTK_LED3) | BIT8(BOARD_PORTK_LED4)))

#ifdef S12XET256_HOST_REGFILE
/* host tests: the register file, the loader's handshake bytes and the machine state are test-owned */
volatile uint8_t s12xet256_regfile[0x400];
volatile uint8_t s12xet256_host_handshake[16];
uint8_t s12xet256_host_i_masked;                       /* 1 while interrupts are masked */
uint32_t s12xet256_host_delay_us;
void (*s12xet256_host_write_hook)(const volatile uint8_t *reg, uint8_t value);   /* sees every read-modify-write the helpers make, in order */
void (*s12xet256_host_int_hook)(uint8_t cfaddr, uint8_t index, uint8_t data);    /* sees every interrupt route written (the register file keeps one bank only) */
volatile uint8_t s12xet256_host_guard[8];
#define HANDSHAKE0 (s12xet256_host_handshake[0])
#define GUARD (s12xet256_host_guard)
#else
#define HANDSHAKE0 (*(volatile uint8_t *)S12XET256_HANDSHAKE_START)
#define GUARD ((volatile uint8_t *)S12XET256_GUARD_START)
#endif

volatile bool s12xet256_contactor_closed;   /* the layer's contactor command: the board has no relay output, so nothing drives it (the console prints it) */
volatile uint8_t s12xet256_copctl;          /* COPCTL read back after the start-up's one write: what the watchdog really runs at */

/* ---- interrupt mask and atomic access ------------------------------------------------------------------------------------------------- */

#ifdef S12XET256_HOST_REGFILE
void (*s12xet256_host_before_mask)(void);   /* an interrupt that comes in just before interrupts are masked */
hal_irq_state_t hal_irq_save(void) {
    hal_irq_state_t old;
    if (!s12xet256_host_i_masked && s12xet256_host_before_mask) s12xet256_host_before_mask();
    old = s12xet256_host_i_masked;
    s12xet256_host_i_masked = 1;
    return old;
}
void hal_irq_restore(hal_irq_state_t previous) {
    s12xet256_host_i_masked = (uint8_t)previous;
}
void s12xet256_irq_enable(void) {
    s12xet256_host_i_masked = 0;
}
#else
/* The previous mask is the interrupt-mask bit of the low byte of the condition code register (0x10 = masked); TFR CCR,A copies that byte on the S12X. */
hal_irq_state_t hal_irq_save(void) {
    uint8_t previous;
    __asm {
        TFR CCR,A
        ANDA #$10
        STAA previous
        SEI
    }
    return previous;
}
void hal_irq_restore(hal_irq_state_t previous) {
    if (previous == 0) {
        __asm {
            CLI
        }
    }
}
void s12xet256_irq_enable(void) {
    __asm {
        CLI
    }
}
#endif

bool hal_test_and_set(volatile uint8_t *flags, uint8_t mask) {
    hal_irq_state_t s = hal_irq_save();
    bool none_set = (*flags & mask) == 0;
    *flags |= mask;
    hal_irq_restore(s);
    return none_set;
}

void hal_set_bits(volatile uint8_t *flags, uint8_t mask) {
    hal_irq_state_t s = hal_irq_save();
    *flags |= mask;
    hal_irq_restore(s);
}

/* read-modify-write of a (non-flag) register, interrupts masked for the duration */
static void reg_set(volatile uint8_t *reg, uint8_t mask) {
    hal_irq_state_t s = hal_irq_save();
    *reg |= mask;
#ifdef S12XET256_HOST_REGFILE
    if (s12xet256_host_write_hook) s12xet256_host_write_hook(reg, *reg);
#endif
    hal_irq_restore(s);
}

static void reg_clear(volatile uint8_t *reg, uint8_t mask) {
    hal_irq_state_t s = hal_irq_save();
    *reg &= (uint8_t)~mask;
#ifdef S12XET256_HOST_REGFILE
    if (s12xet256_host_write_hook) s12xet256_host_write_hook(reg, *reg);
#endif
    hal_irq_restore(s);
}

static void reg_put(volatile uint8_t *reg, uint8_t mask, bool on) {
    if (on) {
        reg_set(reg, mask);
    } else {
        reg_clear(reg, mask);
    }
}

/* ---- time ------------------------------------------------------------------------------------------------------------------------------ */

/* In 32 bits, as the part computes it: cycles x 10^6 does not fit (12 000 x 10^6 > 2^32, which gave 284 on the part), so the oscillator is divided by
   1000 first. The operands are uint32_t so that a host build wraps where the part would; board_check_tick_fits (board header) keeps the product in range. */
uint32_t hal_tick_period_us(void) {
    uint32_t cycles = (uint32_t)BOARD_RTI_OSC_CYCLES;
    uint32_t osc_khz = (uint32_t)(BOARD_OSC_HZ / 1000UL);
    return (uint32_t)(cycles * (uint32_t)1000U) / osc_khz;
}

uint32_t hal_counter_hz(void) {
    return BOARD_COUNTER_HZ;
}

void hal_delay_us(uint16_t us) {
#ifdef S12XET256_HOST_REGFILE
    s12xet256_host_delay_us += us;
#else
    /* against the free-running counter, in steps short enough for its 16 bits */
    uint16_t start = S12XE_TCNT;
    while (us > 0) {
        uint16_t step = (us > 1000U) ? 1000U : us;
        uint16_t target = (uint16_t)(step * (BOARD_COUNTER_HZ / 1000000UL));
        while ((uint16_t)(S12XE_TCNT - start) < target) {
        }
        start = (uint16_t)(start + target);
        us = (uint16_t)(us - step);
    }
#endif
}

/* ---- pilot ---------------------------------------------------------------------------------------------------------------------------- */

void hal_pilot_drive(uint8_t ch, hal_pilot_mode_t mode, uint8_t duty_percent) {
#ifdef EV_CONFIG
    (void)ch;            /* an EV never sources the pilot: PP6 stays an input and its PWM channel off */
    (void)mode;
    (void)duty_percent;
#else
    if (ch != CH_A) {
        return;
    }
    switch (mode) {
        case HAL_PILOT_LOW:
            reg_clear(&S12XE_PTP, PILOT_PIN);   /* level first, then hand the pin back to the port */
            reg_set(&S12XE_DDRP, PILOT_PIN);
            reg_clear(&S12XE_PWME, PILOT_PIN);
            break;
        case HAL_PILOT_HIGH:
            reg_set(&S12XE_PTP, PILOT_PIN);
            reg_set(&S12XE_DDRP, PILOT_PIN);
            reg_clear(&S12XE_PWME, PILOT_PIN);
            break;
        case HAL_PILOT_PWM:
            S12XE_PWMDTY6 = duty_percent;       /* period 100: the duty register is the percentage */
            reg_set(&S12XE_PWME, PILOT_PIN);
            break;
        default: /* HAL_PILOT_OFF */
            reg_clear(&S12XE_PWME, PILOT_PIN);
            break;
    }
#endif
}

void hal_ev_state_set(uint8_t ch, char state) {
    hal_irq_state_t s;
    uint8_t v;
    if (ch != CH_A) {
        return;
    }
    s = hal_irq_save();
    v = (uint8_t)(S12XE_PORTA & (uint8_t)~STATE_PINS);
    if (state == 'B') {
        v |= BIT8(BOARD_PORTA_STATE_B);
    } else if (state == 'C') {
        v |= BIT8(BOARD_PORTA_STATE_C);
    }
    S12XE_PORTA = v;   /* one write: no state in between */
#ifdef S12XET256_HOST_REGFILE
    if (s12xet256_host_write_hook) s12xet256_host_write_hook(&S12XE_PORTA, v);
#endif
    hal_irq_restore(s);
}

static uint8_t adc_sample(uint8_t channel) {
    uint16_t guard;
    S12XE_ATDCTL5 = channel;                 /* single conversion of one channel; the write starts it and clears the complete flag */
    for (guard = 0; guard < 2000U && (S12XE_ATDSTAT0 & S12XE_ATDSTAT0_SCF) == 0; guard++) {
    }
    return (uint8_t)(S12XE_ATDDR0 >> 8);     /* 8-bit result, left justified: the high byte */
}

/* this board's reading on the reference board's scale (board_xet256.h): (c x gain + offset) / 65536, kept within 0..255. No division: it runs in the edge routine. */
static uint8_t rescale(uint8_t c, long gain, long offset) {
#ifdef BOARD_ANALOG_RAW
    (void)gain;
    (void)offset;
    return c;
#else
    long v = (long)c * gain + offset;
    if (v < 0L) {
        return 0U;
    }
    v >>= 16;
    return (uint8_t)((v > 255L) ? 255L : v);
#endif
}

uint8_t hal_pilot_sample(uint8_t ch) {
    (void)ch;
    return rescale(adc_sample(BOARD_ATD_PILOT), BOARD_PILOT_GAIN, BOARD_PILOT_OFFSET);
}

uint8_t hal_prox_sample(uint8_t ch) {
    (void)ch;
    return rescale(adc_sample(BOARD_ATD_PROX), BOARD_PROX_GAIN, BOARD_PROX_OFFSET);
}

void hal_pilot_edge_arm(uint8_t ch, bool rising) {
    (void)ch;
    reg_put(&S12XE_PPSP, DETECT_PIN, rising);   /* 1 = rising edge (and a pull-down, which stays off: PERP is not set) */
    S12XE_PIFP = DETECT_PIN;                    /* clear a stale flag (write 1) */
    reg_set(&S12XE_PIEP, DETECT_PIN);
}

void hal_pilot_edge_disarm(uint8_t ch) {
    (void)ch;
    reg_clear(&S12XE_PIEP, DETECT_PIN);
}

void hal_pilot_window_restart(void) {
    S12XE_TC3 = (uint16_t)(S12XE_TCNT + BOARD_WINDOW_COUNTS);
    S12XE_TFLG1 = WINDOW_BIT;                  /* clear the channel's flag (write 1) */
    reg_set(&S12XE_TIE, WINDOW_BIT);
}

/* ---- contactor, charge LED, wake line, lock: what the board has ------------------------------------------------------------------------ */

void hal_contactor_set(uint8_t ch, bool closed) {
    if (ch == CH_A) {
        s12xet256_contactor_closed = closed;   /* no relay output on this board */
    }
}

void hal_charge_led_set(uint8_t ch, bool on) {
#ifdef BOARD_CHARGE_LED
    if (ch == CH_A) {
        reg_put(&S12XE_PORTK, BIT8(BOARD_CHARGE_LED), on);
    }
#else
    (void)ch;          /* the board assigns no LED to charging: none unless the build names one */
    (void)on;
#endif
}

void hal_vmu_wakeup_set(bool asserted) {
    (void)asserted;   /* no wake line on this board */
}

void hal_lock_drive(uint8_t ch, hal_lock_drive_t what) {
    (void)ch;         /* no inlet lock on this board (INLET_LOCK_TYPE NONE) */
    (void)what;
}

hal_lock_state_t hal_lock_sense(uint8_t ch) {
    (void)ch;         /* no inlet lock on this board (INLET_LOCK_TYPE NONE) */
    return HAL_LOCK_NOT_KNOWN;
}

bool hal_stop_button(uint8_t ch) {
    (void)ch;         /* no button on this board */
    return false;
}

/* the console's transmit queue (sent by SCI4's transmit-empty interrupt, below): here because the loader command empties it */
#define CONSOLE_TX_SIZE 256U     /* a power of two that fits the 8-bit indices */
static uint8_t console_tx[CONSOLE_TX_SIZE];
static volatile uint8_t console_head, console_tail;    /* head: next free slot; tail: next to send */

/* ---- the port's own console command: back to the resident loader -----------------------------------------------------------------------
   Two lines, the second within 10 s of the first and with nothing in between: ">LOADER#" arms, ">LOADER:YES#" confirms (each ends with CR LF, as every console line;
   the '#' may be left out). Only lines that begin like one of the two are held back here; every other byte goes to the application's console at once, as before.
   A held line that turns out not to be one of the two is handed on whole, so the application sees every byte in order. Any other line disarms. The restart itself
   waits for the main loop (s12xet256_main_service): the reply must leave the console first. On the confirmation the application's output still queued is dropped
   and later output is refused, so the reply goes out at once even when the application floods the console; the restart then comes when the reply has left, or
   LOADER_GO_MAX_MS after the confirmation, whichever is first (finding T4, 2026-12-21: with a flooding application the wait had no bound). */

#define LOADER_ARM_MS 10000U
#define LOADER_GO_MAX_MS 100U   /* the reply (about 70 bytes, 6 ms at 115200) has long left by then */
static const char *const loader_lines[] = { ">LOADER#\r\n", ">LOADER\r\n", ">LOADER:YES#\r\n", ">LOADER:YES\r\n" };
#define LOADER_LINES ((uint8_t)(sizeof loader_lines / sizeof loader_lines[0]))
#define LOADER_HOLD_MAX 16U
static char hold[LOADER_HOLD_MAX];
static uint8_t hold_n;
static bool passing;                          /* this line is not ours: bytes go straight through until its LF */
static volatile uint16_t loader_armed_ms;      /* > 0: a ">LOADER:YES#" now is accepted */
static volatile bool loader_go;                /* confirmed: the main loop restarts into the loader */
static volatile uint8_t loader_go_ms;          /* time since the confirmation, up to LOADER_GO_MAX_MS (the 1 ms interrupt) */
#ifndef BOARD_START_GUARD_OFF
static bool start_was_system;                  /* the last s12xet256_reset_cause(): a reset other than power-on or low voltage */
static volatile uint16_t guard_ms;             /* main-loop time since the start, up to BOARD_START_GUARD_MS (the 1 ms interrupt) */
static bool guard_counting;                    /* this start still counts as failed */
#endif

static bool console_queue(char c);

static void console_say(const char *s) {
    while (*s != '\0') {
        (void)console_queue(*s++);
    }
}

/* 0: no line starts so; 1: the held bytes start one of the lines; 2 + i: they are line i, whole */
static uint8_t loader_match(void) {
    uint8_t i, k, best = 0;
    for (i = 0; i < LOADER_LINES; i++) {
        const char *t = loader_lines[i];
        for (k = 0; k < hold_n && t[k] != '\0' && t[k] == hold[k]; k++) {
        }
        if (k == hold_n) {
            if (t[k] == '\0') {
                return (uint8_t)(2U + i);
            }
            best = 1;
        }
    }
    return best;
}

static void loader_line(uint8_t which) {
    if (which < 2U) {                                             /* >LOADER# */
        loader_armed_ms = LOADER_ARM_MS;
        console_say(">LOADER:ARMED#Send >LOADER:YES# within 10 s to restart into the resident loader\r\n");
    } else if (loader_armed_ms != 0U) {                           /* >LOADER:YES#, armed */
        loader_armed_ms = 0;
        console_tail = console_head;                              /* the application's queued output dropped (this runs in the console's interrupt, which also sends) */
        loader_go_ms = 0;
        loader_go = true;                                         /* from here the application's output is refused */
        console_say(">LOADER:GO#Restarting into the resident loader (its menu on this port)\r\n");
    } else {
        console_say(">LOADER:NOT ARMED#Send >LOADER# first\r\n");
    }
}

static void console_byte(uint8_t c) {
    uint8_t i, m;
    if (passing) {
        lincp_console_rx(c);
        if (c == (uint8_t)'\n') {
            passing = false;
        }
        return;
    }
    hold[hold_n++] = (char)c;
    m = loader_match();
    if (m >= 2U) {                                                /* one of ours, whole */
        hold_n = 0;
        loader_line((uint8_t)(m - 2U));
        return;
    }
    if (m == 1U && hold_n < LOADER_HOLD_MAX) {
        return;                                                   /* could still be ours: keep holding */
    }
    loader_armed_ms = 0;                                          /* another line: the confirmation must come next */
    for (i = 0; i < hold_n; i++) {
        lincp_console_rx((uint8_t)hold[i]);
    }
    passing = (c != (uint8_t)'\n');
    hold_n = 0;
}

/* ---- console on SCI4: a transmit queue drained by the transmit-empty interrupt ------------------------------------------------------------ */

bool hal_console_putc(char c) {
    if (loader_go) {
        return false;                          /* on the way to the loader: only the reply goes out */
    }
    return console_queue(c);
}

static bool console_queue(char c) {
    hal_irq_state_t s;
    uint8_t next;
    bool ok;
    s = hal_irq_save();                       /* before the head is read: the tick prints too */
    next = (uint8_t)(console_head + 1U);
    ok = (next != console_tail);
    if (ok) {
        console_tx[console_head] = (uint8_t)c;
        console_head = next;
        S12XE_SCI4CR2 |= S12XE_SCI_CR2_TIE;    /* the interrupt sends it (control register: no flag bits in it) */
    }
    hal_irq_restore(s);
    return ok;
}

/* An edge of the pilot that comes while another interrupt routine runs waits for its end, and is seen late: by how much at most, lincp_pilot_edge() is told. The tick is the longest of these routines. The
   others here are counted in the same way, one after the other without a gap as one. The LIN driver's own tick is not ours: it runs every 500 us, for up to 32 us on the S12G96 (counted), right after our
   tick if both are due, so an edge up to LATE_COUNTS after either may have waited, too */
#define LATE_COUNTS  ((uint16_t)(BOARD_COUNTER_HZ / 1000000UL * 40UL))
#define ENTRY_COUNTS ((uint16_t)(BOARD_COUNTER_HZ / 1000000UL * 3UL))   /* from the request of an interrupt to the first line of its service */
static uint16_t busy_from, busy_to;
static uint16_t since_lin_tick(uint16_t now) {
    (void)now;
    return (uint16_t)((uint16_t)((uint16_t)(BOARD_BUS_HZ / 2000UL) - 1U - S12XE_PITCNT0) >> 1);   /* PIT channel 0 counts the bus clock down to the LIN tick (s12xet256_lin_config.h) */
}
static void busy_begin(void) {
    uint16_t now = S12XE_TCNT, since = since_lin_tick(now);
    if ((uint16_t)(now - busy_to) >= LATE_COUNTS) {
        busy_from = (since < LATE_COUNTS) ? (uint16_t)(now - since) : now;      /* right after the LIN tick, too, without a gap */
    }
}
static void busy_end(void) { busy_to = S12XE_TCNT; }

static uint16_t edge_late(uint16_t now) {
    uint16_t since = since_lin_tick(now);
    if ((uint16_t)(now - busy_to) < LATE_COUNTS) {
        return (uint16_t)(now - busy_from + ENTRY_COUNTS);
    }
    return (since < LATE_COUNTS) ? (uint16_t)(since + ENTRY_COUNTS) : 0U;
}

void s12xet256_sci4_service(void) {
    uint8_t sr1 = S12XE_SCI4SR1;
    busy_begin();
    if ((sr1 & S12XE_SCI_SR1_RDRF) != 0) {
        console_byte(S12XE_SCI4DRL);           /* reading the status and then the data register clears the flag */
    } else if ((sr1 & S12XE_SCI_SR1_OR) != 0) {
        (void)S12XE_SCI4DRL;                   /* an overrun clears the same way */
    }
    if ((sr1 & S12XE_SCI_SR1_TDRE) != 0 && (S12XE_SCI4CR2 & S12XE_SCI_CR2_TIE) != 0) {
        if (console_tail != console_head) {
            S12XE_SCI4DRL = console_tx[console_tail];
            console_tail = (uint8_t)(console_tail + 1U);
        } else {
            S12XE_SCI4CR2 = (uint8_t)(S12XE_SCI4CR2 & (~S12XE_SCI_CR2_TIE & 0xFFU));
        }
    }
    busy_end();
}

/* ---- interrupt services ---------------------------------------------------------------------------------------------------------------- */

void s12xet256_rti_service(void) {
    busy_begin();
    S12XE_CRGFLG = S12XE_CRGFLG_RTIF;       /* write 1 to clear; only this flag */
    if (loader_armed_ms != 0U) {
        loader_armed_ms--;
    }
    if (loader_go && loader_go_ms < LOADER_GO_MAX_MS) {
        loader_go_ms++;
    }
#ifndef BOARD_START_GUARD_OFF
    if (guard_ms < BOARD_START_GUARD_MS) {
        guard_ms++;
    }
#endif
    {
        bool op = lincp_in_operation();
        uint16_t run = S12XE_TCNT;              /* 24 counts a microsecond; it wraps after 2.7 ms */
        lincp_tick();
        run = (uint16_t)(S12XE_TCNT - run);
        if (run > port_tick_run_max) {
            port_tick_run_max = run;
        }
        if (op && run > port_tick_run_max_op && lincp_in_operation()) {
            port_tick_run_max_op = run;
        }
    }
    busy_end();
}

void s12xet256_window_service(void) {
    busy_begin();
    S12XE_TFLG1 = WINDOW_BIT;
    lincp_pilot_window_expired();            /* restarts the window itself */
    busy_end();
}

void s12xet256_portp_service(void) {
    uint16_t now = S12XE_TCNT;               /* first: the timestamp is the edge's */
    uint16_t late = edge_late(now);
    uint8_t flags = (uint8_t)(S12XE_PIFP & S12XE_PIEP & DETECT_PIN);
    uint8_t polarity = S12XE_PPSP;           /* the polarity armed is the edge that came: read it before lincp re-arms */
    S12XE_PIFP = flags;                      /* clear exactly what is handled (write 1) */
    if (flags != 0) {
        lincp_pilot_edge(CH_A, (polarity & DETECT_PIN) != 0, now, late);
    }
}

/* ---- the start guard (board_xet256.h) --------------------------------------------------------------------------------------------------- */

/* The record, 4 of the guard's 8 bytes: 0x5A 0xC3, then n (failed starts in a row, this one included) and n XOR 0xFF. Anything else there (RAM after a power-up,
   a record of another program) reads as no failed start. The other 4 bytes are not used. */
#define GUARD_MAGIC0 0x5AU
#define GUARD_MAGIC1 0xC3U
#ifndef BOARD_START_GUARD_OFF

static void guard_write(uint8_t n) {
    GUARD[0] = GUARD_MAGIC0;
    GUARD[1] = GUARD_MAGIC1;
    GUARD[2] = n;
    GUARD[3] = (uint8_t)(n ^ 0xFFU);
}

/* Runs once the watchdog runs (it is what makes a stuck start a reset) and before anything that might hang. Returns true when it handed the part back to the loader
   (on the part it does not return then). */
static bool start_guard(void) {
    uint8_t failed = 0;
    if (start_was_system && GUARD[0] == GUARD_MAGIC0 && GUARD[1] == GUARD_MAGIC1 && (uint8_t)(GUARD[2] ^ GUARD[3]) == 0xFFU) {
        failed = GUARD[2];
    }
    if (failed >= BOARD_START_GUARD_STARTS) {
        s12xet256_enter_loader();          /* forgets the record: after the loader, the program gets its full number of tries again */
        return true;
    }
    guard_write((uint8_t)(failed + 1U));   /* this start counts as failed until the main loop proves otherwise */
    guard_ms = 0;
    guard_counting = true;
    return false;
}
#endif

/* ---- watchdog, the loader --------------------------------------------------------------------------------------------------------------- */

void s12xet256_cop_feed(void) {
    S12XE_ARMCOP = 0x55U;
    S12XE_ARMCOP = 0xAAU;
}

/* The loader's own way back (the board's maintainers, from the loader's code): PORF cleared first, because the loader's start-up wipes the handshake byte while
   PORF is set (it is, after a power-up, until someone clears it); then 0x09 to 0x37F0 (bit 0: stay in the loader; bits 1-3 = 4: its menu on SCI4, the console);
   interrupts masked; a watchdog reset. A value other than $55 and $AA written to ARMCOP is a COP reset at once (11.3.2.12) when the COP runs. */
#define HANDSHAKE_LOADER_ON_SCI4 0x09U
void s12xet256_enter_loader(void) {
    (void)hal_irq_save();
#ifndef BOARD_START_GUARD_OFF
    GUARD[0] = 0;                          /* the start guard's record forgotten (whatever starts next starts with a clean count) */
    GUARD[1] = 0;
#endif
    S12XE_CRGFLG = S12XE_CRGFLG_PORF;
    HANDSHAKE0 = HANDSHAKE_LOADER_ON_SCI4;
    S12XE_ARMCOP = 0x00U;
#ifndef S12XET256_HOST_REGFILE
    for (;;) {
    }
#endif
}

/* The main loop's pass: the start guard's all-clear once the loop has run for BOARD_START_GUARD_MS; a confirmed restart into the loader, once the console's queue is
   empty and its last byte has left (TC). */
void s12xet256_main_service(void) {
#ifndef BOARD_START_GUARD_OFF
    if (guard_counting && guard_ms >= BOARD_START_GUARD_MS) {
        guard_counting = false;
        guard_write(0);
    }
#endif
    if (loader_go && ((console_tail == console_head && (S12XE_SCI4SR1 & S12XE_SCI_SR1_TC) != 0) || loader_go_ms >= LOADER_GO_MAX_MS)) {
        loader_go = false;
        s12xet256_enter_loader();
    }
}

/* ---- the trap --------------------------------------------------------------------------------------------------------------------------- */

/* Every interrupt vector the port does not use leads here (s12xet256_trap_isr; tools/gen_s12xet256_prm.py --default-vector), and so do the unimplemented-opcode trap,
   SWI, XIRQ, SYS and the MPU and XGATE errors: the program's state is not to be trusted. Nothing here reads RAM or calls anything. The pilot outputs go to the levels a
   reset leaves them at (EV: PA2 and PA3 low, state A; SE: the PWM stopped and PP6 an input, which turns the add-on's output off); the rails (PK5, PE2, PE3) stay as they
   are, so that the console and the companion computer keep power. Then the part is reset at once by a value other than $55 and $AA written to ARMCOP: the COP's reset
   vector is the loader's, which starts this program again. If the COP is off (an earlier program may have used its one write) the part waits here with its outputs safe. */
void s12xet256_trap_service(void) {
#ifdef EV_CONFIG
    S12XE_PORTA = (uint8_t)(S12XE_PORTA & (uint8_t)~STATE_PINS);
#else
    S12XE_PWME = (uint8_t)(S12XE_PWME & (uint8_t)~PILOT_PIN);
    S12XE_DDRP = (uint8_t)(S12XE_DDRP & (uint8_t)~PILOT_PIN);
#endif
    S12XE_ARMCOP = 0x00U;
#ifndef S12XET256_HOST_REGFILE
    for (;;) {
    }
#endif
}

/* ---- initialisation ------------------------------------------------------------------------------------------------------------------- */

/* the vectors this port and the open LIN port take: handled by the CPU (RQST 0) at level 1 (6.3.2.3, 6.3.2.4). The LIN port writes its own at its first LIN_DRV_Init. */
static const uint8_t own_vectors[] = {S12XET256_VEC_RTI, S12XET256_VEC_PORT_P, S12XET256_VEC_ECT_CH3, S12XET256_VEC_SCI4};

static void interrupts_init(void) {
    uint8_t i;
    S12XE_IVBR = S12XET256_IVBR;                    /* our vector table (0x7F10-0x7FFF); the three reset vectors stay the loader's */
    for (i = 0; i < (uint8_t)sizeof own_vectors; i++) {
        uint8_t index = (uint8_t)((own_vectors[i] & 0x0FU) >> 1);
        uint8_t data = (uint8_t)(1U << S12XE_INT_CFDATA_PRIOLVL_SHIFT);   /* RQST 0 (the CPU), level 1 */
        S12XE_INT_CFADDR = (uint8_t)(own_vectors[i] & 0xF0U);
        S12XET256_REG8(S12XE_INT_CFDATA0_ADDR + index) = data;
#ifdef S12XET256_HOST_REGFILE
        if (s12xet256_host_int_hook) s12xet256_host_int_hook((uint8_t)(own_vectors[i] & 0xF0U), index, data);
#endif
    }
    /* what an earlier program may have left enabled: off before anything is unmasked */
    S12XE_CRGINT = 0;
    S12XE_TIE = 0;
    S12XE_PIEP = 0;
    S12XE_PIEH = 0;
    S12XE_PIEJ = 0;
    S12XE_PITINTE = 0;
    S12XE_PITCE = 0;
    S12XE_ATDCTL2 = 0;
    S12XE_SCI0CR2 = 0;
    S12XE_SCI1CR2 = 0;
    S12XE_SCI2CR2 = 0;
    S12XE_SCI4CR2 = 0;
}

/* 12 MHz crystal -> PLL -> 48 MHz bus. The loader may have left the PLL selected (with any dividers), so the system clock goes back to the oscillator first
   (SYNR may not be written while PLLSEL = 1, 11.3.2.1), then the dividers, the lock, and the PLL selected again and read back (11.3.2.6). If the lock never comes,
   spin: the watchdog resets, with every output still safe. */
static void clock_init(void) {
    uint32_t guard;
    S12XE_CLKSEL = (uint8_t)(S12XE_CLKSEL & (uint8_t)(0xFFU ^ S12XE_CLKSEL_PLLSEL))   /* XOR within 8 bits: ~ of an unsigned constant would widen it */;
    S12XE_PLLCTL = (uint8_t)(S12XE_PLLCTL_CME | S12XE_PLLCTL_PLLON | S12XE_PLLCTL_SCME);   /* the reset value: clock monitor, PLL on, self-clock mode; no modulation */
    S12XE_SYNR = (uint8_t)((BOARD_VCOFRQ << S12XE_SYNR_VCOFRQ_SHIFT) | (BOARD_SYNDIV << S12XE_SYNR_SYNDIV_SHIFT));
    S12XE_REFDV = (uint8_t)((BOARD_REFFRQ << S12XE_REFDV_REFFRQ_SHIFT) | (BOARD_REFDIV << S12XE_REFDV_REFDIV_SHIFT));
    S12XE_POSTDIV = (uint8_t)(BOARD_POSTDIV << S12XE_POSTDIV_POSTDIV_SHIFT);
    for (guard = 0; guard < 800000UL && (S12XE_CRGFLG & S12XE_CRGFLG_LOCK) == 0; guard++) {
    }
    S12XE_CLKSEL = (uint8_t)(S12XE_CLKSEL | S12XE_CLKSEL_PLLSEL);
    if ((S12XE_CLKSEL & S12XE_CLKSEL_PLLSEL) == 0) {
        for (;;) {
        }
    }
}

static void io_init(void) {
    /* port K: the 3.3 V rail on (data first, then the direction), the LEDs off, PK7 an input; the pull-ups of port K on (the loader's own setting) */
    S12XE_PORTK = (uint8_t)((S12XE_PORTK | BIT8(BOARD_PORTK_3V3_ENABLE)) & (uint8_t)~LED_PINS);
    S12XE_DDRK = (uint8_t)((S12XE_DDRK | BIT8(BOARD_PORTK_3V3_ENABLE) | LED_PINS) & (uint8_t)~BIT8(BOARD_PORTK_COMPANION_3V3));
    S12XE_PUCR = (uint8_t)(S12XE_PUCR | S12XE_PUCR_PUPKE);

    /* port E: the pilot supply on, both roles; the companion computer's rail as the loader left it, unless the build says otherwise */
    S12XE_PORTE = (uint8_t)(S12XE_PORTE | BIT8(BOARD_PORTE_PILOT_SUPPLY));
    S12XE_DDRE = (uint8_t)(S12XE_DDRE | BIT8(BOARD_PORTE_PILOT_SUPPLY));
#ifdef BOARD_PE3_DRIVE_HIGH
    S12XE_PORTE = (uint8_t)(S12XE_PORTE | BIT8(BOARD_PORTE_COMPANION_5V));
    S12XE_DDRE = (uint8_t)(S12XE_DDRE | BIT8(BOARD_PORTE_COMPANION_5V));
#endif

    /* port A: the EV state pins low (state A) in both roles, as the loader leaves them; PA0 and PA1 inputs */
    S12XE_PORTA = (uint8_t)(S12XE_PORTA & (uint8_t)~STATE_PINS);
    S12XE_DDRA = (uint8_t)((S12XE_DDRA | STATE_PINS) & (uint8_t)~(BIT8(0) | BIT8(1)));

    /* port T: every pin an input (PT1 and PT2 share the pilot detector's net; PT6 holds the companion computer in reset if driven low) */
    S12XE_DDRT = 0;

    /* port P: the SE holds the pilot high from start-up so that LIN can run; the EV drives nothing. The detector, prox and the rest are inputs, no pull devices. */
#ifdef EV_CONFIG
    S12XE_DDRP = 0;
#else
    S12XE_PTP = (uint8_t)(S12XE_PTP | PILOT_PIN);
    S12XE_DDRP = PILOT_PIN;
#endif
    S12XE_PERP = 0;

    /* port H: the 5 V fault flags and the console's receive pin are inputs with pull-ups; PH3 drives the proximity pull-up (low = on), level first */
#if BOARD_PROX_PULLUP
    S12XE_PTH = (uint8_t)(S12XE_PTH & (uint8_t)~BIT8(BOARD_PTH_PROX_PULLUP));
#else
    S12XE_PTH = (uint8_t)(S12XE_PTH | BIT8(BOARD_PTH_PROX_PULLUP));
#endif
    S12XE_DDRH = (uint8_t)((S12XE_DDRH | BIT8(BOARD_PTH_PROX_PULLUP)) & (uint8_t)~(BIT8(BOARD_PTH_5V_FAULT_1) | BIT8(BOARD_PTH_5V_FAULT_2) | BIT8(BOARD_PTH_CONSOLE_RX)));
    S12XE_PERH = (uint8_t)(S12XE_PERH | BIT8(BOARD_PTH_5V_FAULT_1) | BIT8(BOARD_PTH_5V_FAULT_2) | BIT8(BOARD_PTH_CONSOLE_RX));

    /* port J: a pull-up on the LIN receive pin (the SCI takes both pins) */
    S12XE_PERJ = (uint8_t)(S12XE_PERJ | BIT8(BOARD_PTJ_LIN_RX));

    /* port AD0: the LIN transceiver's enable is held high by its pull-up (an input); the analog inputs are inputs; the loader's DIP1 (PAD08) is not touched */
    S12XE_DDR0AD0 = (uint8_t)(S12XE_DDR0AD0 & (uint8_t)~BIT8(BOARD_PT0AD0_LIN_ENABLE));
    S12XE_PER0AD0 = (uint8_t)(S12XE_PER0AD0 | BIT8(BOARD_PT0AD0_LIN_ENABLE));
    S12XE_DDR1AD0 = (uint8_t)(S12XE_DDR1AD0 & (uint8_t)~(BIT8(BOARD_ATD_PILOT) | BIT8(BOARD_ATD_PROX)));
}

static void adc_init(void) {
    S12XE_ATDCTL1 = (uint8_t)((0U << S12XE_ATDCTL1_SRES_SHIFT) | S12XE_ATDCTL1_SMP_DIS | 0x0FU);   /* 8-bit results, discharge before sampling, trigger channel at its reset value */
    S12XE_ATDCTL2 = 0;                                                                              /* no interrupts, no fast flag clear */
    S12XE_ATDCTL3 = S12XE_ATDCTL3_S1C;                                                              /* one conversion per sequence, left justified, no FIFO */
    S12XE_ATDCTL4 = (uint8_t)((7U << S12XE_ATDCTL4_SMP_SHIFT) | (BOARD_ATD_PRS << S12XE_ATDCTL4_PRS_SHIFT));   /* longest sample time, ATD clock = bus / 12 = 4 MHz */
}

static void pwm_init(void) {
#ifndef EV_CONFIG
    S12XE_PWME = (uint8_t)(S12XE_PWME & (uint8_t)~PILOT_PIN);                       /* stopped: the port drives the pin until hal_pilot_drive() says otherwise */
    S12XE_PWMPRCLK = (uint8_t)((S12XE_PWMPRCLK & (uint8_t)(0xFFU ^ S12XE_PWMPRCLK_PCKB_MASK)) | (BOARD_PWM_PCKB << S12XE_PWMPRCLK_PCKB_SHIFT));   /* clock B = bus / 16 */
    S12XE_PWMSCLB = BOARD_PWM_SCLB;                                                   /* scaled clock SB = B / (2 x 15) */
    S12XE_PWMCAE = (uint8_t)(S12XE_PWMCAE & (uint8_t)~PILOT_PIN);                   /* left aligned */
    S12XE_PWMCLK = (uint8_t)(S12XE_PWMCLK | PILOT_PIN);                             /* channel 6 on SB */
    S12XE_PWMPOL = (uint8_t)(S12XE_PWMPOL | PILOT_PIN);                             /* high for the first part of the period */
    S12XE_PWMCTL = 0;                                                                  /* no concatenation */
    S12XE_PWMSDN = 0;                                                                  /* no emergency shutdown */
    S12XE_PWMPER6 = BOARD_PWM_PERIOD;                                                  /* 100 steps: the duty register is the percentage */
    S12XE_PWMDTY6 = 50U;
#else
    S12XE_PWME = (uint8_t)(S12XE_PWME & (uint8_t)~PILOT_PIN);                       /* an EV never drives the pilot */
#endif
}

static void timer_init(void) {
    S12XE_TSCR1 = S12XE_TSCR1_TEN;                                                     /* counting, legacy prescaler (PRNT 0), no fast flag clear */
    S12XE_TSCR2 = (uint8_t)(BOARD_ECT_PR << S12XE_TSCR2_PR_SHIFT);                    /* bus / 2 = 24 MHz, no overflow interrupt */
    S12XE_TIOS = (uint8_t)(S12XE_TIOS | WINDOW_BIT);                                  /* channel 3: output compare, the sample window */
    S12XE_OCPD = (uint8_t)(S12XE_OCPD | WINDOW_BIT);                                  /* its compare does not drive PT3 */
    S12XE_TCTL2 = (uint8_t)(S12XE_TCTL2 & (uint8_t)(0xFFU ^ (S12XE_TCTL2_OM3 | S12XE_TCTL2_OL3)));
    S12XE_TFLG1 = WINDOW_BIT;
}

static void rti_init(void) {
    S12XE_RTICTL = (uint8_t)(S12XE_RTICTL_RTDEC | BOARD_RTI_RTR);                     /* 12 x 10^3 oscillator cycles = 1 ms */
    S12XE_CRGFLG = S12XE_CRGFLG_RTIF;
    S12XE_CRGINT = S12XE_CRGINT_RTIE;
}

static void console_init(void) {
    uint16_t sbr = (uint16_t)BOARD_CONSOLE_SBR;
    console_head = 0;
    console_tail = 0;
    hold_n = 0;
    passing = false;
    loader_armed_ms = 0;
    loader_go = false;
    loader_go_ms = 0;
    S12XE_SCI4SR2 = 0;                                                                 /* AMAP 0: the baud and control registers, not the alternative ones */
    S12XE_SCI4BDH = (uint8_t)(sbr >> 8);
    S12XE_SCI4BDL = (uint8_t)sbr;
    S12XE_SCI4CR1 = 0;                                                                 /* 8 data bits, no parity */
    S12XE_SCI4CR2 = (uint8_t)(S12XE_SCI_CR2_TE | S12XE_SCI_CR2_RE | S12XE_SCI_CR2_RIE);
}

void s12xet256_hw_init(void) {
    interrupts_init();
    S12XE_COPCTL = (uint8_t)(BOARD_COP_CR << S12XE_COPCTL_CR0_SHIFT);   /* the one write after reset (the loader leaves it); read back for the bench */
    s12xet256_copctl = S12XE_COPCTL;
#ifndef BOARD_START_GUARD_OFF
    if (start_guard()) {
        return;                         /* handed back to the loader (host builds only: on the part the watchdog has reset it) */
    }
#endif
    clock_init();                       /* before the console: SCI4's divisor is computed for the 48 MHz bus, and the part starts at 6 MHz */
    s12xet256_cop_feed();               /* a fresh 0.70 s from here: the lock wait ran on the 6 MHz bus; the main loop feeds it from its first pass */
    io_init();
    adc_init();
    rti_init();
    console_init();
    pwm_init();
    timer_init();
}

/* The cause of the last reset (lincp_reset_cause()): power-on or low voltage (PORF, LVRF) against anything else. The flags survive a system reset and are cleared
   here by writing 1 to them alone (11.3.2.4). The loader reads them but does not clear them, so they are still the reset's when this runs. */
uint8_t s12xet256_reset_cause(void) {
    uint8_t flags = S12XE_CRGFLG;
    S12XE_CRGFLG = (uint8_t)(S12XE_CRGFLG_PORF | S12XE_CRGFLG_LVRF | S12XE_CRGFLG_ILAF);
#ifndef BOARD_START_GUARD_OFF
    start_was_system = (flags & (S12XE_CRGFLG_PORF | S12XE_CRGFLG_LVRF)) == 0U;   /* for the start guard, which runs in s12xet256_hw_init */
#endif
    return (uint8_t)(((flags & (S12XE_CRGFLG_PORF | S12XE_CRGFLG_LVRF)) != 0U) ? LINCP_RESET_POWER_ON : LINCP_RESET_SYSTEM);
}
