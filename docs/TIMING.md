<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware -->

# Timing

## The clocks

| Clock | Period | Where |
|---|---|---|
| the application's tick | 1 ms (`LINCP_TICK_US`); the port reports the real period through `hal_tick_period_us()` | `lincp_tick()` |
| the LIN schedule's time base | 1 ms, the same tick; the generated configuration's base must equal `LINCP_TICK_US` or `lincp.c` does not compile | the SE's `l_sch_tick()` in `lincp_tick()` |
| the LIN-CP state machine | every 20 ticks (`RTI_TICKS_PER_LINCP_LOOP`) | `DetermineLINCPState()` |
| pilot measurement | each channel once every 4 ticks (A on tick 0, B on tick 2) | `lincp_tick()`, `lincp_pilot_edge()` |
| proximity sample | every 2 ticks | `lincp_tick()` |
| the scheduler | true milliseconds: the tick adds `hal_tick_period_us()` and keeps the remainder | `scheduler.c` |
| the LIN driver's own tick | 500 µs (the open S12 SCI driver; the port's timer) | the driver |

`RTI_TICKS_PER_SECOND` is 1000 (`config.h`). The reference counted 926 ticks of 1.083 ms as a second and ran long; this version counts true
milliseconds.

## The standard's timers

As the application defines them (`lincp/include/lin-cp.h`), with the clauses each one serves. A value is in ticks of 1 ms.

<!-- BEGIN GENERATED timers (tools/gen_docs.py): do not edit by hand -->
| Constant | Value | Clauses (J3068) | What it bounds |
|---|---|---|---|
| `T_SESTART` | 500 ms | 9.4.1.2 | SE max time to start LIN Schedule |
| `T_EVSTART` | 1 s | 9.4.1.3 | EV max time to start responding |
| `T_PWM` | 1.4 s | 9.5.2.2 | SE time to attempt LIN-CP before switching to PWM-CP (Tpwm_min 1.3 s, Tpwm_max 1.5 s; PWM_CHARGE_ENABLE only) |
| `T_EVCLOSE` | 3 s | 9.7.2.4 | EV max time to close S2 |
| `T_SECLOSE` | 3 s | 9.7.2.5 | SE max time to close the Contactor |
| `T_GLITCH` | 1 s | 9.7.2.6, 9.7.2.7 | SE or EV time to ignore CP level glitch |
| `T_SEADAPT` | 10 s | 9.7.3.2 | SE max time to adapt SeAvailableCurrents to external limit (for example, energy management system) |
| `T_EVADAPT` | 5 s | 9.7.3.6 | EV max time to adapt load current to SeAvailableCurrents |
| `T_SEOPEN` | 3 s | 9.7.4.2, 10.7.2.2 | SE max time to open the Contactor |
| `T_RAMPDOWN` | 6 s | 9.7.5.1, 10.2.1.1 | SE min time to wait before interrupting supply |
| `T_EVOPEN` | 3 s | 9.7.5.2, 10.7.1.1 | EV max time to open S2 |
| `T_UNLOCK` | 3 s | 9.8.1.1, 9.8.2.2 | EV max time to unlock Inlet |
| `T_VER` | 5 s | 10.3.1.1, 10.3.2.1 | SE and EV timeout before Version selection fails |
| `T_VER_HOLD` | 2 s | 10.3.2.1 | SE time to hold SeStatusVer = Error before it restarts (project decision, 2026-12-21) |
| `T_INIT` | 5 s | 10.4.1.1, 10.4.2.1 | SE and EV timeout before initialization fails |
| `T_INIT_HOLD` | 2 s | 10.4.2.1 | SE time to hold SeStatusInit = Error before it restarts (project decision, 2026-12-23) |
| `T_NOLIN` | 2 s | 10.7.1.1, 10.7.1.2 | EV min time to wait before opening S2, no LIN Headers |
| `T_SE_12` | 100 ms | 10.8.4.1 | SE max time to open the Contactor, SE detects CP Level 12 |
| `T_EV_unlocked` | 100 ms | 10.8.5.1 | EV max time to stop drawing current if unexpectedly unlocked. |
<!-- END GENERATED timers -->

What the pair bench measures against them (the scenario named in brackets; [TESTING.md](TESTING.md#the-scenarios) has every one):

| Timer | Limit | Measured on the bench |
|---|---|---|
| TSEstart | the SE's first header within 0.5 s of CP 12 to 9 | checked (`se_starts_ver_in_time`) |
| TEVstart | the EV answers within 1 s | checked (`ev_ready_in_time`, `replug`) |
| TnoLIN, EV | S2 opens more than 2 s and at most 3 s (TEVopen) after the last header | 2.007 to 2.018 s over eight points of the Op cycle (`ev_no_headers_s2_closed`) |
| TnoLIN, SE | the contactor opens more than 2 s and at most 3 s (TSEopen) after the last response | 2.003 to 2.014 s over the same eight points (`se_no_responses_contactor_closed`) |
| Tver, Tinit | Error written within 5 s | checked (`ver_outcome`, `init_outcome`, `ev_waits_for_tver`) |
| Trampdown | the SE keeps the contactor 6 s after the zeros | checked (`se_ramp_down`) |
| Tglitch | a 0.8 s CP level 9 does not open the contactor; a lasting one does within Tglitch + TSEopen | checked (`cp_glitch_is_ignored`, `cp_level_9_stays`) |
| TSE_12 | the contactor opens within 100 ms of CP level 12 | checked (`cp_level_12_while_charging`) |
| TEVclose, TSEclose | S2, then the contactor, within 3 s of both Permit_V | checked (`closing_times`) |
| TSEadapt, TEVadapt | 10 s and 5 s | checked (`current_adaptation`) |

The TnoLIN figures were measured on 2026-12-16; `test_pair_bench.py` writes them to `host/build/pair/results/tnolin_sweep.txt` on every run.

## Schedule repetition

* Every schedule's period is not a whole number of mains periods (J3068 8.5.1.2).
* In Op, SeStatus and EvStatus go out at least nine times a second (8.5.1.3).
* With version 252, EvModeCtrl, SeModeCtrl and SeTargets1 go out at least four times a second (J3068/2 6.3.1.1).

`schedule_repetition` checks all three.

## The interrupt budget

This is the number a port must respect. There is one interrupt level, so while `lincp_tick()` runs, the LIN UART's interrupt waits. At
19 200 bit/s one byte takes 521 µs. The receiver holds one byte while it shifts in the next, so the driver has one byte time to fetch it. A tick that
keeps the interrupt off for longer can lose a byte, and with it the frame, when it falls into a frame.

The pair bench measures the budget with the real S12 SCI driver on its register models. The scenario `rti_pass_budget US` holds interrupts off for
`US` microseconds in every tick of both nodes:

| Pass length | Result (2026-12-16) |
|---|---|
| up to 400 µs | no disturbance at all: no overrun, no merged or lost driver tick (the scenario requires this) |
| 440 µs, 460 µs | the session still establishes and charges (the test requires 440 µs to pass) |
| 480 µs | the session no longer establishes |
| 600 µs | fails (the test requires it to fail, so the bench keeps showing the edge) |

The measured first failing length is written to `host/build/pair_real/results/rti_pass_threshold.txt`. The models' interrupt latencies are
included; the real tick's length has to be measured on the part. **Keep the tick's worst case well under 400 µs.** The
driver's counters show whether it is: overruns (`ovr`) and merged ticks (`mg`) that grow during a soak mean it is too long
([CONSOLE.md](CONSOLE.md)).

**How long the tick is.** Counted in the machine code of the S12G96 build of 2026-12-25 (with the page buffers cleared in the next tick), with a model of the CPU's instructions and bus cycles, with the
analog conversion taken as done at once. The passes are those of a session of the pair bench, its frames replayed into the machine code at seven positions of the pass; other sessions may hold longer ones:

| Tick | Bus cycles: SE, EV | at 24 MHz (S12G96) | at 48 MHz (XET256, taken as half) |
|---|---|---|---|
| Operation, a pass of the LIN-CP state machine, median | 4 719, 3 760 | 197 µs, 157 µs | 98 µs, 78 µs |
| Operation, the longest | 10 980, 8 747 | **458 µs**, 364 µs | 229 µs, 182 µs |
| the longest before Operation, without a restart; at the SE after a reset of the EV | 16 147, 11 576 | **673 µs**, **482 µs** | 336 µs, 241 µs |
| a restart of the control sequence because the other side was reset during charging; at the EV with the new version choice in the same pass, and the page buffers cleared in the next tick | 22 141, 20 954 | **923 µs**, **873 µs** | **461 µs**, **437 µs** |
| a restart of the EV out of a session for another reason: the page buffers in the same tick | 24 020 | **1 001 µs** | **500 µs** |
| a restart of the EV when no identity pages have come since the last one, as at a wake-up | 19 050 | **794 µs** | 397 µs |

The bold numbers are over the budget. The LIN receiver holds one byte while it shifts in the next, so the driver has one byte time (0.52 ms at 19 200 bit/s) to fetch it. A tick that keeps the interrupts off for longer can lose a
byte when it falls into a frame, and one of two byte times always does. A frame that is lost comes again within a cycle of the schedule, and at a restart the control sequence starts over anyway. The S12G96 has never run on a
board.

**Measured on the XET256** (`tk`, `to`), with the version before this one (commit `249caa2`), on 2026-12-24 and 25: in Operation up to 589 µs at the SE and 570 µs at the EV, when the other side's identity was printed in the tick; since the start
863 µs at the SE, at a restart, and 1 356 µs at the EV, a restart and the version choice in one pass. The count of that version had given 511 and 446 µs, and 703 and 1 137 µs, so the measured ticks are up to 28 % longer than the counts, which are of the
S12G96's machine code, halved for the XET256, and leave out the wait for the analog conversion. This does not show how exact they are for the S12G96: until somebody measures there, allow 30 % more.

**What it cost, and what to expect.** With that version the EV lost a received byte in 27 of 339 wake-ups; charging began as fast as without a loss. The cause is most likely the choice of the version, three times in a wake-up, each time in a tick of about 0.6 ms (from a
model fitted to the measured ticks; nobody has measured these ticks one by one). In this version that tick no longer prints and writes only the signals that change: 241 µs counted, and 397 µs together with the restart at a wake-up. A restart out of a session may take 0.5 to 0.65 ms on the part, about one byte time or a
little more, so a byte can still be lost then. On a part nobody has measured this version yet ([Status](../README.md#status)).

What takes the time:

* **Writing a signal** to its frame: about 300 cycles for each frame that carries it. So a signal is written only when its value changes (`LW` in `lin-cp.h`); a comparison takes about a tenth of that.
* **The page buffers** at a restart: about 700 bytes at the SE and 850 at the EV.
* **The CRC-32 of the paged exchanges** (J3068/1, J3068/2): 546 cycles for a page of 8 bytes, with a table of 256 entries (1 KB of flash) and no 32-bit shift; at most two pages in one tick on the pair bench.
* **Console text:** about 150 cycles for each character. Changes in the other side's information codes are printed by the main loop, a line at a time; two full lists that differ make over 100 lines. In `many_code_changes` the pair bench has seen up to 88
  characters from one tick.
* **Scheduled functions** (time-outs, holds, the lock): at most one in each tick.

## Pilot measurement

* The pilot is a 1 kHz PWM, so its period is about 1 ms. The application accepts 960 to 1040 Hz, twice the standard's tolerance, using limits it
  derives from `hal_counter_hz()`.
* Each sample is taken 6 µs (`EDGE_BACKOFF_TIME_US`) after its edge, to let the line settle.
* If no edge comes within the sample window (about 1.3 ms), the pilot is steady and is sampled as it is. While in LIN-CP the application
  waits five windows before it decides, because the LIN traffic leaves larger gaps.
* The voltage readings pass through filters before a state changes (`FILTER_SIZE` and the thresholds after it in `config.h`): one sample in 4 ms, 12 samples,
  and 6 to 11 of them have to agree, depending on the decision. No single sample opens or closes anything.
* The EV measures one period in 4 ms. A period outside the limits above says nothing about the duty. The duty is the median of the last 24 good periods;
  a change of more than 3 % counts as soon as the median shows it, a smaller one when it has lasted 0.2 s. The pilot counts as gone when at most 2 of 12
  periods have been good for 0.2 s; until then the last duty stands.

### Noise on the pilot of a PWM session

What the pair bench rides through (`pwm_noise`, both sides disturbed at once, a build with `PWM_CHARGE_ENABLE`), with 30 random patterns for each entry: no
opening in 20 s, the EV's limit at 30 to 32 A for an offer of 32 A, and a lower offer followed within 0.5 s (0.3 s was the longest).

| Disturbance | From before the plug-in on, with pauses | Beginning while the pair charges |
|---|---|---|
| jitter of every edge | ±30 µs | not run |
| edges not seen | 20 % | not run |
| short spikes in the high half | 40 % of the periods | not run |
| noise on every voltage sample | ±1.4 V | ±2.0 V |
| wild samples, anything from -12 to 12 V | 20 % | 20 % |
| hum of 50 or 60 Hz | 1.0 V amplitude | 1.5 V amplitude |
| all at once: ±10 µs, 5 % of the edges, 5 % of the periods, ±0.5 V, 5 % wild samples, 0.3 V at 50 Hz | yes | not run |

Under all of these an unplug opens the contactor within TSE_12 (100 ms): 67 ms was the longest in these runs, 97 ms (noise of ±2.0 V) in a second series of 60 to 240
patterns. 0 V opens it after 1 s, as on LIN.

What gives way first beyond that: with 30 % wild samples an unplug took up to 147 ms in about one run in a hundred, and with ±40 µs of jitter the EV stayed 1 A above a lower
offer for more than a second in some runs. With still more the pair does not start, or it stops with the contactor open.

This is a model: it draws its disturbances at random, and the line has no capacitance, no cable and no neighbouring switching supply. A bench run should measure,
with a load and with the longest cable: the jitter and the rise and fall times of the edges at both ends; how many periods the EV counts as bad in a
minute, while a load is switched; the duty and the frequency at both ends (SAE J1772 allows the station ±0.5 % of duty); the edges with both LIN transceivers on
the line; the voltage of the levels at both ends and the noise on them; the hum with the vehicle's charger running; and the time from an
unplug to the open contactor.
