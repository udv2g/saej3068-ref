# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""Frame identifiers: generated configuration against the standard, and the compile-time guard.

The oracle is oracle/j3068_frames.py (typed from the standards). Generated frames.json, the generated C tables and the
guard header are the things under test. A swapped EvID/SeID table must be caught at three places: the frames.json check,
the guard's compile, and the table read straight from the compiled lin_cfg.c.

    python3 -I -m unittest discover -s tests          (from the root of this tree; PYTHONPATH is not needed: the tests set it up)
"""
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(ROOT, "oracle"))
import j3068_frames as O  # noqa: E402
from reqtag import req  # noqa: E402

LINGEN_SRC = os.path.join(ROOT, "open-lincp-stack", "src")
CORE = os.path.join(ROOT, "host", "core")  # the BSD core with patches/*.patch applied (see tools/build_host.sh)
STUBS = os.path.join(ROOT, "open-lincp-stack", "tests", "stubs")
LDF = os.path.join(ROOT, "lin", "ldf", "J3068-2.ldf")
TOMLS = {"SE": os.path.join(ROOT, "lin", "ref-se.toml"), "EV": os.path.join(ROOT, "lin", "ref-ev.toml")}
IDS_H_TOOL = os.path.join(ROOT, "tools", "frames_json_to_ids_h.py")
GUARD_INC = os.path.join(ROOT, "lincp", "include")
CC = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")

# The standard's name for frame 13 is SeErrorList (J3068 SEP2024 Table 12); the reference's LDF said StErrorList and the v2 copy of the LDF
# is corrected (lin/ldf/CHANGES-vs-83b9ff0.txt). Any name difference is now a finding, so this set is empty.
KNOWN_NAME_DEVIATIONS = {}


def slurp(path):
    with open(path, encoding="utf-8") as fh:
        return fh.read()


def setUpModule():
    """The patched core is made by tools/build_host.sh; make it when a fresh checkout has none."""
    if not os.path.exists(os.path.join(CORE, ".patched")):
        r = subprocess.run(["sh", "tools/build_host.sh", "se"], cwd=ROOT, capture_output=True, text=True)
        assert r.returncode == 0, r.stderr[-800:]


def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def swap_ev_se_id(ldf_text):
    """A table with EvID and SeID the wrong way round: the defect this guard is for."""
    out = re.sub(r"(\bEvID:\s*)15\b", r"\g<1>__X__", ldf_text)
    out = re.sub(r"(\bSeID:\s*)16\b", r"\g<1>15", out)
    return out.replace("__X__", "16")


def swap_frames(ldf_text, a, b):
    """Swap the identifiers of two frames by name (any frames)."""
    ia = re.search(r"\b%s:\s*(\d+)\b" % a, ldf_text).group(1)
    ib = re.search(r"\b%s:\s*(\d+)\b" % b, ldf_text).group(1)
    out = re.sub(r"(\b%s:\s*)%s\b" % (a, ia), r"\g<1>__X__", ldf_text)
    out = re.sub(r"(\b%s:\s*)%s\b" % (b, ib), r"\g<1>%s" % ia, out)
    return out.replace("__X__", ib)


class Gen:
    """lingen output for one role, from a (possibly modified) LDF, in a temp dir."""

    def __init__(self, test, role, ldf_text=None):
        self.dir = tempfile.mkdtemp(prefix="v2ids-")
        test.addCleanup(shutil.rmtree, self.dir, True)
        ldf_dir = os.path.join(self.dir, "ldf")
        os.makedirs(ldf_dir)
        with open(os.path.join(ldf_dir, "J3068-2.ldf"), "w", encoding="utf-8") as fh:
            fh.write(ldf_text if ldf_text is not None else slurp(LDF))
        shutil.copy(TOMLS[role], os.path.join(self.dir, "gen.toml"))
        self.out = os.path.join(self.dir, "out")
        env = dict(os.environ, PYTHONPATH=LINGEN_SRC)
        r = run([sys.executable, "-m", "lingen", "--config", os.path.join(self.dir, "gen.toml"), "--out", self.out],
                env=env, cwd=self.dir)
        self.rc, self.err = r.returncode, r.stderr
        self.role = role
        if self.rc == 0:
            r2 = run([sys.executable, "-I", IDS_H_TOOL, os.path.join(self.out, "frames.json"),
                      os.path.join(self.out, "lincp_frame_ids_gen.h")])
            assert r2.returncode == 0, r2.stderr
            with open(os.path.join(self.out, "frames.json"), encoding="utf-8") as fh:
                self.frames = json.load(fh)

    def guard_compile(self):
        src = os.path.join(self.dir, "guard.c")
        with open(src, "w", encoding="utf-8") as fh:
            fh.write('#include "lincp_frame_ids.h"\nint lincp_guard_unit;\n')
        return run([CC, "-std=c90", "-pedantic", "-Wall", "-Wextra", "-I", GUARD_INC, "-I", self.out, "-c", src,
                    "-o", os.path.join(self.dir, "guard.o")])

    def table_probe(self):
        """Read the identifiers out of the compiled lin_cfg.c (its static id list) for every frame whose flag macro the
        generated lin_app_names.h defines, and compare with the oracle. Returns the list of mismatch strings."""
        names_h = slurp(os.path.join(self.out, "lin_app_names.h"))
        handles = dict((m.group(1), int(m.group(2))) for m in re.finditer(
            r"#define l_flg_tst_LI0_(\w+)_flag\(\) \(\(l_bool\)g_lin_frame_flag_handle_tbl\[(\d+)\]\)", names_h))
        by_name = O.frame_ids_by_name()
        rows = []
        for name, h in sorted(handles.items(), key=lambda kv: kv[1]):
            if name in by_name:
                rows.append('{ "%s", %du, %du }' % (name, h, by_name[name]))
        src = os.path.join(self.dir, "probe.c")
        with open(src, "w", encoding="utf-8") as fh:
            fh.write('#include <stdio.h>\n#include "lin_app_names.h"\n#include "lin_cfg.c"\n'
                     "struct row { const char *n; unsigned h; unsigned id; };\n"
                     "static const struct row t[] = {\n  %s\n};\n"
                     "int main(void) {\n  unsigned i, bad = 0;\n"
                     "  for (i = 0; i < sizeof t / sizeof t[0]; i++) {\n"
                     "    unsigned got = s_lin_ids_LI0[t[i].h + 1u];\n"
                     '    if (got != t[i].id) { printf("%%s: handle %%u carries id %%u, the standard says %%u\\n", t[i].n, t[i].h, got, t[i].id); bad++; }\n'
                     "  }\n  printf(\"rows %%u bad %%u\\n\", (unsigned)(sizeof t / sizeof t[0]), bad);\n  return bad ? 1 : 0;\n}\n"
                     % ",\n  ".join(rows))
        exe = os.path.join(self.dir, "probe")
        r = run([CC, "-std=c99", "-w", "-I", self.out, "-I", STUBS, "-I", os.path.join(CORE, "include"),
                 "-I", os.path.join(CORE, "coreapi"), "-I", os.path.join(CORE, "transport"), src, "-o", exe])
        self.assert_probe_built = r.returncode == 0, r.stderr
        if r.returncode != 0:
            raise AssertionError("probe did not build: " + r.stderr[:600])
        p = run([exe])
        return p.returncode, p.stdout


def check_frames_json(frames_json, role):
    """The oracle comparison. Returns (wire_faults, name_findings); wire_faults empty means the identifiers are right."""
    ifc = [i for i in frames_json["interfaces"] if not i.get("inert")][0]
    faults, findings = [], []
    seen = set()
    for fr in ifc["frames"]:
        fid = fr["id"]
        seen.add(fid)
        if fid == O.GO_TO_SLEEP_ID:
            if fr["pid"] != O.PID[60]:
                faults.append("go-to-sleep PID %02X != %02X" % (fr["pid"], O.PID[60]))
            continue
        if fid not in O.FRAMES:
            faults.append("frame %r has id %d, which no edition of the standard assigns to a frame" % (fr["name"], fid))
            continue
        name, pub, _ed, cite = O.FRAMES[fid]
        if fr["name"] != name:
            findings.append((fid, fr["name"], name))
            # a name that belongs to a different identifier is a wire fault, not a naming finding
            if fr["name"] in O.frame_ids_by_name():
                faults.append("frame %s carries id %d; the standard gives it %d" % (fr["name"], fid, O.frame_ids_by_name()[fr["name"]]))
        if fr["length"] != O.FRAME_LENGTH_BYTES:
            faults.append("%s (id %d): length %d, standard says %d" % (name, fid, fr["length"], O.FRAME_LENGTH_BYTES))
        if fr["pid"] != O.PID[fid]:
            faults.append("%s (id %d): PID %02X, LIN Table 2.4 says %02X" % (name, fid, fr["pid"], O.PID[fid]))
        if O.NODE_ROLE[fr["publisher"]] != pub:
            faults.append("%s (id %d): published by %s (%s), the prefix says %s" % (name, fid, fr["publisher"],
                                                                                     O.NODE_ROLE[fr["publisher"]], pub))
    for name, fid in O.frame_ids_by_name().items():
        if fid in seen or (role == "EV" and name == "CaProperties"):
            continue
        faults.append("the generated table has no identifier %d (%s)" % (fid, name))
    return faults, findings


class OracleSelfCheck(unittest.TestCase):
    @req("LIN 2.2A 2.3.1.3")
    def test_pid_table_equals_the_parity_equations(self):
        for fid, pid in O.PID.items():
            self.assertEqual(O.pid_from_id(fid), pid, "identifier %d" % fid)

    @req("J3068 8.4.1.1")
    def test_ids_unique_in_range_and_prefix_matches_publisher(self):
        prefix = {"SE": "Se", "EV": "Ev", "CA": "Ca"}
        names = [v[0] for v in O.FRAMES.values()]
        self.assertEqual(len(names), len(set(names)))
        for fid, (name, pub, _ed, _cite) in O.FRAMES.items():
            self.assertTrue(0 <= fid <= 59)
            self.assertTrue(name.startswith(prefix[pub]), name)
            self.assertIn(fid, O.PID)

    @req("J3068/1 5.2")
    def test_the_two_identifiers_this_oracle_exists_for(self):
        self.assertEqual(O.FRAMES[O.EV_ID_FRAME_ID][0], "EvID")
        self.assertEqual(O.FRAMES[O.SE_ID_FRAME_ID][0], "SeID")
        self.assertEqual((O.EV_ID_FRAME_ID, O.SE_ID_FRAME_ID), (0x0F, 0x10))

    def test_reserved_ranges_do_not_overlap_frames(self):
        for ed, ranges in O.RESERVED.items():
            for lo, hi, _what in ranges:
                for fid in O.FRAMES:
                    if ed == "base" and fid in (15, 16, 21, 22, 23, 24, 25):
                        continue  # defined by a later edition
                    if ed == "/1" and fid in (21, 22, 23, 24, 25):
                        continue
                    self.assertFalse(lo <= fid <= hi, "%s reserves %d..%d but frame %d exists" % (ed, lo, hi, fid))


@unittest.skipUnless(CC, "no C compiler")
class GeneratedAgainstStandard(unittest.TestCase):
    @req("J3068 8.4.1", "J3068 8.2", "J3068/1 5.2", "J3068/2 6.2", "LIN 2.2A 2.3.1.3")
    def test_both_roles_match_the_oracle(self):
        for role in ("SE", "EV"):
            g = Gen(self, role)
            self.assertEqual(g.rc, 0, g.err)
            faults, findings = check_frames_json(g.frames, role)
            self.assertEqual(faults, [], "%s: wire faults" % role)
            self.assertEqual(dict((fid, (have, std)) for fid, have, std in findings), KNOWN_NAME_DEVIATIONS,
                             "%s: a frame name differs from the standard's" % role)

    @req("J3068 8.1")
    def test_se_is_the_commander_and_ev_the_responder(self):
        roles = {"SE": "commander", "EV": "responder"}
        for role, want in roles.items():
            g = Gen(self, role)
            ifc = [i for i in g.frames["interfaces"] if not i.get("inert")][0]
            self.assertEqual(ifc["role"], want, role)
            self.assertEqual(O.NODE_ROLE[ifc["node"]], role, role)

    @req("J3068/1 5.2", "J3068/2 6.2")
    def test_ev_id_and_se_id_in_generated_frames_json(self):
        for role in ("SE", "EV"):
            g = Gen(self, role)
            ifc = g.frames["interfaces"][0]
            ids = dict((f["name"], f["id"]) for f in ifc["frames"])
            self.assertEqual(ids["EvID"], 0x0F, role)
            self.assertEqual(ids["SeID"], 0x10, role)

    @req("J3068/1 5.2")
    def test_guard_compiles_on_the_reference_tables(self):
        for role in ("SE", "EV"):
            g = Gen(self, role)
            r = g.guard_compile()
            self.assertEqual(r.returncode, 0, "%s: %s" % (role, r.stderr))

    @req("J3068 8.4.1", "J3068/1 5.2")
    def test_generated_c_tables_carry_the_standards_identifiers(self):
        for role in ("SE", "EV"):
            g = Gen(self, role)
            rc, out = g.table_probe()
            self.assertEqual(rc, 0, "%s: %s" % (role, out))
            self.assertIn("bad 0", out)


@unittest.skipUnless(CC, "no C compiler")
class SwappedTableIsCaught(unittest.TestCase):
    """The regression this work exists for, at every layer."""

    def setUp(self):
        self.ldf = swap_ev_se_id(slurp(LDF))
        self.assertNotEqual(self.ldf, slurp(LDF))

    def test_frames_json_check_fails(self):
        for role in ("SE", "EV"):
            g = Gen(self, role, self.ldf)
            self.assertEqual(g.rc, 0, g.err)  # lingen itself cannot know: the swapped table is a valid LDF
            faults, _ = check_frames_json(g.frames, role)
            self.assertTrue(any("EvID" in f and "16" in f for f in faults), faults)
            self.assertTrue(any("SeID" in f and "15" in f for f in faults), faults)

    def test_guard_refuses_to_compile(self):
        for role in ("SE", "EV"):
            g = Gen(self, role, self.ldf)
            r = g.guard_compile()
            self.assertNotEqual(r.returncode, 0, role)
            self.assertIn("swapped", r.stderr)
            self.assertIn("0x0F", r.stderr)

    def test_compiled_table_disagrees_with_the_standard(self):
        for role in ("SE", "EV"):
            g = Gen(self, role, self.ldf)
            rc, out = g.table_probe()
            self.assertEqual(rc, 1, role)
            self.assertIn("EvID: handle", out)
            self.assertIn("SeID: handle", out)

    def test_any_other_swap_is_caught_by_the_guard_too(self):
        # not the case the header names, but the same defect class: two frames exchange identifiers
        for a, b in (("EvStatus", "SeStatus"), ("EvJ3072", "SeJ3072"), ("EvVersionList", "SeVersionList")):
            g = Gen(self, "SE", swap_frames(slurp(LDF), a, b))
            self.assertEqual(g.rc, 0, g.err)
            r = g.guard_compile()
            self.assertNotEqual(r.returncode, 0, "%s<->%s was not caught" % (a, b))
            self.assertIn("lincp_frame_id_mismatch_", r.stderr)

    def test_a_node_without_evid_is_refused(self):
        text = slurp(LDF)
        # take EvID out of the standard's vocabulary everywhere the LDF names it (frame, schedules)
        text = re.sub(r"\bEvID\b", "EvIDX", text)
        g = Gen(self, "SE", text)
        if g.rc != 0:
            self.skipTest("lingen refused the variant: " + g.err[:200])
        r = g.guard_compile()
        self.assertNotEqual(r.returncode, 0)
        self.assertIn("no frame EvID", r.stderr)


if __name__ == "__main__":
    unittest.main()
