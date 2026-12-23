<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware -->

# The pair bench

The supply-equipment (SE) role and the electric-vehicle (EV) role of `lincp/` in one process, on one virtual LIN bus and one modelled pilot line, judged against
the standard's tables as typed in `oracle/`.

```
python3 -I tools/build_pair.py                  # host/build/pair/pair_bench       the bus model's own LIN driver functions
python3 -I tools/build_pair.py --driver real    # host/build/pair_real/pair_bench  the open core's S12 SCI port on register-level models, one per node
python3 -I tools/build_pair.py --driver real --port s12xet256   # host/build/pair_real_xet256/pair_bench  the same with the XET256 port's glue, on its model
python3 -I tools/build_pair.py --ram-sections --out host/build/pair_ram   # macOS only: each role's RAM in sections of its own (the watchdog_reset_* scenarios)
host/build/pair/pair_bench list                 # the scenarios
host/build/pair/pair_bench <scenario> [numbers] # PAIR_VERBOSE=1: what the nodes did and said; PAIR_FRAMES_FROM_MS=n: the wire from then on
python3 -I -m unittest discover -s tests -p "test_pair_bench.py"
```

## How it is put together

* **Two roles in one process.** Both roles are the same sources with a different configuration, so their global names clash. `tools/build_pair.py` compiles each
  source to assembly, gives every global name a role defines the role's prefix (`se_`, `ev_`), and assembles. A C-level rename does not work: the layer builds
  `l_u8_rd_LI0_<signal>` names by token pasting. What a role calls and does not define (libc, the sanitizer runtime, the bus model) stays shared.
* **`pair_node.c`** is one node's harness (compiled once per role): reset, init, tick, main step, the pilot edge and window entry points, the console, a few reads
  of the layer's state. **`pair_main.c`** is the bench: the plant (pilot line, plug-in, ticks at their own phases, 10 us steps), the wire checks, the scenarios.
* **The bus** is the open LIN stack's `tests/bench/vbus.c` (from `open-lincp-stack/`, the export of the commit `tools/open_stack.py` pins). With `--driver real` each
  node also has its own copy of the stack's
  register-level model (`tests/ports/s12-sci/sim/sim.c`): the open core's S12 SCI port runs on it exactly as it is built for the S12G96 (the EV's interface is
  on SCI1 only so that both nodes can share the bus model, whose hardware instance is the SCI number). With `--port s12xet256` the glue is the XET256 port's,
  on that part's model (the SE on SCI0, the EV on SCI1). A new port's LIN glue joins the bench as an entry of `PORTS` in `tools/build_pair.py` (its directory
  and its configuration header); a class like `PairBenchXet256Driver` in `tests/test_pair_bench.py` runs the main list on it.
* **What the checks compare with** is `oracle/j3068_frames.py` (identifiers, publishers) and `oracle/j3068_layouts.py` (where each signal lies, the values of the
  status signals, the frames of each schedule), typed from the standards. A scenario with a `REQ:` line above it shows those requirements
  (`tools/req_coverage.py` lists which requirement has which test); a scenario without one describes what the ported layer does.
* **Known deviations.** Where the layer does something the standard does not allow, `tests/test_pair_bench.py` lists the failing check in `KNOWN_DEVIATIONS`
  with the reason. The test passes while exactly those checks fail and fails when one stops failing, so a fixed defect has to leave the list.
* **Variants.** The test also builds the layer with one line changed (a mutant the bench must catch, or a peer that does something the standard has a rule for)
  and runs the scenario that is meant to see it.

## What it does not show

No port's HAL, pin, cycle count or stack depth is in it. The RTI-pass scenario (`rti_pass_budget`) gives the length the application's periodic pass may
have before the LIN session fails (about 460 us with the models' latencies); the pass's real length is a measurement on the part. The pilot levels are exact, one
cord rating is used, there is no lock, no second channel and no load-current model.
