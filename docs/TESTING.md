<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware -->

# Testing

Every test runs on the host. Together they check four things.

1. The **LIN configuration** is the standard's: identifiers, publishers, signal positions, schedules.
2. The **application** behaves as the standard requires: the pair bench, an SE and an EV against each other.
3. The **ports** (S12G96, XET256) write the registers the manual says, and their builds meet their rules.
4. The **tree** keeps its rules: provenance, the seam, the documentation.

What no host test can show, and what a bench has shown so far, is at the end.

## Running

```sh
python3 -I tools/open_stack.py fetch                         # once: the open LIN stack at the pinned commit
python3 -I -m unittest discover -s tests                     # everything (the count is below), about fifteen minutes
python3 -I -m unittest discover -s tests -p "test_pair_bench.py"    # only the pair bench
python3 -I -m unittest discover -s tests -p "test_frame_ids.py" -k Generated   # one class
python3 -I tools/req_coverage.py                             # which requirement has which test
```

Run from the root of the tree. `-I` keeps the interpreter from loading modules from the working directory. Each test builds what it needs (the
patched core, the host seam test, the pair bench) under `host/`, which can be deleted at any time.

### Inputs that are not in the tree

Some tests compare with documents that cannot be distributed. Without them those tests **skip** and say why; nothing else depends on them.

| Input | Used by | How to provide it |
|---|---|---|
| the open LIN stack | nearly everything | `python3 -I tools/open_stack.py fetch` (or `fetch --from DIR` with a local clone) |
| the MC9S12G reference manual, as text | `test_s12g96_bits.py`, `test_s12g96_data.py` | `pdftotext -layout MC9S12GRMV1.pdf std/MC9S12GRMV1.txt`, or the environment variable `S12G_MANUAL_TXT` |
| the MC9S12XE reference manual (Rev. 1.25), as text | `test_s12xet256_data.py` (the checks against the manual; the checks of the committed data run without it) | `pdftotext -layout MC9S12XEP100RMV1.pdf std/MC9S12XEP100RMV1.txt` |
| the standards' PDFs | `test_oracle_vs_pdf.py` | `J3068_202409.pdf`, `J3068_1_202312.pdf`, `J3068_2_202401.pdf`, `lin_spec_2.2A.pdf` in `std/`, or in the directory `J3068_STANDARDS_DIR` names; needs `pdftotext` |

<!-- BEGIN GENERATED suite (tools/gen_docs.py): do not edit by hand -->
The suite has 1462 tests. A tree with only the open LIN stack runs them all and skips 22: 11 need the S12G manual's text in std/; 4 need the S12XE manual's text in std/; 2 need the standards' PDFs; 1 needs the standards' text in std/ (it checks the requirement counts of docs/status.json against tools/req_gaps.py); 4 repeat this project's record of each change made to the layer, which is kept with the project's working files. Measured on a clean clone on 2026-12-26.
<!-- END GENERATED suite -->

The last four take each change made to the layer since the first reference implementation out again and require its fault to return; the record
they read is kept with the project's working files and is not part of this tree, so on a clone they skip. The changes made since 2026-12-20 are
taken out again by public variants instead (`VARIANTS` in `tests/test_pair_bench.py`), which run everywhere.

## The test files

| File | What it checks | Needs | Skips when |
|---|---|---|---|
| `test_frame_ids.py` | the generated configuration's frame identifiers and publishers against `oracle/j3068_frames.py`; that a description file with EvID and SeID swapped is caught three ways (the generator's output, the compile-time guard in `lincp_frame_ids.h`, the compiled table) | the stack, a C compiler | no C compiler (the oracle's self-check always runs) |
| `test_frame_layouts.py` | every signal of `oracle/j3068_layouts.py` at the same byte, bit and width in each role's generated configuration; that a moved signal is caught | the stack | never (it fails if the generator cannot run) |
| `test_init_compat_oracle.py` | the Initialization compatibility oracle (`oracle/init_compat.py`) on the corners of J3068 9.6.2.3 and 9.6.3.1 | Python | never |
| `test_seam_c.py` | the C-level checks of `tests/host/test_seam.c`, both roles: `lincp/` on the host port, called directly | the stack, a C compiler | no stack |
| `test_seam_structure.py` | that `lincp/` reaches the machine only through `hal.h`: its includes, no register names in its code, every undefined symbol of its objects a seam, stack or C library symbol, no unused seam function, `hal.h` exactly the two halves; that `lincp/` uses nothing of `hal_can.h`, and `j1939/` nothing else of the machine and no function of `lincp/` | the stack, a C compiler, `nm` | never |
| `test_init_values.py` | that `lincp_data_init()` gives every object the bytes in `tests/data/initial_values_*.json` (the reference's initialisers, but for the version list and the certification buffers, which changed on 2026-12-23); the identity strings' layout, padding and cutting; the certification times' bytes; `tools/lin_cfg_split_init.py` | a C compiler, the patched core | no C compiler |
| `test_paged_crc.py` | the CRC routine of the paged exchanges (`lincp/src/paged_crc.c`), compiled alone: the worked example of J3068/1 7.3.1.2, and cycles of 1 to 250 random pages against Python's `zlib.crc32` | a C compiler | no C compiler |
| `test_j1939_codec.py` | the conversions of `j1939/j1939_codec.c` against typed values and against the rules written again in Python, over every 8-bit and 16-bit input; the same source evaluated by the compiler for a target with a 16-bit int | a C compiler | no C compiler; the 16-bit check: no clang with such a target |
| `test_j1939_net.py` | `j1939/j1939_net.c` on CAN buses in software (below): address claim, requests, when sending starts and stops, bus faults, long messages, the filters, 11-bit frames, a second controller beside it; each scenario also with the millisecond counter wrapping at seven moments | a C compiler | no C compiler |
| `test_j1939_app.py` | the whole of `j1939/` on the same buses: the content, rate and order of the messages sent, stale limits, two inlets, the VIN in one frame and in packets with every fault, and beside units that answer without one; random runs of four units with lost, late and repeated frames, bus-offs, full buffers and sleeping units, in which the rules are checked every millisecond | a C compiler | no C compiler |
| `test_j1939_rx.py` | `j1939/j1939_rx.c` by itself: every field from its bytes, numbers that are none, how long a value lives, one sender at a time, the charger's current, the vehicle's consent and wish; in four builds and with the millisecond counter wrapping, and seventeen planted faults that must be seen | a C compiler | no C compiler |
| `test_j1939_build.py` | the J1939 options: no warning, and an error for an SE build, a missing manufacturer code or a wrong value; that without `J1939_ENABLE` every `lincp/` object is the same byte for byte as without the option's code | a C compiler; the stack for the last | no C compiler, no stack |
| `test_two_channels.py` | the information-code and version-list handlers on channel B as well as A (`tests/host/test_two_channels.c`): each channel keeps its own received lists, a page past the buffer is not stored, the node's own list goes out as it was set and cleared (random calls); and that the defects found on 2026-12-23 and 25, put back, are seen | the stack, a C compiler, `patch` | any of those missing |
| `test_init_data_audit.py` | that no writable object of either role, the core included, has a non-zero initialiser (the S12G96 start-up has no copy-down) | the stack, a C compiler, `nm`, `patch` | any of those missing |
| `test_lin_driver_glue.py` | the board's glue to the open S12 SCI port, both roles, one and two channels: it compiles with warnings as errors, provides every driver function the core calls, its vector list, the timer-channel guard, the counter mapping; that no file of the port is edited | the stack, a C compiler, `patch` | any of those missing |
| `test_hal_s12g96.py` | the S12G96 HAL run on the host against a register file, both roles (clock, tick, PWM, ADC, edge capture, lock bridge, trap, reset cause); by structure, that write-1-to-clear flags are never read-modify-written, no routine unmasks, the trap touches only registers, the vector wrappers and table are complete | a C compiler | no C compiler (the structure checks always run) |
| `test_s12g96_bits.py` | the generated bit and field masks against the typed table and the manual's register summaries; that a mis-typed bit is reported | the manual as text | no manual text |
| `test_s12g96_data.py` | the generated device data, register header, memory map, linker segments and vectors against the manual, and against the open stack's own S12G96 part header written separately | the manual as text, the stack | no manual text |
| `test_s12g96_build.py` | the build gate on logs and maps of real vendor-compiler builds kept as fixtures (sizes, budget, vectors, initialised data, diagnostics, the trapped image) and on deliberate violations; `prepare`'s manifest (every source, the include order, the defines, the parameter file) | the stack and `patch` for `prepare` | the gate checks always run |
| `test_hal_s12xet256.py` | the XET256 HAL on a register file that starts full of an earlier program's leftovers, ten builds (both roles and each board option); the start guard; the analog scale's constants against the board's dividers; by structure: flags, no unmasking in an interrupt, the trap, data before direction on the rails, no port T output, the RAM clear around the start guard and the loader's handshake bytes, every word of the vector table | a C compiler | no C compiler (the structure checks always run) |
| `test_s12xet256_data.py` | the XET256 device data, registers, bits and linker segments against the manual; that the register check refuses a wrong offset; the board's pin numbers and functions against the pin-out table; the placement against the loader's rules; agreement with the open stack's own part header | the manual as text | no manual text (the checks of the committed data always run) |
| `test_s12xet256_build.py` | the loader image tool (address forms, 32-byte records, every refusal), the XET256 `prepare`, and its gate on a map written in the linker's format | the stack and `patch` for `prepare` | the image and gate checks always run |
| `test_xet256_lin_glue.py` | the XET256 board's glue to the open S12 SCI port with warnings as errors: SCI2 and the tick only, the configuration's numbers, the counters from SCI2 | the stack, a C compiler, `patch` | any of those missing |
| `test_cw_log.py` | the compiler-log checker (`tools/cw_check_log.py`) on the kept logs: no initialised data, no error, no unknown warning, no diagnostic from the port's own files | Python | never |
| `test_provenance.py` | the SPDX line on every source; no chip- or compiler-vendor copyright notice; none of the vendor files this tree must not contain, by name; `THIRD-PARTY.md` names each component | Python | never |
| `test_public_tree.py` | the tree's file rules (`tools/tree_files.py`): no home-directory path, no mixed line endings, `.gitignore` covers what the tools generate; every relative link and every tree path a document names exists | Python | never |
| `test_req_coverage.py` | that `tools/req_coverage.py` ends with 0: every requirement tag of a test names a row of `oracle/requirements.py`; that it fails on one that does not | Python | never |
| `test_docs.py` | the generated sections of the documentation are current (`tools/gen_docs.py --check`); every test file, every tool, every HAL function and every scenario is documented | Python | never |
| `test_oracle_vs_pdf.py` | the oracle's frame tables and the LIN protected-identifier table against the standards' own PDFs | the PDFs, `pdftotext` | no PDFs |
| `test_pair_bench.py` | the pair bench (below): on the bus model, on the real S12 SCI driver with the S12G96 port's glue, and again with the XET256 port's on the XET256's model | the stack, a C compiler | no C compiler or no stack |

`tests/host/test_seam.c` exercises the application through the host port with C-level checks (the scheduler's overflow, the tick-period warning,
the console's formats and overlong lines, the pilot and its edge measurement, the version page). `test_seam_c.py` builds and runs it in both roles;
by hand: `sh tools/build_host.sh se && host/build/se/test_seam`, and the same with `ev`. Each ends with `SE: N checks, 0 failures` (or `EV:`).
`tests/host/test_hal_s12g96.c` and `tests/host/test_hal_s12xet256.c` are the two HALs' host tests, run by `test_hal_s12g96.py` and
`test_hal_s12xet256.py`.

## The CAN buses in software

`tests/j1939/can_bus.c` is two separate CAN buses, each for up to eight controllers, in one process with one clock of its own. A unit has a controller on
each. The model's unit is the frame: arbitration by identifier, filters that compare as few bits as the hardware does,
acknowledgment by any other controller that is awake, back-to-back repetition of an unacknowledged frame, the collision of two frames with one identifier,
the transmit error counter with bus-off and recovery, three transmit buffers and a receive ring of eight. A test can lose, repeat, delay or destroy
frames, fill the transmit buffers, force bus-off, or let everybody sleep so that nobody acknowledges. Bit timing, stuff bits and the receive error counters are
not in it.

`tests/test_j1939_net.py` and `tests/test_j1939_app.py` compile `j1939/` several times, each copy with its functions renamed, so that several units share the
bus. The scenarios are in `tests/j1939/test_j1939_net.c` and `tests/j1939/test_j1939_app.c`, what they share in `tests/j1939/world.c`. To run one by hand, build
with `build()` of `tests/test_j1939_net.py`, then `test_j1939_app NAME [CLOCK]`, where `CLOCK` is the units' millisecond counter at the start and, for
`random_run`, also the seed. The status and the VIN sessions that `lincp/` gives through `lincp_vehicle.h` are simulated.

## The pair bench

The SE role and the EV role of `lincp/` run in one process, on the open LIN stack's virtual LIN bus, with a modelled pilot line (levels, PWM, S2,
the contactor, plug-in and removal), each node with its own 1 ms tick at its own phase, stepping in 10 µs. The checks compare what is on the wire
and what the nodes do with `oracle/`, which is typed from the standards independently of the description files.

```sh
python3 -I tools/build_pair.py                  # host/build/pair/pair_bench: the bus model's own driver functions
python3 -I tools/build_pair.py --driver real    # host/build/pair_real/pair_bench: the open S12 SCI port on register-level models, S12G96 glue
python3 -I tools/build_pair.py --driver real --port s12xet256   # host/build/pair_real_xet256/pair_bench: the same with the XET256 port's glue, on its model
python3 -I tools/build_pair.py --ram-sections --out host/build/pair_ram   # macOS only: each role's RAM in sections of its own, for the watchdog_reset_* scenarios
host/build/pair/pair_bench list
host/build/pair/pair_bench se_ramp_down
PAIR_VERBOSE=1 host/build/pair/pair_bench se_ramp_down          # what each node did, when, and its console
PAIR_FRAMES_FROM_MS=9000 host/build/pair/pair_bench se_ramp_down   # every frame on the wire from 9 s on, with its bytes
```

A run ends with `pair NAME: N checks, F failures` and exit status 0 only if F is 0. Lines starting `FAIL` are failed checks; `INFO` lines are
measurements.

**How `test_pair_bench.py` judges a scenario.** Every scenario must pass in full, except the checks listed in `KNOWN_DEVIATIONS`: those must
fail, and the test fails when one of them stops failing, so a fixed defect has to leave the list ([CONFORMANCE.md](CONFORMANCE.md#known-deviations)).
On top of the scenarios it runs:

* the scenarios of its main list (`SCENARIOS`, some with several arguments) on all three builds: the bus model's driver, and the real driver
  with the S12G96 port's glue and with the XET256 port's;
* the TnoLIN scenarios swept over eight points of the Op schedule's cycle, and a full session at seven pairs of tick phases;
* the interrupt budget: the session must survive a 440 µs pass of the application's tick and must not survive 600 µs ([TIMING.md](TIMING.md#the-interrupt-budget));
* **variants**: the layer built with one line changed, either a defect the bench must catch (a mutant) or a peer that does something the
  standard has a rule for, with the scenario meant to see it;
* an Initialization matrix of SE and EV ratings against the compatibility oracle;
* watchdog resets of one node while the other runs (macOS only: the build keeps each role's RAM in sections of its own so one can be cleared).

**Protocol versions.** `tools/build_pair.py` builds both roles with `SUPPORT_PVERSION_252`, so the scenarios run at 252 unless a variant changes the list;
the layer's own default (3 and 2) is the variant `default_versions`.

**How it is built.** Both roles are the same sources, so their global names clash. `tools/build_pair.py` compiles each source to assembly,
prefixes every global name a role defines (`se_`, `ev_`) and assembles the result; a C-level rename does not work because the layer builds the
LIN signal accessors by token pasting. Libc, the sanitizers and the bus model stay shared. The default build runs under the address and
undefined-behaviour sanitizers.

**What it does not show.** No HAL of a port, pin, cycle count or stack depth is in it (each port's glue to the LIN driver is, on the part's model). The pilot levels are exact, one cable rating is used, there is
no lock, no second channel (`test_two_channels.py` covers two handlers on channel B) and no load-current measurement.

### The scenarios

<!-- BEGIN GENERATED scenarios (tools/gen_docs.py): do not edit by hand -->
195 scenarios. 120 all three builds, 67 layer variants, 6 watchdog resets (macOS), 1 no test, 1 tick-phase sweep. Run one with `host/build/pair/pair_bench NAME [numbers]` (`host/build/pair_real/pair_bench` or `host/build/pair_real_xet256/pair_bench` for the real driver). Exceptions: a scenario run by "layer variants" is written for the variant build `tests/test_pair_bench.py` makes for it, and on the plain layer it is not meaningful (two of them fail there by design); a "watchdog resets" scenario needs a build made with `tools/build_pair.py --ram-sections` (macOS); `tick_phases` takes the EV's and the SE's tick phase in µs. Requirements are the scenario's `REQ:` line in `tests/pair/pair_main.c`; a scenario without one describes what the layer does. "Run by" is how `tests/test_pair_bench.py` runs it: on all three builds (the bus model; the real S12 SCI port with the S12G96 port's glue; the same with the XET256 port's glue on the XET256's model), through layer variants (the layer or a peer built with one change), in the watchdog-reset class, in the tick-phase sweep, or not at all (a diagnostic printout).

| Scenario | What it sets up and checks | Requirements it shows | Run by |
|---|---|---|---|
| `session` | Plugs in at 200 ms and runs a normal session to charging, then checks the EV presents state C and both nodes report version negotiation, identification and certification exchanges complete. | none | all three builds |
| `se_starts_ver_in_time` | Checks the SE sends its first header (SeVersionList, id 0) no earlier than plug-in and within TSEstart (500 ms), with SeStatusVer, SeStatusInit and SeStatusOp at 0 and SeSelectedVersion at FF. | J3068 9.4.1.2 | all three builds |
| `ev_ready_in_time` | Checks every EV-published frame is answered more than 1 s (TEVstart) after the start, the first EvVersionList response comes within TEVstart, and its statuses, EvResponseError and EvSelectedVersion hold start values. | J3068 9.4.1.3 | all three builds |
| `wire_is_valid` | Runs to charging and checks every frame the family defines for an SE-EV session appears with a response, and that no frame appears that no node of the session publishes. | J3068 8.4.1.1, J3068 8.2, LIN 2.2A 2.3.1.3, J3068 8.4.1, J3068/1 5.2, J3068/2 6.2 | all three builds |
| `publishers` | Checks each node answers every header of the frames it publishes in Op, then mutes the EV and confirms only SE-published frames still get responses, matching the standard's publisher table. | J3068 8.1, J3068 8.4.1, J3068 8.4.1.3 | all three builds |
| `ev_never_sends_headers` | Mutes the SE after charging starts and checks that no header appears on the bus, since the EV, as responder, must never send one. | J3068 8.1 | all three builds |
| `status_signals` | Watches SeStatus and EvStatus through a session, checking no Not Available status, reserved bits all 1, no Permit_V before Ver and Init are Complete, no Complete regression, and final Complete/Complete/Permit_V on both sides. | J3068 8.3.31.2, J3068 8.3.17.2, J3068 8.3.30.1, J3068 8.3.31.1, J3068 8.3.32.1, J3068 8.3.16.1, J3068 8.3.17.1, J3068 8.3.18.1, J3068 9.5.2.4, J3068 9.6.2.6, J3068 9.5.3.3, J3068 9.6.3.2, J3068 9.7.2.2, J3068 9.7.2.3 | all three builds |
| `schedule_frames` | Checks the SE's schedule follows its status (Ver, then Init, then Op), that every frame each schedule table requires appears, and that only the four Ver-table frames come during Ver. | J3068 9.5.1.3, J3068 9.6.1.3, J3068 9.7.1.3, J3068 8.5.1.1, J3068 9.5.1.1, J3068 9.5.1.2, J3068 9.6.1.1, J3068 9.6.1.2, J3068 9.7.1.1, J3068 9.7.1.2 | all three builds |
| `ev_no_headers_s2_closed` | Charges, then silences the SE's headers at a chosen point in the Op cycle and checks the EV opens S2 more than TnoLIN (2 s) and at most TEVopen (3 s) after the last header. | J3068 10.7.1.1 | all three builds |
| `se_no_responses_contactor_closed` | Charges, then mutes the EV at a chosen point in the Op cycle and checks the SE opens the contactor more than TnoLIN (2 s) and at most TSEopen (3 s) after the last response. | J3068 10.7.2.1 | all three builds |
| `se_no_responses_contactor_open` | Lets the EV answer through version selection, silences it in Initialization (contactor open) for 5 s, and checks the SE restarts 2.0 to 2.5 s after the EV's last response, the contactor never closes, and the session reaches charging once the EV answers again. | J3068 10.7.2.2 | all three builds |
| `se_silent_ev_from_plug_in` | Keeps the EV silent from plug-in for 10 s and checks SeStatusVer = Error goes out when Tver runs out (4.9 to 5.2 s after the first header), with no restart before it and the contactor never closed, then that the SE restarts 2 s after its Error and that the pair reaches charging once the EV answers. | J3068 10.3.2.1 | all three builds |
| `ev_no_headers_s2_open` | Starts with the SE sending no headers and checks the EV does not close S2, then lets the SE resume and checks charging starts within 8 s. | J3068 10.7.1.2 | all three builds |
| `cp_level_12_while_charging` | Charges, then makes the pilot read +12 V and checks the contactor opens within TSE_12 (100 ms) and SeStatusOp goes to Deny_V (0). | J3068 10.8.4.1 | all three builds |
| `cp_level_0_while_charging` | Charges, then shorts the pilot to 0 V and checks the contactor opens within Trampdown plus TSEopen (9 s), SeStatusOp = Deny_V appears on the wire, schedule Ver does not start while the pilot is at 0 V, starts with start values within 0.5 s of its return, and the pair charges again. | J3068 10.8.3.1 | all three builds |
| `identity_arrives` | Gives each node identity strings (VIN, name, manufacturer, firmware, serial) and checks each string reaches the other node in full, with both sides reporting ID COMPLETE. | none | all three builds |
| `checksum_faults` | Corrupts the checksum of 20 EvStatus responses on the wire and checks the SE keeps the contactor closed and the EV stays in state C. | none | all three builds |
| `ver_outcome` | Runs the version selection with the SE and/or EV forced to fail (by argument) and checks SeStatusVer or EvStatusVer = Error appears within Tver (5 s), stays Error, and Complete is not written after a failure. | J3068 10.3.1.1, J3068 10.3.2.1 | all three builds |
| `init_outcome` | Runs initialisation with the SE and/or EV forced to fail (by argument) and checks SeStatusInit or EvStatusInit = Error appears within Tinit (5 s) of the start of Init, with no Complete written after a failure. | J3068 10.4.1.1, J3068 10.4.2.1, J3068 9.6.2.3, J3068 9.6.3.1 | all three builds |
| `se_restarts_on_ev_not_available` | Charges, sets EvSelectedVersion to Not Available (FF) in the EV, and checks the SE restarts the Ver schedule with SeStatusVer, SeStatusInit, SeStatusOp at 0 and SeSelectedVersion at FF. | J3068 10.2.1.3 | all three builds |
| `se_init_restart_storm` | Sends the SE back from Init to Ver about every 200 ms for 8 s (the EV's EvSelectedVersion set to Not Available each time the SE reaches Init) and checks SeStatusInit = Error never goes out, so no Tinit of an earlier control sequence runs out in a later one, then that the pair reaches charging. | J3068 9.4.1.2, J3068 10.4.2.1 | all three builds |
| `ev_restarts_on_se_not_available` | Charges, sets SeSelectedVersion to Not Available (FF) in the SE, and checks the EV resets its three status signals to start values; whether S2 opens is only reported. | J3068 10.2.2.3 | all three builds |
| `schedule_repetition` | Checks the Ver and Op schedule periods are not whole multiples of the mains period, and that SeStatus, EvStatus (at least 9 per second) and EvModeCtrl, SeModeCtrl, SeTargets1 (at least 4) repeat often enough. | J3068 8.5.1.2, J3068 8.5.1.3, J3068/2 6.3.1.1 | all three builds |
| `sleep_ev_wakes` | The vehicle stops wanting to charge: the EV opens S2, waits its delay, writes EvAwake = 0, the SE sends one go-to-sleep command and no header after it. Then the vehicle wants to charge again: wake-up signal, schedule Ver 0.1 to 0.6 s later, charging. Twice. | J3068 10.1.1.1, J3068 10.1.1.2, J3068 10.1.1.3, J3068 10.1.2.1, J3068 10.1.2.2 | all three builds |
| `sleep_se_own_reason` | The SE has a fault, or nothing to offer (argument): it goes to sleep by itself, 2 s after its Error or after its delay, nobody wakes meanwhile, and it wakes the EV when it can supply again. | J3068 10.8.2.1, J3068 10.1.3.1 | all three builds |
| `sleep_s2_toggle` | S2 closes for so many ms (argument) at a sleeping SE: 0.3 and 3.5 s wake it, 10 ms does not, and the contactor stays open. | J3068 9.4.1.2 | all three builds |
| `sleep_power_loss` | CP level 0 with the connector in: the SE loses power while charging, or keeps it while the pair sleeps, or the pilot switches five times (argument). S2 is open, the EV sleeps and wakes once for each return, and the pair charges. | J3068 10.5.1.1, J3068 10.5.1.2 | all three builds |
| `sleep_stuck_request` | An EV that asks for sleep from its first answer on (a variant) charges, and is let to sleep about 3 s after its vehicle stops wanting to. | J3068 10.1.1.2 | layer variants |
| `sleep_vehicle_silent` | The vehicle's controllers do not answer: woken by the SE, the EV asserts the vehicle's wake line and waits its delay before it asks for sleep again; when the vehicle answers, the pair charges. | J3068 10.1.3.2 | all three builds |
| `sleep_on_pwm` | An oscillating pilot without LIN: the EV sleeps with S2 open, edges that go on do not wake it, a pilot that begins to oscillate and the vehicle's wish do. | none | all three builds |
| `sleep_battery_full` | With the simulated battery (a variant), full after 5 s: the EV stops, asks for sleep and stays asleep; the next connection charges. | J3068 10.1.1.1 | layer variants |
| `sleep_user_unlocks` | With an inlet lock (a variant), the user ends the session while the pair sleeps or the SE has no power (argument): the lock is open within 3 s and LIN does not wake. | J3068 10.1.1.4, J3068 10.5.1.3 | layer variants |
| `lock_session` | Built with an inlet lock: it is locked before EvStatusOp = Permit_V, opens 3 s after S2 on a stop, closes again, opens for the user's end; pulses and pauses as configured. Argument: how long the lock has to be driven (ms), 1000 more: its switch says nothing while it moves. | J3068 9.7.2.1, J3068 9.8.2.2 | layer variants |
| `lock_wanted_while_it_opens` | Built with an inlet lock: the wish to charge comes back so many ms (argument) after the EV has begun to open the inlet: S2 closes only after the inlet has been locked again. | J3068 9.7.2.1 | layer variants |
| `lock_jammed` | An inlet lock that never closes: five pulses, information code 23h, no Permit_V, no charging; a new plug-in with a sound lock charges. Argument 1: a lock that does not open is tried again for ever, more slowly after five pulses. | J3068 9.7.2.1, J3068 9.8.1.1 | layer variants |
| `lock_opened_by_hand` | Somebody opens the inlet while the pair charges for so many ms (argument): the EV's limit is 0 within 100 ms, under 1 s it goes on, after it the EV stops in order and allows charging again 45 s later. | J3068 10.8.5.1, J3068 10.8.5.2 | layer variants |
| `stop_button` | The stop button at the inlet, ten cases (argument): pressed once, twice, held, then an unplug, a lock that does not close, a restart, silence, 0 V or sleep during the 45 s after which charging may start again; and pressed while nothing is charging. | J3068 9.8.1.1, J3068 9.8.2.1, J3068 9.8.2.2 | layer variants |
| `sleep_random` | Forty events at random moments (the argument is the seed): changes of mind, faults, unplugging, CP level 0, S2 at the station, a pause of the headers. No node sleeps with its switch closed, the pair does not go round, it charges when everything is right again, and after a new plug-in. | J3068 10.1.1.3, J3068 10.1.2.2, J3068 10.1.3.2 | all three builds |
| `sleep_se_wakes` | While the pair sleeps, the SE has nothing to offer (nobody wakes), then can supply again and wakes the EV with headers. The vehicle still does not want to charge, so the EV asks again at once and the pair sleeps: one cycle. | J3068 10.1.3.1, J3068 10.1.3.2 | all three builds |
| `sleep_command_lost` | The go-to-sleep command does not reach the EV, which takes 2 s of silence as agreed and can still wake the SE; with argument 1 its first block of wake-up signals is lost too, and the second one does it. | J3068 10.1.1.3, J3068 10.7.1.2 | all three builds |
| `sleep_without_consent` | A station that never reads the request keeps sending headers: the EV sleeps 10 s after it asked, answers none of them, is not woken by headers that go on, and is woken by headers after more than 2 s of silence. | J3068 10.1.3.2 | all three builds |
| `sleep_never_let` | The same station pauses its headers again and again: after the EV's third sleep of this kind headers no longer wake it, its own wish to charge does, and it sends no wake-up signal into a bus with headers. | J3068 10.1.3.2 | all three builds |
| `sleep_unasked` | A go-to-sleep command that the EV did not ask for, while charging: S2 opens within 3 s, and the station's headers bring the pair back to charging. By argument: a first byte other than 00 is no command, other values in bytes 2 to 8 still are one. | J3068 10.1.1.3, J3068 10.7.1.1 | all three builds |
| `sleep_wish_crosses` | The vehicle wants to charge again so many ms (argument) after the EV has asked for sleep, before, with or after the go-to-sleep command, and with the command lost: the pair must charge again with at most one sleep. | J3068 8.3.1.1 | all three builds |
| `sleep_asked_while_supplying` | Changes EvAwake to 0 on its way to the SE while the contactor is closed: the SE keeps the supply and sends no command. | J3068 10.1.1.2 | all three builds |
| `sleep_unplugged` | Unplugs the connector while the pair sleeps and plugs it in again (argument: ms in between): headers and charging as after any plug-in. | J3068 9.4.1.2 | all three builds |
| `sleep_after_failure` | With a pair that cannot agree (a variant), checks the EV asks for sleep after its last restart, the SE lets it, and both stay asleep without a new reason. | J3068 10.4.1, J3068 10.1.1.2 | layer variants |
| `sleep_early_signal` | Another maker's EV sends its wake-up signals as early as 0 ms after the go-to-sleep command (the argument): the SE must wake within 0.5 s. | J3068 10.1.2.2 | all three builds |
| `sleep_supply_returns` | The SE can supply again so many ms (argument) after it has begun to go to sleep, while its command is on the way: the SE still wakes the EV, once, and lets it sleep again. | J3068 10.1.3.1 | all three builds |
| `sleep_reset_ev` | Resets the EV at eight moments while the pair goes to sleep, sleeps or wakes: the EV, which has forgotten the sleeping station and wants to charge after its start, wakes it, and the pair charges within 12 s. | J3068 10.6.2.1, J3068 10.1.2.1 | watchdog resets (macOS) |
| `id_protocol` | Audits the identification page exchange of both nodes for page order, page numbers, first/last/count fields, status progression, data stability, CRC-page rules and DATA-after-peer-ID_COMPLETE, and checks the CRC-32 example 74BC80FD. | J3068/1 7.2.2.4, J3068/1 7.2.2.5, J3068/1 7.2.2.6, J3068/1 7.2.3.1, J3068/1 7.2.3.2, J3068/1 7.2.4.2 | all three builds |
| `crc_pages` | Audits every cycle of EvID, SeID, EvJ3072 and SeJ3072: one CRC page right after the cycle's last page, carrying the CRC-32 the bench computes itself from the cycle's pages, none in the SunSpec stage, and a CrcStatus that goes from F to match; the argument says which side sends no CRC (variants). | J3068/1 6.2.1, J3068/1 6.2.4, J3068/1 7.2.2.7, J3068/1 7.3.1.1, J3068/1 7.3.1.2, J3068/1 7.3.1.3, J3068/1 7.4.1.1, J3068/1 7.4.1.2, J3068/1 7.4.1.3, J3068/2 8.2.2.1, J3068/2 8.2.2.2, J3068/2 8.2.2.3, J3068/2 8.3.2.1, J3068/2 8.3.2.2, J3068/2 8.3.2.3 | all three builds |
| `crc_faults` | Changes all four paged streams on their way to the receiver for 14 s: a wrong CRC (1), no CRC page (2), a page damaged under a good LIN checksum (3), or a peer that sends no CRC (4). Checks that no damaged cycle completes the exchange, that CrcStatus says so and charging goes on, that a peer without a CRC completes as before, and that the exchange completes once the bus is left alone. | J3068/1 7.2.3.1, J3068/1 7.3.1.3, J3068/1 7.4.1.3, J3068/2 8.1.1.1, J3068/2 8.2.2.3, J3068/2 8.3.2.3 | all three builds |
| `crc_data_stage` | In the data stage, sends new values in cycles whose CRC is wrong for 9 s and checks each receiver keeps the earlier values and reports the mismatch, then takes the new ones once the CRC matches again. | J3068/1 7.3.1.3, J3068/1 7.4.1.3 | all three builds |
| `id_content` | Gives every identification field a string and checks the pages carry each string cut to the field's size and padded as the standard says, with every page of each field sent. | J3068/1 6.2.2, J3068/1 6.2.5 | all three builds |
| `data_values` | After charging starts, sends three patterned sets of data-stage values and checks each node's layer holds every value of the peer after 12 s of the data stage. | none | all three builds |
| `current_signals` | Checks the current signals on the wire (SeMaxCurrent, SeAvailableCurrent, EvMaxCurrent, EvMinCurrent, EvPresentCurrent, EvRequestedCurrent) are valid values, mutually consistent for unwired contacts, Not Available where unmeasured, and not above 63 A. | J3068 8.3.6.2, J3068 8.3.9.1, J3068 8.3.12.3, J3068 8.3.13.2, J3068 8.3.21.2, J3068 8.3.21.3, J3068 8.3.26.1, J3068 8.3.12.2, J3068 8.3.13.1, J3068 8.3.21.1, J3068 9.7.3.1 | all three builds |
| `j3068_2_values` | In a Protocol Version 252 session, checks the J3068/2 frames carry values from the standard's value tables, reserved fields all ones, and start values on each frame's first response. | J3068/2 6.1.1, J3068/2 6.1.2, J3068/2 6.1.3, J3068/2 6.1.6, J3068/2 6.1.7, J3068/2 6.1.8, J3068/2 6.1.9, J3068/2 6.1.10, J3068/2 6.1.13, J3068/2 6.1.14, J3068/2 6.1.15, J3068/2 6.1.16, J3068/2 6.1.17, J3068/2 6.2 | all three builds |
| `j3072_pages_on_wire` | Has both nodes fill the certification buffers with a pattern and checks every certification page on the wire carries the right field at the right position, with unused bytes at FF. | J3068/2 7.4.2, J3068/2 7.4.5, J3068/2 8.4.1.3, J3068/2 8.4.2.3 | all three builds |
| `data_pages_on_wire` | Has both nodes fill the data buffers with a pattern and checks every data page on the wire (97 to 250) is defined for its sender and carries the application's values at the table's positions. | J3068/1 6.2.3, J3068/1 6.2.6 | all three builds |
| `j3072_protocol` | Audits the EvJ3072 and SeJ3072 certification page exchange the same way as the identification exchange: order, ranges, first/last/count fields, status progression, stable data, CRC rule, and SunSpec stage start. | J3068/2 8.1.1.1, J3068/2 8.4.1.1, J3068/2 8.4.2.1 | all three builds |
| `se_power_outage` | Charges, then shorts the pilot to 0 V and silences the SE, checks the EV opens S2, then restores both and checks charging resumes within 15 s. | J3068 10.5.1.1 | all three builds |
| `driver_counters` | Runs 10 s of session on the real driver build and reads each node's driver counters from the console, checking error counters are zero and break and tick counters have advanced. | none | all three builds |
| `console_commands` | Sends every command of the command table in docs/CONSOLE.md, with example values, to the node of its role, and checks none is answered as unknown or malformed, so the document and the console cannot drift apart. | none | all three builds |
| `replug` | Charges, removes the connector (pilot 12 V) and replugs it, and checks the SE restarts Ver, the EV answers within TEVstart of the restart, and charging resumes within 12 s. | J3068 9.4.1.3 | all three builds |
| `signal_values` | Checks the version lists are valid and contain version 2, EvAwake is 1 throughout, SeStatusVer = Complete follows the EV's EvStatusVer = Complete, and SeSelectedVersion carries the EV's choice afterwards. | J3068 8.3.19.1, J3068 8.3.33.1, J3068 9.5.1.4, J3068 8.3.1.1, J3068 9.5.2.3, J3068 9.5.3.2 | all three builds |
| `op_frames_by_version` | Checks the Op schedule carries exactly the frames of the version the EV selected: Table 13 frames for version 2, plus ID frames 15 and 16 for 3, plus frames 21 to 25 for 252, and nothing else. | J3068 9.7.1.3, J3068/1 5.3, J3068/2 6.3 | all three builds |
| `init_values_are_valid` | Checks the Init frame values are ones the signal tables define: SeFrequency, EvFrequencies, SeConnectionType, EvConnectionType, voltages up to 1000.0 V, a value in each EV voltage limit whose contacts are wired, matched Not Available pairs and zero-limit rules. | J3068 8.3.3.1, J3068 8.3.23.2, J3068 8.3.2, J3068 8.3.22, J3068 8.3.7.1, J3068 8.3.7.2, J3068 8.3.8.1, J3068 8.3.8.2, J3068 8.3.10.2, J3068 8.3.11.2, J3068 8.3.28.1 | all three builds |
| `init_handshake` | Checks the order of the initialisation handshake: the SE's nominal voltage is on the wire before EvStatusInit = Complete, and SeStatusInit = Complete comes after the EV's. | J3068 9.6.2.3, J3068 9.6.3.1 | all three builds |
| `bus_fuzz` | Applies seeded random bus damage (flipped bits, dropped bytes, framing errors, overruns, missing breaks) for 20 s, then checks that 15 s after it stops the session is charging again in Op with balanced interrupt masks. | none | all three builds |
| `rti_pass_budget` | With the real driver only: makes each node's periodic pass hold interrupts off for the given number of microseconds, reports overruns and merged or lost ticks, and for passes up to 400 us requires no disturbance and an unbroken session. | none | all three builds |
| `ev_follows_deny_v` | Uses a layer variant in which the SE writes SeStatusOp = Deny_V 3 s after start, and checks S2 opens within TEVopen (3 s) of it and the contactor opens within TSEopen (3 s) of S2. | J3068 9.7.5.2, J3068 9.7.5.3 | layer variants |
| `closing_times` | Checks the closing sequence timing: S2 closes within TEVclose (3 s) after both SeStatusOp and EvStatusOp are Permit_V, and the contactor closes after S2 and within TSEclose (3 s). | J3068 9.7.2.4, J3068 9.7.2.5 | all three builds |
| `ev_stops_and_resumes` | Stops the EV through its console, checks S2 and the contactor open (contactor within TSEopen of Deny_V or S2), then lets the EV resume and checks EvStatusOp = Permit_V, S2 and contactor close within their limits. | J3068 9.7.4.2, J3068 9.7.4.3, J3068 9.7.2.4, J3068 9.7.2.5 | all three builds |
| `se_stops` | Stops the SE through its console and checks the contactor opens and SeStatusOp = Deny_V is written before the supply is interrupted. | J3068 9.7.5 | all three builds |
| `current_adaptation` | Lowers the SE's limit to 10 A and checks SeAvailableCurrentL1 follows within TSEadapt (10 s) and the EV load falls within TEVadapt (5 s), then raises it to 30 A and checks the load never exceeds it. | J3068 9.7.3.2, J3068 9.7.3.6, J3068 9.7.3.3 | all three builds |
| `se_ramp_down` | Asks the SE for an ordinary stop and checks SeAvailableCurrentX = 0 is written first, the contactor stays closed until Trampdown (6 s) passes, SeStatusOp = Deny_V follows, S2 opens within 3 s, and the contactor within 3 s of that. | J3068 9.7.5.1 | all three builds |
| `se_resumes_during_ramp_down` | Asks the SE to stop and then withdraws the stop within Trampdown, and checks no Deny_V is written, the contactor stays closed, available currents return within 1 s and the load recovers. | J3068 9.7.5.4 | all three builds |
| `se_fault_stop` | Sends a residual-current stop to the SE and checks the contactor opens within 500 ms without a ramp-down and SeStatusOp = Deny_V is written. | J3068 9.7.5 | all three builds |
| `se_keeps_ev_minimum` | Asks the SE for 6 A and checks it never writes SeAvailableCurrentL1 between 0 and the EV's EvMinCurrentL1 while supplying, and settles at the larger of 6 A and that minimum. | J3068 9.6.2.5 | all three builds |
| `current_coding` | For a connection-type coding given by argument, checks the highest SeAvailableCurrent the SE offers, the EV layer's limit and the load all equal that rating, and that no more than 63 A is offered on L1 or N with L2 or L3 active. | J3068 9.7.3.4, J3068 9.7.3.5, J3068 8.3.21.3 | all three builds |
| `coding_tracks` | Starts at the 32 A cord coding and checks the EV layer allows that many amps, then checks the EV layer's limit follows later changes of the coding. | J3068 9.7.3.4, J3068 9.7.3.5 | all three builds |
| `plug_codings` | Presents the EV inlet with the 63 A proximity band, starts at a given coding and checks the EV layer's limit follows each connector coding change, including a 0 A coding that keeps the session running. | J3068 9.7.3.4, J3068 9.7.3.5 | all three builds |
| `se_limits_below_ev_minimum` | With a fixed-load or coding limit (by argument), asks the SE for 6 A and checks EvMinCurrentL1 is written as 16 A, then restores 48 A, checking the SE's offer respects the EV minimum. | J3068 9.6.2.5, J3068 9.7.3.5, J3068 9.7.5.1, J3068 9.7.5.4 | layer variants |
| `pwm_duty_cap` | Checks the pilot PWM duty the SE computes for 100 A and 250 A equals the duty for the connector coding (argument), and that the duty drops to the 20 A value after the coding falls to 20 A. | J3068 9.7.3.5 | all three builds |
| `j1772_proximity` | Presents a J1772 connector on the EV inlet, checks the EV layer allows the SE's offer, then simulates pressing and releasing S3 and checks the limit and load go to 0 A within 5 s and return. | J3068 9.7.3.4 | layer variants |
| `ev_init_failure_retries` | Forces EvStatusInit = Error repeatedly over 45 s and checks the EV restarts exactly three times, holds Error at least 2 s before each restart, then holds Error with EvAwake = 0, and the SE writes SeStatusInit = Error. | J3068 10.4.1.1, J3068 10.4.1, J3068 10.4.2.1, J3068 10.2.1.2 | layer variants |
| `ev_waits_for_tver` | Uses SE variants that reach their start values within Tver or never do, and checks the EV waits the full Tver (5 s) before writing EvStatusVer = Error, and not at all if the SE recovers in time. | J3068 9.5.3.1, J3068 10.3.1.1 | layer variants |
| `ev_ramp_down` | Stops the EV through its console and checks that it opens S2 only once its load is at or below 1 A and its limit to the application is 1 A or less, and that the contactor does not open under load. | J3068 9.7.4.1 | all three builds |
| `session_end_by_user` | Sends an unlock-request stop from the EV and checks EvStatusOp = Deny_V, S2 opening and the contactor opening within TSEopen (3 s), then removes the connector and checks the contactor stays open and no current flows. | J3068 9.8.2.1, J3068 9.7.4.2 | all three builds |
| `watchdog_reset_se` | Resets the SE's RAM as a watchdog reset during charging and checks the SE restarts Ver within TSEstart, shows start values, rebuilds the session within 15 s and reports MCU reset (SeInfoEntry 0x15). | J3068 10.6.1.1, J3068 10.6.1.2, J3068 11.1 | watchdog resets (macOS) |
| `watchdog_reset_se_nothing_connected` | Resets the SE while nothing is connected (CP level 12), replugs, and checks charging starts and the MCU reset (SeInfoEntry 0x15) is not reported to the new connection session. | J3068 11.1 | watchdog resets (macOS) |
| `watchdog_reset_ev` | Resets the EV's RAM as a watchdog reset during charging and checks the SE opens the contactor within TSEopen, the EV restarts with start-value statuses, and the session re-establishes within 15 s. | J3068 10.6.2.1, J3068 10.6.2.2 | watchdog resets (macOS) |
| `cp_glitch_is_ignored` | Charges, then forces the pilot to read 9 V for 0.8 s while S2 is closed and checks the SE does not open the contactor, since Tglitch allows up to 1 s. | J3068 9.7.2.6 | all three builds |
| `cp_level_9_stays` | Charges, then forces the pilot to 9 V and keeps it there, and checks the SE opens the contactor within Tglitch plus TSEopen (4 s). | J3068 9.7.4.2 | all three builds |
| `cp_level_held` | While charging, holds the pilot at a voltage (argument, tenths of a volt) for 6 s: level 6 changes nothing, 12 V opens the contactor within 100 ms, everything else after Tglitch, 0 V too, with Deny_V no earlier than the opening. No restart while the voltage stays. Then the pilot is right again: after less than 4.5 V the SE starts a new control sequence within 0.5 s, and the pair charges. | J3068 9.7.2.6, J3068 9.7.4.2, J3068 10.8.3.1, J3068 10.8.4.1 | all three builds |
| `cp_level_glitch` | While charging, holds the pilot at nine voltages other than level 6, 0 V among them, for 0.8 s each, and once at three of them in turn, and checks that neither the contactor nor S2 opens and no Deny_V goes out. | J3068 9.7.2.6 | all three builds |
| `offer_limits` | With an EV whose EvMinCurrentX is as the argument says, sets every coding, a safety limit of 10 A and a setting of 6 A in all combinations, and checks each SeAvailableCurrentX is a number and exactly the setting, raised to a valid minimum and cut to the limits. | J3068 8.3.21.1, J3068 9.7.3.1, J3068 9.7.3.5, J3068 9.6.2.5 | all three builds |
| `new_connection_after_failure` | With a cord too small for the EV (a variant) the EV uses up its restarts and stops; then the connector is out and another cord, which fits, goes in: the pair charges within 10 s. | J3068 10.4.1, J3068 9.4.1.3 | layer variants |
| `headers_stop_s2_open` | Silences the SE in Initialization, in the version selection, or while the EV pauses in Op (argument) and checks the EV is back at its start values 2 to 3 s after the last header, and that the pair charges when the headers return. | J3068 10.7.1.2 | all three builds |
| `old_timer_ends_with_the_sequence` | The SE restarts from Op and is slow in the new selection (a variant): with headers on the bus all the time, the EV must not go back to its start values in it. | J3068 10.2.2.3 | layer variants |
| `init_fails_at_the_se` | The SE finds the pair incompatible and the EV does not (a variant): the SE holds its Error 1.5 to 2.5 s and restarts, three times, the EV writes Error at Tinit, and after 38 s nobody restarts any more. | J3068 10.4.2.1, J3068 10.4.1.1 | layer variants |
| `user_stop_outlasts_a_restart` | The user ends the session at the EV; a restart by the SE and an outage of its control power do not make the EV charge again; after an unplug the next session charges. | J3068 9.8.2.1 | all three builds |
| `setting_of_zero` | The energy management sets 0 A (argument: the case): while charging the SE pauses at 0 A with the contactor closed, for SE_ZERO_PAUSE at most, then stops as in 9.7.5.1; before the plug-in, for a fixed load and after a stop by the user there is no pause. Code 0x19 each time, and it charges again with 16 A. | J3068 9.6.2.5, J3068 9.7.5.1, J3068 9.7.3.1 | all three builds |
| `zero_as_it_closes` | A setting of 0 A at 140 moments around the closing of the contactor: it never closes after the setting. | J3068 9.7.5.4 | all three builds |
| `zero_pause_again` | A second pause at 0 A has its whole time (argument 0); a fixed load that the EV reports in a pause ends it (1). | J3068 9.7.5.1 | all three builds |
| `zero_pause_load` | An EV that draws current in a pause at 0 A by its own report (argument: the case): 3 A or more on a line contact for 6.2 s without a break ends the pause, with Deny_V and code 0x22; less, a break, or no report does not. | J3068 9.7.3.5 | all three builds |
| `safety_limit_of_zero` | A safety limit of 0 A, or the 0 A coding of a plug after 1 s (argument: the case), is an ordinary stop at once, also out of a pause; the contactor does not close while it lasts, and its end lets the pair charge again. | J3068 9.7.5.1, J3068 9.7.3.5 | all three builds |
| `first_code_list` | The first list of information codes in a new control sequence, after an unplug or LIN sleep (argument: the case), holds only codes that are valid then. | J3068 9.4.1.2, J3068 9.4.1.3 | all three builds |
| `fixed_load_told_before` | The product declares a fixed load before the plug-in: the EV says 0x25 in the connection, after a new start by the SE and after LIN sleep, until the product takes it back. | J3068 9.7.5.1 | all three builds |
| `zero_pause_short` | A product with a pause of 2 s at 0 A (layer variant): Deny_V still comes only after Trampdown. | J3068 9.7.5.1 | layer variants |
| `old_init_frames` | Sends the SE back to Ver eighty times while its first Init frames are on the wire, at swept moments: Init frames of the old control sequence must not count in the new one (EvStatusInit stays Incomplete in Ver), and the pair charges. | J3068 9.4.1.3 | all three builds |
| `ev_reads_level_0` | The EV alone reads 4 V while the pair charges, for so many ms (argument): 0.8 s changes nothing, 1.5 s opens S2 after Tglitch, and the pair charges again. | J3068 9.4.1.3 | all three builds |
| `dead_bus_at_level_0` | 0 V with a dead bus for 1, 3 and 10 s, while charging, in Op with S2 open and in Initialization, and CP returning at 9, 6 or 12 V (argument): the SE starts nothing at level 0, starts over within 0.5 s of the return, and the pair charges. | J3068 10.7.2.2, J3068 10.5.1.1, J3068 10.5.1.2 | all three builds |
| `unconfigured_ev` | An EV that sends 0 for all eight limits of schedule Init, or for all but one, or only at first, or with one frame arriving late (argument): the SE recognises only the first and last kind, after 1 s of zeros in all three frames, says so once, keeps its Error without starting over, and charges when valid values come. | J3068 10.4.2.1 | all three builds |
| `pwm_session` | A PWM charging session with an EV without LIN (both sides built with PWM): a lower coding, safety limit and setting reach the pilot at once and the EV follows; pauses by either side, a setting of 0 A, a fault; the contactor opens after S2 on an ordinary stop; after an unplug the SE tries LIN first. | J3068 6.2.3.1, J3068 5.3.1.4, J3068 B.1.4.1.1 | layer variants |
| `pwm_stop` | An ordinary stop of the SE in a PWM session that is taken back after so many ms (argument): the stop is finished, the pilot stays steady for 3 s, then the pair charges. Argument 0: the EV leaves S2 closed, and the contactor opens after 6 s. | J3068 9.5.4.2 | layer variants |
| `pwm_not_after_a_dip` | Built with PWM: 0 V with a dead bus for so many ms (argument) before the EV has answered in version selection: no PWM, and the pair charges over LIN. | J3068 5.3.1.4 | layer variants |
| `pwm_not_after_lin` | Built with PWM: a pair that charges on LIN loses the EV's answers for so many ms (argument), and charges on LIN again: no PWM once LIN has worked in this connection. | J3068 5.3.1.4 | layer variants |
| `pwm_diode_lost` | The EV's diode shorts while the pair charges with PWM (argument: ms): 0.8 s is ridden through; after 1 s the contactor opens and stays open until the diode is back. | J3068 9.7.2.6 | layer variants |
| `pwm_cp_level_held` | PWM charging with CP held at a voltage (argument, tenths of a volt) for 6 s: 12 V opens the contactor within 0.12 s, everything else but level 6 after Tglitch, 0 V too, no PWM at CP level 0, and the pair charges afterwards. | J3068 10.8.3.1 | layer variants |
| `pwm_and_an_ev_on_lin` | An EV that answers on LIN and never chooses a version (variants): PWM only if it lists version 0 (argument 1), and then in place of the restart after Tver; otherwise never. | J3068 9.5.2.2, J3068 5.3.1.4, J3068/1 4.2.2.1 | layer variants |
| `ev_chooses_pwm` | An EV that chooses version 0 (a variant): the SE sends SeSelectedVersion = 0 for a cycle of schedule Ver, stops LIN, and the pair charges with PWM. | J3068 9.5.2.5, J3068 9.5.4.1, J3068 9.5.4.2 | layer variants |
| `pwm_sleep` | The SE as a PWM station: the EV whose vehicle does not want to charge sleeps while the pilot oscillates, wakes when PWM begins again without closing S2, and charges when the vehicle wants to. | J3068 10.1.1.1 | layer variants |
| `pwm_random` | Forty random events in a PWM session (the argument is the seed): the contactor is never closed for more than 0.2 s with S2 open, the pair charges when everything is right again, and after a new plug-in. | J3068 9.5.4.2 | layer variants |
| `stopped_ev_takes_part_again` | Beside a station without LIN sleep (a variant), an EV that has used up its restarts takes part again after 3 s of silence, after a power loss of the station, and after its restart (argument). | J3068 10.7.1.2, J3068 10.2.2.3, J3068 9.4.1.3 | layer variants |
| `late_choice_keeps_the_error` | An EV that comes onto the bus only after the SE's Tver: the SE still shows its Error for 1.5 to 2.5 s, then restarts, and the pair charges. | J3068 10.3.2.1 | layer variants |
| `se_restart_ends_the_hold` | The SE restarts while the EV holds the Error of a failed Initialization (a variant): the EV chooses a version again within 0.3 s. | J3068 10.2.2.3 | layer variants |
| `rcd_trip` | The SE's residual-current device trips while charging: the contactor opens at once with Deny_V, and no status shows Error. | J3068 10.8.2.2 | all three builds |
| `setting_per_contact` | The energy management sets 0 A on L2 and L3 only: an EV that needs nothing there charges single-phase; one that needs 10 A there (a variant, argument 1) gets an ordinary stop. | J3068 9.6.2.5 | all three builds |
| `state_passes_in_one_tick` | Runs the pilot state machine twice in every tick, as the LIN code does at times, and puts CP at 9 V while charging, or at 0 V while the EV pauses (argument), for 0.5 s eight times: shorter than Tglitch, so nothing may change. | J3068 9.7.2.6 | all three builds |
| `internal_fault` | The product reports an internal fault at the SE or the EV, while charging, in Ver, in Init, or between the EV's choice and the SE's Complete (argument): the supply ends with Deny_V, then the status of the task in progress is Error until the fault is gone, and the pair charges again. | J3068 10.8.1.1, J3068 10.8.1.2, J3068 10.8.2.1, J3068 10.8.2.2 | all three builds |
| `setting_stays` | Sets 10 A before the plug-in and checks no offer goes above it through the plug-in, a pause and a restart by either side, and an unplug with a new plug-in; then a later setting of 32 A takes effect. | J3068 9.7.3.2, J3068 9.7.3.1 | all three builds |
| `j3072_times` | Checks that the three times of the certification pages go out as 56-bit numbers, least significant byte in byte A, with the value the host port was given, and that the other side holds the same number. | J3068/2 7.3.2, J3068/2 7.3.16, J3068/2 7.3.49 | all three builds |
| `no_power_control_offered` | In a Protocol Version 252 session through the identification and certification exchanges, checks that every EvModeCtrl response offers no power-control mode (0) and no unit scheme (FFFF) and acknowledges none (FF). | J3068/2 9.5.2.1 | all three builds |
| `info_code_pages` | Has each side in turn send an information-code list one page longer than the other's receive buffer and checks it is dropped and charging goes on, then a list of one code followed by an empty one, and checks the console reports the code set and cleared. | none | all three builds |
| `pwm_fallback` | Uses a layer variant with PWM_CHARGE_ENABLE and an EV that never answers, and checks the SE offers PWM between 1.3 s and 1.5 s after its first header and sends headers until then. | J3068 9.5.2.2, J3068 5.3.2.2, J3068 5.3.1.4 | layer variants |
| `cp_0_for_a_second` | 0 V with a dead bus for 0.9 or 1.3 s, while charging, with S2 open, in Initialization and in version selection, seen by the EV or not (argument): 0.9 s changes nothing; after 1.3 s the contactor is open, and the SE starts over within 0.5 s of the pilot's return and not before. | J3068 10.8.3.1, J3068 9.7.2.6 | all three builds |
| `first_pages_after_a_restart` | The SE starts over in Op fifteen times at swept moments (argument: which of four sweeps): in the new schedule Op the first page of the identification is the control page, on both sides. | J3068 9.4.1.2 | all three builds |
| `old_responses_after_a_restart` | The SE starts over in Op forty times at swept moments and the EV falls silent: responses of the old control sequence do not start TnoLIN in the new one, so the SE does not start over again within 3 s. | J3068 10.7.2.2, J3068 10.3.2.1 | all three builds |
| `many_code_changes` | The EV sends two full lists of information codes with nothing in common: the SE's console names each change once, and the tick does not print them. | J3068 11.1 | all three builds |
| `vehicle_values` | The vehicle's values (lincp_vehicle.h) arrive in the SE's fields; voltage and current, changed every 90 ms, never come from different moments; cleared values are Not Available again. | J3068/1 6.2.3 | all three builds |
| `vehicle_status` | What lincp_ev_status_get() tells the vehicle before the plug-in, while it charges, after a stop, while LIN sleeps, after the unplug and with the proximity circuit open. | none | all three builds |
| `vehicle_lock_state` | The state of an inlet lock reaches the SE and the vehicle: locked while it charges, unlocked after a stop. | none | layer variants |
| `vehicle_wish_blip` | The station has put the EV to sleep, and the vehicle says no or nothing for so many ms (argument) and yes again: only a no of 1 s or a silence of EV_SLEEP_DELAY makes the yes a new wish, which wakes the station once. | J3068 10.1.2.1 | all three builds |
| `vehicle_wish_crosses` | The vehicle's yes comes at 30 moments around the go-to-sleep command: the pair charges every time. | none | all three builds |
| `vehicle_flickers` | A vehicle that changes its mind every so many ms (argument) for ten minutes: no sleep if it is faster than EV_SLEEP_DELAY, else one sleep and one wake-up for each change. | none | all three builds |
| `vin_from_vehicle` | A build with EV_VIN_FROM_VEHICLE, the vehicle's answer after so many ms (argument; 0 never, 9999 "none"): only control pages "not ready" until then, afterwards the VIN of the vehicle or else the product's, unchanged; asked once in each connection. | J3068/1 7.2.2.2, J3068/1 7.2.2.4, J3068/1 7.2.2.5 | layer variants |
| `vehicle_yes_counts_at_once` | The vehicle's yes in the second before the EV would ask for sleep, just before a station wakes it, or in the last second of the time a station that ignores the request gets (argument): the EV takes the yes at once, does not sleep, and S2 does not close and open again. | J3068 8.3.1.1, J3068 10.1.1.1 | all three builds |
| `vehicle_short_yes_after_a_wake_up` | The station wakes the EV, and the vehicle says yes for 0.2 to 1.5 s: the EV asks for sleep only EV_SLEEP_DELAY after that yes. | J3068 10.1.1.1 | all three builds |
| `vin_after_a_slow_unplug` | A build that asks for the VIN: the pilot contact opens so many ms before the proximity contact (argument), or the station loses its power before the connector comes out (9999): the next connection waits for its own VIN. | J3068/1 7.2.2.2, J3068/1 7.2.2.5 | layer variants |
| `vehicle_prox_fails` | The proximity circuit is open for 3 s while the pilot and LIN go on: the station does not come and go for the vehicle, and the VIN is not asked for again. | none | layer variants |
| `vehicle_reset_beside_a_sleeper` | The EV restarts while the pair sleeps, and the vehicle says nothing or no (argument): nobody wakes the station, the vehicle still hears of it, and when the station wakes the EV a silent vehicle gets its time. | J3068 10.1.2.1, J3068 10.1.3.2 | watchdog resets (macOS) |
| `vehicle_status_pwm` | What lincp_ev_status_get() tells the vehicle at a PWM station: while it charges, and with S2 open. | none | layer variants |
| `vehicle_latch` | A J1772 inlet's latch as the vehicle and the SE get it: engaged, released, unknown. | none | layer variants |
| `vehicle_override` | The stop button at the inlet as the override switch: active for the vehicle and the SE once it is pressed. | none | layer variants |
| `identity_missing` | Both products have no identity texts: their pages go out as Not Available (FF), not as an error (00). | none | all three builds |
| `sleep_prox_opens` | The proximity circuit is open for a moment while the pair sleeps: a new wish of the vehicle still wakes the station. | J3068 10.1.2.1 | all three builds |
| `no_signal_at_a_silent_station` | A station with a steady pilot and no LIN (argument: what was plugged in before): a wish that ends and begins again sends no wake-up signal, and the station does not count as present. | J3068 10.1.2.1 | all three builds |
| `vehicle_consent` | A build with EV_VEHICLE_CONSENT_REQD: no charging before the consent, an ordinary stop when it goes, and a no without a withdrawn consent stops the charging only after EV_SLEEP_DELAY. | J3068 9.7.4.1 | layer variants |
| `vehicle_first_word_after_a_reset` | The same build, the EV reset while the pair sleeps: a vehicle that says yes after so many ms (argument) causes one wake-up, one that says nothing none. | J3068 10.1.2.1 | watchdog resets (macOS) |
| `choice_without_complete` | An EV (a variant) that writes its choice and keeps EvStatusVer = Incomplete, and changes the choice or not (argument): the SE returns the choice with SeStatusVer = Incomplete, follows the change, stays in schedule Ver, and writes Error at Tver or for a version it does not support. | J3068 9.5.2.3, J3068 10.3.2.1 | layer variants |
| `choice_at_tver` | The EV comes onto the bus so late that its choice reaches the SE around the end of Tver, at twenty moments 6 ms apart, some of them in the very tick in which Tver ends: the SE completes the selection or writes Error, but never goes on to Initialization with SeStatusVer = Error. | J3068 9.5.2.4, J3068 10.3.2.1 | all three builds |
| `limits_fit_late` | An EV (a variant) whose limits do not fit for 60 s although it calls its Initialization complete: the SE starts over three times and then stays with its Error; when the limits fit, it starts over once more and the pair charges. | J3068 10.4.2.1 | layer variants |
| `limits_fit_late_every_time` | An EV whose limits do not fit at the start of every Initialization and fit a little later (argument, ms): the SE starts over a limited number of times. | J3068 10.4.2 | layer variants |
| `lock_switch_fails` | The inlet's pin moves and its switch has failed: it always says open, or nothing (argument, tens); then the user asks for the connector on the console, with the button, or not at all (units). No charging, the fault is said, and the pin is out in the end. | J3068 9.7.2.1, J3068 9.8.1.1 | layer variants |
| `lock_switch_says_locked` | The lock's switch says locked for ever; a stop opens the inlet, and the wish to charge comes back so many ms later (argument): S2 does not close with the pin out. | J3068 9.7.2.1 | layer variants |
| `lock_without_a_connector` | No connector, and the lock does not say that it is open (argument: 1 says locked, 2 says nothing, 3 jammed): a few pulses, then slowly, and said once. | J3068 9.8.1.1 | layer variants |
| `stop_button_and_more` | The stop button, and 20 s later another reason not to charge (argument: the console's unlock request, an ordinary stop, the vehicle): the inlet opens once and is not locked again after the 45 s. | J3068 9.8.1.1 | layer variants |
| `stop_button_before_the_plug_in` | The stop button is pressed with no connector in, and one is plugged in so many ms later (argument): the pair charges at once. | J3068 9.8.1.1 | layer variants |
| `ev_tells_its_current` | The product tells the layer its load current: EvPresentCurrentX carries it, and an ordinary stop ends when at most 1 A flows. | J3068 9.7.4.1, J3068 8.3.12.1 | all three builds |
| `ev_stop_taken_back` | A stop of the EV taken back at 45 moments within its first 180 ms, with a quick charger: the contactor never opens while S2 stays closed, and never above 1 A. | J3068 9.7.4.1, J3068 9.7.4.2 | all three builds |
| `ev_stops_after_the_se` | The SE stops for a short fault, and the EV's user stops before S2 is open: Deny_V goes out at once, and the contactor does not close again. | J3068 9.7.4.1 | all three builds |
| `ev_stops_by_itself` | The EV ends the charging inside its own tick (a full simulated battery) at 40 moments of the schedule with 30 A flowing: Deny_V goes out, and the contactor opens, at 1 A at most. | J3068 9.7.4.1 | layer variants |
| `v1_ev_session` | An EV that behaves as version 1's does (a variant): charging, a stop and a start by each side, a setting, an unplug and a new plug-in. | J3068 9.7.4.2, J3068 9.7.5.3 | layer variants |
| `v1_ev_interrupted` | The same EV, with the SE off the bus for so many ms from version selection or Initialization on (argument): the pair charges in the end, after the SE's one timed wake-up at the latest. | J3068 10.3.1.1, J3068 10.4.1.1 | layer variants |
| `v1_random` | Version 1's behaviour on one side: forty random events (the argument is the seed; 1000 more for an older EV that freezes when headers have been missing, 2000 more for the SE), and the pair charges when everything is right again, with the older EV after a new plug-in at the latest. | J3068 9.7.4.2 | layer variants |
| `v1_se_session` | An SE that behaves as version 1's does (a variant): charging, a stop by each side, a fault, 0 A, 0 V, LIN gone, an unplug, and an EV that wants to sleep beside a station that does not know LIN sleep. | J3068 9.5.3.2, J3068 10.5.1.1 | layer variants |
| `unconfigured_ev_pwm` | The same EV at an SE built with PWM: LIN stops 1 s after the first zeros, the pair charges with PWM through pauses and CP level 0 without a LIN header, and a new plug-in uses LIN again. With argument 1 the EV lists version 3 and not 0: no PWM, and the console says so. | J3068 10.4.2.1, J3068/1 4.2.2.1 | layer variants |
| `another_makers_ev` | An EV controller of another make (variants), which lists version 2 only, looks at the first entry of the SE's list alone, and gives up with EvAwake = 0 after 5 s. Configured it charges on LIN, sleeps and charges again; not configured it charges with PWM where the SE has it, and is let to sleep otherwise (argument). | J3068 9.5.3.2, J3068 10.1.1.2 | layer variants |
| `pwm_noise` | A PWM session with a disturbed pilot: jitter, missed edges, spikes, noise and wild values on the samples, hum, or some of everything (argument: kind * 1000 + strength). For 20 s nothing opens and the EV's limit stays at 30 to 32 A; then it follows a lower offer within 0.5 s, and 0 V and an unplug still open the contactor in time. | none | layer variants |
| `pwm_duty_edges` | Duty cycles of 5, 8, 10, 85 and 96 % (argument) with jitter and missing edges: the EV's limit does not jump, and 5 % gives no current. | none | layer variants |
| `pwm_drift` | The offer drifts from 53 to 27 % and back: the EV's limit is never more than 1 A above it for longer than 0.4 s. | none | layer variants |
| `pwm_edges_wait` | The EV's tick holds its interrupts off and the crystals differ a little, so edges of the pilot are seen late for seconds (argument: the offer, the length of the tick, the case): the EV never takes more than 1 A above the offer, and follows a lower one. | none | layer variants |
| `pwm_all_phases` | All 100 phases, 10 us apart, between the EV's tick and the station's pilot (argument: how long the tick holds the interrupts off): the EV's limit is never above the offer of 6 to 80 A, and never 0 A. | none | layer variants |
| `pwm_plug_in_phases` | A plug-in at 50 phases between the EV's tick and the pilot, the crystals the same (argument: the offer and the length of the tick): at 16 A and more the EV starts within 5 s in each. | none | layer variants |
| `pwm_missed_and_late` | Edges of the pilot that are not seen, together with edges that wait behind the EV's tick (argument: how many, and the offer): the limit is not above the offer; with jitter up to 2 A for a moment, a known limitation. | none | layer variants |
| `pwm_lower_offer` | A lower PWM offer at 50 phases between the EV's tick and the pilot, with ticks that vary, so that an edge waits in some measurements only (argument: the longest tick): the EV follows within 5 s. | J3068 9.7.3.6 | layer variants |
| `pwm_digital` | A PWM pilot of 5 %, at the plug-in or after an offer (argument): S2 stays open or opens, and closes when there is an offer. | none | layer variants |
| `lock_at_a_pwm_station` | The inlet's lock at a station that offers only PWM (argument: the build and the offer): the EV locks only when it can charge there. | none | layer variants |
| `lock_over_a_restart` | LIN starts over while the pair charges (argument: how): the inlet stays locked, and the pair charges again. | J3068 9.7.2.1 | layer variants |
| `pwm_pilot_lost` | The EV sees no pilot edges for so many ms (argument): 150 ms change nothing; after 1.5 s the limit is 0 within 0.35 s, S2 opens within 3 s, and the pair charges again afterwards. | none | layer variants |
| `long_fault` | An internal fault of the SE from version selection on, for 40 s, longer than the EV's restarts: the pair charges within 8 s of its end without an unplug. | J3068 10.8.2.1, J3068 10.1.3.1 | all three builds |
| `bringup` | Starts both nodes at time 0 and prints 20 half-second status lines (pilot mode, duty, contactor, schedule picker, EV state, frame count) with the change log and consoles; it makes no checks of its own. | none | no test |
| `tick_phases` | Run with two numbers, the EV's and the SE's tick phase in microseconds (pair_bench tick_phases EV SE); checks that the session reaches charging within 8 s whatever the phase of the two ticks. | none | tick-phase sweep |
<!-- END GENERATED scenarios -->

## Adding a test

* A test that shows a requirement says so: the decorator `@req("J3068 9.7.5.1")` from `tests/reqtag.py` on a Python test, or a line
  `/* REQ: J3068 9.7.5.1 */` directly above a pair-bench scenario function. The requirement must exist in `oracle/requirements.py`;
  `tools/req_coverage.py` fails on a tag that names none (`UNKNOWN TAG`), and `test_req_coverage.py` runs it.
* A test of what the layer does that the standard does not settle carries no tag: it describes the implementation, it is not evidence about the
  standard.
* A new scenario: its function and an entry in the `SCENARIOS` table of `tests/pair/pair_main.c` (with a `/* REQ: ... */` line directly above the
  function if it shows a requirement), one sentence in `tests/pair/scenario_notes.json`, and one entry in `tests/test_pair_bench.py`: in its
  `SCENARIOS` list to run it on all three builds (with its arguments, if it takes any), or as the scenario of a `VARIANTS` entry, or in
  `WATCHDOG_SCENARIOS`. `PairBenchSweeps.test_scenario_list_is_complete` fails until it is in one of them, and `test_docs.py` until the sentence is
  there and `python3 -I tools/gen_docs.py` has been run.
* A variant is an entry of `VARIANTS`: `(name, [(file under lincp/, old text, new text)], scenario, arguments, expectation)`, where the expectation
  is `("fail", text of the check that must fail)`, `("pass", None)` or `("known", [texts])`; each old text must occur exactly once in its file.
* A known deviation is an entry of `KNOWN_DEVIATIONS`: `scenario: {text of the failing check: why}`. [CONFORMANCE.md](CONFORMANCE.md#known-deviations)
  lists it.

## What no host test shows

* That any register does on a part what the manual says: PLL lock, flag clearing, ADC timing, the watchdog period.
* The pin map against the board's netlist.
* Anything of a real CAN bus: the bit timing, the transceiver, a CAN controller's own behaviour, a vehicle's traffic and how it sleeps and wakes. No port
  has a CAN driver yet.
* The real length of the application's tick (measured on the XET256, [TIMING.md](TIMING.md#the-interrupt-budget)) and the real stack depth (not measured).
* Interoperation with other implementations' firmware on a real LIN bus. What a bench has shown of it is below; the suite does not repeat it.

## Runs on a bench

Two XET256 boards, an SE and an EV, joined by the pilot line that carries LIN, with bench builds (`--bench`: proximity checking off, Protocol Version 252 on) and **without mains voltage**: the
contactor was commanded and its command read on the console, but no current flowed. "Charging" below means this state: S2 and the contactor commanded closed. Not a conformance test, and not evidence for a row of [CONFORMANCE.md](CONFORMANCE.md).

**2026-12-22**, commit `3c370c6`: the version 2 EV against another implementation's SE for 10 minutes; version 2 on both sides with a 2-hour soak: no reset, time-out, restart or LIN error. The console's return
to the resident loader worked on both boards.

**2026-12-24 and 25**, commit `249caa2`, the last one on a bench ([Status](../README.md#status)):

| What | Result |
|---|---|
| version 2 EV with another implementation's SE; version 2 SE with another implementation's EV; version 2 on both | charging for 10 minutes each, no restart, no LIN error. Between the two version 2 nodes the certification and identification pages complete within 8 s; with the other implementation's SE they did not complete |
| five stops at the EV | the contactor opens after 0.02 to 0.06 s: at once, not after the current has ended, as that commit did it. The ordinary stop that waits for it came later |
| five stops at the SE, and an offer of 0 A | the contactor opens after 7.2 to 7.3 s (6 s for the EV's current to end, then S2) |
| the EV falls silent while charging | the contactor opens 2.0 s later; the SE starts over until the EV is back, then charging in 0.4 s |
| either node falls silent in version selection, or as Initialization begins | charging 0.4 to 0.5 s after it is back |
| each board reset three times while charging, one reset at a time | charging again 0.4 to 0.5 s after the board's start; the other side shows its information code |
| pilot voltage while charging and with S2 open (oscilloscope) | 6.3 V and 9.3 V |
| 10 minutes of LIN sleep | no break on the bus, and nobody woke; charging 0.6 s after the wake-up |
| soak, 2 hours, about 713 000 frames | no error counter changed on either side |
| a night: 289 wake-ups by the EV, 50 by the SE, 300 stops without sleep, six stretches of charging | charging again every time it was wanted, within 0.63 s; no restart. **The EV lost one received byte in 27 of the 339 wake-ups** ([why](TIMING.md#the-interrupt-budget)); the SE counted no error |

Not shown: anything under load or with mains voltage, the S12G96, a real vehicle or station, proximity, the inlet lock, channel B.
