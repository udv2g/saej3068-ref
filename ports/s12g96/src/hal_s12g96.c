/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * hal_s12g96.c - hal.h on the S12G96 of the reference board (board_ref.h).
 *
 * Written from the S12G reference manual (register bits: s12g96_bits.h, checked against it) and the wiring of the reference's own
 * hand-written hardware sources; no vendor header or runtime source is used. One interrupt level: no routine here is entered from another
 * and the read-modify-write helpers mask interrupts, so a write from the main loop and one from an interrupt cannot lose each other.
 * Flag registers (write 1 to clear) are only ever written with the exact mask: never read-modify-write.
 */
#include <stdint.h>
#include <stdbool.h>
#include "hal.h"
#include "lincp.h"
#include "s12g96_regs.h"
#include "s12g96_bits.h"
#include "board_ref.h"
#include "s12g96_port.h"

uint16_t port_tick_run_max_op;   /* the same, of the ticks that began and ended in Operation */
uint16_t port_tick_run_max;   /* the longest lincp_tick() so far, in counts of the timer: hal_lin_diag_get() */

#define BIT8(n) ((uint8_t)(1U << (n)))
#define WINDOW_BIT BIT8(BOARD_WINDOW_TIM_CH)
typedef char hal_check_window_channel[(BOARD_WINDOW_TIM_CH == 1U) ? 1 : -1];   /* the registers below are channel 1's by name */
#define CH_A 0
#define CH_B 1

#ifdef S12G96_HOST_REGFILE
/* host tests: the register file and the machine state are test-owned */
volatile uint8_t s12g96_regfile[0x400];
uint8_t s12g96_host_i_masked;                       /* 1 while interrupts are masked */
uint32_t s12g96_host_delay_us;
void (*s12g96_host_write_hook)(const volatile uint8_t *reg, uint8_t value);   /* sees every read-modify-write the helpers make, in order */
#endif

/* ---- interrupt mask and atomic access ------------------------------------------------------------------------------------------------- */

#ifdef S12G96_HOST_REGFILE
void (*s12g96_host_before_mask)(void);   /* an interrupt that comes in just before interrupts are masked */
hal_irq_state_t hal_irq_save(void) {
    hal_irq_state_t old;
    if (!s12g96_host_i_masked && s12g96_host_before_mask) s12g96_host_before_mask();
    old = s12g96_host_i_masked;
    s12g96_host_i_masked = 1;
    return old;
}
void hal_irq_restore(hal_irq_state_t previous) {
    s12g96_host_i_masked = (uint8_t)previous;
}
void s12g96_irq_enable(void) {
    s12g96_host_i_masked = 0;
}
#else
/* Not inline: the inline assembler uses the A register, which is free to use in an ordinary function. The previous mask is the
   interrupt-mask bit of the condition code register (0x10 = masked). */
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
void s12g96_irq_enable(void) {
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
#ifdef S12G96_HOST_REGFILE
    if (s12g96_host_write_hook) s12g96_host_write_hook(reg, *reg);
#endif
    hal_irq_restore(s);
}

static void reg_clear(volatile uint8_t *reg, uint8_t mask) {
    hal_irq_state_t s = hal_irq_save();
    *reg &= (uint8_t)~mask;
#ifdef S12G96_HOST_REGFILE
    if (s12g96_host_write_hook) s12g96_host_write_hook(reg, *reg);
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
#ifdef S12G96_HOST_REGFILE
    s12g96_host_delay_us += us;
#else
    /* against the free-running counter, in steps short enough for its 16 bits */
    uint16_t start = S12G_TCNT;
    while (us > 0) {
        uint16_t step = (us > 1000U) ? 1000U : us;
        uint16_t target = (uint16_t)(step * (BOARD_COUNTER_HZ / 1000000UL));
        while ((uint16_t)(S12G_TCNT - start) < target) {
        }
        start = (uint16_t)(start + target);
        us = (uint16_t)(us - step);
    }
#endif
}

/* ---- pilot ---------------------------------------------------------------------------------------------------------------------------- */

void hal_pilot_drive(uint8_t ch, hal_pilot_mode_t mode, uint8_t duty_percent) {
#ifdef EV_CONFIG
    (void)ch;            /* an EV never sources the pilot: PP4 and PP5 stay inputs and their PWM channels off */
    (void)mode;
    (void)duty_percent;
#else
    uint8_t pin = BIT8(ch == CH_B ? BOARD_PTP_PWM_B : BOARD_PTP_PWM_A);   /* the PWM channel number is the pin number */
    switch (mode) {
        case HAL_PILOT_LOW:
            reg_clear(&S12G_PTP, pin);     /* level first, then hand the pin back to the port */
            reg_clear(&S12G_PWME, pin);
            break;
        case HAL_PILOT_HIGH:
            reg_set(&S12G_PTP, pin);
            reg_clear(&S12G_PWME, pin);
            break;
        case HAL_PILOT_PWM:
            if (ch == CH_B) {
                S12G_PWMDTY4 = duty_percent;   /* period 100: the duty register is the percentage */
            } else {
                S12G_PWMDTY5 = duty_percent;
            }
            reg_set(&S12G_PWME, pin);
            break;
        default: /* HAL_PILOT_OFF */
            reg_clear(&S12G_PWME, pin);
            break;
    }
#endif
}

void hal_ev_state_set(uint8_t ch, char state) {
    uint8_t b = BIT8(ch == CH_B ? BOARD_PTT_STATE_B_B : BOARD_PTT_STATE_B_A);
    uint8_t c = BIT8(ch == CH_B ? BOARD_PTT_STATE_C_B : BOARD_PTT_STATE_C_A);
    hal_irq_state_t s = hal_irq_save();
    uint8_t v = (uint8_t)(S12G_PTT & (uint8_t)~(b | c));
    if (state == 'B' || state == 'C') {
        v |= b;
    }
    if (state == 'C') {
        v |= c;
    }
    S12G_PTT = v;   /* one write: no state in between */
#ifdef S12G96_HOST_REGFILE
    if (s12g96_host_write_hook) s12g96_host_write_hook(&S12G_PTT, v);
#endif
    hal_irq_restore(s);
}

static uint8_t adc_sample(uint8_t channel) {
    uint16_t guard;
    S12G_ATDCTL5 = channel;                 /* single conversion of one channel; the write starts it and clears the complete flag */
    for (guard = 0; guard < 2000U && (S12G_ATDSTAT0 & S12G_ATDSTAT0_SCF) == 0; guard++) {
    }
    return (uint8_t)(S12G_ATDDR0 >> 8);     /* left justified: the 8-bit result is the high byte */
}

uint8_t hal_pilot_sample(uint8_t ch) {
    return adc_sample(ch == CH_B ? BOARD_ATD_PILOT_B : BOARD_ATD_PILOT_A);
}

uint8_t hal_prox_sample(uint8_t ch) {
    return adc_sample(ch == CH_B ? BOARD_ATD_PROX_B : BOARD_ATD_PROX_A);
}

void hal_pilot_edge_arm(uint8_t ch, bool rising) {
    uint8_t bit = BIT8(ch == CH_B ? BOARD_PTP_PILOT_DET_B : BOARD_PTP_PILOT_DET_A);
    reg_put(&S12G_PPSP, bit, rising);       /* 1 = rising edge (and a pull-down, which stays off: PERP is not set) */
    S12G_PIFP = (uint8_t)(BIT8(BOARD_PTP_PILOT_DET_A) | BIT8(BOARD_PTP_PILOT_DET_B));   /* clear stale flags of both channels (write 1) */
    reg_set(&S12G_PIEP, bit);
}

void hal_pilot_edge_disarm(uint8_t ch) {
    reg_clear(&S12G_PIEP, BIT8(ch == CH_B ? BOARD_PTP_PILOT_DET_B : BOARD_PTP_PILOT_DET_A));
}

void hal_pilot_window_restart(void) {
    S12G_TC1 = (uint16_t)(S12G_TCNT + BOARD_WINDOW_COUNTS);
    S12G_TFLG1 = WINDOW_BIT;                /* clear the channel 1 flag (write 1) */
    reg_set(&S12G_TIE, WINDOW_BIT);
}

/* ---- contactor, charge LED, wake line, lock -------------------------------------------------------------------------------------------- */

void hal_contactor_set(uint8_t ch, bool closed) {
    reg_put(&S12G_PTT, BIT8(ch == CH_B ? BOARD_PTT_CONTACTOR_B : BOARD_PTT_CONTACTOR_A), closed);
}

void hal_charge_led_set(uint8_t ch, bool on) {
    (void)ch;   /* the reference board has no charge LED */
    (void)on;
}

void hal_vmu_wakeup_set(bool asserted) {
    reg_put(&S12G_PTJ, BIT8(BOARD_PTJ_VMU_WAKEUP), asserted);
}

void hal_lock_drive(uint8_t ch, hal_lock_drive_t what) {
    uint8_t plus = BIT8(ch == CH_B ? BOARD_PT0AD_RELAY_B_PLUS : BOARD_PT0AD_RELAY_A_PLUS);
    uint8_t minus = BIT8(ch == CH_B ? BOARD_PT0AD_RELAY_B_MINUS : BOARD_PT0AD_RELAY_A_MINUS);
    uint8_t on = (what == HAL_LOCK_LOCK) ? plus : (what == HAL_LOCK_UNLOCK) ? minus : 0;
    /* break before make: whatever must go off goes off first, then the side that comes on */
    reg_clear(&S12G_PT0AD, (uint8_t)((plus | minus) & (uint8_t)~on));
    if (on != 0) {
        reg_set(&S12G_PT0AD, on);
    }
}

hal_lock_state_t hal_lock_sense(uint8_t ch) {
    return ((S12G_PTIJ & BIT8(ch == CH_B ? BOARD_PTJ_SENSE_LOCK_B : BOARD_PTJ_SENSE_LOCK_A)) == 0) ? HAL_LOCK_LOCKED : HAL_LOCK_UNLOCKED;   /* the pin reads low when locked */
}

bool hal_stop_button(uint8_t ch) {
    (void)ch;         /* no button on this board */
    return false;
}

/* ---- console on SCI2: a transmit queue drained by the transmit-empty interrupt ------------------------------------------------------------ */

#define CONSOLE_TX_SIZE 256U     /* a power of two that fits the 8-bit indices */
static uint8_t console_tx[CONSOLE_TX_SIZE];
static volatile uint8_t console_head, console_tail;    /* head: next free slot; tail: next to send */

bool hal_console_putc(char c) {
    hal_irq_state_t s;
    uint8_t next;
    bool ok;
    s = hal_irq_save();                       /* before the head is read: the tick prints too */
    next = (uint8_t)(console_head + 1U);
    ok = (next != console_tail);
    if (ok) {
        console_tx[console_head] = (uint8_t)c;
        console_head = next;
        S12G_SCI2CR2 |= S12G_SCI_CR2_TIE;    /* the interrupt sends it (control register: no flag bits in it) */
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
    return (uint16_t)(now - (uint16_t)(S12G_TC0 - (uint16_t)(BOARD_COUNTER_HZ / 2000UL)));   /* TC0: when the LIN tick is due next (s12g96_lin_config.h) */
}
static void busy_begin(void) {
    uint16_t now = S12G_TCNT, since = since_lin_tick(now);
    if ((uint16_t)(now - busy_to) >= LATE_COUNTS) {
        busy_from = (since < LATE_COUNTS) ? (uint16_t)(now - since) : now;      /* right after the LIN tick, too, without a gap */
    }
}
static void busy_end(void) { busy_to = S12G_TCNT; }

static uint16_t edge_late(uint16_t now) {
    uint16_t since = since_lin_tick(now);
    if ((uint16_t)(now - busy_to) < LATE_COUNTS) {
        return (uint16_t)(now - busy_from + ENTRY_COUNTS);
    }
    return (since < LATE_COUNTS) ? (uint16_t)(since + ENTRY_COUNTS) : 0U;
}

void s12g96_sci2_service(void) {
    uint8_t sr1 = S12G_SCI2SR1;
    busy_begin();
    if ((sr1 & S12G_SCI_SR1_RDRF) != 0) {
        lincp_console_rx(S12G_SCI2DRL);       /* reading the status and then the data register clears the flag */
    } else if ((sr1 & S12G_SCI_SR1_OR) != 0) {
        (void)S12G_SCI2DRL;                   /* an overrun clears the same way */
    }
    if ((sr1 & S12G_SCI_SR1_TDRE) != 0 && (S12G_SCI2CR2 & S12G_SCI_CR2_TIE) != 0) {
        if (console_tail != console_head) {
            S12G_SCI2DRL = console_tx[console_tail];
            console_tail = (uint8_t)(console_tail + 1U);
        } else {
            S12G_SCI2CR2 = (uint8_t)(S12G_SCI2CR2 & (~S12G_SCI_CR2_TIE & 0xFFU));   /* the mask kept within 8 bits: a cast of ~0x80U would lose data */
        }
    }
    busy_end();
}

/* ---- interrupt services ---------------------------------------------------------------------------------------------------------------- */

void s12g96_rti_service(void) {
    busy_begin();
    S12G_CPMUFLG = S12G_CPMUFLG_RTIF;      /* write 1 to clear; only this flag */
    {
        bool op = lincp_in_operation();
        uint16_t run = S12G_TCNT;              /* 24 counts a microsecond; it wraps after 2.7 ms */
        lincp_tick();
        run = (uint16_t)(S12G_TCNT - run);
        if (run > port_tick_run_max) {
            port_tick_run_max = run;
        }
        if (op && run > port_tick_run_max_op && lincp_in_operation()) {
            port_tick_run_max_op = run;
        }
    }
    busy_end();
}

void s12g96_tim1_service(void) {
    busy_begin();
    S12G_TFLG1 = WINDOW_BIT;
    lincp_pilot_window_expired();           /* restarts the window itself */
    busy_end();
}

void s12g96_portp_service(void) {
    uint16_t now = S12G_TCNT;               /* first: the timestamp is the edge's */
    uint16_t late = edge_late(now);
    uint8_t mine = (uint8_t)(BIT8(BOARD_PTP_PILOT_DET_A) | BIT8(BOARD_PTP_PILOT_DET_B));
    uint8_t flags = (uint8_t)(S12G_PIFP & S12G_PIEP & mine);
    uint8_t polarity = S12G_PPSP;           /* the polarity armed is the edge that came: read it before lincp re-arms */
    S12G_PIFP = flags;                      /* clear exactly what is handled (write 1) */
    if ((flags & BIT8(BOARD_PTP_PILOT_DET_A)) != 0) {
        lincp_pilot_edge(CH_A, (polarity & BIT8(BOARD_PTP_PILOT_DET_A)) != 0, now, late);
    }
    if ((flags & BIT8(BOARD_PTP_PILOT_DET_B)) != 0) {
        lincp_pilot_edge(CH_B, (polarity & BIT8(BOARD_PTP_PILOT_DET_B)) != 0, now, late);
    }
}

/* ---- watchdog ------------------------------------------------------------------------------------------------------------------------ */

void s12g96_cop_feed(void) {
    S12G_CPMUARMCOP = 0x55U;
    S12G_CPMUARMCOP = 0xAAU;
}

/* ---- the trap --------------------------------------------------------------------------------------------------------------------------- */

/* Every interrupt vector the port does not use leads here (s12g96_trap_isr; tools/gen_s12g96_prm.py --default-vector), and so do the unimplemented-opcode trap, SWI and
   XIRQ: the part has taken an interrupt nothing enabled or nothing can be assumed about, so the program's state is not to be trusted. Nothing here reads RAM or calls
   anything. The outputs go to the levels the reset leaves them at (port T low: EV state pins at A, SE contactors open; the lock bridge coasting; the SE's pilot pins
   high with the PWM stopped: state A; an EV's are inputs and stay so, with its pilot switches off), and the part is reset at once: a value other than $55 and $AA written to CPMUARMCOP is a COP reset (S12CPMU 10.3.2.12), whose vector,
   like the clock monitor's, is the reset entry. The watchdog is on from the first thing hw_init does; if it were not, the part waits here for ever with its outputs safe. */
void s12g96_trap_service(void) {
#ifndef EV_CONFIG
    uint8_t pilot = (uint8_t)(BIT8(BOARD_PTP_PWM_A) | BIT8(BOARD_PTP_PWM_B));
#endif
    uint8_t lock = (uint8_t)(BIT8(BOARD_PT0AD_RELAY_A_PLUS) | BIT8(BOARD_PT0AD_RELAY_A_MINUS) | BIT8(BOARD_PT0AD_RELAY_B_PLUS) | BIT8(BOARD_PT0AD_RELAY_B_MINUS));
    S12G_PTT = 0U;
    S12G_PT0AD = (uint8_t)(S12G_PT0AD & (uint8_t)~lock);
#ifdef EV_CONFIG
    S12G_PT0AD = (uint8_t)(S12G_PT0AD | (uint8_t)(BIT8(BOARD_PT0AD_PWM_ENABLE_A) | BIT8(BOARD_PT0AD_PWM_ENABLE_B)));   /* the pilot switches off */
#else
    S12G_PTP = (uint8_t)(S12G_PTP | pilot);
    S12G_PWME = (uint8_t)(S12G_PWME & (uint8_t)~pilot);
#endif
    S12G_CPMUARMCOP = 0x00U;
#ifndef S12G96_HOST_REGFILE
    for (;;) {
    }
#endif
}

/* ---- initialisation ------------------------------------------------------------------------------------------------------------------- */

#define COP_RATE_CR 0x04U       /* CR[2:0] = 100: 2^20 cycles of the internal 1 MHz clock, about one second (Table 10-13); tune on the board */

/* 12 MHz crystal -> PLL -> 24 MHz bus. The system clock is the PLL from reset (PLLSEL = 1) and runs at a quarter of the VCO until it locks,
   so the sequence is: enable the oscillator, set the dividers, wait for the lock and the oscillator qualification, then let the real-time
   interrupt use the oscillator. If they never come, spin: the watchdog resets and tries again, with every output still at its reset level. */
static void clock_init(void) {
    uint32_t guard;
    S12G_CPMUPROT = 0x26U;                                          /* clock configuration registers unprotected (they are at reset) */
    S12G_CPMUOSC = S12G_CPMUOSC_OSCE;
    S12G_CPMUREFDIV = (uint8_t)((BOARD_REFFRQ << S12G_CPMUREFDIV_REFFRQ_SHIFT) | (BOARD_REFDIV << S12G_CPMUREFDIV_REFDIV_SHIFT));
    S12G_CPMUSYNR = (uint8_t)((BOARD_VCOFRQ << S12G_CPMUSYNR_VCOFRQ_SHIFT) | (BOARD_SYNDIV << S12G_CPMUSYNR_SYNDIV_SHIFT));
    S12G_CPMUPOSTDIV = (uint8_t)(BOARD_POSTDIV << S12G_CPMUPOSTDIV_POSTDIV_SHIFT);
    for (guard = 0; guard < 400000UL && (S12G_CPMUFLG & (S12G_CPMUFLG_LOCK | S12G_CPMUFLG_UPOSC)) != (S12G_CPMUFLG_LOCK | S12G_CPMUFLG_UPOSC); guard++) {
    }
    if ((S12G_CPMUFLG & (S12G_CPMUFLG_LOCK | S12G_CPMUFLG_UPOSC)) != (S12G_CPMUFLG_LOCK | S12G_CPMUFLG_UPOSC)) {
        for (;;) {
        }
    }
    S12G_CPMUCLKS |= S12G_CPMUCLKS_RTIOSCSEL;                       /* real-time interrupt on the oscillator (needs UPOSC) */
}

static void io_init(void) {
    uint8_t unused_p;

    /* port T: all outputs, all low: EV pins at state A / SE contactors open */
    S12G_PTT = 0;
    S12G_DDRT = 0xFFU;

    /* port S: pull-ups on the two LIN receive pins; the unused upper four outputs low (the LIN transmit and receive pins are the SCI's) */
    S12G_PERS = (uint8_t)(BIT8(0) | BIT8(2));
    S12G_PTS = 0;
    S12G_DDRS = 0xF0U;

    /* port P: the SE's pilot outputs high (so LIN is possible); the EV sources no pilot, its two pins stay inputs. The two detect inputs and the over-temperature input, the rest low */
    unused_p = (uint8_t)(BIT8(6) | BIT8(1) | BIT8(0));
#ifdef EV_CONFIG
    S12G_PTP = 0;
    S12G_DDRP = unused_p;
#else
    S12G_PTP = (uint8_t)(BIT8(BOARD_PTP_PWM_A) | BIT8(BOARD_PTP_PWM_B));
    S12G_DDRP = (uint8_t)(BIT8(BOARD_PTP_PWM_A) | BIT8(BOARD_PTP_PWM_B) | unused_p);
#endif

    /* port J: LIN enables on, wake and shutdown lines low; the sense pins are inputs in the EV, low outputs in the SE */
    S12G_PERJ = 0;
    S12G_PTJ = (uint8_t)(BIT8(BOARD_PTJ_LIN_A_ENABLE) | BIT8(BOARD_PTJ_LIN_B_ENABLE));
#ifdef EV_CONFIG
    S12G_DDRJ = 0x0FU;
#else
    S12G_DDRJ = 0xFFU;
#endif

    /* port AD: the 0AD half drives the lock H-bridge (low = coasting) and the enables of the two pilot switches: low = enabled in the SE; high in the EV, so
       that no switch, if the board has them, connects the pilot to the +/-12 V supply. The unused 1AD pins are outputs low, the four analog inputs (1AD0..3) have their digital input buffers off */
#ifdef EV_CONFIG
    S12G_PT0AD = (uint8_t)(BIT8(BOARD_PT0AD_PWM_ENABLE_A) | BIT8(BOARD_PT0AD_PWM_ENABLE_B));
#else
    S12G_PT0AD = 0;
#endif
    S12G_DDR0AD = 0xFFU;
    S12G_PT1AD = 0;
    S12G_DDR1AD = 0xF0U;
    S12G_ATDDIENL = (uint8_t)(S12G_ATDDIENL & (uint8_t)~(BIT8(BOARD_ATD_PILOT_A) | BIT8(BOARD_ATD_PILOT_B) | BIT8(BOARD_ATD_PROX_A) | BIT8(BOARD_ATD_PROX_B)));
}

static void adc_init(void) {
    S12G_ATDCTL1 = (uint8_t)((0U << S12G_ATDCTL1_SRES_SHIFT) | S12G_ATDCTL1_SMP_DIS | 0x0FU);   /* 8-bit results, discharge before sampling, trigger channel at its reset value */
    S12G_ATDCTL3 = S12G_ATDCTL3_S1C;                                                             /* one conversion per sequence, left justified, no FIFO */
    S12G_ATDCTL4 = (uint8_t)((7U << S12G_ATDCTL4_SMP_SHIFT) | (1U << S12G_ATDCTL4_PRS_SHIFT));   /* longest sample time (24 clocks), ATD clock = bus / 4 = 6 MHz (at most 8 MHz) */
}

static void pwm_init(void) {
#ifdef EV_CONFIG
    S12G_PWME = 0;                                                 /* no pilot output: every channel stays off */
#else
    uint8_t both = (uint8_t)(BIT8(BOARD_PTP_PWM_A) | BIT8(BOARD_PTP_PWM_B));
    S12G_PWMPRCLK = (uint8_t)(3U << S12G_PWMPRCLK_PCKA_SHIFT);   /* clock A = bus / 8 */
    S12G_PWMSCLA = 15U;                                            /* scaled clock A = A / (2 * 15) */
    S12G_PWMCAE = 0;                                               /* left aligned */
    S12G_PWMCLK = both;                                            /* channels 4 and 5 use the scaled clock A */
    S12G_PWMPER4 = 100U;                                           /* period of 100 steps: the duty register is the percentage */
    S12G_PWMPER5 = 100U;
    S12G_PWMDTY4 = 50U;
    S12G_PWMDTY5 = 50U;
    S12G_PWMPOL = both;                                            /* the pin is high for the first part of the period */
    S12G_PWME = 0;                                                 /* stopped: the pilot pins are driven by the port until hal_pilot_drive() says otherwise */
#endif
}

static void timer_init(void) {
    S12G_TSCR1 = S12G_TSCR1_TEN;     /* the free-running counter at the bus clock (prescaler 0 at reset) */
    S12G_TSCR2 = 0;
    S12G_TIOS = WINDOW_BIT;          /* channel 1: output compare, pin not connected (its output action is off), the sample window */
    S12G_TIE = 0;
    S12G_TFLG1 = 0xFFU;
}

static void rti_init(void) {
    S12G_CPMURTI = (uint8_t)(S12G_CPMURTI_RTDEC | (BOARD_RTI_RTR_LOW & 0x0FU));   /* RTR[6:4] = 0, RTR[3:0] = 11: 12 * 10^3 cycles */
    S12G_CPMUINT = S12G_CPMUINT_RTIE;
}

static void console_init(void) {
    uint16_t sbr = (uint16_t)BOARD_CONSOLE_SBR;
    console_head = 0;
    console_tail = 0;
    S12G_SCI2BDH = (uint8_t)(sbr >> 8);
    S12G_SCI2BDL = (uint8_t)sbr;
    S12G_SCI2CR1 = 0;                                               /* 8 data bits, no parity */
    S12G_SCI2CR2 = (uint8_t)(S12G_SCI_CR2_TE | S12G_SCI_CR2_RE | S12G_SCI_CR2_RIE);
}

void s12g96_hw_init(void) {
    S12G_CPMUCOP = COP_RATE_CR;        /* write once after reset: enables the watchdog */
    clock_init();
    io_init();
    adc_init();
    rti_init();
    console_init();
    pwm_init();
    timer_init();
}

/* The cause of the last reset (lincp_reset_cause()): power-on or low voltage (PORF, LVRF) against anything else (the watchdog, the clock monitor,
   an illegal address, the reset pin, which leave both clear). The three reset flags survive a system reset and are cleared here by writing 1
   to them alone (S12CPMU 10.3.2.4), so that the next reset is read afresh; the other flags of the register are left as they are. */
uint8_t s12g96_reset_cause(void) {
    uint8_t flags = S12G_CPMUFLG;
    S12G_CPMUFLG = (uint8_t)(S12G_CPMUFLG_PORF | S12G_CPMUFLG_LVRF | S12G_CPMUFLG_ILAF);
    return (uint8_t)(((flags & (S12G_CPMUFLG_PORF | S12G_CPMUFLG_LVRF)) != 0U) ? LINCP_RESET_POWER_ON : LINCP_RESET_SYSTEM);
}
