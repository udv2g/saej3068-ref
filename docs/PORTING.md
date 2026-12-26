<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware -->

# Porting to another microcontroller

This is the walk-through for bringing the J3068 application up on a new part or a new board. The S12G96 port (`ports/s12g96/`,
[its README](../ports/s12g96/README.md)) is the worked example throughout; it has never run on a board. The XET256 port (`ports/s12xet256/`,
[its README](../ports/s12xet256/README.md)) is a second, for a board whose resident loader owns the reset vectors and starts the application by a
jump; it has run on a bench pair ([TESTING.md](TESTING.md#runs-on-a-bench)), and on a part with nested interrupt priorities it is the
closer model. [HAL.md](HAL.md) is the
contract of each function.

## What you write, and what you do not touch

| You write, in `ports/<mcu>/` | You use as it is |
|---|---|
| the reset entry and the start-up | `lincp/` (the application, both roles) |
| `main`: hardware set-up, `lincp_init()`, interrupts on, the loop | the generated LIN configuration (`lingen` from `lin/`) |
| the 24 functions of `hal.h` | the open LIN core and its patches |
| the interrupt routines that call `lincp.h` | a LIN driver for your UART: the open LIN stack's, if it has a port for your part, or your own |
| the linker inputs and the vector table | |
| the identity strings and certification times of the product | |

`lincp/` must not need a change for a new port. If it does, the seam is missing something: say so in an issue rather than adding an `#ifdef` for
your part in `lincp/`.

## Before you start: what the part must have

* **A periodic interrupt at 1 ms** (`LINCP_TICK_US`), steady to better than 1 %. The LIN schedule's slots are counted in it.
* **A free-running counter** that can timestamp edges, at a frequency high enough to measure a 1 kHz PWM's duty to 1 % (a few hundred kHz at least)
  and at most 62.9 MHz, because the layer measures a pilot period as a 16-bit difference (prescale a faster timer; [HAL.md](HAL.md#hal_counter_hz)),
  and **edge interrupts** on the pilot detect input with selectable polarity.
* **A one-shot timer** for the pilot sample window (about 1.3 ms).
* **An 8-bit (or better) ADC** for the pilot and proximity inputs, fast enough to finish within a few tens of microseconds.
* **A PWM output** at 1 kHz (SE).
* **A UART that can send a LIN break** and read back what it sends, and a timer tick for the LIN driver (the open driver uses 500 µs).
* **A second UART** for the console is strongly advised: it is how a node is brought up and soaked ([CONSOLE.md](CONSOLE.md)).
* **Memory:** on the 16-bit S12 the whole image is about 29 KB of code, 5.7 KB of constants and 6.3 KB of RAM with a 1 KB stack, for one channel.
  A 32-bit part will need more code and somewhat more RAM.

## Step by step

### 1. The interrupt model

Decide how your part keeps to **one interrupt level** ([ARCHITECTURE.md](ARCHITECTURE.md#execution-contexts)). On a part with one maskable level
(the S12) it holds by itself. On a part with nested priorities (an S12X, a Cortex-M), either give every interrupt that calls into `lincp/` or into the
LIN driver the same priority, or mask in each routine's prologue. Then `hal_irq_save` and `hal_irq_restore` are a save-and-mask and a restore of
the global mask (PRIMASK on a Cortex-M, the I bit on an S12), and `hal_test_and_set` / `hal_set_bits` are a masked read-modify-write.

### 2. Start-up

Bring every output to its safe state **before** `lincp_init()`: pilot at its positive level (SE), EV state pins at A, contactor open, lock coasting,
wake line low. Then:

```c
void main(void) {
    uint8_t cause = my_reset_cause();   /* first, before anything clears the flags */
    my_hw_init();                       /* clock, watchdog, pins, ADC, PWM, timers, console, LIN UART: interrupts stay masked */
    lincp_init();
    lincp_reset_cause(cause);           /* LINCP_RESET_POWER_ON or LINCP_RESET_SYSTEM */
    my_irq_enable();
    for (;;) {
        my_watchdog_feed();
        lincp_main_step();
    }
}
```

The application sets all of its own data in `lincp_init()`, so a start-up with or without a copy-down of initialised data works. Every
vector the port does not use should lead to a trap that makes the outputs safe and resets the part (the S12G96 port's `s12g96_trap_service`).

### 3. The machine half (`hal_core.h`)

Eight functions: the mask and atomic helpers, `hal_tick_period_us`, `hal_delay_us`, `hal_console_putc` (a queue drained by the UART's transmit
interrupt; drop rather than wait), and `hal_lin_diag_get` (return false until your LIN driver keeps counters). This half does not depend on the
board, so a second board with the same part reuses it.

### 4. The board half (`hal_j3068.h`)

Fourteen functions, the board's J3068 hardware. The parts that need care:

* **Pilot edges.** Arm the edge interrupt for the polarity asked, read the counter **first** in the routine, clear only that edge's flag, call
  `lincp_pilot_edge(ch, rising, counter, late)`. With one interrupt level an edge waits while the tick or another routine runs: remember when each of them
  began and ended, and give `late`, the time since the beginning, for an edge that is served right after one (`edge_late()` in both ports). A part with an
  input capture on the pilot's pin gives the captured time and 0. The application samples the pilot itself, 6 µs after an edge, through `hal_delay_us` and
  `hal_pilot_sample`.
* **The window.** `hal_pilot_window_restart` restarts a one-shot of about 1.3 ms; when it fires, call `lincp_pilot_window_expired()`.
* **Samples.** Return 8 bits on the reference board's scale ([HAL.md](HAL.md#hal_pilot_sample): pilot 128 + V × 95/12, proximity V × 255/5):
  `lincp/include/adc_constants.h` holds the thresholds for each CP level and is part of `lincp/`, not edited. A board with another divider converts
  in its HAL, as the XET256 port does ((count × gain + offset) / 65 536).
* **Outputs.** Contactor (SE), EV state pins (EV), lock H-bridge (EV, break before make), wake line (EV), charge LED.
* **Identity.** `hal_identity_string` returns the product's strings from memory a plain pointer can read.

### 5. The LIN driver

The application talks to the LIN core only; the core talks to a driver through its `LIN_DRV_*` port functions. The open LIN stack has a port for
the S12 SCI (S12G and S12XE families); `ports/s12g96/src/lin_driver/` shows how a board configures it without editing it:
`include/s12g96_lin_config.h` sets the part, the bus clock, which SCIs carry LIN, the tick channel and period, and each two-line unit includes that
header before the port's own wrapper. For another family, write a driver against the core's port functions, or contribute a port to the open
LIN stack: its [docs/PORT-CONTRACT.md](https://github.com/udv2g/open-lincp-stack/blob/b88ea8807009f9c4948391d7e35798c3c8db1ce0/docs/PORT-CONTRACT.md) (at the commit this tree is pinned to) says what one must provide.

The driver's own tick (500 µs in the open driver) and its UART interrupt are routines of the port too, at the same single level.

**A LIN driver for a new family.** What the driver must do, whichever way it is written:
* provide the core's `LIN_DRV_*` functions; after `sh tools/build_host.sh se`, `nm -u host/build/se/objs/core_*.o | grep LIN_DRV_` lists the ones
  the core calls;
* run LIN at 19 200 bit/s; a commander (the SE) within 0.5 % of it (LIN 2.2A);
* send a break of at least 13 bit times (the S12 ports send 14), and read back every byte it sends;
* keep its 500 µs tick, and fill `hal_lin_diag_t` for `>D:A#` (until it does, `hal_lin_diag_get` returns false);
* run at the one interrupt level of everything that calls into `lincp/`.

`lincp_init()` calls `l_sys_init()` and `l_ifc_init()` itself. To prove a driver on the host, give its glue an entry in `PORTS` of
`tools/build_pair.py` (its directory and configuration header) with a register-level model of the UART, and a class like
`PairBenchXet256Driver` in `tests/test_pair_bench.py`: the whole main list of scenarios then runs on it. On the part, run it against a known-good
peer, as the XET256 EV was against another implementation's SE on 2026-12-22.

### 6. The tick routine

Call `lincp_tick()` from the 1 ms interrupt, and nothing else heavy. **Its run time is the most important number of a port**: while it runs, the
LIN UART's interrupt waits. At 19 200 bit/s a byte takes 521 µs; if the tick holds the interrupt off for longer than that, the next byte can
overrun. The pair bench measures the budget with the real driver: a pass of 460 µs still lets the session establish, one of 480 µs does not
([TIMING.md](TIMING.md#the-interrupt-budget)). Measure yours on the part (toggle a pin, or soak and watch the driver's overrun and merged-tick
counters with `>D:A#`). If it is too long, move work from the tick to the main loop.

### 7. Build inputs

* Include path: `lincp/include`, your port's `include`, the generated configuration's directory, the core's `include`, and your driver's.
* Defines: `CH_A_ONLY`, always: it is the only configuration built and tested. Without it channel B's paths compile, but the generated LIN
  configuration's second interface is inert (`inert = true` for `LI1` in `lin/ref-se.toml` and `lin/ref-ev.toml`), so channel B cannot run LIN-CP.
  `lincp/include/config.h` leaves `CH_A_ONLY` off, so give it on the command line. `EV_CONFIG` for the EV role (nothing for the SE).
* Generated sources: run `lingen` with `lin/ref-se.toml` or `lin/ref-ev.toml`, then `tools/frames_json_to_ids_h.py` and, if your start-up
  has no copy-down, `tools/lin_cfg_split_init.py`. `tools/s12g96_build.py prepare` does all of it for the S12G96 and writes a compiler-neutral
  `manifest.json` (sources, include order, defines); copy that tool's shape for your part.
* The compiler must accept C90 with `<stdint.h>` and `<stdbool.h>`. Build with warnings on; the host builds use `-Wall -Wextra`.

### 8. Prove it on the host first

Before the part, build your HAL on the host against a model of its registers, as `tests/host/test_hal_s12g96.c` does: set up a register file,
call each HAL function, and check the register contents against the manual's formulas (clock, tick, PWM frequency, ADC clock). Add the structure
checks of `tests/test_hal_s12g96.py` (no read-modify-write of write-1-to-clear flags, no unmask inside a routine, every vector set). The include rule of `tests/test_seam_structure.py` (ports include `hal.h`, never a half) already covers every
directory under `ports/`. Then run your LIN glue in the pair bench (step 5).

### 9. Bring-up on the part

1. Console first: `Startup` must appear on reset. Send a bare CR LF, then `>E:01#`: the answer `Error:01` shows the node reads your lines (every
   line ends with CR LF: [CONSOLE.md](CONSOLE.md#command-format)).
2. The tick: toggle a spare pin in the tick routine and check 500 Hz on a scope (1 ms high, 1 ms low, within 1 %); or, once step 4 runs, check that
   schedule Ver's headers come 11 ms apart. When your driver fills `hal_lin_diag_t`, also: send `>D:A#` twice, a timed second apart; the driver's
   `tick` field (hexadecimal, wrapping) must advance by about 2000 (0x7D0).
3. Pilot: on an SE, the PWM duty on a scope; on an EV, the state pins against the resistor network.
4. LIN: an SE whose pilot reads CP level 12 (nothing connected) runs the null schedule and sends no headers. Put CP level 9 on the pilot (an EV,
   or the EV's state-B network) and within 0.5 s (J3068 9.4.1.2) the SE sends schedule Ver. With an EV the version selection completes, and the EV's
   console prints `Version Negotiation successful.  Chose Version: 03` (FC, which is 252, if both were built with it); the SE prints nothing for it.
5. A full session, then the soak: the driver's overrun (`ovr`) and merged-tick (`mg`) counters must stay at zero.
6. The failure cases the pair bench runs (unplug, silence, pilot at 12 V or 0 V while charging, a watchdog reset) on the real pair.

## Checklist

- [ ] one interrupt level, shown (no routine unmasks; equal priorities or masking prologues)
- [ ] every output safe before `lincp_init()`; every unused vector trapped
- [ ] `hal_tick_period_us()` within 1 % of 1000
- [ ] edge timestamps read first in the routine; flags cleared by exact writes
- [ ] samples scaled as `adc_constants.h` expects
- [ ] contactor and lock polarities right; the lock bridge breaks before it makes
- [ ] console queue drops rather than blocks
- [ ] identity strings in memory a plain pointer can read
- [ ] the tick's run time measured against the budget
- [ ] the stack's high-water mark measured. Neither port gives a way to do it yet: both clear the stack with the rest of RAM, so there is no fill
  pattern to look for, and no console command reports it. With a debugger, fill the stack area with a pattern at the reset entry, soak a full session
  with console traffic, and read the deepest byte that changed; keep a margin, and record the figure per role in the port's README

## With an RTOS

Neither port uses one, and none has been tried. What the layer needs is the same as on bare metal: one task runs `lincp_main_step()` and no other
task calls into `lincp/`; `lincp_tick()` and the LIN driver's tick come from hardware timer interrupts, not from the RTOS tick; every interrupt that
calls into `lincp/` or the LIN driver has one shared priority, and `hal_irq_save` must hold off every one of them (on a Cortex-M PRIMASK does; a
BASEPRI mask does too, if it covers that shared priority). Console output leaves through `hal_console_putc`'s queue, drained by the UART's
transmit interrupt, so it never blocks a task.
