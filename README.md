<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware -->

# SAE J3068 LIN-CP reference implementation, version 2

Firmware for both ends of an SAE J3068 AC charging connection: the **supply equipment (SE)**, which is the LIN commander, and the **electric vehicle
(EV)**, which is a responder. It implements the J3068 control sequence over LIN-CP (Protocol Version 2), the J3068/1 identification and data pages
(version 3), and, as a build option, the J3068/2 frames, Op252 schedule and J3072 certification pages (version 252). It does **not** implement J3068/2 power control or
grid codes ([Known limitations](#known-limitations)).

This is the `v2` branch of [udv2g/saej3068-ref](https://github.com/udv2g/saej3068-ref), a pre-release. The default branch,
[`main`](https://github.com/udv2g/saej3068-ref/tree/main), is version 1: the first reference implementation. Version 2 takes its application as of
commit [`83b9ff0`](https://github.com/udv2g/saej3068-ref/tree/83b9ff0) and makes it portable; [docs/CHANGES-FROM-V1.md](docs/CHANGES-FROM-V1.md)
says what changed and which of main's later fixes version 2 does not have yet. Version 2 is not product firmware and has no safety approval
([ARCHITECTURE: safety scope](docs/ARCHITECTURE.md#safety-scope)).

* **`lincp/`**: the J3068 application, the same source for both roles, written against a small hardware seam (`lincp/include/hal.h`, 24 functions).
* **`j1939/`**: the beginning of an optional CAN interface to the vehicle, for the EV; off by default and not yet in any firmware build
  ([ARCHITECTURE](docs/ARCHITECTURE.md#the-vehicles-can-bus-j1939)).
* **`ports/`**: one directory per microcontroller. `ports/s12g96/` is the NXP MC9S12G96 of the reference board; `ports/s12xet256/` is an NXP MC9S12XET256 board started by a resident serial loader; `ports/host/` is a stub for the host tests.
* **The open LIN stack** ([udv2g/open-lincp-stack](https://github.com/udv2g/open-lincp-stack), BSD-3-Clause): the LIN core, the S12 SCI driver and the
  LIN configuration generator. It is not copied into this tree: a tool fetches the one commit this tree is pinned to and checks it.
* **Tests that judge the firmware against the standard**: the standard's frame tables, signal layouts and requirements are typed in `oracle/`, and a
  *pair bench* runs an SE and an EV against each other on a modelled LIN bus and pilot line (the counts are under Status).

## Status

<!-- BEGIN GENERATED status (tools/gen_docs.py): do not edit by hand -->
| | Status on 2026-12-25 |
|---|---|
| On hardware | **XET256:** ran on a pair of XET256 bench boards on 2026-12-22 (commit `3c370c6`) and on 2026-12-24 and 25 (commit `249caa2`), as **bench builds** (`prepare se OUTDIR --bench` and `prepare ev OUTDIR --bench --pe3-high`: proximity checking off, so not for a vehicle; Protocol Version 252 on) and without mains voltage. **What came after `249caa2` has not run on a board:** PWM charging, the ordered stop with a load current, the inlet lock, the stop button, the shorter tick. In those runs version 2 reached the charging state (S2 and the contactor commanded closed) with another implementation in both roles and with itself, ran a 2-hour soak and a night of stops, LIN sleep and wake-ups without a restart of its own, and started again after resets of either board. The EV lost a received byte in 27 of 339 wake-ups, without a delay of the charging. What was done and measured: [TESTING](docs/TESTING.md#runs-on-a-bench). **S12G96:** never run on a board. Not yet measured on any part: the interrupt latency, the stack depth, the analog scaling of the pilot and proximity inputs |
| Host tests | 1457 tests. With the manuals' text and the standards' PDFs in `std/` they pass; on a fresh clone 22 skip ([why](docs/TESTING.md#inputs-that-are-not-in-the-tree)). Run on macOS only so far (Apple clang, Python 3.14); not yet on Linux or Windows |
| Pair bench | 195 scenarios: 120 run on all three builds (the bus model's driver; the open S12 SCI driver on register-level models, with the S12G96 port's glue and with the XET256 port's), 67 only through variants of the layer, 6 as watchdog resets (macOS), 1 tick-phase sweep, 1 diagnostic printout; 524 variants of the layer. The bench shows 0 deviation from the standard ([CONFORMANCE](docs/CONFORMANCE.md#known-deviations)); 1 known non-conformance it cannot show is listed there too ([list](docs/CONFORMANCE.md#known-non-conformances)) |
| Requirements | 190 rows in `oracle/requirements.py` (151 shall, 2 may, 37 table facts), each with at least one test. They cover 150 of the 333 requirements the three standards number (J3068 122 of 204; J3068/1 15 of 50; J3068/2 13 of 79); the other 40 rows are tables and clauses without a number. Each row's evidence is in [CONFORMANCE](docs/CONFORMANCE.md) |
| Firmware builds | CodeWarrior for S12(X) 5.2, the vendor's HC12/HCS12X compiler and linker. XET256: both roles on 2026-12-19, on 2026-12-22 with the fixes the first bench run found, on 2026-12-23, and on 2026-12-24 with the firmware sources of commit `249caa2`, each time with `--bench`: 0 errors, build gate and loader-image check passed. S12G96: both roles on 2026-11-25, on 2026-12-23, and on 2026-12-24 with the firmware sources of commit `249caa2`: 0 errors, no initialised data, build gate passed |
<!-- END GENERATED status -->

The first reference implementation has the longer record on hardware. Version 2 has run on one bench so far; it is for porting, review and further bench work.

## Known limitations

<!-- BEGIN GENERATED limitations (tools/gen_docs.py): do not edit by hand -->
* One channel only (`CH_A_ONLY`): channel B's code compiles, but the generated LIN configuration's second interface is inert, so channel B cannot run LIN-CP ([CONFIGURATION](docs/CONFIGURATION.md)).
* J3068/2: no power control, no grid codes, no SunSpec tunnel. The EV offers no power-control mode, and Protocol Version 252 is off by default ([CONFIGURATION](docs/CONFIGURATION.md#protocol-versions)).
* The LIN transceiver is not switched to its own sleep mode during LIN sleep ([ARCHITECTURE](docs/ARCHITECTURE.md#lin-sleep-and-wake-up)).
* **PWM charging is not ready for use.** It is a build option, off by default, and does not build without a second switch that says the firmware is for a test bench (`PWM_CHARGE_ENABLE`, `PWM_FOR_BENCH_TESTS_ONLY`). It has never run on a board, its pilot has not been measured against SAE J1772, and on the host bench, with 30 µs of jitter on the pilot, the EV's limit was up to 2 A above the offer, for up to 9 s in all in 210 s ([CONFIGURATION](docs/CONFIGURATION.md)). Charging over LIN does not depend on it. An edge of the pilot that comes during the EV's own 1 ms tick cannot be timed. On a pilot without noise the EV takes less than the offer for as long as that lasts, not more, and not less than 6 A; at a plug-in with an offer of 6 A it may start only when the edge has moved on. If a station goes from an offer straight to 5 % (digital communication) in that time, without a pause of the PWM, the EV takes up to 10 A for 3 s and then 6 A, not 0 A, until the edge has moved on. With many missed edges at an offer of 75 A and more, or with 30 µs of jitter at 6 A, its limit can go to 0 A ([TIMING](docs/TIMING.md#edges-that-wait)).
* An EV controller that has not been configured (it sends 0 for all its limits) is recognised, but charges only at an SE built with `PWM_CHARGE_ENABLE`, and not if it lists version 3 without version 0.
* The EV measures no load current itself: the product tells it (`lincp_ev_present_current_set()`), or an ordinary stop waits its full 5 s.
* The J1939 (CAN) interface to the vehicle is unfinished and off by default: it claims an address, sends the inlet's messages and asks for the VIN, on a software bus only. No firmware runs it yet, it uses no other message of the vehicle, and no port has a CAN driver. Two such units on one bus keep each other and the bus awake ([ARCHITECTURE](docs/ARCHITECTURE.md#the-vehicles-can-bus-j1939)).
* No temperature input, no inlet lock and no stop button in the default EV (both are build options, tested on the pair bench only), no cable assembly as a LIN node.
* The S12G96 port has never run on a board; the XET256 port has run on one bench pair, with proximity checking off.
* The 1 ms tick is longer than its budget of 400 µs in some cases, counted in the machine code: at a restart (S12G96 up to 1.0 ms, XET256 up to 0.5 ms), on the S12G96 also before Operation (up to 0.67 ms), and on the S12G96 in the longest passes of Operation (0.46 ms). Measured on the XET256 with commit `249caa2`, ticks were up to 28 % longer than counted, and the EV lost a byte in 27 of 339 wake-ups, most likely while it chose the version, without a delay of the charging. The tick is shorter now, but a byte on the LIN bus can still be lost ([TIMING](docs/TIMING.md#the-interrupt-budget)).
* Host tests have run on macOS only.
* The product's own application drives the layer through the console's commands or the few calls in `lincp/include/lincp.h`, and an EV's through `lincp/include/lincp_vehicle.h` as well ([HAL](docs/HAL.md#what-the-evs-product-gives-and-asks-lincp_vehicleh)); there is no fuller product interface yet.
<!-- END GENERATED limitations -->

## Five minutes on the host

You need Python 3 (tested with 3.14), a C compiler that calls itself `cc` (clang or gcc), `patch` and `git`.

```sh
python3 -I tools/open_stack.py fetch          # the open LIN stack at the pinned commit, into open-lincp-stack/ (checked against its own checksums)
python3 -I tools/build_pair.py                # the pair bench: host/build/pair/pair_bench
host/build/pair/pair_bench session            # one charging session, SE and EV; ends with "pair session: N checks, 0 failures"
PAIR_VERBOSE=1 host/build/pair/pair_bench session   # the same, with what each node did and printed
python3 -I -m unittest discover -s tests      # everything (about fifteen minutes)
```

## Where to read next

| You want to | Read |
|---|---|
| understand how the pieces fit | [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) |
| bring the firmware up on another microcontroller | [docs/PORTING.md](docs/PORTING.md), then [docs/HAL.md](docs/HAL.md) |
| build the S12G96 firmware | [docs/BUILDING.md](docs/BUILDING.md) and [ports/s12g96/README.md](ports/s12g96/README.md) |
| build the XET256 firmware, or see a port for a part started by a loader | [ports/s12xet256/README.md](ports/s12xet256/README.md) |
| run and read the tests | [docs/TESTING.md](docs/TESTING.md) |
| see what is checked against which clause | [docs/CONFORMANCE.md](docs/CONFORMANCE.md) |
| know the timers and the interrupt budget | [docs/TIMING.md](docs/TIMING.md) |
| change the build options (role, single phase, versions) | [docs/CONFIGURATION.md](docs/CONFIGURATION.md) |
| drive a node from its serial console | [docs/CONSOLE.md](docs/CONSOLE.md) |
| know what changed from the first reference implementation | [docs/CHANGES-FROM-V1.md](docs/CHANGES-FROM-V1.md) |
| look up a term | [docs/GLOSSARY.md](docs/GLOSSARY.md) |
| contribute | [CONTRIBUTING.md](CONTRIBUTING.md) |

## The tree

```
lincp/             the J3068 application (both roles), and the seam a port implements (lincp/include/hal.h, lincp.h)
j1939/             the EV's J1939 interface to the vehicle, unfinished: address claim, messages sent, VIN (off by default)
ports/s12g96/      the MC9S12G96 port: start-up, HAL, interrupt routines, glue to the open S12 SCI driver, device data, linker inputs
ports/s12xet256/   the MC9S12XET256 port: the same parts, plus the resident loader's placement rules and image form
ports/host/        the host stub of the seam, for the tests
lin/               the LIN description files (lin/ldf/) and the configuration of each role for the generator (lin/ref-se.toml, lin/ref-ev.toml)
oracle/            the standard's frames, signal layouts and requirements, typed from the standards, with clause numbers
tests/             unit and structure tests, the host seam test, the pair bench (tests/pair/), CAN buses in software (tests/j1939/)
tools/             the build, generation, documentation and publishing tools
docs/              this documentation
Hardware/          the reference board's design, carried from main: the original Pulsonix files, the schematic as PDF, the variants' parts
                   lists, and a KiCad 10 port (Hardware/KiCad/README.md). Its microcontroller is the MC9S12G96 that ports/s12g96/ is for
```

What the tools fetch or generate (`open-lincp-stack/`, `host/`, `lin/out/`, `std/`) is listed in `.gitignore` and is never part of the tree.

## The standards

The SAE standards are not distributed here. Requirements are summarised and cited by clause number (`J3068 9.7.5.1`, `J3068/1 7.2.3.2`,
`J3068/2 6.1.7`). Some rows and descriptions follow the standard's wording; the clause itself is what counts, not the summary.
The editions used: SAE J3068 (September 2024), J3068/1 (December 2023), J3068/2 (January 2024),
and the LIN specification 2.2A. A few tests compare the oracle with the standards' own PDFs; they run only where you point them at your copies
([docs/TESTING.md](docs/TESTING.md)).

## Licence

BSD 3-Clause ([LICENSE](LICENSE)). The open LIN stack and the LIN core it carries have their own BSD-3-Clause notices, which travel with every copy;
[THIRD-PARTY.md](THIRD-PARTY.md) lists every third-party component and what is deliberately not here. To cite this work, see [CITATION.cff](CITATION.cff).
