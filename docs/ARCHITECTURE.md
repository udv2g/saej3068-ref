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
    hal["hal.h seam: hal_core.h + hal_j3068.h<br/>implemented by ports/s12g96, ports/s12xet256 or ports/host"]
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
* **The seam** is `lincp/include/hal.h`: 24 functions a port implements (what the application asks of the machine and of the board), and
  `lincp/include/lincp.h`: the functions the port calls. Nothing else crosses between `lincp/` and a port. `tests/test_seam_structure.py` checks
  that no file of `lincp/` reaches past it.
* **The LIN core** is the open LIN stack's patched copy of the BSD-3-Clause LIN 2.2A core of NXP's MCUXpresso SDK. The application uses its
  node API: it selects schedule tables (the SE), reads and writes signals through the names the generator made, and reads frame flags. The core
  is not edited in this tree; the open LIN stack keeps the patches ([THIRD-PARTY.md](../THIRD-PARTY.md)).
* **The LIN driver** below the core differs by build. Both firmware ports use the open stack's S12 SCI port (a byte engine driven from the SCI
  interrupt and a 500 µs timer tick): the S12G96 on SCI0 with a timer channel-0 tick, the XET256 on SCI2 with a PIT channel-0 tick, every LIN vector
  at interrupt level 1. The pair bench uses either the bus model's own driver functions or the same S12 SCI port on register-level models of the
  SCI and timer, once with each port's glue.
* **A port** (`ports/<mcu>/`) owns the reset entry, the vector table, the interrupt routines and the board's wiring, and implements the seam.

## Execution contexts

There is **one interrupt level**: every context that calls into `lincp/` runs at the same priority, so no interrupt routine preempts another, and
the main loop is the only context that can be interrupted. The atomic helpers of the seam (`hal_irq_save`, `hal_test_and_set`, `hal_set_bits`)
exist for sharing between the main loop and an interrupt routine, and for nothing else. A part that nests interrupts has to mask in each routine's
prologue so that the rule holds. This is the open LIN stack's own "one level" model (its [docs/PORT-CONTRACT.md](https://github.com/udv2g/open-lincp-stack/blob/b88ea8807009f9c4948391d7e35798c3c8db1ce0/docs/PORT-CONTRACT.md), row I0, at the commit this tree
is pinned to), so the core and its driver need no locking of their own.

| Context | Called by the port | What `lincp/` does there |
|---|---|---|
| start-up | once, after the port's hardware set-up, with interrupts masked | `lincp_init()`: every object of the layer is set by code (`lincp_data_init()`), then the LIN interfaces, the scheduler, the pilot, the start-up state of the outputs |
| periodic tick, every 1 ms (`LINCP_TICK_US`) | the tick interrupt | `lincp_tick()`: the EV or SE pilot state machine of each channel; arms the pilot edge capture (channel A on tick 0 of 4, channel B on tick 2); samples proximity every second tick; runs at most one scheduled function whose time is over; runs the LIN-CP state machine every 20 ticks; the SE's `l_sch_tick` (the LIN schedule) every tick; advances the scheduler's clock |
| pilot edge | the edge-capture interrupt, after `hal_pilot_edge_arm()` | `lincp_pilot_edge()`: from the counter values of a rising, a falling and the next rising edge, the pilot's high and low voltages (sampled 6 µs after the edge), and on the EV the period and duty |
| sample window, about 1.3 ms | the window timer's interrupt | `lincp_pilot_window_expired()`: no edge in time means a steady pilot (no PWM); the level is sampled as it is |
| console receive | the console UART's receive interrupt | `lincp_console_rx()`: collects a line; the main loop parses it |
| main loop | the port's `for (;;)` loop | `lincp_main_step()`: a received console command, the scheduler's countdown (`process_delay_table()`), every 10 ms the pilot and proximity filters, one line of the other side's information codes if they have changed, the EV's vehicle wake line |

The **scheduler** (`scheduler.c`) is a table of 25 delayed functions. The tick counts true milliseconds (it keeps the remainder of `hal_tick_period_us()`), the main loop counts the
functions' times down, and the tick runs the ones whose time is over, at most one in each tick: they work on the same state machines and LIN signals as the tick. A function that has been cancelled or
started again meanwhile does not run. Most of the application's timing (time-outs, holds, retries, the lock's drive
pulses) is a scheduled callback. [TIMING.md](TIMING.md) lists the timers.

## Start-up

```
port reset entry      stack pointer, clear all of RAM, call main            (ports/s12g96/src/s12g96_reset.c)
                      XET256: the resident loader jumps to the entry through 0x7FFE; it masks interrupts, loads the stack pointer,
                      clears RAM except the start guard (0x37E8-0x37EF) and the loader's handshake bytes (0x37F0-0x37FF)
                      (ports/s12xet256/src/s12xet256_reset.c)
port main             read and clear the reset cause
                      hardware set-up: watchdog, clock, pins (every output in its safe state), ADC, PWM, timers, console; interrupts masked
                      lincp_init()
                      lincp_reset_cause(power-on | system)
                      unmask interrupts
                      loop: feed the watchdog, lincp_main_step() (the XET256 also runs s12xet256_main_service())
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
    Note over SE,EV: plug-in, the SE sees CP level 12 change to 9 (J3068 9.4.1.2)
    Note over SE: schedule Ver within TSEstart (0.5 s), Tver (5 s) from its first header
    SE->>EV: SeVersionList: SeSupportedVersionX, statuses at their start values
    EV->>SE: EvVersionList: EvSelectedVersion and EvStatusVer = Complete together (9.5.3.2)
    SE->>EV: SeSelectedVersion = the EV's choice, SeStatusVer = Complete (9.5.2.3)
    Note over SE,EV: schedule Init, Tinit (5 s): ratings, frequencies, connection types
    EV->>SE: EvStatusInit = Complete (the SE's ratings suit the EV, 9.6.3.1)
    SE->>EV: SeStatusInit = Complete (every EV Init frame read and EvStatusInit = Complete, 9.6.2.3)
    Note over SE,EV: schedule Op (version 2), Op3 (version 3) or Op252 (version 252)
    EV->>SE: EvStatus: EvStatusOp = Permit_V while the EV wants AC (9.7.2.2)
    SE->>EV: SeStatus: SeStatusOp = Permit_V while willing and CP is at level 9 or 6, SeAvailableCurrentX
    Note over EV: both Permit_V, so S2 closes within TEVclose (3 s), CP level 6 (9.7.2.4)
    Note over SE,EV: EvStatusOp = Permit_V and CP level 6 in schedule Op, so the SE closes the contactor within TSEclose (3 s) (9.7.2.5)
    EV->>SE: EvPresentCurrents: EvPresentCurrentX
    Note over SE,EV: ID and data pages (Op3, Op252), certification pages (Op252), SeInfoList and EvInfoList in every schedule
    Note over SE,EV: TnoLIN (2 s): the EV rearms it on every header, the SE on every EV response after the first
```

| Step | Where in `lincp/` |
|---|---|
| CP levels, PWM, the SE's and the EV's pilot states, the ramp-down before an ordinary stop | `pilot.c` (`DetermineEvseState`, `DetermineEvState`, the voltage, period and duty filters) |
| version selection, Init, Op, their time-outs, restarts, TnoLIN | `lin-cp.c` (`DetermineLINCPState`, `InitChecks`, `verify_comm_ver`) |
| the version list pages | `protocol_version_handler.c` |
| what the SE offers: ratings, current coding, safety limits, energy management, the PWM duty | `evse_smarts.c` |
| J3068/1 identification and data pages (control page, ID pages, data stage) | `ids_handler.c` |
| the CRC page that closes each cycle of the paged exchanges, sent and checked | `paged_crc.c` |
| J3068/2 certification and SunSpec pages | `j3072_handler.c` |
| information code lists (SeInfoList, EvInfoList) | `info_code_handler.c`, `info_codes.h`, `InfoCodeStrings.h` |
| the inlet lock and the stop button (EV) | `lock.c` |
| the vehicle data interface (EV): the vehicle's values for the data stage, and the supply's state for the vehicle | `vehicle_data.c` |
| console commands | `serialCmds.c`, [CONSOLE.md](CONSOLE.md) |

Which frames each schedule carries, and which node publishes each frame, are the standard's tables; the generated configuration holds them, and
the oracle (`oracle/j3068_frames.py`, `oracle/j3068_layouts.py`) checks them independently.

### The SE's LIN-CP states

`SchedulePicker` in `lin-cp.c`. Tver and Tinit running out write Error and do not change the state by themselves.

```mermaid
stateDiagram-v2
    state "no control sequence (null schedule)" as Idle
    state "Ver: version selection, Tver 5 s" as Ver
    state "Init: Initialization, Tinit 5 s" as Init
    state "Op: schedule Op, Op3 or Op252" as Op
    [*] --> Idle: lincp_init
    Idle --> Ver: CP level 12 to 9 (pilot.c sends startLIN)
    Ver --> Init: the EV's choice is supported and EvStatusVer = Complete
    Init --> Op: every EV Init frame compatible and EvStatusInit = Complete
    Ver --> Ver: restart after SeStatusVer = Error held 2 s, or TnoLIN after the EV's first response
    Init --> Ver: restart when EvSelectedVersion or EvStatusVer changes, after SeStatusInit = Error held 2 s (at most 3 times), or on TnoLIN
    Op --> Ver: restart when EvSelectedVersion, EvStatusVer or EvStatusInit changes, or on TnoLIN (currents 0, Deny_V)
    Op --> Ver: CP level 0 for longer than 1 s, once it is over (pilot.c sends startLIN)
    Ver --> Idle: stopLIN (pilot.c, SE states A0 and B1)
    Init --> Idle: stopLIN
    Op --> Idle: stopLIN
```

CP level 0 for longer than 1 s ends the control sequence in every one of these states, not only in Op; a shorter dip changes nothing. While CP is at level 0 every restart waits until the pilot is back ([CONFORMANCE.md](CONFORMANCE.md#readings-of-the-standard)). LIN sleep
(`StartSleep`, `RunSleep`) has [its own section](#lin-sleep-and-wake-up).

### The EV's LIN-CP progress

`lin-cp.c`; whether S2 closes is the pilot state machine's (`pilot.c`), shown in the session above.

```mermaid
stateDiagram-v2
    state "waits for SeVersionList" as Wait
    state "version chosen" as Chosen
    state "Init, Tinit running" as InInit
    state "Init complete" as InitOK
    state "Op: EvStatusOp follows the wish to charge" as EvOp
    state "Error held 2 s (EV_FAIL_HOLD)" as Hold
    state "stopped, EvAwake = 0" as Stopped
    [*] --> Wait
    Wait --> Chosen: SE statuses at start values, EvSelectedVersion and EvStatusVer = Complete written together
    Wait --> Hold: Tver (5 s from the first SeVersionList) runs out, EvStatusVer = Error
    Chosen --> InInit: the first header of schedule Init, Tinit (5 s) starts
    Chosen --> Hold: Tver runs out before the SE completes, EvStatusVer = Error
    InInit --> InitOK: the SE's ratings suit the EV, EvStatusInit = Complete
    InInit --> Hold: Tinit runs out, EvStatusInit = Error
    InitOK --> Hold: Tinit runs out before the SE completes, EvStatusInit = Error
    Chosen --> Wait: TnoLIN, start values
    InInit --> Wait: TnoLIN, start values
    InitOK --> Wait: TnoLIN, start values
    InInit --> Chosen: SeVersionList again (the SE restarted), Tinit cancelled, the choice kept
    InitOK --> EvOp: SeStatusInit = Complete
    InitOK --> Wait: SeVersionList again (the SE restarted), start values
    Hold --> Wait: every signal to its start value (the restart request), at most 3 times per connection
    Hold --> Stopped: after the third restart
    Stopped --> Wait: CP level 0, or one attempt when the SE restarts
    Hold --> Wait: the SE restarts after a failed Init, start values
    EvOp --> Wait: SeVersionList again (the SE restarted), or TnoLIN (2 s without a header, S2 opens), start values
```

The EV's Tinit starts at the first header of schedule Init, not when the EV chooses the version in Ver, and a SeVersionList cancels it
([CONFORMANCE.md](CONFORMANCE.md#readings-of-the-standard), the reading of 2026-12-06). It runs until both sides have completed. CP level 0 for longer than
Tglitch leads from every state to "waits for SeVersionList", with start values and every restart (9.4.1.3). An internal
fault with S2 open holds the EV where it is, with Error in the status of the task in progress.

### PWM charging

Only in a build with `PWM_CHARGE_ENABLE`. The SE's pilot states are in `pilot.c`.

```mermaid
stateDiagram-v2
    state "LIN first: schedules Ver and Init" as Lin
    state "steady pilot, no offer (B1)" as B1
    state "PWM, contactor open (B2)" as B2
    state "PWM, contactor closed (C2)" as C2
    [*] --> Lin: CP level 12 to 9
    Lin --> B1: no answer on LIN for 1.4 s, or version 0 agreed for a cycle of schedule Ver, or no choice before Tver by an EV that lists version 0, or an EV controller that is not configured
    B1 --> B2: willing to supply, at least 6 A to offer, and no PWM for 3 s
    B2 --> C2: CP level 6 and a negative half at -12 V
    B2 --> B1: not willing, or less than 6 A
    C2 --> B2: CP level 9, or for 1 s any other level but 6 or no negative half at -12 V
    C2 --> B1: ordinary stop: the pilot goes steady, then the contactor opens when S2 is open, at the latest after 6 s
    C2 --> B1: a fault or a residual-current trip at once, CP level 0 after 1 s
    B1 --> [*]: CP level 12
    B2 --> [*]: CP level 12
    C2 --> [*]: CP level 12
```

* Once PWM has begun, it stays until the connector is out. The next plug-in tries LIN first again.
* An EV that answers on LIN and does not list version 0 gets no PWM (J3068 5.3.1.4, J3068/1 4.2.2.1). One exception: a controller that has not been configured
  and does not list version 3 either ([CONFORMANCE.md](CONFORMANCE.md#readings-of-the-standard), 10.4.2).
* The duty follows the coding, the safety limit and the setting at once, also while the contactor is closed. A duty cannot say less than 6 A, so less than
  that is an ordinary stop.
* A stop that has begun is finished, also when its cause goes away: the pilot stays steady for at least 3 s before PWM begins again. An EV may ignore a shorter
  pause, or leave S2 open after it (SAE J1772, Appendix E).
* After 1 s at CP level 0 the contactor opens, and the SE offers no PWM until the pilot is back.

### The EV's stop, the inlet lock and the stop button

`pilot.c` and `lock.c`. An ordinary stop of the EV brings the current down before it opens S2; the inlet stays locked until the station has opened its contactor for certain.

```mermaid
stateDiagram-v2
    state "charging: S2 closed, inlet locked" as On
    state "ramp-down: limit 0 A, still Permit_V" as Down
    state "Deny_V, S2 opens 0.15 s later" as Deny
    state "S2 open, inlet still locked" as Open
    state "inlet open" as Free
    state "inlet closes: pulses until it is confirmed" as Lock
    state "lock fault: code 23h, no charging" as Fault
    [*] --> Free
    Free --> Lock: Initialization complete and the vehicle wants to charge
    Lock --> On: confirmed, then Permit_V from both sides
    Lock --> Fault: 5 pulses in vain, then one that opens the inlet
    On --> Down: the vehicle, the user or the stop button ends the charging
    Down --> On: the cause goes away
    Down --> Deny: at most 1 A on every contact, or 5 s
    Deny --> Open
    Open --> Free: 3 s after S2 has opened
    Open --> On: the vehicle wants to charge again
    Free --> Lock: 45 s after the last press of the stop button, connector in, nothing else against charging
    Fault --> Free: the connector is out, or a press
```

* A fault, the proximity circuit and a stop by the station do not wait for the ramp-down.
* An inlet that somebody opens by hand while charging: limit 0 A within 100 ms, and after 1 s a stop as by the button.
* Once Deny_V is out, a wish to charge that comes back waits until S2 is open.
* Without a lock (`INLET_LOCK_TYPE NONE`, the default) the inlet counts as locked.

### What ends what

What an event does to the things a node remembers beyond one control sequence:

| Event | the EV's Error hold and stop | the EV's count of restarts | the user's request to end the session | the SE's count of restarts | LIN sleep and what it remembers |
|---|---|---|---|---|---|
| the connector is out for more than 1 s | end | 0 | ends | 0, by CP level 12 | ends on both sides; the station, the sleeps without consent and the SE's one timed wake-up are forgotten |
| CP level 0 for more than 1 s, the connector in | end | 0 | stays | stays | the EV sleeps until CP is back; a sleeping SE wakes when it is back |
| no header for more than 2 s | end; one attempt if the count is used up | stays | stays | stays | an EV that has asked for sleep takes it as agreed |
| the SE restarts after a failed Initialization | end; one attempt if the count is used up | stays | stays | +1 if its own hold ran out | an EV that asked because it had stopped takes the request back |
| both sides complete Initialization | none running | 0 | stays | 0 | the EV's 10 s for a station that ignores its request start afresh |
| the EV's own hold runs out | restart; after the third, stop | +1 | stays | stays | after the third the EV asks for sleep |
| an internal fault ends | start values, unless the EV has stopped | stays | stays | stays | the node that had the fault wakes the other side |

The stop button's 45 s end only by their time or when the connector is out: a restart, missing headers, CP level 0 and LIN sleep neither end them nor start them again.

### LIN sleep and wake-up

`lin_sleep.c`, J3068 10.1. "Asleep" means that LIN is quiet and the node waits for a wake-up: pilot, proximity input, lock, console and watchdog
go on. Sleep is only for S2 open, the contactor open and CP level 9 (the EV also sleeps at CP level 0), and every way out that leads to LIN starts
schedule Ver with start values. It has run on a bench pair, too ([TESTING.md](TESTING.md#runs-on-a-bench)).

```mermaid
stateDiagram-v2
    state "awake: Ver, Init or Op" as Awake
    state "EV asks: EvAwake = 0" as Asks
    state "both asleep" as Both
    state "EV asleep, station's headers go on" as Alone
    state "EV asleep, CP level 0" as Dark
    state "EV asleep, S2 open on a PWM pilot" as B2
    Awake --> Asks: no wish to charge for 60 s and S2 open, or the last restart used up, or an internal fault once its Error is sent
    Awake --> Both: the SE by itself, 2 s after the Error of its fault, or after 60 s with nothing to offer
    Awake --> Dark: CP level 0 for longer than Tglitch, the connector in
    Awake --> B2: no wish to charge for 60 s, no LIN
    Asks --> Awake: the wish to charge returns, EvAwake = 1
    Asks --> Both: the SE sends the go-to-sleep command once, or no header for more than TnoLIN
    Asks --> Alone: headers still come 10 s after the request
    Both --> Awake: the EV sends wake-up signals, S2 closes, CP level 0 ends, or the SE sends headers
    Dark --> Awake: CP level 0 ends
    B2 --> Awake: the wish to charge returns, a steady pilot begins to oscillate, or headers
    Alone --> Awake: the wish to charge returns, or headers after a silence of more than TnoLIN
    Alone --> Both: the go-to-sleep command comes after all
```

* A node wakes the other side only for a new reason: the wish to charge, or the ability to supply, begins again. The console names the cause of
  every sleep and wake-up ([CONSOLE.md](CONSOLE.md)). There is one exception: after a negotiation that showed
  Error on either side the SE wakes the EV once, 60 s later, and only once in a connection.
* An EV that slept because a negotiation had failed makes one attempt when headers wake it, not four.
* The vehicle's wish to charge ends when it has said no for 1 s, or has not said yes for 60 s; a new one begins with a yes of 1 s after that (`vehicle_data.c`). Only a new wish wakes a station, so a vehicle bus that
  drops out for some seconds, or a controller that changes its mind quickly, wakes nobody.
* A vehicle that does not want to charge asks for sleep again at once when a station wakes it. One whose controllers do not answer
  (`lincp_ev_set_vehicle()`) is woken over its wake line and has 60 s to answer.
* An SE that reads EvAwake = 0 from the EV's first answer on negotiates first, because an EV may have kept the value from its last sleep. It lets
  the EV sleep once nothing has come of the session for 3 s.
* The EV sends up to three blocks of three wake-up signals, 60 s apart, until a header comes. It sends none while headers are on the bus.
* An EV that starts, restarts after a reset, or sees the end of CP level 0, with CP level 9, and sees no header for more than TnoLIN cannot know whether the station sleeps. It
  wakes it if it wants to charge, and stays quiet otherwise.
* A station that ignores the request does not conform, but the EV still has to be able to sleep. It then answers no header: its own frames are
  taken out of the identifier list of the LIN core (`lin_cfg_answer_LI0()`, made by `tools/lin_cfg_split_init.py`), while the station's frames and
  the go-to-sleep command are still received. After the third such sleep in one connection, headers no longer wake it.

The standards know more wake-up paths than LIN's:

| Path | Who wakes whom | Source | Here |
|---|---|---|---|
| LIN wake-up signal | the EV wakes the SE | J3068 10.1.2 | yes |
| LIN headers | the SE wakes the EV | J3068 10.1.3 | yes |
| steady pilot to PWM (B1 to B2) | the station wakes the EV | J1772 Appendix E, transition 14 | yes |
| S2 closed and opened again | the EV wakes a sleeping station | J1772 6.4.8.1; IEC 61851-1:2017 Table A.6, sequence 11, for vehicles and stations with ISO 15118 communication | yes, in LIN sleep, as an extra: the standards define it only with that communication |
| pause agreed in the digital session | either side sleeps, then one of the above | J1772 6.4.8; ISO 15118 | no |
| CP level 0 for 4 s (state E) | the station wakes certain older vehicles | J1772 Appendix K, informative | no |

While the pilot already oscillates, a station has no means on the pilot to wake an EV.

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
**single-channel** (`CH_A_ONLY`): the pair bench, the host tests and the S12G96 and XET256 builds all use one channel. The channel B paths are kept
and compile, but the generated LIN configuration's second interface is inert (`inert = true` for `LI1` in `lin/ref-se.toml` and
`lin/ref-ev.toml`), so channel B cannot run LIN-CP. A host test runs the information-code and version-list handlers on channel B
(`tests/test_two_channels.py`); nothing else of channel B is run.

## The vehicle's CAN bus (J1939)

An optional interface between the EV and the vehicle's controllers, off by default (`J1939_ENABLE`,
[CONFIGURATION.md](CONFIGURATION.md#the-vehicles-can-bus-j1939)). **It is unfinished**: it sends the inlet's messages, asks for the VIN
and uses the vehicle's messages, but there is no CAN driver in either port, no firmware build compiles it, and it has run on a CAN bus in software only, with the
EV's side simulated. What it knows of the EV, the status and the wish for a VIN, it reads through `lincp_vehicle.h`. `lincp/` does not know it:
`tests/test_seam_structure.py` checks that no file of `lincp/` names a CAN function, and `tests/test_j1939_build.py` that without the option every object is
the same byte for byte.

| File | What it does |
|---|---|
| `lincp/include/hal_can.h` | the optional third part of the seam: the CAN controllers and their transceivers, for any use of CAN ([HAL.md](HAL.md#the-can-controllers-hal_canh)) |
| `j1939/j1939.h` | the two calls a port or product makes: `j1939_init()` once, `j1939_step()` in every pass of the main loop |
| `j1939/j1939_codec.c` | conversions without state: identifiers, the NAME, received numbers with their error and reserved ranges, currents, voltage, frequency |
| `j1939/j1939_net.c`, `j1939/j1939_transport.c` | each inlet as a unit on the bus: address claim (J1939-81), requests and refusals, long messages received as broadcasts (J1939-21), and when to send at all |
| `j1939/j1939_tx.c` | the messages sent, from the status of the inlet |
| `j1939/j1939_vin.c` | the vehicle identification number for a session: requested, checked, shortened, and handed over or given up after 5 s |
| `j1939/j1939_rx.c` | the vehicle's other messages: values for the station, the charger's present current, the vehicle's consent and its wish to charge |

Everything runs in the main loop, never in an interrupt routine. Every inlet has a NAME and an address of its own, and all share one controller, `J1939_CAN`.
Frames with 11-bit identifiers are ignored; a product that wants them from the same bus reads the controller itself and passes the others on with
`j1939_net_frame()`.

**What it sends.** The numbers of messages (PGN) and fields (SPN) are those of SAE J1939DA, edition of 2022; later editions may add fields.

| PGN | Content | When |
|---|---|---|
| 64213 | the current the vehicle may draw on L1, L2, L3 and N. **0 A, never "not available", whenever the supply is not permitted** | every 100 ms; a change at once, but at least 10 ms after the last |
| 64214 | latch, override and lock of the inlet | every second |
| 65238 | whether a connector is in the inlet | every second |
| 32768 | which energy source there is, to the vehicle's charging controller. Its consent field says "not available" | every second; a change at once, but at least 100 ms after the last |
| 64196 | nominal voltages and frequency | on request |

Each of them also answers a request. Messages are not queued: what cannot be handed over is made again later from the values of then. One pass's messages wait
in the controller at most; after 100 ms without an acknowledgment, or when a limit drops, they are taken back and made afresh, so that a vehicle that
wakes up does not read an old, higher limit. A frame that is on the wire at that moment still ends. Nothing new is handed over for 2 ms, counted from the
next pass of the main loop, because its acknowledgment would otherwise count for the new frame, and an address claim could be lost unnoticed.

**When it sends.** The inlet's controller may stay powered while the vehicle sleeps, so its frames have to wake the vehicle at a plug-in, and must not
keep it awake afterwards:

```mermaid
stateDiagram-v2
    state "quiet: nothing is sent" as Quiet
    state "alone: only the address claim is on the bus" as Alone
    state "claimed for 250 ms, no message yet" as Hold
    state "messages are sent" as Up
    [*] --> Alone: power-up
    Quiet --> Alone: plug-in, the supply is permitted, a VIN is wanted, or the user or the station asks
    Quiet --> Hold: a frame from another unit, answered with the claim
    Alone --> Hold: another unit acknowledges the claim
    Alone --> Quiet: J1939_WAKE_TIME (60 s) without an answer, and no supply permitted
    Hold --> Up: nobody with a lower NAME has objected
    Hold --> Hold: the address is lost, the next free one is claimed
    Up --> Hold: the address is lost, or the controller was bus-off
    Up --> Quiet: J1939_QUIET_TIME (60 s) without a frame from another unit, and no supply permitted
    Up --> Alone: supply permitted, and 60 s without a frame or an acknowledgment
```

* **While the supply is permitted, sending never stops**: a charger that only listens needs its limit, and the battery is being charged. An acknowledged
  frame then counts like a received one. After 60 s with neither the bus is gone, and the claim alone is offered until somebody answers; the limit follows
  about 250 ms later. When the supply ends, the 60 s begin, and the limit of 0 A goes out for that long if anybody listens.
* **A plug-in** is a connector that was not there before. Without a pilot, only proximity can tell. A build without proximity checking then says "unknown",
  and a proximity voltage in an error range does not tell whether a connector is inserted (J3068 Table 11, note 1). Message 65238 says so to the vehicle
  ("not available", "error"), but neither starts anything, and both count as "not there" once they have lasted for 1 s. A station keeps the connection for up
  to 1 s of 0 V, so a pilot that is gone for less is no sign that somebody has unplugged. The price: unplugging and plugging in again within 1 s is not seen
  in these two cases. A broken pilot that is gone for longer than 1 s again and again keeps the unit awake.
* A claim that nobody acknowledges is repeated by the controller itself. After 1 s it is taken back and offered again after a random 0 to 153 ms, because
  two units that claim one address at the same instant destroy each other's frame.
* The first frame of another unit brings one more claim: that unit's software may not have run yet when its controller acknowledged the first one.
* With all 120 addresses taken, the inlet says so (from address 254) and from then on only receives and answers requests for its claim. A later plug-in
  or request to start, after a quiet time, tries again.
* **Two units with one NAME**, because both were given the same serial number or one was never given any, send from one address, and a charger could follow
  the limit of the wrong station. When a claim with the inlet's own NAME comes in, from whatever address, `j1939_net_duplicate()` reports it and the limits
  of that inlet are 0 A on CAN; everything else goes on. The claim is answered at once, and every later one if the inlet's own last claim is at least 80 ms
  old, so that the other unit knows as well; for the same reason a message from the inlet's own address brings its claim again. If a second unit starts
  within those 80 ms, it gets no answer, but it hears the limit of 0 A from its own address before it may send, and claims again. So the 80 ms must stay
  shorter than the 100 ms between two limits. A gateway that sends the inlet's own claim back to it has the same effect. If it needs 80 ms or more for that,
  or if a gateway between two such units needs more than 40 ms each way, the claims go on without end, at most 12 a second from each unit.
* **What ends the 0 A,** apart from power-up, is a look for the other unit that has found nobody. It begins at a plug-in at that inlet, and when sending
  starts anew after a quiet time; there is no quiet time while any other unit talks. The inlet claims its address twice, the second time 1.05 s after the
  first claim was acknowledged, because the answer to the first may have been lost, or the other unit may have been silent for a moment. If neither a claim
  with the inlet's NAME nor a message from its address has come in 0.25 s after the second one was acknowledged, the limits of the status go out again. If
  one of them does come in, the look is over, and the 0 A stay until the next one. While nobody acknowledges, or after a bus-off, hearing nothing proves
  nothing, and the wait begins anew. During a charge the 0 A do not end by themselves.
* **Known limits of the look:** once the other unit is gone, or after one stray claim, the limit is back about 1.3 s after the plug-in, not at once. A unit
  that says nothing at all during the look is taken for gone. If the other unit has another address, only its claims show it, and one lost answer can be
  enough to miss it.
* **Known limit: two units of this kind on one bus** hear each other's periodic messages, so neither goes quiet while the other sends, and the bus stays
  awake. Two inlets of one unit do not have this problem. A product with two units on one bus has to solve it.

**What it uses of the vehicle's messages**, each from its number to the group of `lincp_vehicle.h` that it fills:

| PGN | Content | Not Available after |
|---|---|---|
| 65248, 65279 | odometer; range on fuel | 5 s; 30 s |
| 61600 | capacity for charging and discharging | 1 s |
| 61584, 64706 | battery voltage and current; state of charge for the user | 1 s; 5 s |
| 64606 | state of health, asked for in every session | the end of the session |
| 65269 | temperatures of the cabin and outside | 5 s |
| 61586, 61589 | battery temperatures; the same as coarse values | 1 s |
| 61585, 61587, 61590 | cell voltages; cells being balanced; state of the balancing | 1 s |
| 64197 | the present current, from the charger of that inlet only (`J1939_CHARGER_SA_A`, `_B`) | 250 ms |
| 32768 | consent and mode of the charging controller, with `J1939_REQD_FOR_CHARGE` only | 2.5 s: a refusal |

The first unit that sends a value is held on to until it has been silent for that time, or says that it has none, so two units never alternate in one field.
The state of health is asked for when a session has lasted for 1 s and the VIN is settled, and again every 60 s, at most five times in a session, as
long as nobody has told it: the vehicle may wake later. A number in an error or
reserved range becomes what J3068/1 6.1 has for it.

**The VIN.** When a session needs it, it is requested from all units (PGN 65260), at most three times. An answer may come in one frame or as a broadcast in
packets of 7 bytes, of which only the first 17 are kept. The VIN ends at `*`, at an unused byte (FF), a blank or 00, after 17 characters or with the message;
by default only its first 8 characters leave the vehicle (`J1939_VIN`). Every session gets one result, within 5 s. The first request of a session goes out no
sooner than 1 s after the last one of the session before.

Several units may answer, and one that was never programmed must not hide the one that has the VIN. An answer counts only if it has at least 8 characters,
all of them printable, and the first 8 are digits or capital letters and not all the same: 17 zeros, a row of X or `NOT_PROGRAMMED` is not a VIN. Otherwise
the request stays open. Of two broadcasts at once only the first can be followed. So the last two units whose broadcast failed or was of no use are
remembered, and they give way to any other. Of the two, one that came in complete without a usable VIN gives way to one that has only failed; if they are
equal, the later to the earlier. Beside three or more units with useless broadcasts the VIN can be missed. The session is told that there is no VIN 1.25 s
after the third request or, if a broadcast is still running then, when that has ended; at the latest after the 5 s.

## What is not here

* The vehicle-side J1939 (CAN) interface of the reference is not carried over. A new one is being written ([above](#the-vehicles-can-bus-j1939)); no
  firmware runs it yet, and it uses none of the vehicle's messages but the VIN.
* PWM charging (`PWM_CHARGE_ENABLE`) is a build option and off by default ([below](#pwm-charging) is what it does when it is on).
* The EV measures no load current. The product can tell it (`lincp_ev_present_current_set()`); without that an ordinary stop waits 5 s before S2 opens.
* J3068/2 power control and grid codes, and the SunSpec tunnel are not implemented
  ([CONFORMANCE.md](CONFORMANCE.md#known-non-conformances)).
* No product interface beyond the console, the few calls of `lincp.h` (`lincp_ev_current_limit`, `lincp_se_set_connector_coding`, ...) and, for the EV, the vehicle data interface `lincp_vehicle.h`.

## Safety scope

The layer commands the supply contactor (SE) and S2 (EV) from the J3068 state machines, and decides when an SE stops. What it does, as the pair
bench shows on the host: the contactor opens within TSE_12 of CP level 12 and on the exceptional stops (an error, a residual-current trip, given to
it as a stop cause), the SE ramps down before an ordinary stop, and an EV never closes S2 without both Permit_V. What it does not do, and a product
must provide on its own, independently of this firmware:
* residual-current or ground-fault protection (the layer only reacts to a trip it is told of);
* a contactor weld check;
* over-temperature monitoring of the connector, cable or contactor (the reference board has a temperature input; no seam function reads it);
* metering;
* authorisation of a session;
* the cable assembly's own rating checks beyond the proximity coding.

Coding rules applied: C90 with `<stdint.h>` and `<stdbool.h>`, host builds with `-Wall -Wextra` and the address and undefined-behaviour
sanitizers. Not done: MISRA C, static analysis, a safety assessment. Version 2 has no safety approval and is not product firmware.
