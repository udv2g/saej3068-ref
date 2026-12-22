<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware -->

# SAE J3068 LIN-CP reference implementation, version 2

Firmware for both ends of an SAE J3068 AC charging connection: the **supply equipment (SE)**, which is the LIN commander, and the **electric vehicle
(EV)**, which is a responder. It covers SAE J3068 (control pilot, LIN-CP, Protocol Version 2), J3068/1 (identification and data pages, version 3) and
J3068/2 (the J3072 certification pages and power control, version 252).

Version 2 takes the application of the first reference implementation ([udv2g/saej3068-ref](https://github.com/udv2g/saej3068-ref), commit `83b9ff0`)
and makes it portable:

* **`lincp/`**: the J3068 application, the same source for both roles, written against a small hardware seam (`lincp/include/hal.h`, 22 functions).
* **`ports/`**: one directory per microcontroller. `ports/s12g96/` is the NXP MC9S12G96 of the reference board; `ports/s12xet256/` is an NXP MC9S12XET256 board started by a resident serial loader; `ports/host/` is a stub for the host tests.
* **The open LIN stack** ([udv2g/open-lincp-stack](https://github.com/udv2g/open-lincp-stack), BSD-3-Clause): the LIN core, the S12 SCI driver and the
  LIN configuration generator. It is not copied into this tree: a tool fetches the one commit this tree is pinned to and checks it.
* **Tests that judge the firmware against the standard**: the standard's frame tables, signal layouts and requirements are typed in `oracle/`, and a
  *pair bench* runs an SE and an EV against each other on a modelled LIN bus and pilot line: 64 scenarios, most of them on two different LIN drivers.

## Status

| | |
|---|---|
| Host tests | 361, all passing (macOS, Apple clang, Python 3.14; not yet run on Linux or Windows) |
| Pair bench | 64 scenarios: 55 run on both LIN drivers (the bus model's, and the real S12 SCI driver over register-level models), 5 through variants of the layer, 3 as watchdog resets, 1 is a diagnostic printout; 1 known deviation from the standard, listed with its reason |
| Requirements | 142 requirements paraphrased in `oracle/requirements.py`, every one with at least one test ([docs/CONFORMANCE.md](docs/CONFORMANCE.md)) |
| S12G96 firmware | compiled and linked for both roles with the HC12 vendor compiler on 2026-11-25 (0 errors, no initialised data, build gate passed). The application has changed since then (the fixes of December 2026) and has not been through that compiler again |
| XET256 firmware | the second port (`ports/s12xet256/`), written 2026-12-19: host-tested only (its HAL on a register file, its LIN glue through the whole pair bench on the part's model, its device data and pins against the manual). Compiled and linked for both roles with the vendor compiler on 2026-12-19, and again on 2026-12-22 with the fixes the first bench run found (0 errors, build gate and loader-image check passed). Run on a bench on 2026-12-22 (next row) |
| On hardware | **XET256: run on a bench pair, 2026-12-22.** The EV role, against another implementation's SE, reached the Op phase at protocol version 252 and ran 10 minutes with no LIN error. An SE and an EV of version 2 together completed the identification and certification pages, commanded the contactor closed, and ran a 2-hour soak with no reset, timeout, restart or LIN error. The S12G96 port has not run on a board. The interrupt latency and the stack depth are still to be measured |

The first reference implementation has the longer record on hardware. Version 2 has run on one bench so far; it is for porting, review and further bench work.

## Five minutes on the host

You need Python 3 (tested with 3.14), a C compiler that calls itself `cc` (clang or gcc), `patch` and `git`.

```sh
python3 -I tools/open_stack.py fetch          # the open LIN stack at the pinned commit, into open-lincp-stack/ (checked against its own checksums)
python3 -I tools/build_pair.py                # the pair bench: host/build/pair/pair_bench
host/build/pair/pair_bench session            # one charging session, SE and EV; ends with "pair session: N checks, 0 failures"
PAIR_VERBOSE=1 host/build/pair/pair_bench session   # the same, with what each node did and printed
python3 -I -m unittest discover -s tests      # everything (about ten minutes)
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
ports/s12g96/      the MC9S12G96 port: start-up, HAL, interrupt routines, glue to the open S12 SCI driver, device data, linker inputs
ports/s12xet256/   the MC9S12XET256 port: the same parts, plus the resident loader's placement rules and image form
ports/host/        the host stub of the seam, for the tests
lin/               the LIN description files (lin/ldf/) and the configuration of each role for the generator (lin/ref-se.toml, lin/ref-ev.toml)
oracle/            the standard's frames, signal layouts and requirements, typed from the standards (paraphrased, clause numbers only)
tests/             unit and structure tests, the host seam test, the pair bench (tests/pair/)
tools/             the build, generation, documentation and publishing tools
docs/              this documentation
```

What the tools fetch or generate (`open-lincp-stack/`, `host/`, `lin/out/`, `std/`) is listed in `.gitignore` and is never part of the tree.

## The standards

The SAE standards are not distributed here and their text is not quoted. Requirements are paraphrased and cited by clause number
(`J3068 9.7.5.1`, `J3068/1 7.2.3.2`, `J3068/2 6.1.7`). The editions used: SAE J3068 (September 2024), J3068/1 (December 2023), J3068/2 (January 2024),
and the LIN specification 2.2A. A few tests compare the oracle with the standards' own PDFs; they run only where you point them at your copies
([docs/TESTING.md](docs/TESTING.md)).

## Licence

BSD 3-Clause ([LICENSE](LICENSE)). The open LIN stack and the LIN core it carries have their own BSD-3-Clause notices, which travel with every copy;
[THIRD-PARTY.md](THIRD-PARTY.md) lists every third-party component and what is deliberately not here. To cite this work, see [CITATION.cff](CITATION.cff).
