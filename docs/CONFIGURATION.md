<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware -->

# Configuration

The build options of the application are preprocessor symbols: most are set in `lincp/include/config.h`, and the role and channel count are
given on the compiler's command line. This page lists every option a product is expected to set, what it does and whether the tests exercise it.
Values in `config.h` marked "DO NOT MODIFY" derive from the others.

## Role and channels

| Symbol | Where | Effect | Tested |
|---|---|---|---|
| `EV_CONFIG` | command line (`-DEV_CONFIG`) | build the EV role; without it the build is the SE (`SE_CONFIG` follows) | both roles, everywhere |
| `CH_A_ONLY` | command line | one charging channel (A). Without it both A and B are built, but channel B cannot run LIN-CP: the generated configuration's second interface is inert (`lin/ref-se.toml`, `lin/ref-ev.toml`). `config.h` leaves it off, so give it on the command line | **only `CH_A_ONLY` is built and tested**; give it always |
| `LIN_CHARGE_ENABLE` | `config.h`, on | LIN-CP | yes |
| `PWM_CHARGE_ENABLE` | `config.h`, off | **Not ready for use: for a test bench only, and it does not build without `PWM_FOR_BENCH_TESTS_ONLY`.** Open: it has never run on a board (needed: starts at 6, 16 and 48 A, and the EV's limit compared with the offer for hours), and with 30 µs of jitter on the pilot the EV's limit can be up to 2 A above the offer (up to 9 s in all in 210 s on the host bench) ([TIMING.md](TIMING.md)). PWM charging beside LIN (Protocol Version 0). At least one of the two must be on. An SE built with it tries LIN first and offers PWM 1.4 s (`T_PWM`) after its first header if the EV has not answered (J3068 9.5.2.2 asks for 1.3 to 1.5 s); at once if the EV chooses version 0; in place of the restart after Tver if the EV answers, lists version 0 and has not chosen. An SE whose supply is above 480Y/277 V offers no PWM whatever this option says (J3068 5.3.2.2) | on the pair bench, both sides built with it: variants (`pwm_session`, `pwm_stop`, `pwm_cp_level_held`, `pwm_random` and others). Not on a board, and not measured against SAE J1772's pilot tolerances |
| `PWM_FOR_BENCH_TESTS_ONLY` | `config.h`, off | The second switch of PWM charging: without it a build with `PWM_CHARGE_ENABLE` stops with an error. It changes nothing else | `tests/test_seam_c.py` (`PwmIsNotReady`) |

## Protocol versions

`SUPPORTED_PVERSIONS` lists the versions the node offers beyond version 2, which is always supported. For the EV, the order is its order of
preference. The default is `PVER_SLASH_1,`: 3 (J3068/1), then 2.

Version 252 (J3068/2) is a build option, because this implementation covers J3068/2 only in part ([README](../README.md#known-limitations)). To offer
252 first, define `SUPPORT_PVERSION_252`: on the command line (`-DSUPPORT_PVERSION_252`), by uncommenting its line in `config.h`, or with
`--version-252` of the two `prepare` commands ([BUILDING.md](BUILDING.md)). The XET256's `--bench` includes it. At 252 the EV offers no
power-control mode. The pair bench is built with 252; its variants run sessions at 2 and 3, and with the default list (`op_frames_by_version`).

## Paged exchanges

| Symbol | Where | Effect | Tested |
|---|---|---|---|
| `SEND_CRC_PAGES` | `config.h`, on | close every cycle of the identification, data and certification pages with the CRC page (J3068/1 7.2.2.7, 7.2.4.1; J3068/2 8.2.2, 8.3.2). The standard makes it optional. Without it the control page says that no CRC is sent. A CRC the other device announces is checked either way | on: everywhere; off in the EV, in the SE and in both: variants (`crc_pages`) |

## LIN sleep

Choices of this implementation; the standard gives no values for them ([ARCHITECTURE.md](ARCHITECTURE.md#lin-sleep-and-wake-up)). All in `config.h`.

| Symbol | Default | Meaning |
|---|---|---|
| `EV_WISH_STABLE` | 1000 ms | EV: how long the vehicle's "no" has to last to end its wish to charge, and its "yes" to begin a new one, which wakes a sleeping station (`lincp_ev_set_vehicle()`) |
| `EV_SLEEP_DELAY` | 60 s | how long the vehicle has not wanted to charge before the EV asks for sleep. The pair bench is built with 6 s |
| `EV_SLEEP_GRACE` | 10 s | how long headers may go on after the request before the EV sleeps anyway |
| `EV_UNCONDITIONAL_MAX` | 3 | after this many such sleeps in one connection headers no longer wake the EV |
| `EV_WAKE_BLOCKS`, `EV_WAKE_PAUSE`, `EV_WAKE_REPEAT` | 3, 60 s, 200 ms | blocks of three wake-up signals, the pause between blocks (6 s on the pair bench) and between signals |
| `SE_ZERO_PAUSE` | 15 min | SE, on LIN: how long a setting of 0 A leaves the contactor closed, with 0 A offered, before it becomes an ordinary stop (15 s on the pair bench). It is meant for short shortages of current. An EV that reports 3 A or more all the time is stopped after 6.2 s; one that does not report its current is not watched, so the product's own meter has to end the pause if it finds a load. After less than 6 s the stop still takes Trampdown (6 s from the first zeros at least), so the time only says when the SE begins to stop. 0: stop at once. A bidirectional system that has to answer fast may need longer |
| `SE_SLEEP_DELAY` | 60 s | how long the SE has had nothing to offer, with the contactor open, before it goes to sleep by itself (10 s on the pair bench) |
| `SE_RETRY_WAKE` | 60 s | after a sleep that followed a failed negotiation: when the SE wakes the EV, once per connection (12 s on the pair bench) |
| `SE_STALE_REQUEST` | 3 s | EvAwake = 0 from the EV's first answer on: how long nothing has come of the session before the SE lets the EV sleep |
| `EV_BATTERY_SECONDS` | not defined | a simulated battery for demonstrations: full after S2 has been closed for this many seconds in a connection. The EV then stops wanting to charge |
| `SE_WAKE_TO_HEADER` | 120 ms | from a wake-up signal to schedule Ver (at least 100 ms, ISO 17987-2 5.3.3) |

## Ratings and connector

Voltages are in tenths of a volt, currents in amperes.

| Symbol | Default | Meaning |
|---|---|---|
| `SE_FREQUENCY` | `SixtyHz` | the supply frequency the SE offers (`FiftyHz`, `SixtyHz`) |
| `SE_NOMINAL_VOLTAGE_LL`, `SE_NOMINAL_VOLTAGE_LN` | 2080, 1200 | 208 V line to line, 120 V line to neutral |
| `SE_MAX_CURRENT_L`, `SE_MAX_CURRENT_N` | 48, 48 | the SE's rating per conductor |
| `SE_CONNTP` | `CONNTP_TYPE_2` | the SE's connector (J3068 8.3.22): an SAE J3068 AC6 (IEC 62196-2 type 2), case C |
| `SE_CONNECTOR_CODING_A` | 32 | the rating the current coding resistor of the SE's own connector shows (J3068 Table 10: 13, 20, 32, 63; for a socket-outlet SE, Table B1 also 48 and `LINCP_CODING_0_A`). 0: no coding resistor (a J1772 connector). The value at start-up; an SE that measures it gives each reading to `lincp_se_set_connector_coding()` |
| `EV_FREQUENCIES` | `FiftyOrSixtyHz` | what the EV accepts |
| `EV_MAX_VOLTAGE_LL`, `EV_MAX_VOLTAGE_LN`, `EV_MIN_VOLTAGE_LL`, `EV_MIN_VOLTAGE_LN` | 4800, 2770, 2080, 1200 | the EV's voltage range |
| `EV_MAX_CURRENT_L`, `EV_MAX_CURRENT_N`, `EV_MIN_CURRENT_L` | 48, 48, 0 | the EV's current range |
| `EV_CONNTP` | `CONNTP_TYPE_2` | the EV's inlet |
| `EV_ACCEPT_J1772_PROX` | on | a J3068 AC6 inlet also accepts a J1772 connector's proximity values (as through an adapter): no current coding, so the EV's limit is the SE's pilot, and 0 A while S3 is pressed. Without it such a connector gives 0 A |

**Current coding.** The SE never offers more than its connector's coding, and the EV never draws more than the coupler's coding, unless the
connection types exchanged in Init rule out an EV cable assembly and an adapter without coding (J3068 9.7.3.4, 9.7.3.5). Then the ratings
decide. The 63 A coding means 70 A when the connection is two-wire: the SE provides contact 1 only, or the EV draws single-phase only. The pair
bench checks six configurations of this (`current_coding`, `coding_tracks`, `plug_codings`, `pwm_duty_cap`, `j1772_proximity`).

## Wiring

| Symbol | Default | Effect | Tested |
|---|---|---|---|
| `SINGLE_PHASE` | off | the unit is wired single-phase, two wires (contacts 1 and 4). An SE supplies contact 1 only (SeMaxCurrentL2 = L3 = 0, SeAvailableCurrentL2/L3 and SeNomVoltageLL Not Available); an EV draws single-phase only (EvMaxCurrentL2/L3 and the other L2/L3 values Not Available, EvPresentCurrentL2/L3 = 0). Sets the line-to-line voltages to Not Available | yes (pair bench variants) |
| `TYPE_I_COUPLER` | off | as `SINGLE_PHASE`, and the proximity levels of a type 1 coupler | no |
| `INLET_LOCK_TYPE` | `NONE` | EV: `FOUR_WIRE`: an inlet lock with an H-bridge and a switch that tells locked from unlocked. `BY_PORT`: any other lock; the port drives it (`hal_lock_drive()`) and answers locked, unlocked or not known yet (`hal_lock_sense()`) | on the pair bench, with a model of a lock (`lock_session`, `lock_jammed`, `lock_opened_by_hand`). Not on a board |
| `EV_INLET_STOP_BUTTON` | off | EV: a button at the inlet that ends the charging and opens the inlet (`hal_stop_button()`). Charging may start again 45 s after the last press if the connector is still in | on the pair bench (`stop_button`). Not on a board |
| `EV_VEHICLE_CONSENT_REQD` | off | EV: no charging without the vehicle's consent (`lincp_ev_charge_consent_set()`, [HAL.md](HAL.md#what-the-evs-product-gives-and-asks-lincp_vehicleh)); withdrawn, the EV makes an ordinary stop. A vehicle that only does not want any more is then charged for `EV_SLEEP_DELAY` longer. `J1939_REQD_FOR_CHARGE` switches it on |
| `EV_VIN_FROM_VEHICLE`; `EV_VIN_WAIT` | off; 6000 ms | EV: the VIN comes from the vehicle. The identification waits for it (`lincp_ev_vin_wanted()`), at most `EV_VIN_WAIT` in each connection, and then goes on with the VIN of the product's identity text |
| `DISABLE_PROX_CHECKING` | off | EV only, for a bench with nothing on the proximity pin: every proximity sample reads as a connector coded 63 A (70 A on two wires), or with `TYPE_I_COUPLER` as a J1772 connector with S3 closed. The cable's coding then no longer limits the current, and a removed connector is not seen (J3068 9.7.3.4, 9.8.1.2). The XET256's `--bench` sets it. **Never in a vehicle** | no host test; the XET256 bench run of 2026-12-22 ran with it |
| `PRE_RELEASE_HARDWARE`, `WHITEBOARD_HARDWARE` | off | board variants of the reference implementation. **No effect in this version**: wiring belongs to the port | n/a |

## Board options of the XET256 port

| Option | Default | What it does |
|---|---|---|
| `BOARD_PILOT_DETECT_PP2` | off | the pilot edge detector is on PP2 (a reworked board) instead of PP1 |
| `BOARD_PE3_DRIVE_HIGH` | off | the start-up drives the companion computer's 5 V rail (PE3) high; without it the rail stays as the loader set it |
| `BOARD_CHARGE_LED` | none | a port K bit (0 to 3), one of the four LEDs, lit while charging; without it the charge indicator drives nothing |
| `BOARD_PROX_PULLUP_ON`, `BOARD_PROX_PULLUP_OFF` | on in the EV, off in the SE | the proximity pull-up (PH3) |
| `BOARD_ANALOG_RAW` | off | the pilot and proximity readings unscaled, instead of turned into the reference board's scale |
| `BOARD_START_GUARD_OFF` | off (the guard on) | leaves out the start guard: after 3 starts in a row that never reach 2 s of main loop, the next start goes back to the resident loader |

Each is given on the command line (`tools/s12xet256_build.py prepare --pilot-detect pp2`, `--pe3-high`, `--charge-led N`, `--prox-pullup on|off`, `--analog-raw`, `--no-start-guard`); [the port's README](../ports/s12xet256/README.md#board-roles-and-build-options) says why.

## Timing and behaviour

| Symbol | Default | Meaning |
|---|---|---|
| `EV_FAIL_HOLD` | 2 s | how long the EV holds its Error after a failed version selection or Init, while communication goes on, before it restarts |
| `EV_RESTART_RETRIES` | 3 | restarts per connection after such a failure; then the EV requests sleep and stops |
| `SE_UNCONFIGURED_TIME` | 1 s | the EV has sent 0 for all its limits for this long: the SE takes its controller for one that has not been configured, and does not start over |
| `SE_RESTART_RETRIES` | 3 | the SE's restarts per connection after a failed Init, each after holding its Error for `T_INIT_HOLD` ([TIMING.md](TIMING.md)); then the Error stays, until the EV's limits, which did not fit, do: once more for each such change, as often again at most |
| `LOCK_PULSE`, `LOCK_PAUSE` | 500 ms, 1000 ms | EV, inlet lock: the length of a pulse, and the least time between the end of one and the start of the next, whichever way. Take both from the lock's data sheet |
| `LOCK_TRIES`, `LOCK_SLOW` | 5, 10 s | pulses in vain before a lock that does not close is a fault (one pulse that opens the inlet, then information code 23h and no charging); a lock that does not open is then tried every `LOCK_SLOW` |
| `LOCK_CONNECTOR_STEADY` | 1 s | after the stop button: the connector has been in for so long before the inlet is locked again, if nothing else is against charging |
| `EV_STOP_RECOVERY`, `EV_STOP_BUTTON_STUCK` | 45 s, 10 s | after the last press of the stop button charging may start again; a button held down for so long is named on the console |
| `EV_RAMPDOWN_TIME`, `EV_DENY_TO_S2` | 5 s, 150 ms | an ordinary stop of the EV waits so long for at most 1 A (TEVadapt, the time J3068 9.7.3.6 gives the EV to follow a lower limit); then so long between EvStatusOp = Deny_V and the opening of S2 |
| `CONNECTION_CLEAR_TIME` | 2 min | between connections, after which a new connection is not treated as a restart |
| `VMU_WAKEUP_TIME` | 60 s | how long the EV asserts the vehicle wake line after a supply equipment is first seen |
| `UART_BAUD` | 115 200 | from the reference; **not used by this version**: the port sets its console's rate (the S12G96: `BOARD_CONSOLE_BAUD`, also 115 200) |
| `FILTER_SIZE` and the thresholds after it | 12 | the pilot and proximity filters ([TIMING.md](TIMING.md#pilot-measurement)); the EV's filter of the PWM duty is in `pilot.c` (`PWM_MEDIAN` and the values after it) |

The standard's own timers (Tver, TnoLIN, Trampdown and the others) are not options: they are fixed in `lincp/include/lin-cp.h` as the standard
gives them ([TIMING.md](TIMING.md)).

## The vehicle's CAN bus (J1939)

EV only, and unfinished ([ARCHITECTURE.md](ARCHITECTURE.md#the-vehicles-can-bus-j1939)): no port has a CAN driver yet, so no firmware can be built with it.
The options are in the J1939 section of `config.h`; each can be given on the command line. A product that switches it on has to call `j1939_init()` once and
`j1939_step()` in every pass of the main loop (`j1939/j1939.h`): without them nobody answers the request for the VIN, and the identification waits its full 6
s (`EV_VIN_WAIT`) in every connection, unless `J1939_VIN` is `J1939_VIN_NONE`.

| Symbol | Default | Meaning |
|---|---|---|
| `J1939_ENABLE` | off | the interface as a whole. Not accepted in an SE build. Without it nothing changes in any object |
| `J1939_MANUFACTURER_CODE` | **none** | the product maker's own number (0 to 2047), which SAE assigns; it is part of the NAME that decides who keeps an address. A build without it stops with an error |
| `J1939_CAN` | 0 | the CAN controller, by its number in `hal_can.h`; the port's board file says which one of the part that is |
| `J1939_BIT_RATE` | 250000 | bit/s: 250000 or 500000 |
| `J1939_PREFERRED_SA_A`, `J1939_PREFERRED_SA_B` | 130, 131 | the address each inlet claims first, from 128 to 247 |
| `J1939_WAKE_TIME` | 60 s | how long the address claim is offered while nobody on the bus answers; while the supply is permitted there is no limit |
| `J1939_QUIET_TIME` | 60 s | how long no frame of another unit may have come before the inlet stops sending. While the supply is permitted, acknowledged frames count too, and instead of stopping it offers the address claim until somebody answers. Whether it suits a vehicle depends on how the vehicle goes to sleep |
| `J1939_CONTROLLER_SA` | 73 | the address of the vehicle's charging controller, which gets the energy source message |
| `J1939_SEND_ENERGY_SOURCE` | 1 | 0 if a controller of the vehicle sends the energy source (SPN 7890) itself |
| `J1939_CHARGER_SA_A`, `J1939_CHARGER_SA_B` | 73, **none** | the address of the charger at each inlet; only from it is the present current taken. A build with two inlets needs the second, or it stops with an error |
| `J1939_REQD_FOR_CHARGE` | off | only with `J1939_ENABLE`: the vehicle's charging controller decides whether the EV charges (it switches `EV_VEHICLE_CONSENT_REQD` on). Its silence for 2.5 s, anything but a plain "yes", or a "no" of any other unit is a refusal |
| `J1939_WISH_USES_MODE` | 1 | with `J1939_REQD_FOR_CHARGE`: the vehicle wants to charge when it consents and its charging mode (SPN 7889) asks for more stored energy or is not given. 0: the consent alone is the wish |
| `J1939_VIN` | `J1939_VIN_MASKED` | how much of the VIN reaches the station: its first 8 characters and nothing after them. `J1939_VIN_FULL`: up to 17, which identifies the vehicle to every station. `J1939_VIN_NONE`: it is never asked for. Otherwise `J1939_ENABLE` switches `EV_VIN_FROM_VEHICLE` on: the identification waits for the VIN |

The identity number in the NAME is the product's serial number (21 bits). It is not an option: the product gives it to `j1939_init()`, and it must
differ in every unit made. Two units with the same number on one bus both send limits of 0 A ([ARCHITECTURE.md](ARCHITECTURE.md#the-vehicles-can-bus-j1939)).

`J1939_SEND_SEINFO`, the two message time-outs and the inverter addresses are still the reference's. Nothing here serves them, so the first must stay
off.
