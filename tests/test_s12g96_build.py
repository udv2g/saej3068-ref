# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""tools/s12g96_build.py: `prepare` writes what a build needs (checked here for completeness and for what must not be in it), `gate` judges a
finished build (run here on the real logs and maps of the vendor-compiler runs kept as fixtures, and on deliberate violations it must each catch).
The prepare tests need the export of the open LIN stack (open-lincp-stack/, tools/open_stack.py fetch); the gate tests need nothing but the fixtures."""
import importlib.util
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest


def _text(path, **kw):
    """The whole text of a file, closed again (no ResourceWarning)."""
    with open(path, encoding="utf-8", **kw) as fh:
        return fh.read()


def _json(path):
    with open(path, encoding="utf-8") as fh:
        return json.load(fh)

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
PORT = os.path.join(ROOT, "ports", "s12g96")
sys.path.insert(0, os.path.join(ROOT, "tools"))
import open_stack  # noqa: E402
STACK_READY = not open_stack.problems()
SLOTS = ["hardware.c", "canbus.c", "j1939.c", "j1939-signals.c", "datapage.c", "main.c"]   # the names the port's units were built under in the probes


def load():
    spec = importlib.util.spec_from_file_location("s12g96_build", os.path.join(ROOT, "tools", "s12g96_build.py"))
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


def fixture(name):
    with open(os.path.join(HERE, "data", name), encoding="utf-8") as fh:
        return fh.read()


def device_vectors():
    with open(os.path.join(PORT, "data", "s12g96_device.json"), encoding="utf-8") as fh:
        return json.load(fh)["vectors"]


def with_trap_vectors(map_text, manifest):
    """The map of a build that has the trap routine: the pre-trap fixture plus a line for every vector of the manifest it lacks (the trap and the reset entry placed at
    plausible unpaged addresses). Synthetic: it exercises the gate's reading; the vendor-compiler run of the trapped image (probe P8, 2026-11-25) is judged on its own fixtures below."""
    have = set(int(a, 16) for a in re.findall(r"^\s*0x([0-9A-F]{4})\s+0x[0-9A-F]+\s+\S+\s*$", map_text.split("VECTOR-ALLOCATION SECTION")[1].split("COPYDOWN SECTION")[0], re.M))
    lines = []
    for name, fn in sorted(manifest["vectors"].items()):
        addr = device_vectors()[name]["address"]
        if addr not in have:
            lines.append("     0x%04X        0x%04X   %s" % (addr, 0xC000 if fn == "lincp_reset" else 0xD640, fn))
    head, tail = map_text.split("VECTOR-ALLOCATION SECTION", 1)
    first, rest = tail.split("\n", 3)[0:3], tail.split("\n", 3)[3]
    return head + "VECTOR-ALLOCATION SECTION" + "\n".join(first) + "\n" + "\n".join(lines) + "\n" + rest


class Gate(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.b = load()

    def pre_trap(self):
        """What p6 and p7 were built to: the port's own vectors only, nothing in the other 35."""
        return {"stack": 1024, "entry": "lincp_reset", "vectors": self.b.vector_table(1)}

    def judge(self, role="se", log=None, map_text=None, manifest=None, probe="p7"):
        return self.b.gate(log if log is not None else fixture("cw_%s_%s_build.log" % (probe, role)), map_text if map_text is not None else fixture("cw_%s_%s_map.txt" % (probe, role)),
                           manifest if manifest is not None else self.pre_trap(), SLOTS)

    def test_the_real_builds_pass_with_their_sizes(self):
        """p6: the whole image with the open core's driver; p7: the same with the console command for the driver's counters (+0.9 KB code, +0.2 KB ROM, no RAM)."""
        for probe, expected in (("p6", {"se": (28211, 5483, 6348), "ev": (26994, 4814, 6312)}), ("p7", {"se": (29140, 5685, 6348), "ev": (27927, 4993, 6312)})):
            for role, (code, rom, ram) in expected.items():
                problems, sizes = self.judge(role, probe=probe)
                self.assertEqual(problems, [], "%s %s" % (probe, role))
                self.assertEqual((sizes["banked_code"], sizes["unpaged_rom"], sizes["ram"]), (code, rom, ram), "%s %s" % (probe, role))
                self.assertEqual(sizes["stack"], 1024)
                self.assertEqual(sizes["vectors_set"], 7)   # the six of vectors.json and the reset

    def has(self, problems, text):
        self.assertTrue(any(text in p for p in problems), "expected a violation containing %r in %s" % (text, problems))

    def test_initialised_data_is_refused(self):
        log = fixture("cw_p7_se_build.log") + '  WARNING     <nofile>:-1: C1981: L1981: No copydown created for initialized object "x". Initialization data lost.\n'
        self.has(self.judge(log=log)[0], "initialisers")
        plain = fixture("cw_p7_se_map.txt")
        mp = re.sub(r"(SECTION-ALLOCATION SECTION\n[^\n]*\n-+\n)", r"\1.data                           12   R/W     0x2000     0x200B   RAM\n", plain, count=1)
        self.assertNotEqual(mp, plain)
        self.has(self.judge(map_text=mp)[0], "initialised writable data")
        mp = plain.replace("COPYDOWN SECTION\n", "COPYDOWN SECTION\n  0x2000   12   0xC100\n")
        self.assertNotEqual(mp, plain)
        self.has(self.judge(map_text=mp)[0], "initialised writable data")

    def test_the_ports_own_files_may_not_produce_any_diagnostic(self):
        base = fixture("cw_p7_se_build.log")
        for sev in ("WARNING", "INFORMATION"):
            log = base + "  %s     Project/Sources/hardware.c:12: C5703: Parameter 'x' declared in function 'f' but not referenced\n" % sev
            problems = self.judge(log=log)[0]
            self.has(problems, "the port's own file")
        # a ported file's informational message is understood; an unknown warning is not
        self.assertEqual(self.judge(log=base + "  INFORMATION Project/Sources/pilot.c:9: C5703: Parameter 'x' declared in function 'f' but not referenced\n")[0], [])
        self.has(self.judge(log=base + "  WARNING     Project/Sources/pilot.c:9: C2705: Possible loss of data\n")[0], "unexpected warning")
        self.has(self.judge(log=base + "  ERROR       Project/Sources/pilot.c:9: C1815: x not declared\n")[0], "error")
        self.has(self.judge(log=base.replace("cwbuild: OK", "cwbuild: x"))[0], "successful build")

    def test_budgets(self):
        mp = fixture("cw_p7_se_map.txt")
        big = re.sub(r"(\.common\s+)\d+(\s+R/W)", r"\g<1>4500\2", mp)
        self.assertNotEqual(big, mp)
        self.has(self.judge(map_text=big)[0], "RAM left")
        big = re.sub(r"(\.rodata\s+)\d+(\s+R\s)", r"\g<1>25000\2", mp)
        self.assertNotEqual(big, mp)
        self.has(self.judge(map_text=big)[0], "unpaged ROM")
        big = re.sub(r"(PAGE_0B_263\s+)\d+(\s+R\s)", r"\g<1>40000\2", mp)
        self.assertNotEqual(big, mp)
        self.has(self.judge(map_text=big)[0], "banked code")
        small = re.sub(r"(\.stack\s+)1024(\s+R/W)", r"\g<1>512\2", mp)
        self.assertNotEqual(small, mp)
        self.has(self.judge(map_text=small)[0], "stack 512")
        manifest = {"stack": 2048, "entry": "lincp_reset", "vectors": self.b.vector_table(1)}
        self.has(self.judge(manifest=manifest)[0], "the manifest says 2048")

    def test_vectors(self):
        mp = fixture("cw_p7_se_map.txt")
        gone = re.sub(r"\s*0xFFEE\s+0x[0-9A-F]+\s+LINP_isr_tick", "", mp)
        self.assertNotEqual(gone, mp)
        self.has(self.judge(map_text=gone)[0], "vector TIM_CH0 (0xFFEE) is not set")
        wrong = mp.replace("LINP_isr_tick", "other_isr")
        self.has(self.judge(map_text=wrong)[0], "points at other_isr")
        banked = re.sub(r"(0xFFF0\s+)0x[0-9A-F]+", r"\g<1>0x8123", mp)
        self.assertNotEqual(banked, mp)
        self.has(self.judge(map_text=banked)[0], "not unpaged ROM")
        extra = mp.replace("     0xFFF0", "     0xFFE4        0xD600   stray_isr\n     0xFFF0", 1)
        self.assertNotEqual(extra, mp)
        self.has(self.judge(map_text=extra)[0], "unexpected vector is set: 0xFFE4")
        noreset = re.sub(r"0xFFFE\s+0x[0-9A-F]+\s+lincp_reset", "0xFFFE        0xC000   other_entry", mp)
        self.has(self.judge(map_text=noreset)[0], "reset vector")
        self.has(self.judge(map_text=mp.replace("Entry point: 0xC000 (lincp_reset)", "Entry point: 0xC000 (_Startup)"))[0], "entry point")

    def test_with_the_trap_routine_every_vector_must_be_set_and_right(self):
        full = {"stack": 1024, "entry": "lincp_reset", "vectors": self.b.full_vector_table(1), "default_vector": "s12g96_trap_isr"}
        self.assertEqual(len(full["vectors"]) + 1, len(device_vectors()), "the table covers every vector of the part but the reset")
        self.assertEqual(full["vectors"]["COP"], "lincp_reset")
        self.assertEqual(full["vectors"]["CLOCK_MONITOR"], "lincp_reset")
        self.assertEqual(full["vectors"]["SWI"], "s12g96_trap_isr")
        mp = with_trap_vectors(fixture("cw_p7_se_map.txt"), full)
        problems, sizes = self.judge(map_text=mp, manifest=full)
        self.assertEqual(problems, [])
        self.assertEqual((sizes["vectors_set"], sizes["vectors_unset"]), (len(device_vectors()), 0))
        # the image of p7 (no trap) is refused against the same table, with the count
        problems, sizes = self.judge(manifest=full)
        self.has(problems, "35 vectors are unset")
        self.has(problems, "vector COP (0xFFFA) is not set; expected lincp_reset")
        # one vector erased, one wrong, one routine banked
        gone = re.sub(r"\s*0xFFE2\s+0x[0-9A-F]+\s+s12g96_trap_isr", "", mp)
        self.assertNotEqual(gone, mp)
        problems = self.judge(map_text=gone, manifest=full)[0]
        self.has(problems, "vector TIM_CH6 (0xFFE2) is not set")
        self.has(problems, "1 vectors are unset")
        wrong = re.sub(r"(0xFFFA\s+0x[0-9A-F]+\s+)lincp_reset", r"\g<1>s12g96_trap_isr", mp)
        self.has(self.judge(map_text=wrong, manifest=full)[0], "vector COP (0xFFFA) points at s12g96_trap_isr, expected lincp_reset")
        banked = re.sub(r"(0xFFF6\s+)0x[0-9A-F]+", r"\g<1>0x8123", mp)
        self.has(self.judge(map_text=banked, manifest=full)[0], "not unpaged ROM")

    def test_without_a_trap_routine_in_the_list_unset_vectors_are_only_reported(self):
        problems, sizes = self.judge()
        self.assertEqual(problems, [])
        self.assertEqual(sizes["vectors_unset"], 35)

    def test_extract_keeps_what_the_gate_reads_and_is_stable(self):
        once = self.b.extract_map(fixture("cw_p7_se_map.txt"))
        self.assertEqual(self.b.parse_map(once), self.b.parse_map(fixture("cw_p7_se_map.txt")))
        self.assertEqual(self.b.extract_map(once), once)
        self.assertNotRegex(once, r"[A-Z]:\\\\|/Users/")

    def test_the_budget_file_is_complete(self):
        with open(os.path.join(PORT, "data", "budget.json"), encoding="utf-8") as fh:
            b = json.load(fh)
        for k in ("ram_free_min", "stack_min", "unpaged_rom_max", "banked_code_max"):
            self.assertIsInstance(b[k], int)
            self.assertGreater(b[k], 0)
        self.assertLessEqual(b["unpaged_rom_max"], 32768)
        self.assertLessEqual(b["banked_code_max"], 4 * 16384)


@unittest.skipUnless(STACK_READY and shutil.which("patch"), "needs open-lincp-stack/ at the pinned commit (tools/open_stack.py fetch) and patch")
class Prepare(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.b = load()
        cls.tmp = tempfile.mkdtemp(prefix="s12build-")
        for role in ("se", "ev"):
            r = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "s12g96_build.py"), "prepare", role, os.path.join(cls.tmp, role)], capture_output=True, text=True)
            assert r.returncode == 0, r.stdout + r.stderr

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, True)

    def manifest(self, role):
        with open(os.path.join(self.tmp, role, "manifest.json"), encoding="utf-8") as fh:
            return json.load(fh)

    def test_every_source_of_ours_is_in_the_manifest_and_everything_listed_exists(self):
        for role in ("se", "ev"):
            m = self.manifest(role)
            expected = set()
            for d in ("lincp/src", "ports/s12g96/src", "ports/s12g96/src/lin_driver"):
                expected |= {os.path.join(d, f) for f in os.listdir(os.path.join(ROOT, d)) if f.endswith(".c")}
            self.assertEqual(set(m["sources_repo"]), expected, role)
            for p in m["sources_repo"]:
                self.assertTrue(os.path.isfile(os.path.join(ROOT, p)), p)
            for p in m["sources_outdir"]:
                self.assertTrue(os.path.isfile(os.path.join(self.tmp, role, p)), p)
            for d in m["include_repo"]:
                self.assertTrue(os.path.isdir(os.path.join(ROOT, d)), d)
            for d in m["include_outdir"]:
                self.assertTrue(os.path.isdir(os.path.join(self.tmp, role, d)), d)
            self.assertEqual(m["open_stack"]["commit"], open_stack.REV)

    def test_the_open_ports_sources_are_included_not_compiled_and_the_vendor_driver_is_not_used(self):
        for role in ("se", "ev"):
            m = self.manifest(role)
            allsrc = m["sources_repo"] + m["sources_outdir"]
            self.assertFalse([s for s in allsrc if os.path.basename(s).startswith("linp_")], "the open port's units are built through our wrappers only")
            self.assertFalse([s for s in allsrc if os.path.basename(s) == "lin_driver.c"], "the vendor UART wrapper is replaced by the port")
            inc = [d for d in m["include_outdir"] if d.startswith("LIN_Open/port/")]
            self.assertEqual(inc[:5], ["LIN_Open/port/s12-sci/include", "LIN_Open/port/common/engine/include", "LIN_Open/port/common/hal",
                                       "LIN_Open/port/s12-sci/src", "LIN_Open/port/common/engine/src"],
                             "contract v1 P4: the port's include/, the shared engine's, the shared HAL sequences, then the source directories")
            self.assertFalse([d for d in inc if not d.startswith(("LIN_Open/port/s12-sci/", "LIN_Open/port/common/", "LIN_Open/port/shims/"))],
                             "no other port's directory on the include path (P4)")
            ported = sorted(os.listdir(os.path.join(self.tmp, role, "LIN_Open", "port")))
            self.assertEqual(ported, ["common", "s12-sci", "shims"], "only the S12 SCI port and what it shares is assembled")

    def test_defines_follow_the_role(self):
        self.assertEqual(self.manifest("se")["defines"], ["CH_A_ONLY"])
        self.assertEqual(sorted(self.manifest("ev")["defines"]), ["CH_A_ONLY", "EV_CONFIG"])

    def test_the_parameter_file_has_every_vector_start_up_design_and_stack(self):
        with open(os.path.join(PORT, "data", "s12g96_device.json"), encoding="utf-8") as fh:
            device = json.load(fh)
        for role in ("se", "ev"):
            prm = _text(os.path.join(self.tmp, role, "fw.prm"))
            self.assertIn("INIT lincp_reset", prm)
            self.assertIn("STACKSIZE 0x400", prm)
            self.assertNotRegex(prm, r"\bCOPY\b|\bSTARTUP\b")   # no copy-down, no start-up descriptor
            for name, fn in self.manifest(role)["vectors"].items():
                self.assertRegex(prm, r"VECTOR ADDRESS\s+0x%04X\s+%s\b" % (device["vectors"][name]["address"], fn))
            self.assertEqual(len(re.findall(r"^VECTOR ADDRESS", prm, re.M)), len(device["vectors"]), "every vector of the part has a line, the reset included")
            layout = _text(os.path.join(self.tmp, role, "s12g96_layout.h"))
            self.assertIn("#define S12G96_STACK_SIZE 0x0400", layout)

    def test_the_generated_configuration_is_ready_for_a_start_up_without_copy_down(self):
        for role in ("se", "ev"):
            cfg = _text(os.path.join(self.tmp, role, "gen", "lin_cfg.c"))
            self.assertIn("void lin_cfg_init_data(void)", cfg)
            self.assertNotRegex(cfg, r"volatile l_u8 g_lin_frame_data_buffer\[LIN_FRAME_BUF_SIZE\]\s*=")

    def test_the_gate_reads_what_prepare_wrote(self):
        """The manifest of a real prepare is accepted by the gate (the stack and the vectors it records are the ones the fixtures were built with)."""
        for role in ("se", "ev"):
            m = self.manifest(role)
            self.assertEqual(m["default_vector"], "s12g96_trap_isr")
            problems, sizes = self.b.gate(fixture("cw_p7_%s_build.log" % role), with_trap_vectors(fixture("cw_p7_%s_map.txt" % role), m), m, SLOTS)
            self.assertEqual(problems, [], role)
            self.assertEqual(sizes["vectors_unset"], 0)


class TrappedImage(unittest.TestCase):
    """A vendor-compiler build of 2026-11-25: the whole image of each role with the open core's driver, the six vectors of the port and the trap routine for every
    other vector, compiled and linked by the vendor's tools. Its log and map (paths removed) are the fixtures."""
    @classmethod
    def setUpClass(cls):
        cls.b = load()

    def test_p8_passes_the_gate_with_every_vector_set(self):
        full = {"stack": 1024, "entry": "lincp_reset", "vectors": self.b.full_vector_table(1), "default_vector": "s12g96_trap_isr"}
        for role in ("se", "ev"):
            problems, sizes = self.b.gate(fixture("cw_p8_%s_build.log" % role), fixture("cw_p8_%s_map.txt" % role), full, SLOTS)
            self.assertEqual(problems, [], role)
            self.assertEqual((sizes["vectors_set"], sizes["vectors_unset"]), (len(device_vectors()), 0), role)

    def test_p8_the_resets_lead_to_the_entry_and_the_rest_to_the_trap(self):
        for role in ("se", "ev"):
            m = self.b.parse_map(fixture("cw_p8_%s_map.txt" % role))
            by_addr = {addr: fn for addr, _init, fn in m["vectors"]}
            for name in ("RESET", "COP", "CLOCK_MONITOR"):
                self.assertEqual(by_addr[device_vectors()[name]["address"]], "lincp_reset", (role, name))
            names = [fn for fn in by_addr.values()]
            self.assertEqual(names.count("s12g96_trap_isr"), len(device_vectors()) - 3 - 6, role)   # all but the three resets and the port's six
            self.assertEqual(m["entry"][1], "lincp_reset", role)

    def test_p8_the_trap_adds_no_diagnostic_to_p6(self):
        """The trapped image's log has exactly the diagnostics of P6 (the same sources without the trap): the trap routine and the default vector add none."""
        def diags(text):
            return sorted(re.sub(r":\d+:", ":", l.strip()) for l in text.splitlines() if l.strip().startswith(("WARNING", "ERROR", "INFORMATION")))
        for role in ("se", "ev"):
            self.assertEqual(diags(fixture("cw_p8_%s_build.log" % role)), diags(fixture("cw_p6_%s_build.log" % role)), role)


if __name__ == "__main__":
    unittest.main()
