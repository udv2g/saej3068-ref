# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The documentation keeps up with the code.

  * every generated section (tools/gen_docs.py) is what the code gives today
  * every test file is described in docs/TESTING.md, every tool of the tree in docs/BUILDING.md, every function of hal.h has its own heading
    in docs/HAL.md, every pair-bench scenario has its sentence in tests/pair/scenario_notes.json (and no sentence names a scenario that is gone)
  * README.md leads to every document under docs/
"""
import json
import os
import re
import subprocess
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(ROOT, "tools"))
import gen_docs  # noqa: E402
import tree_files  # noqa: E402

TREE = tree_files.tree_files(ROOT)


def _read(rel):
    with open(os.path.join(ROOT, rel), encoding="utf-8") as fh:
        return fh.read()


class Generated(unittest.TestCase):
    def test_generated_sections_are_current(self):
        r = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "gen_docs.py"), "--check"], cwd=ROOT, capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_the_generators_find_what_they_read(self):
        self.assertEqual(len(gen_docs.hal_functions()), 22)
        self.assertGreater(len(gen_docs.scenarios()), 60)
        self.assertGreater(len(gen_docs.timers()), 15)
        self.assertIn("| T | 2 |", gen_docs.gen_pins())


class Coverage(unittest.TestCase):
    def test_every_test_file_is_described(self):
        text = _read("docs/TESTING.md")
        files = sorted(os.path.basename(p) for p in TREE if re.match(r"tests/test_\w+\.py$", p))
        self.assertEqual([f for f in files if "`%s`" % f not in text], [])

    def test_every_tool_is_described(self):
        text = _read("docs/BUILDING.md")
        tools = sorted(p for p in TREE if re.match(r"tools/[\w.]+\.(py|sh)$", p))
        self.assertEqual([t for t in tools if "`%s`" % t not in text], [])

    def test_every_hal_function_has_its_section(self):
        text = _read("docs/HAL.md")
        missing = [name for _half, name, _sig in gen_docs.hal_functions() if not re.search(r"^### %s$" % name, text, re.M)]
        self.assertEqual(missing, [])

    def test_every_scenario_has_its_sentence_and_no_other(self):
        notes = json.loads(_read("tests/pair/scenario_notes.json"))["scenarios"]
        names = [n for n, _r, _note in gen_docs.scenarios()]
        self.assertEqual([n for n in names if not notes.get(n)], [], "scenarios without a sentence in tests/pair/scenario_notes.json")
        self.assertEqual(sorted(set(notes) - set(names)), [], "sentences for scenarios that do not exist")

    def test_the_readme_leads_to_every_document(self):
        text = _read("README.md")
        docs = sorted(p for p in TREE if p.startswith("docs/") and p.endswith(".md"))
        self.assertEqual([d for d in docs if "(%s)" % d not in text], [])


if __name__ == "__main__":
    unittest.main()
