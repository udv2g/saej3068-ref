<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware -->

# The MC9S12G96 port

The port for the reference board's NXP MC9S12G96 (S12 CPU, 96 KB flash, 8 KB RAM, no XGATE), for both roles. It was written from the public
S12G family reference manual and the S12 CPU reference manual; no vendor start-up, paging or device header is used or redistributed. Building it
is described in [docs/BUILDING.md](../../docs/BUILDING.md); this page is what the port does and why.

<!-- BEGIN GENERATED g96-status (tools/gen_docs.py): do not edit by hand -->
**Status on 2026-12-24.** Never run on a board; it is host-tested (its HAL on a register file, its LIN glue through the whole pair bench on the part's model). Vendor builds with CodeWarrior for S12(X) 5.2, the vendor's HC12/HCS12X compiler and linker: both roles on 2026-11-25, and again on 2026-12-23 with the firmware sources of commit `d5b4480`: 0 errors, no initialised data, build gate passed. The CRC pages of 2026-12-24 have not been built with it. Not yet measured on any part: the interrupt latency, the stack depth, the analog scaling of the pilot and proximity inputs.
<!-- END GENERATED g96-status -->

## Files

| File | What it is |
|---|---|
| `src/s12g96_reset.c` | the reset entry `lincp_reset`: loads the stack pointer, clears all of RAM, calls `main` |
| `src/main.c` | reset cause, hardware set-up, `lincp_init()`, interrupts on, the loop that feeds the watchdog and calls `lincp_main_step()` |
| `src/hal_s12g96.c` | 20 of the 23 functions of `hal.h` (two are in `src/identity_ref.c`, one in `src/lin_driver/hal_lin_diag.c`), and the services behind the interrupt routines |
| `src/s12g96_isr.c` | the interrupt routines: thin wrappers placed in unpaged memory, each calling a service |
| `src/identity_ref.c` | placeholder identity strings (`hal_identity_string`) and the certification times, all Not Available (`hal_certification_time`): **a product replaces this file** |
| `src/lin_driver/` | five two-line units, each including the board's LIN configuration and then the open S12 SCI port's wrapper of the same name, and `hal_lin_diag.c` (the driver's counters for the seam) |
| `include/board_ref.h` | the board's wiring and clock; compile-time checks that the PLL codes fit the manual's tables and the bus is within its limit |
| `include/s12g96_lin_config.h` | what the open S12 SCI port needs: the part, the bus clock, which SCIs, the tick channel and period |
| `include/s12g96_port.h` | the services and start-up functions `main` calls |
| `include/s12g96_regs.h`, `include/s12g96_bits.h`, `include/s12g96_device.h` | registers, bit masks, memory map and vector addresses, **generated** from the manual's text and checked against it (`tools/gen_s12g96_regs.py`, `gen_s12g96_bits.py`, `gen_s12g96_device.py`) |
| `data/s12g96_device.json` | the parsed memory map, vector table and register blocks the generators use |
| `data/budget.json` | the size limits of the build gate |
| `link/s12g96_segments.prm.inc` | the generated memory segments of the linker parameter file |
| `link/vectors.json` | the one list of interrupt routines; the parameter file and the gate are made from it |

## Clock and time

* 12 MHz crystal, PLL to a 48 MHz VCO, **24 MHz bus** (`board_ref.h`: REFDIV 0, SYNDIV 1, POSTDIV 0). The system clock is the PLL from reset, so
  the set-up enables the oscillator, sets the dividers, then waits for lock (a bounded wait; if lock never comes the watchdog resets).
* **The application's tick:** the real-time interrupt on the oscillator, decimal mode, 12 000 cycles: exactly 1 ms.
* **The pilot timestamps:** the free-running timer at the bus clock (24 MHz). The sample window is an output compare on timer channel 1.
* **The ADC clock:** bus / 4 = 6 MHz (the part takes 0.25 to 8 MHz). An 8-bit conversion with the longest sample time takes at most 39 clocks, 6.5 µs. The
  layer samples the pilot 6 µs after an edge, so the sample is in well before the end of the shortest pilot phase, 30 µs ([HAL.md](../../docs/HAL.md#hal_pilot_sample)).
* **The LIN driver's tick:** 500 µs on timer channel 0. The two channels must differ; the driver configuration refuses a clash at compile time.
* **The watchdog** (COP) is enabled first, about 1 s, fed once per main-loop pass. The period is to be tuned on the board.

## Pins

The reference board's wiring, as `include/board_ref.h` states it. **It has not yet been checked against the board's netlist.** The EV state pins
and the SE contactor outputs are the same port T pins: one board serves both roles.

**The pilot outputs in the EV role.** The pilot is an SE output ([HAL.md](../../docs/HAL.md#rules-that-hold-for-every-function)). In an EV build
PP4 and PP5 stay inputs, their PWM channels stay off and `hal_pilot_drive()` does nothing. On the reference board (`Hardware/KiCad`), those pins and
the two enables (PT0AD bits 1 and 2) go to the analog switches SW1 and SW2 (DG470), which connect the pilots to the ±12 V supply through 976 Ω. The EV
and EVB variants do not fit the switches. An EV build drives both enables high, also in the trap, which opens both sides of each switch, so an EV
build cannot drive the pilot on a board that has them either.

<!-- BEGIN GENERATED pins (tools/gen_docs.py): do not edit by hand -->
| Port | Bit | Name in `board_ref.h` | Note |
|---|---|---|---|
| T | 2 | `BOARD_PTT_STATE_B_A` | EV: pin high = state B or C of channel A |
| T | 3 | `BOARD_PTT_STATE_C_A` | EV: pin high = state C of channel A |
| T | 4 | `BOARD_PTT_STATE_B_B` |  |
| T | 5 | `BOARD_PTT_STATE_C_B` |  |
| T | 2 | `BOARD_PTT_CONTACTOR_A` | SE: pin high = contactor A closed |
| T | 4 | `BOARD_PTT_CONTACTOR_B` |  |
| P | 5 | `BOARD_PTP_PWM_A` | PWM channel 5 |
| P | 4 | `BOARD_PTP_PWM_B` | PWM channel 4 |
| P | 2 | `BOARD_PTP_PILOT_DET_A` | edge interrupts on port P |
| P | 3 | `BOARD_PTP_PILOT_DET_B` |  |
| P | 7 | `BOARD_PTP_OVER_TEMP` | input |
| J | 0 | `BOARD_PTJ_LIN_A_ENABLE` |  |
| J | 1 | `BOARD_PTJ_LIN_B_ENABLE` |  |
| J | 2 | `BOARD_PTJ_VMU_WAKEUP` |  |
| J | 3 | `BOARD_PTJ_SLEEP_SHDN` |  |
| J | 4 | `BOARD_PTJ_SENSE_LOCK_A` | low = locked |
| J | 5 | `BOARD_PTJ_SENSE_UNLOCK_A` |  |
| J | 6 | `BOARD_PTJ_SENSE_LOCK_B` |  |
| J | 7 | `BOARD_PTJ_SENSE_UNLOCK_B` |  |
| AD (0AD half) | 7 | `BOARD_PT0AD_RELAY_B_PLUS` |  |
| AD (0AD half) | 6 | `BOARD_PT0AD_RELAY_B_MINUS` |  |
| AD (0AD half) | 5 | `BOARD_PT0AD_RELAY_A_PLUS` |  |
| AD (0AD half) | 4 | `BOARD_PT0AD_RELAY_A_MINUS` |  |
| AD (0AD half) | 2 | `BOARD_PT0AD_PWM_ENABLE_B` | SW2 (DG470, EN active low): low = the switch drives pilot B, high = both its sides open; high in EV builds |
| AD (0AD half) | 1 | `BOARD_PT0AD_PWM_ENABLE_A` | SW1, the same for pilot A |
| ADC input AN | 0 | `BOARD_ATD_PILOT_A` |  |
| ADC input AN | 1 | `BOARD_ATD_PILOT_B` |  |
| ADC input AN | 2 | `BOARD_ATD_PROX_A` |  |
| ADC input AN | 3 | `BOARD_ATD_PROX_B` |  |
<!-- END GENERATED pins -->

Serial: the LIN interfaces are SCI0 (channel A) and SCI1 (channel B), through the open driver; the debug console is SCI2 at 115 200 bit/s. The
build always enables SCI0, and SCI1 only without `CH_A_ONLY`; it never gives SCI2 to the LIN driver. Without `CH_A_ONLY` channel B still cannot run LIN-CP: the
generated configuration's second interface is inert ([CONFIGURATION.md](../../docs/CONFIGURATION.md#role-and-channels)), so give `CH_A_ONLY` always. LIN runs at 19 200 bit/s: divisor 78 at 24 MHz gives
19 230.8 bit/s, +0.16 %, within the driver's 0.5 % limit for a commander. The SE sends a break of 14 bit times rather than the driver's default of
13, LIN's minimum: a responder that counts bits at a slightly slower rate would otherwise see the break short by the divisor's error.

## Interrupts

The S12 CPU has a single maskable interrupt level (an I bit, no priority registers), so the one-level rule of the seam holds by construction: every
routine runs with the mask set by the hardware and nothing unmasks inside it (`test_hal_s12g96.py` counts the unmask instructions). Write-1-to-clear
flags are only ever written with the exact mask, never read-modify-written.

<!-- BEGIN GENERATED vectors (tools/gen_docs.py): do not edit by hand -->
| Vector | Routine | Build |
|---|---|---|
| RTI | `s12g96_rti_isr` | every |
| PORT_P | `s12g96_portp_isr` | every |
| TIM_CH1 | `s12g96_tim1_isr` | every |
| SCI2 | `s12g96_sci2_isr` | every |
| SCI0 | `LINP_isr_sci0` | every |
| TIM_CH0 | `LINP_isr_tick` | every |
| SCI1 | `LINP_isr_sci1` | two LIN interfaces (without `CH_A_ONLY`) |
| reset, COP reset, clock-monitor reset | `lincp_reset` | every |
| every other vector of the part | `s12g96_trap_isr` | every |
<!-- END GENERATED vectors -->

**The trap.** Every vector the port does not use leads to `s12g96_trap_isr`. It brings the outputs to their reset levels (EV state pins at A, SE
contactors open, the lock bridge coasting, the pilots high with their PWM stopped), then writes a value to the watchdog's arm register that the
manual makes a watchdog reset, and waits. It reads no variable and calls nothing. The watchdog and clock-monitor resets have their own vectors,
which lead to the reset entry like the reset itself; `main` reads the reset flags first and passes the cause to the application, whose SE then
reports a restart after an MCU reset (J3068 Table 16, 0x15).

**Order of service.** On this part a pending interrupt with a higher vector address is served first: RTI, then the LIN driver's tick, the sample
window, SCI0, SCI2, and port P (the pilot edges) last. A long routine above delays the pilot edge's timestamp, which is read at the routine's entry.

## Memory

* RAM 8 KB at 0x2000 to 0x3FFF, unpaged. The stack is the linker's `.stack` at the bottom of RAM; its top is generated together with the parameter
  file (`s12g96_layout.h`), so the two cannot disagree.
* **No copy-down.** The reset entry clears RAM; the parameter file has no copy-down or zero-out placement, so the program must contain **no
  writable data with a non-zero initialiser**. The application sets everything in code ([ARCHITECTURE.md](../../docs/ARCHITECTURE.md#start-up));
  the build gate fails on any initialised object the linker reports.
* **Paging.** Only code is banked (flash pages 0x0A, 0x0B, 0x0C, 0x0E through the window at 0x8000). Constant data, strings, interrupt routines and
  the reset entry stay in unpaged flash. Banked calls set the page in the call and return instructions, so no far-data runtime is needed, as long as
  no far data pointer exists (`_FAR_` is empty in `lincp_platform.h`). The flash configuration field (0xFF00 to 0xFF0F) and the vector table
  (0xFF80 to 0xFFFF) are kept out of every placement.

Sizes of the last vendor-compiler build (2026-12-23, the firmware sources of commit `d5b4480`, one LIN interface, all components real, 1 KB stack):

| | SE | EV |
|---|---|---|
| banked code | 31 805 B | 29 284 B |
| unpaged ROM (of 32 KB) | 5 659 B | 4 941 B |
| RAM used (of 8 KB) | 6 426 B | 6 371 B |
| RAM free | 1 766 B | 1 821 B |

Of the RAM, the LIN driver takes 543 B for one SCI. A second LIN interface needs about 400 B more.

The build gate holds an image to these limits:

<!-- BEGIN GENERATED budget (tools/gen_docs.py): do not edit by hand -->
| Limit | Bytes |
|---|---|
| RAM left free, at least | 1024 |
| stack, at least | 1024 |
| unpaged ROM, at most | 24576 |
| banked code, at most | 49152 |
<!-- END GENERATED budget -->

## What is still to be shown on a part

1. That the PLL locks, the flags clear and the ADC samples as the manual says; the watchdog period.
2. The pin map against the board's netlist.
3. The real length of the application's tick (the budget is in [TIMING.md](../../docs/TIMING.md#the-interrupt-budget)) and the real stack depth:
   the console's `>D:A#` counters over a soak show the first, a high-water mark the second.
4. That a watchdog reset, a clock-monitor reset and a stray interrupt arrive where the map says.
5. The product's own identity strings and certification times in place of `identity_ref.c`.
