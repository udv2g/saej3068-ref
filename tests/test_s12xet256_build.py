# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The XET256 firmware's build helper (tools/s12xet256_build.py) and the loader image (tools/s12x_loader_image.py).

The port's vendor builds (2026-12-19, 2026-12-22) are not kept as fixtures: the gate is shown on a map written here in the linker's map format (the
S12G96's real maps, tests/data/cw_p*_map.txt, show that format), and the image tool on S-records written here in the forms a banked S12X link writes."""
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(ROOT, "tools"))
import open_stack  # noqa: E402
import s12x_loader_image as img  # noqa: E402
import s12xet256_build as build  # noqa: E402

READY = bool(shutil.which("patch") and not open_stack.problems())


def srec(kind, addr, data):
    alen = {"S1": 2, "S2": 3}[kind]
    body = bytes([alen + len(data) + 1]) + addr.to_bytes(alen, "big") + bytes(data)
    return kind + (body + bytes([0xFF - (sum(body) & 0xFF)])).hex().upper()


def linker_output(marker=True, table=True, extra=()):
    """S-records as a banked link writes them: code in page 0xFA (PPAGE:offset form), unpaged code at 0xC000 and 0x4000 (local, S1), the vector table
    at 0x7F10-0x7FFF (local), the marker word at 0xE7DE."""
    recs = [srec("S2", 0xFA8000, range(0x40)), srec("S2", 0xFA8040, [0x11] * 5), srec("S1", 0xC000, [0xC0] * 20), srec("S1", 0x4000, [0x40] * 3)]
    if table:
        words = []
        for _ in range(0x7F10, 0x8000, 2):
            words += [0xC0, 0x00]
        for i in range(0, len(words), 16):
            recs.append(srec("S1", 0x7F10 + i, words[i:i + 16]))
    if marker:
        recs.append(srec("S1", 0xE7DE, [0xAB, 0xCD]))
    recs += list(extra)
    return "\n".join(["S0030000FC"] + recs + ["S9030000FC"]) + "\n"


class LoaderImage(unittest.TestCase):
    def test_make_writes_32_byte_aligned_global_records_that_keep_every_byte(self):
        text, mem = img.make(linker_output())
        recs = img.parse(text)
        self.assertEqual({k for k, _a, _d in recs}, {"S2", "S8"})
        for kind, addr, data in recs:
            if kind == "S2":
                self.assertEqual((len(data), addr % 32), (32, 0))
                self.assertGreaterEqual(addr, 0x7E8000)
        back = img.memory_of(recs)
        for g, b in mem.items():
            self.assertEqual(back[g], b, hex(g))
        self.assertEqual(set(back) - set(mem), {g for g in back if back[g] == 0xFF} - set(mem), "padding is 0xFF only")
        # the address forms: PPAGE 0xFA offset 0x8000 is global 0x7E8000; local 0xC000 is 0x7FC000; 0x4000 is 0x7F4000; the marker 0xE7DE is 0x7FE7DE
        self.assertEqual((back[0x7E8000], back[0x7E8001], back[0x7E8040], back[0x7FC000], back[0x7F4000]), (0x00, 0x01, 0x11, 0xC0, 0x40))
        self.assertEqual((back[0x7FE7DE], back[0x7FE7DF]), (0xAB, 0xCD))
        self.assertEqual(img.check(text)[0], [])

    def test_global_and_local_forms_agree(self):
        self.assertEqual(img.to_global("S2", 0xFA8000), 0x7E8000)
        self.assertEqual(img.to_global("S2", 0xFEBFFF), 0x7FBFFF)
        self.assertEqual(img.to_global("S2", 0x7F7FFE), 0x7F7FFE)
        self.assertEqual(img.to_global("S1", 0x7FFE), 0x7F7FFE)
        self.assertEqual(img.to_global("S2", 0x00C000), 0x7FC000)
        with self.assertRaises(ValueError):
            img.to_global("S1", 0x2000)

    def test_check_refuses_what_the_loader_would_skip_or_mistake(self):
        good, _ = img.make(linker_output())
        cases = {
            "marker": img.make(linker_output(marker=False))[0],
            "vector table": img.make(linker_output(table=False))[0],
            "loader's own area": img.make(linker_output(extra=[srec("S1", 0xE800, [1, 2])]))[0],
            "outside the application range": img.make(linker_output(extra=[srec("S2", 0xF88000, [1])]))[0],
            "skips it silently": good + srec("S1", 0x4000, [1]) + "\n",
            "32-byte aligned": good + srec("S2", 0x7F4010, [0] * 32) + "\n",
            "0x7FFFE0": good + srec("S2", 0x7FFFE0, [0] * 32) + "\n",
            "lower-case": good + srec("S2", 0x7F4000, [0xAB] * 32).lower().replace("s2", "S2", 1) + "\n",
        }
        for why, text in cases.items():
            with self.subTest(why=why):
                problems = img.check(text)[0]
                self.assertTrue(any(why in p for p in problems), problems)

    def test_the_windows_option_allows_the_low_window_only_on_request(self):
        text, _ = img.make(linker_output(extra=[srec("S2", 0xE08000, [7])]))
        self.assertTrue(img.check(text)[0])
        self.assertEqual(img.check(text, windows=True)[0], [])

    def test_bad_input_is_refused(self):
        with self.assertRaises(ValueError):
            img.parse("S1050000FF00FF\n")          # checksum
        with self.assertRaises(ValueError):
            img.memory_of(img.parse(srec("S1", 0x4000, [1]) + "\n" + srec("S2", 0x7F4000, [2])))   # one address, two values

    def test_the_command_line_refuses_and_writes_nothing(self):
        tmp = tempfile.mkdtemp(prefix="img-")
        self.addCleanup(shutil.rmtree, tmp, True)
        src, out = os.path.join(tmp, "in.s19"), os.path.join(tmp, "out.s19")
        with open(src, "w") as fh:
            fh.write(linker_output(marker=False))
        r = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "s12x_loader_image.py"), "make", src, out], capture_output=True, text=True)
        self.assertEqual(r.returncode, 1)
        self.assertFalse(os.path.exists(out))
        with open(src, "w") as fh:
            fh.write(linker_output())
        r = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "s12xet256_build.py"), "image", src, out], capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        r = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "s12x_loader_image.py"), "check", out], capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stdout)


def read(*parts):
    with open(os.path.join(*parts), encoding="utf-8") as fh:
        return fh.read()


def map_text(vectors=None, sections=None, copydown=""):
    """A map in the linker's format, of a build that would pass."""
    table = vectors if vectors is not None else build.full_vector_table()
    secs = sections if sections is not None else [
        (".init", 30, "R", 0xC000, 0xC01D, "ROM_C000"), (".rodata", 2200, "R", 0xC01E, 0xC8B5, "ROM_C000"), ("NON_BANKED", 600, "R", 0xC8B6, 0xCB0D, "ROM_C000"),
        ("APP_MARKER", 2, "R", 0xE7DE, 0xE7DF, "APP_MARKER_SEG"), (".text", 16000, "R", 0xFA8000, 0xFABE7F, "PAGE_FA"), (".text1", 12000, "R", 0xFB8000, 0xFBAEDF, "PAGE_FB"),
        (".stack", 1024, "R/W", 0x2000, 0x23FF, "RAM"), (".bss", 5000, "R/W", 0x2400, 0x3787, "RAM"),
        (".vectSeg551_vect", 240, "R", 0x7F10, 0x7FFF, ".vectSeg551")]   # the linker's own segment for the vector table, as in the real link
    out = ["STARTUP SECTION", "-" * 40, "Entry point: 0xC000 (lincp_reset)", "", "*****", "SECTION-ALLOCATION SECTION",
           "Section Name                    Size  Type     From       To       Segment", "-" * 40]
    out += ["%-30s %6d %5s %10s %10s   %s" % (n, sz, t, "0x%X" % f, "0x%X" % to, seg) for n, sz, t, f, to, seg in secs]
    out += ["", "*****", "VECTOR-ALLOCATION SECTION", "    Address     InitValue   InitFunction", "-" * 40]
    out += ["     0x%04X        0xC8B6   %s" % (a, fn) for a, fn in sorted(table.items())]
    out += ["", "*****", "COPYDOWN SECTION", "-" * 40, copydown, "", "*****"]
    return "\n".join(out) + "\n"


LOG = "  build of the firmware\ncwbuild: OK\n"


class Gate(unittest.TestCase):
    def test_a_good_build_passes(self):
        problems, sizes = build.gate(LOG, map_text())
        self.assertEqual(problems, [])
        self.assertEqual(sizes["vectors_set"], 120)
        self.assertEqual(sizes["banked_code"], 28000)
        self.assertEqual(sizes["ram_free"], (0x37E8 - 0x2000) + (0x4000 - 0x3800) - 6024)

    def test_what_it_refuses(self):
        table = build.full_vector_table()
        wrong_entry = {**table, 0x7FFE: "s12xet256_trap_isr"}
        loader_vector = {**table, 0xFFFE: "lincp_reset"}
        missing = {a: f for a, f in table.items() if a != 0x7F8E}
        base = [(".init", 30, "R", 0xC000, 0xC01D, "ROM_C000"), ("APP_MARKER", 2, "R", 0xE7DE, 0xE7DF, "APP_MARKER_SEG"), (".stack", 1024, "R/W", 0x2000, 0x23FF, "RAM")]
        cases = {
            "0x7FFE points at": map_text(vectors=wrong_entry),
            "the hardware's reset vectors are the loader's": map_text(vectors=loader_vector),
            "0x7F8E is not set": map_text(vectors=missing),
            "marker word is not placed": map_text(sections=[s for s in base if s[0] != "APP_MARKER"]),
            "lies outside its segment": map_text(sections=base + [(".rodata", 400, "R", 0xE700, 0xE88F, "ROM_C000")]),
            "outside its segment .vectSeg9": map_text(sections=base + [(".vectSeg9_vect", 32, "R", 0x7E00, 0x7E1F, ".vectSeg9")]),
            "initialised writable data": map_text(sections=base + [(".data", 4, "R/W", 0x2400, 0x2403, "RAM")]),
            "RAM left": map_text(sections=base + [(".bss", 7000, "R/W", 0x2400, 0x3F57, "RAM")]),
        }
        for why, text in cases.items():
            with self.subTest(why=why):
                problems, _ = build.gate(LOG, text)
                self.assertTrue(any(why in p for p in problems), problems)
        problems, _ = build.gate(LOG + "    WARNING hal_s12xet256.c:12: C1234: something\n", map_text())
        self.assertTrue(any("port's own file" in p for p in problems), problems)


@unittest.skipUnless(READY, "needs patch and open-lincp-stack/ at the pinned commit")
class Prepare(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.mkdtemp(prefix="xetprep-")
        builds = {"se": ("se", ["--charge-led", "1"]), "ev": ("ev", ["--pilot-detect", "pp2", "--disable-prox-checking", "--no-start-guard", "--version-252"]),
                  "bench_se": ("se", ["--bench"]), "bench_ev": ("ev", ["--bench"])}
        for name, (role, extra) in builds.items():
            r = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "s12xet256_build.py"), "prepare", role, os.path.join(cls.tmp, name)] + extra,
                               capture_output=True, text=True, cwd=ROOT)
            assert r.returncode == 0, r.stdout + r.stderr
        cls.m = {name: json.loads(read(cls.tmp, name, "manifest.json")) for name in builds}

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, True)

    def test_defines_follow_the_role_and_the_board(self):
        self.assertEqual(self.m["se"]["defines"], ["CH_A_ONLY", "BOARD_CHARGE_LED=3"])     # LED1 is PK3
        self.assertEqual(self.m["ev"]["defines"], ["CH_A_ONLY", "EV_CONFIG", "BOARD_PILOT_DETECT_PP2", "DISABLE_PROX_CHECKING", "BOARD_START_GUARD_OFF",
                                                   "SUPPORT_PVERSION_252"])
        self.assertEqual((self.m["se"]["cpu"], self.m["se"]["memory_model"]), ("HCS12XE", "banked"))

    def test_the_bench_configuration_is_the_owner_s(self):
        """2026-12-19: prox checking off; PE3 as the loader set it, no charge LED and the start guard on (the defaults); the bench's SE board on PP1, its EV board on PP2;
        and Protocol Version 252, which the layer offered by default until 2026-12-23."""
        self.assertEqual(self.m["bench_se"]["defines"], ["CH_A_ONLY", "DISABLE_PROX_CHECKING", "SUPPORT_PVERSION_252"])
        self.assertEqual(self.m["bench_ev"]["defines"], ["CH_A_ONLY", "EV_CONFIG", "BOARD_PILOT_DETECT_PP2", "DISABLE_PROX_CHECKING", "SUPPORT_PVERSION_252"])
        self.assertEqual((self.m["bench_se"]["configuration"], self.m["se"]["configuration"]), ("bench", "custom"))

    def test_every_source_of_ours_is_in_the_manifest_and_everything_listed_exists(self):
        for name, m in self.m.items():
            role = name
            listed = set(m["sources_repo"])
            for d in ("lincp/src", "ports/s12xet256/src", "ports/s12xet256/src/lin_driver"):
                for f in os.listdir(os.path.join(ROOT, d)):
                    if f.endswith(".c"):
                        self.assertIn(os.path.join(d, f), listed)
            for f in m["sources_repo"]:
                self.assertTrue(os.path.exists(os.path.join(ROOT, f)), f)
            for f in m["sources_outdir"]:
                self.assertTrue(os.path.exists(os.path.join(self.tmp, role, f)), f)
            self.assertFalse(any("s12g96" in f for f in m["sources_repo"] + m["include_repo"]), "the other port's files")

    def test_the_lin_interface_is_on_sci2(self):
        for role in ("se", "ev"):
            h = read(self.tmp, role, "gen", "lin_cfg.h")
            self.assertIn("#define LIN_LI0_HARDWARE_INSTANCE 2U", h)

    def test_the_parameter_file_and_the_gate_agree(self):
        prm = read(self.tmp, "se", "fw.prm")
        self.assertEqual(prm.count("VECTOR ADDRESS"), 120)
        self.assertIn("INIT lincp_reset", prm)
        self.assertNotIn("0xFFFE", prm)
        table = {int(a, 16): f for a, f in self.m["se"]["vector_table"].items()}
        self.assertEqual(table, build.full_vector_table())
        problems, _ = build.gate(LOG, map_text(), self.m["se"])
        self.assertEqual(problems, [])
        layout = read(self.tmp, "se", "s12xet256_layout.h")
        self.assertIn("#define S12XET256_STACK_TOP  0x2400", layout)


if __name__ == "__main__":
    unittest.main()
