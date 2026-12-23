# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The seam, as structure: lincp/ reaches the machine only through hal.h.

  1. include scan      every #include of lincp/ is its own header, the LIN stack's generated/core headers, or a standard header;
                       none names a device, compiler-installed or vendor header
  2. register scan     no S12 register, pin, intrinsic or inline assembly token in code (comments excluded)
  3. symbol closure    link-level: every undefined symbol of the lincp objects is defined by another lincp object, is one of the
                       functions hal.h declares, belongs to the LIN stack API/generated configuration, or is the C library
  4. no dead seam      every function hal.h declares is called by lincp in at least one role
  5. the split         hal.h is hal_core.h + hal_j3068.h, each function in its half (since 2026-12-06)
Needs the host objects: tools/build_host.sh se && tools/build_host.sh ev (the test builds them when they are missing).
"""
import os
import re
import subprocess
import sys
import unittest


def _read(path, **kw):
    """The whole text of a file, closed again (no ResourceWarning)."""
    with open(path, encoding="utf-8", **kw) as fh:
        return fh.read()

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
INC = os.path.join(ROOT, "lincp", "include")
SRC = os.path.join(ROOT, "lincp", "src")

STD_HEADERS = {"stdint.h", "stdbool.h", "stddef.h", "string.h"}
STACK_HEADERS = {"lin.h", "lin_app_names.h", "lincp_frame_ids_gen.h"}
FORBIDDEN_HEADER = re.compile(r"(derivative|hidef|mc9s12|MC9S12|fsl_|start12|datapage|types)\.h$|^lin_cfg\.h$|lin_hw_cfg|lin_cfg_e")
REGISTER_TOKENS = re.compile(
    r"\b(PT[A-Z0-9]*_PT[A-Z0-9]+|PT0AD\w*|DDR[A-Z0-9]+_?\w*|PWME_\w+|PWMDTY\d|PWMPER\d|PWMPOL\w*|PWMCLK\w*|PWMPRCLK\w*|PWMSCLA|PWMCAE\w*|"
    r"ATD\d?(CTL|STAT|DR)\w*|TCNT|TC\d|TFLG\d\w*|TIOS|TSCR\d\w*|SCI\d(SR|DR|BD|CR|ASR|ACR)\w*|CAN\d?(CTL|RFLG|RIER|IDAC|BTR)\w*|CPMU\w+|"
    r"PIE[A-Z]_\w+|PIF[A-Z]_\w+|PPS[A-Z]_\w+|__RTIF|COPCTL|__asm|asm|EnableInterrupts|DisableInterrupts|VectorNumber_\w+|MCU_BUS_FREQ|BTAS)\b")


HAL_HALVES = ("hal_core.h", "hal_j3068.h")
HAL_CORE = {"hal_irq_save", "hal_irq_restore", "hal_test_and_set", "hal_set_bits", "hal_tick_period_us", "hal_delay_us", "hal_console_putc",
            "hal_lin_diag_get"}
HAL_J3068 = {"hal_pilot_drive", "hal_ev_state_set", "hal_pilot_sample", "hal_prox_sample", "hal_counter_hz", "hal_pilot_edge_arm",
             "hal_pilot_edge_disarm", "hal_pilot_window_restart", "hal_contactor_set", "hal_charge_led_set", "hal_vmu_wakeup_set",
             "hal_lock_drive", "hal_lock_sense_locked", "hal_identity_string", "hal_certification_time"}


def hal_declarations(name=None):
    """The hal_* functions the seam declares: in one half (name) or in both."""
    out = set()
    for f in ((name,) if name else HAL_HALVES):
        out |= set(re.findall(r"\b(hal_[a-z0-9_]+)\s*\(", strip_comments(_read(os.path.join(INC, f)))))
    return out


def strip_comments(text):
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    return re.sub(r"//[^\n]*", " ", text)


def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def lincp_files():
    for d in (INC, SRC):
        for f in sorted(os.listdir(d)):
            if f.endswith((".c", ".h")):
                yield os.path.join(d, f)


class IncludeAndRegisterScan(unittest.TestCase):
    def test_includes_are_own_stack_or_standard(self):
        own = set(os.listdir(INC))
        bad = []
        for path in lincp_files():
            text = strip_comments(_read(path))
            for m in re.finditer(r'^\s*#\s*include\s*[<"]([^>"]+)[>"]', text, flags=re.M):
                name = m.group(1)
                if name in own or name in STD_HEADERS or name in STACK_HEADERS:
                    if FORBIDDEN_HEADER.search(name):
                        bad.append((path, name))
                    continue
                bad.append((path, name))
        self.assertEqual(bad, [])

    def test_no_register_tokens_in_code(self):
        hits = []
        for path in lincp_files():
            text = strip_comments(_read(path))
            # #pragma lines are wrapped for the HC12 compiler and carry no register access
            for n, line in enumerate(text.split("\n"), 1):
                m = REGISTER_TOKENS.search(line)
                if m and not line.strip().startswith("#pragma"):
                    hits.append("%s:%d: %s" % (os.path.relpath(path, ROOT), n, m.group(0)))
        self.assertEqual(hits, [])


def ensure_built(role):
    objs = os.path.join(ROOT, "host", "build", role, "objs")
    if not os.path.isdir(objs) or not [f for f in os.listdir(objs) if f.startswith("lincp_")]:
        r = run(["sh", "tools/build_host.sh", role], cwd=ROOT)
        assert r.returncode == 0, r.stderr[-800:]
    return objs


def norm(sym):
    return sym[1:] if sym.startswith("_") and sys.platform == "darwin" else sym


def symbols(obj, flag):
    r = run(["nm", flag, "-P", obj])  # POSIX output: "name type [value]"
    out = set()
    for line in r.stdout.splitlines():
        parts = line.split()
        if len(parts) >= 2 and parts[0] != obj + ":":
            out.add(norm(parts[0]))
    return out


class SymbolClosure(unittest.TestCase):
    def check_role(self, role):
        objs_dir = ensure_built(role)
        objs = [os.path.join(objs_dir, f) for f in sorted(os.listdir(objs_dir)) if f.startswith("lincp_")]
        defined, undefined = set(), set()
        for o in objs:
            defined |= symbols(o, "-g") - symbols(o, "-u")
            undefined |= symbols(o, "-u")
        hal_decl = hal_declarations()
        stack = re.compile(r"^(l_[a-z0-9_]+|lin_\w+|LIN_\w+|g_lin_\w+)$")
        libc = re.compile(r"^(mem(cpy|set|cmp|move)|str(len|cmp|ncmp|cpy)|__stack_chk\w*|__asan\w*|__ubsan\w*|__sanitizer\w*|dyld_stub_binder|___\w+)$")
        unexplained = sorted(s for s in undefined - defined
                             if s not in hal_decl and not stack.match(s) and not libc.match(s))
        self.assertEqual(unexplained, [], "%s: symbols lincp needs that nothing declares as seam or stack" % role)
        used_hal = {s for s in undefined if s in hal_decl}
        return hal_decl, used_hal

    def test_se(self):
        self.hal_se = self.check_role("se")
        self.assertTrue(self.hal_se[1])

    def test_ev(self):
        self.hal_ev = self.check_role("ev")
        self.assertTrue(self.hal_ev[1])

    def test_no_dead_seam(self):
        decl, used_se = self.check_role("se")
        _, used_ev = self.check_role("ev")
        unused = sorted(decl - used_se - used_ev)
        self.assertEqual(unused, [], "hal.h declares functions lincp never calls (prune them or use them)")


class HalSplit(unittest.TestCase):
    """hal.h is the two halves and nothing else (since 2026-12-06): hal_core.h the machine, hal_j3068.h the board's J3068 hardware and
    the identity; each function in exactly one half; lincp/ and the ports include hal.h, never a half."""

    def test_hal_h_is_the_two_halves(self):
        text = strip_comments(_read(os.path.join(INC, "hal.h")))
        self.assertEqual(re.findall(r'#include\s+["<]([^">]+)[">]', text), list(HAL_HALVES))
        self.assertEqual(re.findall(r"\b(hal_[a-z0-9_]+)\s*\(", text), [], "hal.h declares nothing itself")

    def test_each_function_is_in_its_half(self):
        self.assertEqual(hal_declarations("hal_core.h"), HAL_CORE)
        self.assertEqual(hal_declarations("hal_j3068.h"), HAL_J3068)
        self.assertFalse(HAL_CORE & HAL_J3068)

    def test_the_core_half_needs_nothing_of_the_j3068_half(self):
        core = strip_comments(_read(os.path.join(INC, "hal_core.h")))
        self.assertEqual(sorted(re.findall(r'#include\s+["<]([^">]+)[">]', core)), ["stdbool.h", "stdint.h"])
        self.assertEqual(re.findall(r'#include\s+["<]([^">]+)[">]', strip_comments(_read(os.path.join(INC, "hal_j3068.h")))), ["hal_core.h"])

    def test_only_hal_h_includes_a_half(self):
        ports = os.path.join(ROOT, "ports")
        files = [os.path.join(d, f) for top in (SRC, INC, ports) for d, _s, fs in os.walk(top) for f in fs if f.endswith((".c", ".h"))]
        bad = [os.path.relpath(p, ROOT) for p in files if os.path.basename(p) not in ("hal.h", "hal_j3068.h")
               and re.search(r'#include\s+"hal_(core|j3068)\.h"', _read(p))]
        self.assertEqual(bad, [], "include hal.h, not one of its halves")


if __name__ == "__main__":
    unittest.main()
