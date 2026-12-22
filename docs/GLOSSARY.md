<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware -->

# Glossary

| Term | Meaning here |
|---|---|
| **SE** | supply equipment: the charging station. In LIN-CP it is the LIN commander |
| **EV** | electric vehicle. In LIN-CP it is a LIN responder |
| **CP**, control pilot | the signal line between SE and EV. Its levels (12, 9, 6, 3, 0 V positive level; -12 V) say whether a vehicle is connected and ready; in LIN-CP it also carries LIN |
| **CP level** | the positive level of the pilot as the SE sees it: 12 (nothing connected), 9 (connected, S2 open), 6 (S2 closed), 3, 0 (fault or no power) |
| **PWM-CP** | the pilot as a 1 kHz PWM whose duty signals the current offered (the J1772 method); Protocol Version 0 here |
| **LIN-CP** | J3068's use of LIN on the control pilot |
| **S2** | the EV's switch that moves the pilot from level 9 to level 6: the EV asks for, or accepts, AC voltage |
| **S3** | the latch switch of a J1772 connector, pressed when the user lifts the latch |
| **contactor** | the SE's switch of the AC supply |
| **proximity**, prox | the circuit through which the EV detects a connector and its current coding |
| **current coding** | the resistor in a connector or cable that states its current rating (J3068 Table 10; Table B1 for plugs) |
| **connection type** | SeConnectionType and EvConnectionType: which connector and inlet each side has (J3068 8.3.2, 8.3.22). Together they decide whether a coding may be exceeded |
| **Protocol Version** | 0 (PWM-CP), 2 (J3068), 3 (J3068/1), 252 (J3068/2). Chosen by the EV from the SE's list in schedule Ver |
| **schedule** | a LIN schedule table the SE runs: Ver (version selection), Init (Initialization), Op (Operation; Op with the J3068/1 frames for version 3; Op252 for version 252) |
| **Ver, Init, Op** | the three phases of a session; each side's status for each is a signal (SeStatusVer, EvStatusInit, ...) with the values Incomplete, Complete, Error, Not Available (Op: Deny_V, Permit_V) |
| **Permit_V, Deny_V** | the two values of SeStatusOp and EvStatusOp: whether each side permits AC voltage |
| **Not Available** | the value of a signal that has no value to give (all ones in its width) |
| **start values** | the values each signal has when a control sequence begins (J3068 9.4.1) |
| **Trampdown** | the SE's ramp-down before it interrupts the supply in an ordinary stop: SeAvailableCurrentX = 0 for 6 s first |
| **TnoLIN** | the time without LIN (headers for the EV, responses for the SE) after which a node acts: 2 s |
| **Tglitch** | how long a CP level change is ignored as a glitch: up to 1 s |
| **information code** | an entry of SeInfoList or EvInfoList (J3068 Table 15, Table 16): a reason or an event, such as 0x15, the SE's restart after an MCU reset |
| **control page, ID page, CRC page** | the pages of J3068/1's multiplexed exchange: the control page carries the stage and the page count, the ID pages the identification, the CRC page a check of them |
| **J3072 pages** | the certification (EvJ3072, SeJ3072) and SunSpec data pages of J3068/2 |
| **commander, responder** | LIN's master and slave nodes |
| **header, response** | a LIN frame's two parts: the commander's break, sync and protected identifier; then the publisher's data and checksum |
| **PID** | protected identifier: the frame identifier with two parity bits |
| **LDF** | LIN description file: the frames, signals, nodes and schedules (`lin/ldf/`) |
| **lingen** | the open LIN stack's configuration generator: LDF and a role's TOML in, the core's configuration out |
| **open LIN stack** | [udv2g/open-lincp-stack](https://github.com/udv2g/open-lincp-stack): the patched open LIN core, drivers, `lingen` and test models |
| **seam** | the boundary between `lincp/` and a port: `hal.h` one way, `lincp.h` the other |
| **port** | the code for one microcontroller and board (`ports/<mcu>/`) |
| **one interrupt level** | the rule that every context calling into `lincp/` or the LIN driver runs at one priority, so none preempts another |
| **tick** | the 1 ms periodic interrupt that calls `lincp_tick()`; also the LIN driver's own 500 µs tick |
| **pair bench** | the host program in which an SE and an EV run against each other (`tests/pair/`) |
| **oracle** | the standard's tables and requirements typed in `oracle/`, against which the tests judge the code |
| **known deviation** | a check the bench shows failing, listed with its reason; the tests require it to keep failing until fixed |
| **variant**, mutant | the application built with one line changed, to show that a test catches a defect or that a peer behaving as the standard allows still works |
| **copy-down** | the start-up step that copies initial values of variables from ROM to RAM; the S12G96 port has none |
| **COP** | the S12's watchdog (computer operating properly) |
| **banked, unpaged** | on the S12G96, flash reached through the page window at 0x8000 (code only) or directly (constants, interrupt routines) |
| **build gate** | `tools/s12g96_build.py gate` (and `tools/s12xet256_build.py gate`): the checks a firmware image must pass |
| **resident loader** | on the XET256 board, the serial loader at the top of the flash: it owns the reset vectors, takes images in one S-record form and starts the application by a jump |
| **IVBR** | the S12X's interrupt vector base register: the XET256 port's vectors are at 0x7F10-0x7FFF (IVBR 0x7F); the three reset vectors never move |
| **marker word** | 0xABCD at 0xE7DE: the word the XET256 board's loader reads before it starts the application |
