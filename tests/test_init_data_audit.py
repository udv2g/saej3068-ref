# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""Ratchet: writable data with non-zero initialisers in what the S12G96 image links (lincp, the generated tables, the open core).

The start-up design (ports/s12g96/src/s12g96_reset.c) clears RAM and has no copy-down, so every such object must be set by code
before use (lincp_data_init()). The count is zero and must stay zero.
Host check: compile with the host compiler, list the data symbols of the objects with `nm`. Skipped where `nm` or the
generated configuration is not available.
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
sys.path.insert(0, os.path.join(ROOT, "tools"))
import open_stack  # noqa: E402
CC = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")
BASELINE = {"se": 0, "ev": 0}  # was 48 / 47 on 2026-11-20; all converted 2026-11-21 (lincp_data_init()); keep at zero


def initialised_objects(role):
    gen = tempfile.mkdtemp(prefix="initaudit-")
    try:
        env = dict(os.environ, PYTHONPATH=os.path.join(ROOT, "open-lincp-stack", "src"))
        r = subprocess.run([sys.executable, "-m", "lingen", "--config", os.path.join(ROOT, "lin", "ref-%s.toml" % role), "--out", gen],
                           capture_output=True, text=True, env=env, cwd=ROOT)
        assert r.returncode == 0, r.stderr
        subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "frames_json_to_ids_h.py"), os.path.join(gen, "frames.json"),
                        os.path.join(gen, "lincp_frame_ids_gen.h")], check=True)
        subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "lin_cfg_split_init.py"), gen], check=True)
        core = os.path.join(ROOT, "host", "core")
        stubs = os.path.join(ROOT, "open-lincp-stack", "tests", "stubs")
        inc = ["-I" + os.path.join(ROOT, "lincp", "include"), "-I" + gen, "-I" + os.path.join(core, "include"),
               "-I" + os.path.join(core, "coreapi"), "-I" + os.path.join(core, "transport"), "-I" + stubs]
        flags = ["-std=gnu99", "-w", "-O0", "-DCH_A_ONLY"] + (["-DEV_CONFIG"] if role == "ev" else [])
        srcs = ([os.path.join(ROOT, "lincp", "src", f) for f in sorted(os.listdir(os.path.join(ROOT, "lincp", "src")))] + [os.path.join(gen, "lin_cfg.c")] +
                [os.path.join(core, d, f) for d in ("coreapi", "transport", "lowlevel") for f in sorted(os.listdir(os.path.join(core, d))) if f.endswith(".c") and f != "lin_driver.c"])
        names = []
        for i, s in enumerate(srcs):
            o = os.path.join(gen, "o%d.o" % i)
            r = subprocess.run([CC] + flags + inc + ["-c", s, "-o", o], capture_output=True, text=True)
            assert r.returncode == 0, (s, r.stderr[:300])
            out = subprocess.run(["nm", "-P", o], capture_output=True, text=True).stdout
            for line in out.splitlines():
                parts = line.split()
                if len(parts) >= 2 and parts[1] in ("D", "d") and not re.match(r"_?(ltmp|l_|__unnamed|\.L)", parts[0]):
                    names.append("%s:%s" % (os.path.basename(s), parts[0].lstrip("_")))
        return names
    finally:
        shutil.rmtree(gen, True)


@unittest.skipUnless(CC and shutil.which("nm") and shutil.which("patch") and not open_stack.problems(),
                     "needs a C compiler, nm, patch and open-lincp-stack/ at the pinned commit (tools/open_stack.py fetch)")
class InitialisedDataRatchet(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        open_stack.core(os.path.join(ROOT, "host", "core"))

    def check(self, role):
        names = initialised_objects(role)
        self.assertLessEqual(len(names), BASELINE[role],
                             "%s: %d objects with non-zero initialisers, baseline %d; new: %s" % (role, len(names), BASELINE[role], names[BASELINE[role]:]))
        return names

    def test_se(self):
        self.check("se")

    def test_ev(self):
        self.check("ev")


if __name__ == "__main__":
    unittest.main()
