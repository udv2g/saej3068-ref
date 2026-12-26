# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The information-code and version-list handlers on channel B (tests/host/test_two_channels.c), both roles.

The generated configuration gives channel B an inert interface, so no LIN session can run there. This test builds lincp without CH_A_ONLY against a copy of the
generated lin_app_names.h in which every signal and frame flag, of both interfaces, is a variable; the C test fills them and calls the handlers. It shows that
each channel keeps its own received lists, (with the sanitizers) that a page past the buffer is not stored, and that the node's own list goes out as it was set and
cleared, over random calls. The mutations show that it sees all of them.

    python3 -I -m unittest discover -s tests -p "test_two_channels.py"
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
CC = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")
sys.path.insert(0, os.path.join(ROOT, "tools"))
import open_stack  # noqa: E402
READY = bool(CC and shutil.which("patch") and not open_stack.problems())

# defects the code had (found on 2026-12-23 and 25), put back one at a time: (file under lincp/, old text, new text, what shows it)
MUTATIONS = [
    ("src/info_code_handler.c", "if (inserted < 0 && info_codes_xmit_buff_1[ch][index] == code) return FALSE;", "if (info_codes_xmit_buff_1[ch][index] == code) return FALSE;", "own list went out wrong"),
    ("src/info_code_handler.c", "if (!end && (index != 0) && (curr == code)) return FALSE;", "if ((index != 0) && (curr == code)) return FALSE;", "own list went out wrong"),
    ("src/info_code_handler.c", "rcv_page >= RCV_BUFFER_SIZE / 6", "rcv_page > RCV_BUFFER_SIZE / 6", "info_codes_rcv_buff"),
    ("src/info_code_handler.c", "mem_copy(new_rcvd_codes, current_rcvd_codes[ch], 32);", "mem_copy(new_rcvd_codes, current_rcvd_codes[0], 32);", "a code received on B"),
    ("src/protocol_version_handler.c", "mem_copy(new_rcvd_protocol_versions[ch], rcvd_protocol_versions[ch], 32);",
     "mem_copy(new_rcvd_protocol_versions[ch], rcvd_protocol_versions[0], 32);", "B's version list was not kept for B"),
]


def run(cmd, **kw):
    r = subprocess.run(cmd, capture_output=True, text=True, **kw)
    if r.returncode != 0:
        raise AssertionError("failed: %s\n%s%s" % (" ".join(cmd[:6]), r.stdout[-800:], r.stderr[-2500:]))
    return r


def names_as_variables(text):
    """lin_app_names.h with the signals and flags of both interfaces as variables; also the source file that defines them."""
    variables = set()

    def one(m):
        kind, op, name = m.group(1), m.group(2), m.group(3)
        var = "two_ch_" + name
        variables.add(var)
        if op == "wr":
            return "#define l_%s_wr_%s(v) ((void)(%s = (l_u16)(v)))" % (kind, name, var)
        if op == "clr":
            return "#define l_%s_clr_%s() ((void)(%s = 0U))" % (kind, name, var)
        return "#define l_%s_%s_%s() ((l_%s)%s)" % (kind, op, name, "bool" if kind == "flg" else kind, var)

    out = re.sub(r"(?m)^#define l_(u8|u16|bool|flg)_(rd|wr|tst|clr)_(LI[01]_\w+)\((?:v?)\).*$", one, text)
    declared = "".join("extern volatile l_u16 %s;\n" % v for v in sorted(variables))
    out, n = re.subn(r"(?m)^#endif /\* LIN_APP_NAMES_H \*/", lambda m: declared + m.group(0), out)
    if n != 1 or not variables:
        raise AssertionError("lin_app_names.h does not have the form this test knows")
    return out, '#include "lin_app_names.h"\n' + "".join("volatile l_u16 %s;\n" % v for v in sorted(variables))


@unittest.skipUnless(READY, "needs a C compiler, patch and the open LIN stack (tools/open_stack.py fetch)")
class TwoChannels(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        open_stack.core(os.path.join(ROOT, "host", "core"))
        cls.tmp = tempfile.mkdtemp(prefix="twoch-")
        cls.common = {}
        try:
            for role in ("se", "ev"):
                cls.common[role] = cls.prepare(role)
        except BaseException:
            shutil.rmtree(cls.tmp, True)
            raise

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, True)

    @classmethod
    def prepare(cls, role):
        """What does not depend on the mutation: the generated tables, the variables, the core's objects."""
        work = os.path.join(cls.tmp, role)
        gen, fake = os.path.join(work, "gen"), os.path.join(work, "fake")
        os.makedirs(gen)
        os.makedirs(fake)
        run([sys.executable, "-m", "lingen", "--config", os.path.join(ROOT, "lin", "ref-%s.toml" % role), "--out", gen],
            env=dict(os.environ, PYTHONPATH=os.path.join(ROOT, "open-lincp-stack", "src")), cwd=ROOT)
        run([sys.executable, "-I", os.path.join(ROOT, "tools", "frames_json_to_ids_h.py"), os.path.join(gen, "frames.json"), os.path.join(gen, "lincp_frame_ids_gen.h")])
        run([sys.executable, "-I", os.path.join(ROOT, "tools", "lin_cfg_split_init.py"), gen])
        with open(os.path.join(gen, "lin_app_names.h"), encoding="utf-8") as fh:
            header, source = names_as_variables(fh.read())
        os.remove(os.path.join(gen, "lin_app_names.h"))    # no source may find the one-interface names by accident
        for name, text in (("lin_app_names.h", header), ("two_channels_signals.c", source)):
            with open(os.path.join(fake, name), "w", encoding="utf-8") as fh:
                fh.write(text)
        core = os.path.join(ROOT, "host", "core")
        stubs = os.path.join(ROOT, "open-lincp-stack", "tests", "stubs")
        inc = ["-I" + fake] + ["-I" + os.path.join(ROOT, d) for d in ("ports/host", "host/core/include", "host/core/coreapi", "host/core/transport")] + ["-I" + gen, "-I" + stubs]
        sources = [os.path.join(core, d, f) for d in ("coreapi", "transport", "diagnostic") for f in sorted(os.listdir(os.path.join(core, d))) if f.endswith(".c")]
        sources += [os.path.join(core, "lowlevel", "lin.c"), os.path.join(stubs, "lin_port_stub.c"), os.path.join(gen, "lin_cfg.c"), os.path.join(fake, "two_channels_signals.c")]
        objs = os.path.join(work, "objs")
        os.makedirs(objs)
        run([CC, "-std=gnu99", "-w", "-c"] + inc + ["-I" + os.path.join(ROOT, "lincp", "include")] + sources, cwd=objs)
        return inc, [os.path.join(objs, f) for f in sorted(os.listdir(objs))]

    def build_and_run(self, role, mutation=None):
        inc, objects = self.common[role]
        with tempfile.TemporaryDirectory(dir=self.tmp) as work:
            lincp = os.path.join(ROOT, "lincp")
            if mutation:
                rel, old, new, _shows = mutation
                lincp = os.path.join(work, "lincp")
                shutil.copytree(os.path.join(ROOT, "lincp"), lincp)
                path = os.path.join(lincp, rel)
                with open(path, encoding="utf-8") as fh:
                    text = fh.read()
                self.assertEqual(text.count(old), 1, "the text to change must occur once in %s: %r" % (rel, old))
                with open(path, "w", encoding="utf-8") as fh:
                    fh.write(text.replace(old, new))
            src = os.path.join(lincp, "src")
            exe = os.path.join(work, "two_channels")
            run([CC, "-std=gnu99", "-w", "-g", "-fsanitize=address,undefined", "-fno-omit-frame-pointer"] + (["-DEV_CONFIG", "-DROLE_EV"] if role == "ev" else []) + inc +
                ["-I" + os.path.join(lincp, "include")] + [os.path.join(src, f) for f in sorted(os.listdir(src)) if f.endswith(".c")] +
                [os.path.join(ROOT, "ports", "host", "hal_host.c"), os.path.join(HERE, "host", "test_two_channels.c")] + objects + ["-o", exe])
            r = subprocess.run([exe], capture_output=True, text=True, timeout=60)
            return r.returncode, r.stdout + r.stderr

    def test_each_channel_keeps_its_own_lists(self):
        for role in ("se", "ev"):
            code, text = self.build_and_run(role)
            self.assertNotIn("runtime error", text, text[-2500:])
            self.assertNotIn("AddressSanitizer", text, text[-2500:])
            self.assertIn(" 0 failures", text, text[-2500:])
            self.assertEqual(code, 0, text[-2500:])

    def test_the_defects_it_is_for_are_seen(self):
        for role in ("se", "ev"):
            for m in MUTATIONS:
                code, text = self.build_and_run(role, m)
                self.assertNotEqual(code, 0, "%s: %r was not seen" % (role, m[2]))
                self.assertIn(m[3], text, text[-2500:])


if __name__ == "__main__":
    unittest.main()
