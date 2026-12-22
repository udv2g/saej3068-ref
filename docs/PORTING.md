<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware -->

# Porting to another microcontroller

This is the walk-through for bringing the J3068 application up on a new part or a new board. The S12G96 port (`ports/s12g96/`,
[its README](../ports/s12g96/README.md)) is the worked example throughout. The XET256 port (`ports/s12xet256/`, [its README](../ports/s12xet256/README.md)) is a second, for a board whose resident loader owns the reset vectors and starts the application by a jump. [HAL.md](HAL.md) is the contract of each function.

## What you write, and what you do not touch

| You write, in `ports/<mcu>/` | You use as it is |
|---|---|
| the reset entry and the start-up | `lincp/` (the application, both roles) |
| `main`: hardware set-up, `lincp_init()`, interrupts on, the loop | the generated LIN configuration (`lingen` from `lin/`) |
| the 22 functions of `hal.h` | the open LIN core and its patches |
| the interrupt routines that call `lincp.h` | a LIN driver for your UART: the open LIN stack's, if it has a port for your part, or your own |
| the linker inputs and the vector table | |
| the identity strings of the product | |

`lincp/` must not need a change for a new port. If it does, the seam is missing something: say so in an issue rather than adding an `#ifdef` for
your part in `lincp/`.

## Before you start: what the part must have

* **A periodic interrupt at 1 ms** (`LINCP_TICK_US`), steady to better than 1 %. The LIN schedule's slots are counted in it.
* **A free-running counter** that can timestamp edges, at a frequency high enough to measure a 1 kHz PWM's duty to 1 % (a few hundred kHz at least),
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
  `lincp_pilot_edge(ch, rising, counter)`. The application samples the pilot itself, 6 µs after an edge, through `hal_delay_us` and
  `hal_pilot_sample`.
* **The window.** `hal_pilot_window_restart` restarts a one-shot of about 1.3 ms; when it fires, call `lincp_pilot_window_expired()`.
* **Samples.** Return 8 bits, scaled as the reference board's divider gives them: `lincp/include/adc_constants.h` holds the thresholds for each
  CP level. A board with a different divider must give the same 8-bit values for the same pilot voltages, or the constants must be derived again.
* **Outputs.** Contactor (SE), EV state pins (EV), lock H-bridge (EV, break before make), wake line (EV), charge LED.
* **Identity.** `hal_identity_string` returns the product's strings from memory a plain pointer can read.

### 5. The LIN driver

The application talks to the LIN core only; the core talks to a driver through its `LIN_DRV_*` port functions. The open LIN stack has a port for
the S12 SCI (S12G and S12XE families); `ports/s12g96/src/lin_driver/` shows how a board configures it without editing it:
`include/s12g96_lin_config.h` sets the part, the bus clock, which SCIs carry LIN, the tick channel and period, and each two-line unit includes that
header before the port's own wrapper. For another family, write a driver against the core's port functions, or contribute a port to the open
LIN stack (its `docs/PORT-CONTRACT.md` says what one must provide).

The driver's own tick (500 µs in the open driver) and its UART interrupt are routines of the port too, at the same single level.

### 6. The tick routine

Call `lincp_tick()` from the 1 ms interrupt, and nothing else heavy. **Its run time is the most important number of a port**: while it runs, the
LIN UART's interrupt waits. At 19 200 bit/s a byte takes 521 µs; if the tick holds the interrupt off for longer than about one byte, the next byte
overruns. The pair bench measures the budget with the real driver: a pass of 460 µs still lets the session establish, one of 480 µs does not
([TIMING.md](TIMING.md#the-interrupt-budget)). Measure yours on the part (toggle a pin, or soak and watch the driver's overrun and merged-tick
counters with `>D:A#`). If it is too long, move work from the tick to the main loop.

### 7. Build inputs

* Include path: `lincp/include`, your port's `include`, the generated configuration's directory, the core's `include`, and your driver's.
* Defines: `EV_CONFIG` for the EV role (nothing for the SE), `CH_A_ONLY` for one channel.
* Generated sources: run `lingen` with `lin/ref-se.toml` or `lin/ref-ev.toml`, then `tools/frames_json_to_ids_h.py` and, if your start-up
  has no copy-down, `tools/lin_cfg_split_init.py`. `tools/s12g96_build.py prepare` does all of it for the S12G96 and writes a compiler-neutral
  `manifest.json` (sources, include order, defines); copy that tool's shape for your part.
* The compiler must accept C90 with `<stdint.h>` and `<stdbool.h>`. Build with warnings on; the host builds use `-Wall -Wextra`.

### 8. Prove it on the host first

Before the part, build your HAL on the host against a model of its registers, as `tests/host/test_hal_s12g96.c` does: set up a register file,
call each HAL function, and check the register contents against the manual's formulas (clock, tick, PWM frequency, ADC clock). Add the structure
checks of `tests/test_hal_s12g96.py` (no read-modify-write of write-1-to-clear flags, no unmask inside a routine, every vector set). The include rule of `tests/test_seam_structure.py` (ports include `hal.h`, never a half) already covers every
directory under `ports/`.

### 9. Bring-up on the part

1. Console first: `Startup` must appear on reset.
2. The tick: `>D:A#` twice, one second apart; the driver's `tick` field (hexadecimal, wrapping) must advance by 2000 (0x7D0).
3. Pilot: on an SE, the PWM duty on a scope; on an EV, the state pins against the resistor network.
4. LIN: SE alone shows headers on the bus; with an EV, the version selection completes and the console prints it.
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
- [ ] the stack's high-water mark measured
