<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware -->

# Architecture

This page explains how the firmware is put together: the layers, who calls whom and from which context, how a charging session moves through
the code, and where the LIN configuration comes from. [HAL.md](HAL.md) is the reference for the seam; [PORTING.md](PORTING.md) is the
walk-through for a new microcontroller.

## The layers

```mermaid
flowchart TB
    subgraph app["lincp/ : the J3068 application (one source, two roles)"]
        entry["lincp.h entry points<br/>lincp_init, lincp_tick, lincp_main_step,<br/>lincp_pilot_edge, lincp_pilot_window_expired, lincp_console_rx"]
        sm["state machines<br/>pilot.c, lin-cp.c, evse_smarts.c, lock.c"]
        pages["page exchanges<br/>protocol_version_handler.c, ids_handler.c,<br/>j3072_handler.c, info_code_handler.c"]
        svc["services<br/>scheduler.c, console.c, serialCmds.c"]
    end
    gen["generated LIN configuration<br/>lin_cfg.c/.h, lin_app_names.h,<br/>lincp_frame_ids_gen.h"]
    core["open LIN core (patched)<br/>LIN 2.2A node API, schedule tables"]
    drv["LIN driver<br/>open S12 SCI port (firmware) or<br/>bus model / register models (tests)"]
    hal["hal.h seam: hal_core.h + hal_j3068.h<br/>implemented by ports/s12g96 or ports/host"]
    hw["microcontroller and board<br/>pilot PWM and sense, ADC, contactor or S2 pins,<br/>lock bridge, wake line, console UART"]

    entry --> sm --> pages
    sm --> svc
    sm -- "l_sch_set, l_u8_rd/wr signals, l_flg" --> core
    gen --- core
    core --> drv
    sm --> hal
    hal --> hw
    drv --> hw
    hw -. "interrupts: tick, pilot edge,<br/>window, console" .-> entry
```

* **`lincp/`** is the J3068 application. Both roles are the same source: `lincp/include/config.h` selects the role (`EV_CONFIG`, otherwise the
  SE) and the options ([CONFIGURATION.md](CONFIGURATION.md)). It includes no device or compiler header: `lincp_platform.h` gives it C90 with
  `<stdint.h>` and `<stdbool.h>`.
* **The seam** is `lincp/include/hal.h`: 22 functions a port implements (what the application asks of the machine and of the board), and
  `lincp/include/lincp.h`: the functions the port calls. Nothing else crosses between `lincp/` and a port. `tests/test_seam_structure.py` checks
  that no file of `lincp/` reaches past it.
* **The LIN core** is the open LIN stack's patched copy of the BSD-3-Clause LIN 2.2A core of NXP's MCUXpresso SDK. The application uses its
  node API: it selects schedule tables (the SE), reads and writes signals through the names the generator made, and reads frame flags. The core
  is not edited in this tree; the open LIN stack keeps the patches ([THIRD-PARTY.md](../THIRD-PARTY.md)).
* **The LIN driver** below the core differs by build. The S12G96 firmware uses the open stack's S12 SCI port (a byte engine driven from the SCI
  interrupt and a 500 µs timer tick). The pair bench uses either the bus model's own driver functions or the same S12 SCI port running on
  register-level models of the SCI and timer.
* **A port** (`ports/<mcu>/`) owns the reset entry, the vector table, the interrupt routines and the board's wiring, and implements the seam.

## Execution contexts

There is **one interrupt level**: every context that calls into `lincp/` runs at the same priority, so no interrupt routine preempts another, and
the main loop is the only context that can be interrupted. The atomic helpers of the seam (`hal_irq_save`, `hal_test_and_set`, `hal_set_bits`)
exist for sharing between the main loop and an interrupt routine, and for nothing else. A part that nests interrupts has to mask in each routine's
prologue so that the rule holds. This is the open LIN stack's own "one level" model (its `docs/PORT-CONTRACT.md`, row I0), so the core and its
driver need no locking of their own.

| Context | Called by the port | What `lincp/` does there |
|---|---|---|
| start-up | once, after the port's hardware set-up, with interrupts masked | `lincp_init()`: every object of the layer is set by code (`lincp_data_init()`), then the LIN interfaces, the scheduler, the pilot, the start-up state of the outputs |
| periodic tick, every 1 ms (`LINCP_TICK_US`) | the tick interrupt | `lincp_tick()`: the EV or SE pilot state machine of each channel; arms the pilot edge capture (channel A on tick 0 of 4, channel B on tick 2); samples proximity every second tick; runs the LIN-CP state machine every 20 ticks; the SE's `l_sch_tick` (the LIN schedule) every tick; advances the scheduler's clock |
| pilot edge | the edge-capture interrupt, after `hal_pilot_edge_arm()` | `lincp_pilot_edge()`: from the counter values of a rising, a falling and the next rising edge, the pilot's high and low voltages (sampled 6 µs after the edge), and on the EV the period and duty |
| sample window, about 1.3 ms | the window timer's interrupt | `lincp_pilot_window_expired()`: no edge in time means a steady pilot (no PWM); the level is sampled as it is |
| console receive | the console UART's receive interrupt | `lincp_console_rx()`: collects a line; the main loop parses it |
| main loop | the port's `for (;;)` loop | `lincp_main_step()`: a received console command, then the scheduler's due callbacks (`process_delay_table()`), then the EV's vehicle wake line |

The **scheduler** (`scheduler.c`) is a table of 25 delayed callbacks. The tick counts time down in true milliseconds (it keeps the remainder
of `hal_tick_period_us()`); the callbacks run in the main loop. Most of the application's timing (time-outs, holds, retries, the lock's drive
pulses) is a scheduled callback. [TIMING.md](TIMING.md) lists the timers.

## Start-up

```
port reset entry      stack pointer, clear all of RAM, call main            (ports/s12g96/src/s12g96_reset.c)
port main             read and clear the reset cause
                      hardware set-up: watchdog, clock, pins (every output in its safe state), ADC, PWM, timers, console; interrupts masked
                      lincp_init()
                      lincp_reset_cause(power-on | system)
                      unmask interrupts
                      loop: feed the watchdog, lincp_main_step()
```

**Nothing of the layer is initialised by the compiler.** The S12G96 start-up clears RAM and has no copy-down of initialised data, so every
object that the reference implementation initialised in its definition is set by code in `lincp_data_init()` (one `*_data_init()` per file,
and `lin_cfg_init_data()` for the generated frame buffer). `tests/test_init_values.py` checks, byte for byte, that each object gets the value
the reference gave it; `tests/test_init_data_audit.py` and the build gate keep the count of initialised writable objects at zero. A port whose
start-up does copy initialised data loses nothing by this.

## A charging session, through the code

The SE is the LIN commander: it runs the schedule tables and sends every header; the EV only responds. The control pilot (CP) carries both the
J1772-style levels (12, 9, 6, 3, 0 V positive level) and, in LIN-CP, the LIN signal itself.

```mermaid
sequenceDiagram
    participant SE as SE (commander)
    participant EV as EV (responder)
    Note over SE,EV: plug-in: CP level 12 V to 9 V
    SE->>EV: schedule Ver within TSEstart (0.5 s): SeVersionList, the SE's versions
    EV->>SE: EvVersionList: EvSelectedVersion, EvStatusVer = Complete
    SE->>EV: SeStatusVer = Complete, SeSelectedVersion = the EV's choice
    Note over SE,EV: schedule Init: the ratings (voltages, currents, frequencies, connection types)
    EV->>SE: EvStatusInit = Complete (compatible)
    SE->>EV: SeStatusInit = Complete
    Note over SE,EV: schedule Op (Op, Op with J3068/1 frames for version 3, Op252 for version 252)
    EV->>SE: EvStatusOp = Permit_V, S2 closes (CP level 6)
    SE->>EV: SeStatusOp = Permit_V, contactor closes
    SE->>EV: SeAvailableCurrentX; EvPresentCurrentX back
    Note over SE,EV: J3068/1 identification and data pages, J3068/2 certification and SunSpec pages, info codes
```

| Step | Where in `lincp/` |
|---|---|
| CP levels, PWM, the SE's and the EV's pilot states, the ramp-down before an ordinary stop | `pilot.c` (`DetermineEvseState`, `DetermineEvState`, the voltage, period and duty filters) |
| version selection, Init, Op, their time-outs, restarts, TnoLIN | `lin-cp.c` (`DetermineLINCPState`, `InitChecks`, `verify_comm_ver`) |
| the version list pages | `protocol_version_handler.c` |
| what the SE offers: ratings, current coding, safety limits, energy management, the PWM duty | `evse_smarts.c` |
| J3068/1 identification and data pages (control page, ID pages, CRC page, data stage) | `ids_handler.c` |
| J3068/2 certification and SunSpec pages | `j3072_handler.c` |
| information code lists (SeInfoList, EvInfoList) | `info_code_handler.c`, `info_codes.h`, `InfoCodeStrings.h` |
| the inlet lock (EV) | `lock.c` |
| console commands | `serialCmds.c`, [CONSOLE.md](CONSOLE.md) |

Which frames each schedule carries, and which node publishes each frame, are the standard's tables; the generated configuration holds them, and
the oracle (`oracle/j3068_frames.py`, `oracle/j3068_layouts.py`) checks them independently.

## The LIN configuration

```mermaid
flowchart LR
    ldf["lin/ldf/J3068-2.ldf<br/>(frames, signals, schedules)"] --> lingen
    toml["lin/ref-se.toml or lin/ref-ev.toml<br/>(node, role, interfaces, core patches)"] --> lingen
    lingen["lingen<br/>(open LIN stack, src/lingen)"] --> cfg["lin_cfg.c/.h, lin_app_names.h, frames.json"]
    cfg --> ids["tools/frames_json_to_ids_h.py<br/>lincp_frame_ids_gen.h"]
    cfg --> split["tools/lin_cfg_split_init.py<br/>frame data image in ROM + lin_cfg_init_data()"]
```

* The description file is the reference implementation's, with one frame renamed to the standard's name (`lin/ldf/CHANGES-vs-83b9ff0.txt`).
* `lincp/include/lincp_frame_ids.h` states the frame identifiers the application relies on and fails to compile if the generated header
  disagrees: a description file that moves a frame cannot build silently.
* The schedule's time base in the generated configuration must equal `LINCP_TICK_US` (1 ms); `lincp.c` fails to compile otherwise.
* `tools/lin_cfg_split_init.py` exists because the S12G96 start-up has no copy-down (above).

## Two channels

The reference board has two charging channels, A and B, each with its own pilot, LIN interface and contactor. This version is built and tested
**single-channel** (`CH_A_ONLY`): the pair bench, the host tests and the S12G96 build all use one channel. The channel B paths are kept and
compile, but are not exercised.

## What is not here

* The vehicle-side J1939 (CAN) interface of the reference is not carried over: its options remain in `config.h`, switched off.
* The PWM-only charging mode (`PWM_CHARGE_ENABLE`) is compiled out; the tests cover LIN-CP.
* No load-current measurement reaches the application (the seam has none), which is why one deviation stays open
  ([CONFORMANCE.md](CONFORMANCE.md)).
