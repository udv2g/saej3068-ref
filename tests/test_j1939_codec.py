# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The conversions of j1939/j1939_codec.c: identifiers, NAME, received numbers, currents, voltage and frequency.

  * against values typed here from the standards' rules, and against the rules written a second time in Python, over every 8-bit and 16-bit input
  * with a 16-bit int: the compiler evaluates the same source as constant expressions for a target that has one (clang only), where a shift that loses
    bits or overflows an int is an error or a wrong value. No test runs on a big-endian processor; the code never looks at a number's bytes in memory,
    which test_no_view_of_memory_as_a_number checks.

    python3 -I -m unittest discover -s tests -p "test_j1939_codec.py"
"""
import os
import random
import re
import shutil
import subprocess
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
CC = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")
CLANG = shutil.which("clang")
CODEC = os.path.join(ROOT, "j1939", "j1939_codec.c")

NONE, ERROR = "none", "error"


def _read(path):
    with open(path, encoding="utf-8") as fh:
        return fh.read()


def has_16_bit_int():
    if not CLANG:
        return False
    r = subprocess.run([CLANG, "--target=msp430", "-x", "c++", "-std=c++20", "-fsyntax-only", "-"], input="static_assert(sizeof(int) == 2);", capture_output=True, text=True)
    return r.returncode == 0


def to_lin(raw, size):
    """What a received number of `size` bytes becomes: the rule, from its most significant byte."""
    top = raw >> (8 * (size - 1))
    if top <= 0xFA:
        return raw
    return 0xFE << (8 * (size - 1)) if top == 0xFE else (1 << (8 * size)) - 1


def current(raw):
    return 255 if raw > 0xFAFF else min(250, -(-raw // 16))


@unittest.skipUnless(CC, "needs a C compiler")
class Codec(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.mkdtemp(prefix="j1939codec-")
        cls.exe = os.path.join(cls.tmp, "codec")
        r = subprocess.run([CC, "-std=c99", "-Wall", "-Wextra", "-Wconversion", "-Werror", "-fsanitize=address,undefined", "-I" + os.path.join(ROOT, "j1939"),
                            os.path.join(HERE, "j1939", "test_j1939_codec.c"), CODEC, "-o", cls.exe], capture_output=True, text=True)
        if r.returncode != 0:
            shutil.rmtree(cls.tmp, True)
            raise AssertionError(r.stderr)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, True)

    def calls(self, lines):
        r = subprocess.run([self.exe], input="\n".join(lines) + "\n", capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stdout[-300:] + r.stderr[-2000:])
        out = r.stdout.splitlines()
        self.assertEqual(len(out), len(lines))
        return out

    def check(self, table):
        """table: (call, expected line)"""
        got = self.calls([call for call, _want in table])
        self.assertEqual([(c, g) for (c, w), g in zip(table, got) if g != w], [])

    def numbers(self, function, inputs, rule):
        got = self.calls(["%s %X" % (function, x) for x in inputs])
        self.assertEqual([(hex(x), g) for x, g in zip(inputs, got) if int(g, 16) != rule(x)][:10], [])

    # ---- identifiers

    def test_identifiers(self):
        # typed by hand: priority, PGN, destination, source -> identifier
        self.check([("id_build 6 EE00 FF 82", "18EEFF82"),       # address claim
                    ("id_build 6 EE00 FF FE", "18EEFFFE"),
                    ("id_build 6 EA00 27 82", "18EA2782"),       # request
                    ("id_build 6 E800 FF 83", "18E8FF83"),       # acknowledgment
                    ("id_build 6 8000 49 82", "18804982"),       # PGN 32768, to one unit
                    ("id_build 6 FED6 27 82", "18FED682"),       # PGN 65238: a destination has no place in it
                    ("id_build 3 F000 27 82", "CF00082"),        # format 240: the first without a destination
                    ("id_build 3 EF00 27 82", "CEF2782"),        # format 239: the last with one
                    ("id_build 0 0 0 0", "0"),
                    ("id_build 7 3FFFF FF FF", "1FFFFFFF"),
                    ("id_build 6 1FED6 0 82", "19FED682"),       # the page bits
                    ("id_parse 18EEFF82", "6 EE00 FF 82"),
                    ("id_parse 18EA2782", "6 EA00 27 82"),
                    ("id_parse 18FED682", "6 FED6 FF 82"),
                    ("id_parse CEF2782", "3 EF00 27 82"),
                    ("id_parse CF00082", "3 F000 FF 82"),
                    ("id_parse 1FFFFFFF", "7 3FFFF FF FF"),
                    ("id_parse 19802782", "6 18000 27 82"),
                    ("id_parse FFFFFFFF", "7 3FFFF FF FF")])     # only 29 bits count

    def test_identifiers_there_and_back(self):
        rnd = random.Random(1939)
        ids = [rnd.randrange(1 << 29) for _ in range(5000)]
        parsed = self.calls(["id_parse %X" % i for i in ids])
        back = self.calls(["id_build " + p for p in parsed])
        self.assertEqual([int(b, 16) for b in back], ids)

    # ---- NAME

    def test_name(self):
        def packed(manufacturer, identity, inlet):
            """Field by field from the most significant one, as J1939-81 lists them."""
            v = 0
            for bits, value in ((1, 1), (3, 0), (4, 0), (7, 0), (1, 0), (8, 86), (5, inlet), (3, 0), (11, manufacturer), (21, identity)):
                v = (v << bits) | value
            return v.to_bytes(8, "little").hex().upper()
        table = [("name 555 A5C3 0", "C3A5A0AA00560080"), ("name 555 A5C3 1", "C3A5A0AA08560080"), ("name 0 0 0", "0000000000560080"),
                 ("name 7FF 1FFFFF 1F", "FFFFFFFFF8560080"), ("name 1 0 0", "0000200000560080"),
                 ("name FFFF FFFFFFFF 0", "FFFFFFFF00560080")]                   # a value too wide does not reach its neighbour
        rnd = random.Random(81)
        for _ in range(2000):
            m, i, n = rnd.randrange(1 << 11), rnd.randrange(1 << 21), rnd.randrange(2)
            table.append(("name %X %X %X" % (m, i, n), packed(m, i, n)))
        self.check(table)

    def test_name_order(self):
        rnd = random.Random(82)
        pairs = [(0, 1), (1, 0), (0, 0), (1 << 63, 1), (0xFF, 0x100), (0x0100000000000000, 0x00FFFFFFFFFFFFFF), ((1 << 64) - 1, (1 << 64) - 2)]
        for _ in range(2000):
            a = rnd.randrange(1 << 64)
            pairs.append((a, a ^ (rnd.randrange(1, 256) << (8 * rnd.randrange(8)))))    # one byte differs
        self.check([("compare %s %s" % (a.to_bytes(8, "little").hex(), b.to_bytes(8, "little").hex()), str((a > b) - (a < b))) for a, b in pairs])

    # ---- numbers in a frame

    def test_numbers_are_least_significant_byte_first(self):
        self.check([("get8 0102030405060708 1", "1"), ("get8 0102030405060708 8", "8"), ("get16 0102030405060708 1", "201"), ("get16 0102030405060708 7", "807"),
                    ("get24 0102030405060708 4", "60504"), ("get24 0102030405060708 6", "80706"), ("get32 0102030405060708 5", "8070605"),
                    ("get16 80FF 1", "FF80"), ("get24 8080FF 1", "FF8080"), ("get32 808080FF 1", "FF808080"),
                    ("put16 1 1234", "3412EEEEEEEEEEEE"), ("put16 7 1234", "EEEEEEEEEEEE3412"), ("put24 6 123456", "EEEEEEEEEE563412"),
                    ("put24 1 FF8001", "0180FFEEEEEEEEEE")])

    def test_a_frame_too_short_gives_not_available(self):
        table = []
        for bytes_, name in ((1, "get8"), (2, "get16"), (3, "get24"), (4, "get32")):
            for n in range(0, 9):
                frame = bytes(range(1, n + 1))
                for first in range(0, 12):
                    inside = first >= 1 and first + bytes_ - 1 <= n
                    want = int.from_bytes(frame[first - 1:first - 1 + bytes_], "little") if inside else (1 << (8 * bytes_)) - 1
                    table.append(("%s %s %X" % (name, frame.hex() or "-", first), "%X" % want))
        self.check(table)

    def test_received_numbers(self):
        # typed by hand: the ends of each range
        self.check([("lin8 FA", "FA"), ("lin8 FB", "FF"), ("lin8 FD", "FF"), ("lin8 FE", "FE"), ("lin8 FF", "FF"),
                    ("lin16 0", "0"), ("lin16 FAFF", "FAFF"), ("lin16 FB00", "FFFF"), ("lin16 FDFF", "FFFF"), ("lin16 FE00", "FE00"), ("lin16 FEFF", "FE00"),
                    ("lin16 FF00", "FFFF"), ("lin16 FFFF", "FFFF"),
                    ("lin24 FAFFFF", "FAFFFF"), ("lin24 FB0000", "FFFFFF"), ("lin24 FDFFFF", "FFFFFF"), ("lin24 FE1234", "FE0000"), ("lin24 FF0000", "FFFFFF"),
                    ("lin24 12FA0000", "FA0000"),
                    ("lin32 FAFFFFFF", "FAFFFFFF"), ("lin32 FB000000", "FFFFFFFF"), ("lin32 FE123456", "FE000000"), ("lin32 FF000000", "FFFFFFFF")])
        self.numbers("lin8", range(256), lambda x: to_lin(x, 1))
        self.numbers("lin16", range(65536), lambda x: to_lin(x, 2))
        self.numbers("lin24", range(0, 1 << 24, 251), lambda x: to_lin(x, 3))
        self.numbers("lin32", range(0, 1 << 32, 65521), lambda x: to_lin(x, 4))

    def test_the_standards_example(self):
        """350 V, 100 A, 100 % and 70 % as a vehicle sends them are the bytes of page 104 in the standard's example."""
        frame_61584 = "FFFFFFFF581BD084"            # bytes 5-6 voltage, bytes 7-8 current
        page = b"".join(int(self.calls(["lin16 " + self.calls(["get16 %s %X" % (frame_61584, first)])[0]])[0], 16).to_bytes(2, "little") for first in (5, 7))
        page += bytes(int(self.calls(["lin8 " + self.calls(["get8 %s %X" % (frame, first)])[0]])[0], 16) for frame, first in (("FA", 1), ("FFFFFFFFAF", 5)))
        self.assertEqual(page.hex().upper(), "581BD084FAAF")

    # ---- currents, voltage, frequency

    def test_present_current(self):
        self.check([("current 0", "0"), ("current 1", "1"), ("current 10", "1"), ("current 11", "2"), ("current 12", "2"),        # 1.1 A is not 1 A
                    ("current FA0", "FA"), ("current FA1", "FA"), ("current 1000", "FA"), ("current FAFF", "FA"),                # 256 A is 250
                    ("current FB00", "FF"), ("current FE00", "FF"), ("current FEFF", "FF"), ("current FF00", "FF"), ("current FFFF", "FF")])
        self.numbers("current", range(65536), current)

    def test_limits(self):
        self.check([("limit 0", "0"), ("limit 1", "10"), ("limit 20", "200"), ("limit FA", "FA0"), ("limit FB", "0"), ("limit FF", "0")])
        self.numbers("limit", range(256), lambda a: 16 * a if a <= 250 else 0)

    def test_voltage(self):
        self.check([("voltage 0", "0"), ("voltage 4B0", "960"), ("voltage 2710", "4E20"), ("voltage 2711", "FFFF"), ("voltage 8000", "FFFF"), ("voltage FFFF", "FFFF")])
        self.numbers("voltage", range(65536), lambda v: 2 * v if v <= 10000 else 0xFFFF)

    def test_frequency(self):
        self.numbers("frequency", range(256), lambda f: {1: 0, 2: 2}.get(f, 0xFF))


class SixteenBitInt(unittest.TestCase):
    def test_no_view_of_memory_as_a_number(self):
        """No cast to a pointer, no union, no library copy in j1939/: nothing there can depend on the byte order or on alignment."""
        found = []
        folder = os.path.join(ROOT, "j1939")
        for f in sorted(os.listdir(folder)):
            text = re.sub(r"/\*.*?\*/", " ", _read(os.path.join(folder, f)), flags=re.S)
            found += ["%s: %s" % (f, m.group(0)) for m in re.finditer(r"\(\s*(?:const\s+)?\w+\s*\*+\s*\)\s*[&\w]|\bunion\b|\bmem\w+\s*\(", text)]
        self.assertEqual(found, [])

    @unittest.skipUnless(has_16_bit_int(), "needs clang with a target that has a 16-bit int")
    def test_the_codec_with_a_16_bit_int(self):
        code = re.sub(r"(?m)^(?:static )?((?:uint\d+_t|int8_t|void|bool) \w+\([^;{]*\) \{)", r"constexpr \1", _read(CODEC))
        header = re.sub(r"(?m)^((?:uint\d+_t|int8_t|void|bool) +\w+\([^;]*\);)", r"constexpr \1", _read(CODEC[:-1] + "h"))
        code = code.replace('#include "j1939_codec.h"', header)
        self.assertEqual(code.count("constexpr"), 2 * 18 + 3, "every function of the codec is evaluated by the compiler")
        cases = ["sizeof(int) == 2",
                 "j1939_id_build(6, 0xEE00, 0xFF, 0x82) == 0x18EEFF82UL", "j1939_id_build(7, 0x3FFFF, 255, 255) == 0x1FFFFFFFUL",
                 "j1939_id_build(6, 0xEF00, 0xFF, 0x82) == 0x18EFFF82UL",
                 "parsed(0x18EEFF82UL, 6, 0xEE00, 0xFF, 0x82)", "parsed(0x1FFFFFFFUL, 7, 0x3FFFFUL, 0xFF, 0xFF)",
                 "named(0x555, 0xA5C3, 1, 0xC3, 0xA5, 0xA0, 0xAA, 0x08)", "named(0x7FF, 0x1FFFFF, 31, 0xFF, 0xFF, 0xFF, 0xFF, 0xF8)",
                 "j1939_get16(high, 8, 1) == 0xFFFEU", "j1939_get24(high, 8, 1) == 0xFDFFFEUL", "j1939_get32(high, 8, 1) == 0xFCFDFFFEUL", "j1939_get16(high, 1, 1) == 0xFFFFU",
                 "put24(0x81FF80UL, 0x80, 0xFF, 0x81)"]
        for x in (0, 1, 0x7FFF, 0x8000, 0xFAFF, 0xFB00, 0xFE00, 0xFEFF, 0xFFFF):
            cases += ["j1939_to_lin16(0x%XU) == 0x%XU" % (x, to_lin(x, 2)), "j1939_current_to_lin(0x%XU) == %dU" % (x, current(x))]
        for x in (0x7FFFFF, 0x800000, 0xFAFFFF, 0xFB0000, 0xFE0001, 0xFFFFFF):
            cases.append("j1939_to_lin24(0x%XUL) == 0x%XUL" % (x, to_lin(x, 3)))
        for x in (0x7FFFFFFF, 0xFAFFFFFF, 0xFB000000, 0xFE000001):
            cases.append("j1939_to_lin32(0x%XUL) == 0x%XUL" % (x, to_lin(x, 4)))
        cases += ["j1939_limit_from_amps(250) == 4000U", "j1939_limit_from_amps(251) == 0U", "j1939_voltage_from_lin(10000) == 20000U",
                  "j1939_voltage_from_lin(0x8001U) == 0xFFFFU", "j1939_to_lin8(0xFB) == 0xFFU", "j1939_frequency_from_lin(2) == 2U"]
        code += """
constexpr uint8_t high[8] = { 0xFE, 0xFF, 0xFD, 0xFC, 0, 0, 0, 0 };
constexpr bool parsed(uint32_t id, uint8_t priority, uint32_t pgn, uint8_t dest, uint8_t source) {
  j1939_id_t p{};
  j1939_id_parse(id, &p);
  return p.priority == priority && p.pgn == pgn && p.dest == dest && p.source == source;
}
constexpr bool named(uint16_t m, uint32_t i, uint8_t inlet, uint8_t b1, uint8_t b2, uint8_t b3, uint8_t b4, uint8_t b5) {
  uint8_t n[8] = {};
  j1939_name_build(n, m, i, inlet);
  return n[0] == b1 && n[1] == b2 && n[2] == b3 && n[3] == b4 && n[4] == b5 && n[5] == 86 && n[6] == 0 && n[7] == 0x80 && j1939_name_compare(n, high) > 0;
}
constexpr bool put24(uint32_t v, uint8_t b1, uint8_t b2, uint8_t b3) {
  uint8_t d[3] = {};
  j1939_put24(d, 1, v);
  return d[0] == b1 && d[1] == b2 && d[2] == b3;
}
""" + "".join('static_assert(%s, "%s");\n' % (c, c) for c in cases)
        with tempfile.TemporaryDirectory() as tmp:
            path = os.path.join(tmp, "codec.cc")
            with open(path, "w", encoding="utf-8") as fh:
                fh.write(code)
            r = subprocess.run([CLANG, "--target=msp430", "-ffreestanding", "-std=c++20", "-Wall", "-Wextra", "-Werror", "-fsyntax-only", path], capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stderr[-3000:])


if __name__ == "__main__":
    unittest.main()
