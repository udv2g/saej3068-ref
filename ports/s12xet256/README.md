<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware -->

# The MC9S12XET256 port

The second port of `lincp/`. It runs on a controller board with an NXP MC9S12XET256 (LQFP-112) and a LIN add-on. The same board serves both
roles: a link on the add-on joins LIN to the +12 V pilot source on the supply equipment's board. LIN rides on the control pilot itself, with
no separate wire, and there is one charging channel.

<!-- BEGIN GENERATED xe-status (tools/gen_docs.py): do not edit by hand -->
**Status on 2026-12-25.** Ran on a pair of XET256 bench boards on 2026-12-22 (commit `3c370c6`) and on 2026-12-24 and 25 (commit `249caa2`), as **bench builds** (`prepare se OUTDIR --bench` and `prepare ev OUTDIR --bench --pe3-high`: proximity checking off, so not for a vehicle; Protocol Version 252 on) and without mains voltage. **What came after `249caa2` has not run on a board:** PWM charging, the ordered stop with a load current, the inlet lock, the stop button, the shorter tick. In those runs version 2 reached the charging state (S2 and the contactor commanded closed) with another implementation in both roles and with itself, ran a 2-hour soak and a night of stops, LIN sleep and wake-ups without a restart of its own, and started again after resets of either board. The EV lost a received byte in 27 of 339 wake-ups, without a delay of the charging. What was done and measured: [TESTING](../../docs/TESTING.md#runs-on-a-bench). Host-tested as well: its HAL on a register file, its LIN glue through the whole pair bench on the part's model, its device data and pins against the manual. Vendor builds with CodeWarrior for S12(X) 5.2, the vendor's HC12/HCS12X compiler and linker: both roles on 2026-12-19, on 2026-12-22 with the fixes the first bench run found, on 2026-12-23, and on 2026-12-24 with the firmware sources of commit `249caa2`, each time with `--bench`: 0 errors, build gate and loader-image check passed. Not yet measured on any part: the interrupt latency, the stack depth, the analog scaling of the pilot and proximity inputs.
<!-- END GENERATED xe-status -->

- The HAL runs on a register file in both roles and every build option.
- The LIN glue runs the whole pair bench on the open stack's model of this part.
- The device data, registers, bits and pin numbers are checked against the manual's text.
- The vendor builds of both roles with `--bench`: on 2026-12-19, SE 31.6 KB banked code and 6.3 KB RAM, EV 29.3 KB and 6.3 KB; on 2026-12-22, SE
  32 229 B banked code, 5 957 B unpaged ROM and 6 490 B RAM (1 678 B free), EV 29 667 B, 5 239 B and 6 434 B (1 734 B free); on 2026-12-24 (the firmware
  sources of commit `249caa2`), SE 36 659 B, 7 131 B and 6 759 B (1 409 B free), EV 34 777 B, 6 291 B and 6 706 B (1 462 B free). The images in the
  loader's form passed `tools/s12x_loader_image.py check`.

The board's wiring comes from its maintainers' pin list. The bench run of 2026-12-22 used it on two boards, the SE board with its pilot detector on
PP1 and the EV board reworked to PP2; what that run did and did not show is under [What remains on a part](#what-remains-on-a-part).

## Files

| File | What it is |
|---|---|
| `include/board_xet256.h` | the board: clock, pins (with their LQFP-112 numbers), PWM, ATD, console, the analog scale; the build options (below) |
| `include/s12xet256_lin_config.h` | the open S12 SCI port's configuration: the part, 48 MHz, LIN on SCI2, every LIN vector at level 1, the 14-bit commander break |
| `include/s12xet256_port.h` | what `main.c` and the interrupt wrappers call |
| `include/s12xet256_device.h`, `s12xet256_regs.h`, `s12xet256_bits.h` | generated from the manual by `tools/gen_s12xet256_device.py`, `gen_s12xet256_regs.py`, `gen_s12xet256_bits.py` |
| `src/hal_s12xet256.c` | 21 of the 24 functions of `hal.h` (two are in `src/identity_ref.c`, one in `src/lin_driver/hal_lin_diag.c`), the start-up (`s12xet256_hw_init`), the interrupt services, the trap |
| `src/s12xet256_reset.c` | the entry: masks interrupts, loads the stack, clears RAM around the start guard and the loader's handshake bytes, calls `main` |
| `src/s12xet256_marker.c` | the loader's marker word, 0xABCD at 0xE7DE |
| `src/s12xet256_isr.c` | thin interrupt wrappers |
| `src/main.c`, `src/identity_ref.c` | as on the S12G96 port |
| `src/lin_driver/` | the five two-line wrappers of the open S12 SCI port, and `hal_lin_diag.c` |
| `data/loader.json` | what the board's resident loader expects of an image: the application area, the marker, the vector base, the entry word, the handshake bytes, the record size |
| `data/s12xet256_device.json`, `*_check.json` | the parsed device data and the record of the register and bit checks |
| `data/budget.json` | the limits of the build gate |
| `link/vectors.json` | which routine each vector gets |
| `link/s12xet256_segments.prm.inc` | the linker segments of the application area |

## Board, roles and build options

- **Role:** the usual `EV_CONFIG` (else SE) and `CH_A_ONLY`, which the board requires: a build without it stops with `#error`.
- **Pilot edge detector:** an unreworked board takes it on **PP1**, the default. A reworked board takes it on **PP2**, built with
  `-DBOARD_PILOT_DETECT_PP2` (`tools/s12xet256_build.py prepare ... --pilot-detect pp2`). The choice is made at build time, not at run time.
  - PT1 and PT2 share PP1's net. The port never drives them: every port T pin stays an input.
- **The companion computer's 5 V rail (PE3):** by default the port leaves it as the loader set it.
  - `-DBOARD_PE3_DRIVE_HIGH` (`--pe3-high`) drives it high instead, data bit first.
  - An output at the reset latch value 0 would cut that computer's power.
- **The supply equipment's pilot** is PP6 on PWM channel 6: 1 kHz, high first, one duty step per percent.
  - PP6 high is +12 V, low is −12 V, and an input turns the add-on's output off.
  - The SE holds PP6 high from start-up, so that LIN can run.
- **The EV** never drives PP6. Its state pins are PA2 (state B) and PA3 (state C), one at a time.
- **The proximity pull-up** (330 Ω from +5 V onto PP) is switched by PH3, low = on. The port drives PH3 in both roles: on in the EV (the vehicle
  inlet's pull-up), off in the SE. `-DBOARD_PROX_PULLUP_ON` or `_OFF` (`--prox-pullup on|off`) overrides that.
  - An EV with nothing on its PP pad reads "disconnected" and will not charge.
  - On a bench without a proximity circuit, build the EV with `DISABLE_PROX_CHECKING` (`--disable-prox-checking`). The SE never checks prox.
- **The charge indicator:** the board assigns none of its four green LEDs (PK3..PK0) to charging, so by default `hal_charge_led_set` drives nothing.
  `-DBOARD_CHARGE_LED=n` (`--charge-led 1..4`) names one of them.
- **The start guard** is on by default; `-DBOARD_START_GUARD_OFF` leaves it out ([below](#the-start-guard)).

What the board does not have, and what the port does instead:

| Function | Port |
|---|---|
| relay output | `hal_contactor_set` keeps the command in `s12xet256_contactor_closed` and drives nothing |
| vehicle wake line | `hal_vmu_wakeup_set` does nothing |
| inlet lock, stop button | none: `hal_lock_drive` does nothing, `hal_lock_sense` says "not known", `hal_stop_button` false (`INLET_LOCK_TYPE NONE`) |
| charge LED | none by default; a build option names one of the four green LEDs |

## The analog scale

The application's levels (`lincp/include/adc_constants.h`) are the reference board's. Its pilot scale is 0x80 + V × 95/12: 0x21 at −12 V, 0xDF at
+12 V. Its proximity scale is V × 255/5.

This board's ATD reference is the always-on 3.3 V. Its dividers give:
- AN00 = 0.09919 × V_pilot + 1.6906 V (47 k from CP, 9.1 k to 3.3 V, 12 k to GND);
- AN03 = 0.648 × V_prox (12 k from PP, 22.1 k to GND).

`hal_pilot_sample` and `hal_prox_sample` turn the 8-bit reading c into the reference's count: (c × gain + offset) / 65536, kept within 0..255.
- The pilot's gain is 67426 and its offset −421535.
- The proximity's gain is 66489 and its offset 32768.

There is no division, so this costs little in the edge routine. The host test puts each of the standard's levels through the board's divider and
the port's scale. It requires each to land within one count of the reference's nominal and inside the reference's band.

**The divider figures come from the board's parts list and netlist.** They are arithmetic, not a measurement on a board. `-DBOARD_ANALOG_RAW`
(`--analog-raw`) hands the layer the converter's reading unscaled. Without the scale the −12 V level would read 39, two counts below the top of
the reference's band (41).

## Clock

- 12 MHz crystal. REFDV 0x80, SYNR 0xC3, POSTDIV 0: a 96 MHz VCO and a **48 MHz bus**. The header checks this arithmetic against the
  manual's tables when it compiles.
- The **1 ms tick** is the RTI on the oscillator clock, decimal divider 12 000.
- The **free-running counter** is the ECT's TCNT at bus / 2 = 24 MHz: the rate the open stack's engine assumes. The pilot sample window
  (1.3 ms) is ECT channel 3, an output compare with its pin disconnected.
- The open stack's 500 µs LIN tick is PIT channel 0.
- The console is SCI4 at 115 200 bit/s (divisor 26, +0.16 %). LIN is SCI2 at 19 200 bit/s.

## Pins

<!-- BEGIN GENERATED xe-pins (tools/gen_docs.py): do not edit by hand -->
| Port | Bit | Name in `board_xet256.h` | Pin and use |
|---|---|---|---|
| K | 5 | `BOARD_PORTK_3V3_ENABLE` | PK5, pin 19: output, high = the 3.3 V rail on (the console's USB-UART, the add-on's comparator bias) |
| K | 3 | `BOARD_PORTK_LED1` | PK3, pin 5: output, high = on (green); no function is assigned to any of the four |
| K | 2 | `BOARD_PORTK_LED2` | PK2, pin 6: output, high = on |
| K | 1 | `BOARD_PORTK_LED3` | PK1, pin 7: output, high = on |
| K | 0 | `BOARD_PORTK_LED4` | PK0, pin 8: output, high = on |
| K | 7 | `BOARD_PORTK_COMPANION_3V3` | PK7, pin 108: input (the companion computer's 3.3 V is present) |
| E | 2 | `BOARD_PORTE_PILOT_SUPPLY` | PE2, pin 54: output, high = the pilot's +/-12 V supply on; both roles (the EV's LIN transceiver is fed from it) |
| E | 3 | `BOARD_PORTE_COMPANION_5V` | PE3, pin 53: the companion computer's 5 V rail; left as the loader set it unless BOARD_PE3_DRIVE_HIGH |
| A | 2 | `BOARD_PORTA_STATE_B` | PA2, pin 59: output, high = state B: 3.16 k, about 2.98 k with the board's pilot divider in parallel [calculated] (J3068 6.2.1.2, Table 6: 3000 ohm, 3 %) |
| A | 3 | `BOARD_PORTA_STATE_C` | PA3, pin 60: output, high = state C: 976 ohm, about 958 ohm with the divider, the whole load of state C (Table 6: 3000 ohm with 1400 ohm in parallel, 955 ohm). Never both: 746 ohm |
| P | 6 | `BOARD_PTP_PILOT_PWM` | PP6, pin 110: SE: PWM channel 6, high = +12 V, low = -12 V, input = the add-on's output off; EV: input |
| P | 2 | `BOARD_PTP_PILOT_DET` | PP2, pin 2: the pilot edge detector on a reworked board (the EV board of the first bench) |
| P | 1 | `BOARD_PTP_PILOT_DET` | PP1, pin 3: a digital input fed from CP through 47 k, clamped to 3.3 V and GND (an unreworked board; the SE board of the first bench) |
| P | 0 | `BOARD_PTP_PROX` | PP0, pin 4: input, on the proximity net |
| H | 0 | `BOARD_PTH_5V_FAULT_1` | PH0: input with its pull-up |
| H | 1 | `BOARD_PTH_5V_FAULT_2` | PH1: input with its pull-up |
| H | 3 | `BOARD_PTH_PROX_PULLUP` | PH3, pin 49: output, low = the 330 ohm pull-up from +5 V onto PP on, high = off |
| H | 4 | `BOARD_PTH_CONSOLE_RX` | PH4, pin 35: RXD4, with its pull-up |
| H | 5 | `BOARD_PTH_CONSOLE_TX` | PH5, pin 34: TXD4 |
| J | 0 | `BOARD_PTJ_LIN_RX` | PJ0, pin 22: RXD2, with its pull-up |
| J | 1 | `BOARD_PTJ_LIN_TX` | PJ1, pin 21: TXD2 |
| AD0 (PT0AD0: PAD15..PAD08) | 7 | `BOARD_PT0AD0_LIN_ENABLE` | PAD15/AN15, pin 82: input with its pull-up: the LIN transceiver's enable (also DIP switch A, which stays open) |
| AD0 (PT0AD0: PAD15..PAD08) | 0 | `BOARD_PT0AD0_LOADER_DIP1` | PAD08: the loader's DIP1 input; never written here |
| ATD0 input AN | 0 | `BOARD_ATD_PILOT` | PAD00/AN00, pin 67: the pilot level |
| ATD0 input AN | 3 | `BOARD_ATD_PROX` | PAD03/AN03, pin 73: the proximity level |
<!-- END GENERATED xe-pins -->

Inputs the port never drives: every port T pin, PP0 (prox), PK7, PB2 and PT6 (the companion computer's lines), and PAD08 (the loader's DIP1). The pin numbers are checked against the manual's pin-out (Table 1-9) by `tests/test_s12xet256_data.py`.

## The resident loader

The board keeps a serial loader in the top of its flash. It owns the part's reset vectors and starts the application by a jump. Its rules,
as the board's maintainers describe them, are in `data/loader.json`:

- **Placement.** The application uses global 0x7E8000-0x7FE7DF, the range every image loaded so far has used:
  - banked pages 0xFA, 0xFB, 0xFC and 0xFE for code;
  - 0x4000-0x7EFF and 0xC000-0xE7DD unpaged.

  The loader's own area, 0x7FE800 and up, is never written. That area includes the flash configuration field (security, protection).
- **The marker word** 0xABCD at 0xE7DE, the last word of the area. The loader starts the application only when it finds it there.
- **Vectors.** The port's own table is at IVBR 0x7F (0x7F10-0x7FFF), and the start-up sets IVBR. The loader starts the program through the
  word at 0x7FFE.
  - **An image must never hold a record at global 0x7FFFE0.** The loader does not move it into the table. It writes the record's last 8 bytes
    into its own data at 0x7FEFF8.
  - The hardware's reset vectors (0xFFFA-0xFFFE) stay the loader's: IVBR does not move them.
  - A watchdog reset therefore goes to the loader, which starts the application again.
- **RAM 0x37F0-0x37FF** belongs to the handshake between the application and the loader. The linker keeps the application's data out of
  it, and the entry's RAM clear skips it. The 8 bytes below it, 0x37E8-0x37EF, are the port's [start guard](#the-start-guard), kept out and
  skipped the same way. The loader's own stack runs down from 0x3000, so a start that passes through the loader leaves both alone.
- **Back to the loader.** `s12xet256_enter_loader()`:
  1. clears PORF first, because after a power-up the loader's start-up wipes the handshake byte while PORF is set;
  2. writes 0x09 to 0x37F0 (bit 0: stay in the loader; bits 1-3 = 4: its menu on SCI4, the console);
  3. masks interrupts and asks for a watchdog reset.

  The console command `>LOADER#` followed by `>LOADER:YES#` within 10 s calls it, once the reply has left the console ([CONSOLE.md](../../docs/CONSOLE.md#commands-of-a-port)).
  The port holds back only lines that begin like those two; every other line reaches the application unchanged.
- **The image** must be S2 records at global addresses, each exactly 32 data bytes at a 32-byte aligned address. The loader skips any
  other record silently and still reports success.
  - The hexadecimal digits must be upper case. S0 is ignored; S7, S8 or S9 ends the file.
  - The loader erases both windows before it writes.
  - It reports success even for overlapping records and failed verifies. Read the flash back another way.
  - `tools/s12x_loader_image.py make` writes this form from the linker's S-records, and `check` holds an image to every rule above.

**At entry** the part is in its reset state, apart from a few of the loader's start-up writes, which differ between its two revisions:
- the PLL is off, so the bus runs at 6 MHz;
- the I bit is set and IVBR is 0xFF, and the stack pointer is not loaded;
- on one revision the pilot supply PE2 is low and PA2/PA3 are inputs.

The port relies on none of this. `s12xet256_hw_init()`:
1. sets IVBR and routes this port's four vectors to the CPU at level 1;
2. switches off every interrupt enable an earlier program may have left on: CRG, ECT, ports P, H and J, PIT, ATD, SCI0, SCI1, SCI2 and SCI4;
3. makes COPCTL's one write and reads it back into `s12xet256_copctl`.
   - The loader never writes COPCTL.
   - Its reset value comes from the flash option byte. The boards' byte is FF: the watchdog off (S12XE manual Tables 1-15 and 1-16).
   - So this write is what turns the watchdog on;
4. runs the start guard (below), which may hand the part back to the loader here;
5. falls back to the oscillator, programs the PLL and selects it;
6. sets the pins, the ATD, the RTI, the console, the PWM and the timer.

### The start guard

A board without a debug pod has one way back to its loader that needs nobody at the bench: the application's own return. A program that resets
itself during its start-up, over and over, would take that away. The start guard gives it back:

- **A start counts as failed** until the main loop has run for 2 s (`BOARD_START_GUARD_MS`, timed by the 1 ms interrupt). Then the main loop
  clears the count.
- **After 3 failed starts in a row** (`BOARD_START_GUARD_STARTS`), the next start hands the part back to the loader with `s12xet256_enter_loader()`,
  as `>LOADER#` does, before the clock is touched. The loader's menu then waits on SCI4.
- **Only resets other than power-on count.** A power-on or low-voltage start (PORF or LVRF, as `s12xet256_reset_cause()` reads them) starts
  the count again, so a power cycle always gives the program its full number of tries. A watchdog reset, an illegal-address reset, and the
  trap's own reset all count.
- **The count** is a 4-byte record at 0x37E8: 0x5A 0xC3, the number of failed starts in a row, and that number XOR 0xFF. Anything else there
  reads as no failed start. A return to the loader, by the console or by the guard, forgets the record, so a program the loader starts next begins
  with a clean count.
- **It runs** right after the watchdog is turned on, because only the watchdog turns a stuck start into a reset, and before the clock and
  everything else that could hang.
- `-DBOARD_START_GUARD_OFF` leaves it out. The record's RAM stays out of the application's RAM either way.

## Interrupts

Every vector this port uses runs at level 1, and so do the open stack's: the one interrupt level `hal.h` requires.

<!-- BEGIN GENERATED xe-vectors (tools/gen_docs.py): do not edit by hand -->
| Vector | Word in the table | Routine |
|---|---|---|
| RTI | 0x7FF0 | `s12xet256_rti_isr` |
| PORT_P | 0x7F8E | `s12xet256_portp_isr` |
| ECT_CH3 | 0x7FE8 | `s12xet256_window_isr` |
| SCI4 | 0x7F86 | `s12xet256_sci4_isr` |
| SCI2 | 0x7F8A | `LINP_isr_sci2` |
| PIT_CH0 | 0x7F7A | `LINP_isr_tick` |
| the table's reset slots (the loader starts the program through 0x7FFE) | 0x7FFA, 0x7FFC, 0x7FFE | `lincp_reset` |
| every other vector of the part (0x7F10-0x7FF8) | | `s12xet256_trap_isr` |
| the hardware's reset, COP and clock-monitor vectors (0xFFFA-0xFFFE) | | the loader's: never written |
<!-- END GENERATED xe-vectors -->

**The trap** takes every vector the port does not use:
1. it brings the pilot outputs to their reset levels (EV: PA2 and PA3 low; SE: the PWM stopped and PP6 an input);
2. it leaves the power rails PK5, PE2 and PE3 as they are, so that the console and the companion computer keep power;
3. it writes ARMCOP with a value that resets the part at once, if the watchdog runs.

## Building

**The two-board bench.** The images that ran on 2026-12-22 were built with these two commands:

```
python3 -I tools/s12xet256_build.py prepare se OUTDIR --bench               # the bench's SE board
python3 -I tools/s12xet256_build.py prepare ev OUTDIR --bench --pe3-high    # the bench's EV board
```

- `--bench` turns proximity checking off in both roles (`DISABLE_PROX_CHECKING`), because nothing is on either board's proximity pad. The EV then
  takes every proximity sample as a connector coded 63 A (70 A on two wires) and never sees a connector removed: **a bench setting, never for a
  vehicle** ([CONFIGURATION.md](../../docs/CONFIGURATION.md)).
- `--bench` also sets the pilot detector of that bench's boards: the SE board on PP1, the EV board on PP2.
- `--bench` also offers Protocol Version 252, as `--version-252` does alone. Without either, the firmware offers 3 and 2.
- `--pe3-high` (EV only, on that bench) drives PE3 high: the 5 V rail of the companion computer on the EV board, which otherwise loses power
  when the loader hands over.
- Everything else is at its default: no charge LED, the contactor command kept in a variable.

Other boards:

```
python3 -I tools/s12xet256_build.py prepare se OUTDIR                      # the SE board (pilot detect PP1)
python3 -I tools/s12xet256_build.py prepare ev OUTDIR --pilot-detect pp2   # an EV board reworked to PP2
python3 -I tools/s12xet256_build.py gate --log BUILD.log --map PROJECT.map --manifest OUTDIR/manifest.json
python3 -I tools/s12xet256_build.py image LINKER.s19 IMAGE.s19              # the loader's form, checked
```

`prepare` writes the same kind of compiler-neutral manifest as the S12G96's (`docs/BUILDING.md`), with these differences:
- the role's LIN input with the interface on hardware instance 2, which is SCI2;
- the part's compiler settings: HCS12XE, banked memory model, as the open stack's `ports/s12-sci/INTEGRATION.md` section 2 gives them.

The gate holds a build to these limits:

<!-- BEGIN GENERATED xe-budget (tools/gen_docs.py): do not edit by hand -->
| Limit | Bytes |
|---|---|
| RAM left free, at least | 1024 |
| stack, at least | 1024 |
| unpaged ROM, at most | 24576 |
| banked code, at most | 49152 |
<!-- END GENERATED xe-budget -->

The limits were set from the S12G96's builds of the same layer. The XET256 builds of 2026-12-19 and 2026-12-22 are within them (the figures are
under Status above).

## Tests

| File | What it checks |
|---|---|
| `tests/test_hal_s12xet256.py` | the HAL on a register file that starts full of leftovers, ten builds (both roles and each board option); the start guard; the analog scale's constants against the board's dividers; by structure: flags never read-modify-written, nothing unmasks in an interrupt, the trap touches only registers, data before direction on the rails, no port T output, the RAM clear around the start guard and the handshake bytes, every word of the vector table |
| `tests/test_s12xet256_data.py` | the generated files against the manual; the register check refuses offsets moved by one or two bytes; the pin numbers against Table 1-9; the placement against the loader's rules; agreement with the open stack's own part header |
| `tests/test_s12xet256_build.py` | the image tool (address forms, 32-byte records, every refusal); `prepare`; the gate, on a map written in the linker's format |
| `tests/test_xet256_lin_glue.py` | the LIN glue with warnings as errors: SCI2 and the tick only, the configuration's numbers, the counters |
| `tests/test_pair_bench.py` (`PairBenchXet256Driver`) | every scenario of the real-driver bench, and the RTI-pass cliff, with this glue on the XET256's model |

## What remains on a part

1. Done 2026-12-19, 2026-12-22, 2026-12-23 and 2026-12-24: the vendor compiler's build of both roles with `--bench`, its gate, and the loader-image check.
2. Not checked: that the part is as the loader's maintainers describe it at entry (DIRECT and MMCCTL1 at their reset values, which the port does not
   write).
3. Shown on 2026-12-22, indirectly: the LIN driver's tick counter advanced 2000 a second (within 1 %) over 20 s, so the PLL and the timers run at
   their rate, and the console's 10 s window for `>LOADER:YES#` closed on time. Not measured: the watchdog's period.
4. Not measured: the analog scale (a reading at +12 V, 0 V and −12 V on the pilot, and with the proximity open, to confirm the divider figures). The
   application told states B and C apart at 9.3 V and 6.3 V on the pilot (2026-12-24).
5. Shown on 2026-12-22: the edge detector (PP1 on the SE board, PP2 on the EV board), the LIN transceiver, and the console on SCI4 (115 200 bit/s,
   lines ending in CR LF).
6. Shown on 2026-12-22: the return to the loader from the console, on both boards; the loader's menu came within 10 ms of `>LOADER:GO#`.
7. Not shown: a trap or watchdog reset through the loader, and the start guard's count of failed starts.
8. Not measured: the interrupt latency and the stack's depth. The length of the application's tick is measured
   ([TIMING.md](../../docs/TIMING.md#the-interrupt-budget)).
