<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware -->

# Building

There are three builds. **Host builds** check the application on your computer. The **pair bench** is a host program in which an SE and an EV
run against each other. The **firmware** is the S12G96 image. All commands run from the root of the tree.

## What you need

| For | Tools |
|---|---|
| everything | Python 3 (tested with 3.14), `git` (to fetch the open LIN stack), `patch` |
| host builds, pair bench, most tests | a C compiler called `cc` (clang or gcc; the builds use the address and undefined-behaviour sanitizers), `nm` |
| the S12G96 device data and its tests | `pdftotext` (poppler) and the MC9S12G reference manual |
| the firmware | an HC12/S12 C compiler and linker that accepts the generated linker parameter file (the reference used the vendor's HC12 compiler) |

Only macOS has been used so far. The builds use nothing specific to it except the RAM-sections build of the pair bench, which only the watchdog
reset tests need and which is macOS only.

## The open LIN stack

```sh
python3 -I tools/open_stack.py fetch                  # from GitHub: the pinned commit, exported into open-lincp-stack/
python3 -I tools/open_stack.py fetch --from DIR       # the same from a local clone (or another URL) that holds the commit
python3 -I tools/open_stack.py check                  # is open-lincp-stack/ the pinned commit with its patches intact?
```

`tools/open_stack.py` pins one commit of [udv2g/open-lincp-stack](https://github.com/udv2g/open-lincp-stack) (`REV`). `fetch` gets exactly that
commit (a shallow fetch into a temporary bare repository, then `git archive`), checks the archive's paths, writes it to `open-lincp-stack/`
and records the commit in `open-lincp-stack/.ARCHIVE-REV`. `check` verifies that file, the parts this tree uses, and every patch against the
stack's own `patches/SHA256SUMS`. Every build calls the same check first and stops if it fails. To move to another commit of the stack, change
`REV`, fetch, and run the whole test suite. The host builds notice the new commit and rebuild the patched core.

## Host builds

```sh
sh tools/build_host.sh se          # host/build/se/test_seam: the SE application on the host port, with C-level checks
sh tools/build_host.sh ev
host/build/se/test_seam
```

`build_host.sh` makes the patched core once (`host/core/`, with `tools/open_stack.py core`), generates the role's LIN configuration
(`lingen`, then `tools/frames_json_to_ids_h.py`, then `tools/lin_cfg_split_init.py`), and compiles the core, the generated tables, `lincp/`, the
host port and `tests/host/test_seam.c` with the sanitizers. `lincp/` is compiled with `-Wall -Wextra -Wdeclaration-after-statement`.
`sh tools/syntax_all.sh` checks every source of both roles for syntax alone.

## The pair bench

```sh
python3 -I tools/build_pair.py                     # host/build/pair/pair_bench
python3 -I tools/build_pair.py --driver real       # host/build/pair_real/pair_bench (the open S12 SCI port on register models)
python3 -I tools/build_pair.py --no-sanitize       # faster to run, for long sweeps
```

[TESTING.md](TESTING.md#the-pair-bench) explains what it runs.

## The S12G96 firmware

The tree does not depend on one compiler or IDE. `tools/s12g96_build.py` writes everything a build needs and judges what the compiler produced.
The project file is yours to make.

### 1. Prepare

```sh
python3 -I tools/s12g96_build.py prepare se OUT_SE      # or: prepare ev OUT_EV       [--stack 0x400]
```

writes into the output directory:

| Output | What it is |
|---|---|
| `gen/` | the role's generated LIN configuration: `lin_cfg.c/.h`, `lin_app_names.h`, `frames.json`, `lincp_frame_ids_gen.h` |
| `LIN_Open/core/` | the open LIN core with the stack's patches applied |
| `LIN_Open/port/` | the open S12 SCI port: `s12-sci/`, `common/engine/`, `common/hal/`, `shims/hc12/` |
| `LIN_Open/LICENSE`, `LIN_Open/THIRD-PARTY.md` | the stack's licence and notices, which travel with every copy |
| `LIN_Open/SOURCE.json` | the repository, the commit, the patches and the SHA-256 of every file copied |
| `fw.prm` | the linker parameter file: placement (code banked, constants and interrupt routines unpaged, no copy-down), the stack, the reset entry, **every** vector of the part (`ports/s12g96/link/vectors.json`; unused ones to the trap) |
| `s12g96_layout.h` | the stack's size and top, from the same numbers as `fw.prm` |
| `manifest.json` | compiler-neutral: the role, the sources (from the tree, `sources_repo`, and from the output, `sources_outdir`), the include directories in order (`include_repo`, `include_outdir`), the defines, the parameter file, the entry, the expected vectors, the open stack's repository and commit |

The build is one LIN interface (`CH_A_ONLY`); the EV role adds `EV_CONFIG`. **Include order matters**: `include_outdir` lists the port's
directories in the order of the open LIN stack's port contract (its `docs/PORT-CONTRACT.md`, row P4), then `gen`, then the core's `include`.

### 2. Compile and link

Make a project from `manifest.json`: every source of both lists, the include directories in their order (the tree's first), the defines, `fw.prm` as
the linker parameter file, and the HC12 shim directory (`LIN_Open/port/shims/hc12`) on the **system** include path so that `<stdint.h>` and
`<stdbool.h>` resolve to it. Banked memory model. No start-up file, no vendor paging runtime and no device header: the entry is `lincp_reset`
(`ports/s12g96/src/s12g96_reset.c`), and the registers are ours.

### 3. Gate

```sh
python3 -I tools/s12g96_build.py gate --log BUILD.log --map PROJECT.map --manifest OUT_SE/manifest.json
```

The gate fails, listing every violation, on:

* any error, or a build not reported as successful;
* any initialised writable data: the linker's "no copy-down created" message (L1981), a `.data` or copy-down section;
* a warning that is not on the short list of understood ones, and **any** diagnostic from the port's own files;
* a vector missing, wrong, unexpected, or pointing outside unpaged ROM; the reset vector and entry not as the manifest says;
* the stack not as configured;
* sizes beyond `ports/s12g96/data/budget.json` ([the port's README](../ports/s12g96/README.md#memory)).

`python3 -I tools/s12g96_build.py extract-map PROJECT.map OUT.txt` keeps the three parts of a map a review needs, without paths;
`python3 -I tools/cw_check_log.py BUILD.log --extract OUT` does the same for the log. `tests/data/` holds such extracts of the real builds of
2026-11-21 to 2026-11-25, which `test_s12g96_build.py` and `test_cw_log.py` judge.

## The S12G96 device data

`ports/s12g96/include/s12g96_regs.h`, `s12g96_bits.h`, `s12g96_device.h`, `ports/s12g96/data/*.json` and `ports/s12g96/link/s12g96_segments.prm.inc`
are generated from the text of the public MC9S12G reference manual and checked against it. They are committed; you only need to make them again
if you change the typed tables in the generators.

```sh
pdftotext -layout MC9S12GRMV1.pdf std/MC9S12GRMV1.txt
python3 -I tools/gen_s12g96_device.py std/MC9S12GRMV1.txt ports/s12g96
python3 -I tools/gen_s12g96_regs.py std/MC9S12GRMV1.txt ports/s12g96
python3 -I tools/gen_s12g96_bits.py std/MC9S12GRMV1.txt ports/s12g96
```

Each register and field is reported CONFIRMED (found where the table says), UNCONFIRMED or CONTRADICTED; the tests require no contradiction.

## The XET256 firmware

`ports/s12xet256/` builds the same way: `python3 -I tools/s12xet256_build.py prepare se|ev OUTDIR [--pilot-detect pp2] [--pe3-high] ...`, then the compiler, then
`gate`, then `image`, which writes the S-records in the one form the board's resident loader takes. Its device data comes from the MC9S12XE manual:

```sh
pdftotext -layout MC9S12XEP100RMV1.pdf std/MC9S12XEP100RMV1.txt
python3 -I tools/gen_s12xet256_device.py std/MC9S12XEP100RMV1.txt ports/s12xet256
python3 -I tools/gen_s12xet256_regs.py std/MC9S12XEP100RMV1.txt ports/s12xet256
python3 -I tools/gen_s12xet256_bits.py std/MC9S12XEP100RMV1.txt ports/s12xet256
```

For the first two-board bench, use `prepare se|ev OUTDIR --bench`: prox checking off, the bench boards' pilot detectors (SE on PP1, EV on PP2), every
other board option at its default. [The port's README](../ports/s12xet256/README.md#building) has the board, the loader's rules, the start-up and
what remains on a part.

## The tools

| Tool | Purpose |
|---|---|
| `tools/open_stack.py` | fetch, check, patch and assemble the pinned open LIN stack |
| `tools/build_host.sh` | the host build of one role with the seam test |
| `tools/build_pair.py` | the pair bench |
| `tools/syntax_all.sh` | syntax check of every source, both roles |
| `tools/s12g96_build.py` | `prepare`, `gate` and `extract-map` for the S12G96 firmware |
| `tools/gen_s12g96_prm.py` | composes the linker parameter file (called by `prepare`) |
| `tools/gen_s12g96_device.py`, `tools/gen_s12g96_regs.py`, `tools/gen_s12g96_bits.py` | the S12G96 device data from the manual's text |
| `tools/s12xet256_build.py` | `prepare`, `gate`, `image` and `extract-map` for the XET256 firmware |
| `tools/gen_s12xet256_prm.py` | the XET256's linker parameter file: placement, the loader's marker word, the vector table at IVBR 0x7F |
| `tools/gen_s12xet256_device.py`, `tools/gen_s12xet256_regs.py`, `tools/gen_s12xet256_bits.py` | the XET256 device data from the manual's text |
| `tools/s12x_loader_image.py` | `make` and `check` an image in the XET256 loader's form (S2, global addresses, 32-byte records) |
| `tools/cw_check_log.py` | judges a compiler log (used by the gate) |
| `tools/frames_json_to_ids_h.py` | the generated frame identifiers as a header, for the compile-time guard |
| `tools/lin_cfg_split_init.py` | the generated frame data as a ROM image plus an init function (no copy-down) |
| `tools/check_app_names.py` | every LIN signal accessor the application uses exists in the generated configuration |
| `tools/dump_initial_values.py` | the bytes of every initialised object, for `tests/data/initial_values_*.json` |
| `tools/req_coverage.py` | which requirement has which test |
| `tools/req_gaps.py` | the standards' numbered requirements without a row or a test (needs the standards' text in `std/`) |
| `tools/gen_docs.py` | the generated sections of the documentation |
| `tools/tree_files.py` | the files of the tree, the content rules, the export |
| `tools/port_slice.py` | the one-time mechanical step that copied the reference's sources into `lincp/` (kept as the record; not part of any build) |
