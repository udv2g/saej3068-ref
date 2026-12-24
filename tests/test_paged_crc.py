# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The CRC routine of the paged exchanges (lincp/src/paged_crc.c) against the standard's worked example and against Python's zlib.crc32, which shares no code with it.

    python3 -I -m unittest discover -s tests -p "test_paged_crc.py"
"""
import os
import random
import shutil
import subprocess
import sys
import tempfile
import unittest
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
from reqtag import req  # noqa: E402
CC = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")
# J3068/1 7.3.1.2, the example: an EV in the data stage that sends pages 104 and 105 only; its CRC is 74BC80FD
EXAMPLE = [bytes.fromhex("68581BD084FAAFFF"), bytes.fromhex("694871127AAFFFFF")]
EXAMPLE_CRC = 0x74BC80FD


@unittest.skipUnless(CC, "needs a C compiler")
class PagedCrc(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.mkdtemp(prefix="pagedcrc-")
        cls.exe = os.path.join(cls.tmp, "paged_crc")
        r = subprocess.run([CC, "-std=c99", "-Wall", "-Wextra", "-Werror", "-fsanitize=undefined", "-I" + os.path.join(ROOT, "lincp", "include"),
                            os.path.join(HERE, "host", "test_paged_crc.c"), os.path.join(ROOT, "lincp", "src", "paged_crc.c"), "-o", cls.exe], capture_output=True, text=True)
        if r.returncode != 0:
            shutil.rmtree(cls.tmp, True)
            raise AssertionError(r.stderr)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, True)

    def crc_pages(self, cycles):
        text = "".join("".join(p.hex() + "\n" for p in c) + "end\n" for c in cycles)
        r = subprocess.run([self.exe], input=text, capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        return [line.split() for line in r.stdout.splitlines()]

    @req("J3068/1 7.3.1.1", "J3068/1 6.2.1")
    def test_the_standards_example(self):
        self.assertEqual(zlib.crc32(b"".join(EXAMPLE)), EXAMPLE_CRC)
        self.assertEqual(self.crc_pages([EXAMPLE]), [["FD80BC74FFFFFF", "11"]])   # byte A is the least significant

    @req("J3068/1 7.3.1.1", "J3068/1 7.4.1.1")
    def test_against_zlib(self):
        rnd = random.Random(3068)
        cycles = [[bytes(rnd.randrange(256) if i else rnd.randrange(1, 251) for i in range(8)) for _ in range(n)] for n in list(range(1, 48)) + [250]]
        want = [[zlib.crc32(b"".join(c)).to_bytes(4, "little").hex().upper() + "FFFFFF", "11"] for c in cycles]
        self.assertEqual(self.crc_pages(cycles), want)


if __name__ == "__main__":
    unittest.main()
