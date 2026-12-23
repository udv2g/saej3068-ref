# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The requirement tags of the tests and the list they point at (oracle/requirements.py) fit together: tools/req_coverage.py ends with 0 and names no unknown tag,
no tag of a C test is written where the tool cannot see it, and the tool does fail on an unknown tag.

    python3 -I -m unittest discover -s tests -p "test_req_coverage.py"
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)


def coverage(root):
    return subprocess.run([sys.executable, "-I", os.path.join(root, "tools", "req_coverage.py")], cwd=root, capture_output=True, text=True)


class RequirementTags(unittest.TestCase):
    def test_every_tag_names_a_listed_requirement(self):
        r = coverage(ROOT)
        self.assertNotIn("UNKNOWN TAG", r.stdout)
        self.assertEqual(r.returncode, 0, r.stdout[-1500:] + r.stderr[-1500:])

    def test_every_c_tag_stands_where_the_tool_reads_it(self):
        """The tool reads a comment `REQ: ...` right above a `static void` function; one anywhere else would count for nothing."""
        for sub in ("host", "pair"):
            d = os.path.join(HERE, sub)
            for f in sorted(os.listdir(d)):
                if f.endswith(".c"):
                    with open(os.path.join(d, f), encoding="utf-8") as fh:
                        text = fh.read()
                    written = len(re.findall(r"/\*\s*REQ:", text))
                    read = len(re.findall(r"/\*\s*REQ:\s*([^*]+?)\s*\*/\s*\n?\s*static void (\w+)", text))
                    self.assertEqual(read, written, "%s/%s: a REQ comment that is not directly above its test" % (sub, f))

    def test_an_unknown_tag_fails(self):
        """A tag without its document, as one stood in pair_main.c until 2026-12-23."""
        with tempfile.TemporaryDirectory() as tmp:
            for d in ("tools", "oracle"):
                shutil.copytree(os.path.join(ROOT, d), os.path.join(tmp, d), ignore=shutil.ignore_patterns("__pycache__"))
            for d in ("host", "pair"):
                os.makedirs(os.path.join(tmp, "tests", d))
            with open(os.path.join(tmp, "tests", "pair", "x.c"), "w", encoding="utf-8") as fh:
                fh.write("/* REQ: J3068 9.4.1.2, 10.4.2.1 */\nstatic void sc_x(void) {}\n")
            r = coverage(tmp)
            self.assertIn("UNKNOWN TAG: 10.4.2.1", r.stdout)
            self.assertEqual(r.returncode, 1, r.stdout[-500:] + r.stderr[-500:])


if __name__ == "__main__":
    unittest.main()
