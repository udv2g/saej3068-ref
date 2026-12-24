<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware -->

# Contributing

Reports and changes are welcome: a disagreement with the standard, a defect, a port to another microcontroller, a test that is missing.

## Reporting

* **A disagreement with the standard:** give the clause number (`J3068 9.7.5.1`), what the standard requires in your words, and what the code
  does. Name the scenario or test that shows it, or say how to show it. Please do not paste the standard's text.
* **A defect:** give the commit, the command, and what it printed. For the pair bench, add the output of the scenario with `PAIR_VERBOSE=1`.
* **A port or a board:** see [docs/PORTING.md](docs/PORTING.md) first; open an issue before a large change, so that the seam can grow if it must.

## Changing the code

1. `python3 -I tools/open_stack.py fetch`, then `python3 -I -m unittest discover -s tests`. Everything must pass before and after your change.
2. Keep `lincp/` free of anything specific to one microcontroller or compiler: no register, no device header, no `#ifdef` for a part. The
   tests enforce it (`test_seam_structure.py`).
3. C90 with `<stdint.h>` and `<stdbool.h>`: declarations at the start of a block (the builds use `-Wdeclaration-after-statement`), no
   initialised writable data (set it in the file's `*_data_init()`; `test_init_data_audit.py` checks).
4. A change of behaviour that the standard decides needs a test that shows it. The test carries the requirement's tag (`@req(...)` or
   `/* REQ: ... */`), and the requirement goes in `oracle/requirements.py` if it is not there, as a short summary that keeps every condition of
   the clause, with its clause number.
5. If the change fixes a known deviation, remove it from `KNOWN_DEVIATIONS` in `tests/test_pair_bench.py`; the test fails until you do.
6. Run `python3 -I tools/gen_docs.py` and commit the documentation it updates. Update the hand-written documentation your change affects. The
   tests check the generated parts and the paths the documents name.
7. Run `python3 -I tools/tree_files.py scan`; it must report no hit.

## File headers

Every source file starts with the SPDX line `SPDX-License-Identifier: BSD-3-Clause` and its copyright line. A file ported from the first
reference implementation also says so in its header (`udv2g/saej3068-ref, commit 83b9ff0`). Never remove a copyright line; add yours to a file
you create. `test_provenance.py` checks the SPDX lines and that no chip-vendor or compiler-vendor notice enters the tree.

## What must not enter the tree

* the standards themselves, or passages copied from them: a requirement row is a clause number and a short summary (some existing rows and
  descriptions follow the standard's wording);
* any chip vendor's or compiler vendor's sources or headers (device headers, start-up and paging runtime, LIN packages, configuration-tool
  output): the registers and start-up here are written from the public manuals ([THIRD-PARTY.md](THIRD-PARTY.md));
* a copy of the open LIN stack: it is fetched at its pinned commit;
* anything `.gitignore` lists.

By contributing you agree that your contribution is licensed under the BSD 3-Clause License of this repository ([LICENSE](LICENSE)).
