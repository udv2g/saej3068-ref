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
  6. the role          every source gives the same code whether the role is on the command line or in config.h; the same for
                       j1939/ and its options
  7. the third part    hal_can.h, optional: lincp/ uses none of it, and j1939/ reaches the machine only through it and lincp/ only through
                       lincp_vehicle.h
Needs the host objects: tools/build_host.sh se && tools/build_host.sh ev (the test builds them when they are missing).
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile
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
             "hal_lock_drive", "hal_lock_sense", "hal_stop_button", "hal_identity_string", "hal_certification_time"}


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
        # the inlet's lock and button are build options, off by default: called in the source, not in these objects
        text = "".join(strip_comments(_read(os.path.join(SRC, f))) for f in os.listdir(SRC) if f.endswith(".c"))
        unused = [f for f in unused if not (f in ("hal_lock_drive", "hal_lock_sense", "hal_stop_button") and re.search(r"\b%s\s*\(" % f, text))]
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


class TestRoleInConfigH(unittest.TestCase):
    """The host builds give the role with -D; a CodeWarrior build defines it in config.h. The code the compiler sees must be the same: a header that asks for the role before config.h has been
    read shows the other role's half, and the compiler then guesses the declarations of the functions called."""

    def preprocessed(self, src, include, defines, gen):
        import shutil
        core = os.path.join(ROOT, "host", "core")
        cc = shutil.which("cc")
        r = subprocess.run([cc, "-std=gnu99", "-E", "-P"] + defines + ["-I", include, "-I", gen, "-I", os.path.join(core, "include"), "-I", os.path.join(core, "coreapi"), "-I", os.path.join(core, "transport"),
                            "-I", os.path.join(ROOT, "open-lincp-stack", "tests", "stubs"), src], capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, "%s: %s" % (os.path.basename(src), r.stderr[-600:]))
        return r.stdout

    def test_the_same_code_as_with_the_role_on_the_command_line(self):
        import shutil
        import tempfile
        for role, names in (("se", ["CH_A_ONLY"]), ("ev", ["CH_A_ONLY", "EV_CONFIG"])):
            gen = os.path.join(ROOT, "host", "build", role, "gen")
            if not os.path.isdir(gen):
                subprocess.run(["sh", os.path.join(ROOT, "tools", "build_host.sh"), role], check=True, capture_output=True, cwd=ROOT)
            with tempfile.TemporaryDirectory() as tmp:
                lincp = os.path.join(tmp, "lincp")
                shutil.copytree(os.path.join(ROOT, "lincp"), lincp)
                cfg = os.path.join(lincp, "include", "config.h")
                text = _read(cfg)
                for n in names:
                    self.assertEqual(text.count("//#define %s\n" % n), 1, n)
                    text = text.replace("//#define %s\n" % n, "#define %s\n" % n)
                with open(cfg, "w", encoding="utf-8") as fh:
                    fh.write(text)
                for f in sorted(os.listdir(SRC)):
                    if f.endswith(".c"):
                        with self.subTest(role=role, source=f):
                            by_flag = self.preprocessed(os.path.join(SRC, f), INC, ["-D" + n for n in names], gen)
                            by_config = self.preprocessed(os.path.join(lincp, "src", f), os.path.join(lincp, "include"), [], gen)
                            self.assertTrue(by_flag == by_config, "%s (%s) compiles to other code when config.h defines the role" % (f, role))


J1939 = os.path.join(ROOT, "j1939")
HAL_CAN = {"hal_can_open", "hal_can_send", "hal_can_receive", "hal_can_abort", "hal_can_status_get", "hal_can_transceiver_set"}
CAN_UNUSED = {"hal_can_transceiver_set"}      # hal_can_open() leaves the transceiver in its normal mode; nothing puts it into standby yet
J1939_FROM_LINCP = {"hal_can.h", "config.h", "lincp_vehicle.h"}  # what j1939/ may include of lincp/
VEHICLE_DATA = re.compile(r"^lincp_ev_\w+$")   # the only functions of lincp/ it may call: those of lincp_vehicle.h


def j1939_files():
    return [os.path.join(J1939, f) for f in sorted(os.listdir(J1939)) if f.endswith((".c", ".h"))]


class CanPart(unittest.TestCase):
    """hal_can.h is the optional third part of the seam: for j1939/ and for products, never for lincp/."""

    def test_its_functions(self):
        text = strip_comments(_read(os.path.join(INC, "hal_can.h")))
        self.assertEqual(hal_declarations("hal_can.h"), HAL_CAN)
        self.assertEqual(sorted(re.findall(r'#include\s+["<]([^">]+)[">]', text)), ["stdbool.h", "stdint.h"])
        self.assertFalse(HAL_CAN & (HAL_CORE | HAL_J3068))

    def test_lincp_does_not_know_it(self):
        bad = [os.path.relpath(p, ROOT) for p in lincp_files() if os.path.basename(p) != "hal_can.h" and re.search(r"\bhal_can\w*", strip_comments(_read(p)))]
        self.assertEqual(bad, [], "lincp/ never depends on CAN")
        for role in ("se", "ev"):
            objs = ensure_built(role)
            found = [f for f in os.listdir(objs) if f.startswith("lincp_") and any(x.startswith(("hal_can", "j1939_net", "j1939_rx", "j1939_tx"))
                                                                                  for x in symbols(os.path.join(objs, f), "-u"))]
            self.assertEqual(found, [], role)

    def test_j1939_includes_and_registers(self):
        own = {os.path.basename(p) for p in j1939_files()}
        bad = []
        for path in j1939_files():
            text = strip_comments(_read(path))
            bad += [(os.path.basename(path), n) for n in re.findall(r'#\s*include\s*[<"]([^>"]+)[>"]', text) if n not in own | J1939_FROM_LINCP | STD_HEADERS]
            bad += [(os.path.basename(path), m.group(0)) for m in REGISTER_TOKENS.finditer(text)]
        self.assertEqual(bad, [])

    def test_j1939_symbols(self):
        """Everything the objects of j1939/ need is another of them, a function of hal_can.h or one of lincp_vehicle.h; the same with one inlet and with two.
        Only j1939_rx.c, j1939_tx.c and j1939_vin.c know lincp_vehicle.h. No writable object has an initial value: the S12 start-ups have no copy-down."""
        for channels in ([], ["-DCH_A_ONLY"]):
            defined, undefined = set(), set()
            with tempfile.TemporaryDirectory() as tmp:
                for path in j1939_files():
                    if path.endswith(".c"):
                        o = os.path.join(tmp, os.path.basename(path) + ".o")
                        r = run(["cc", "-std=c99", "-DEV_CONFIG", "-DJ1939_ENABLE", "-DJ1939_MANUFACTURER_CODE=0x555", "-DJ1939_CHARGER_SA_B=74"] + channels + ["-I" + INC, "-I" + J1939, "-c", path, "-o", o])
                        self.assertEqual(r.returncode, 0, r.stderr[-800:])
                        defined |= symbols(o, "-g") - symbols(o, "-u")
                        undefined |= symbols(o, "-u")
                        if any(VEHICLE_DATA.match(x) for x in symbols(o, "-u")):
                            self.assertIn(os.path.basename(path), ("j1939_rx.c", "j1939_tx.c", "j1939_vin.c"))
                        lines = [x.split() for x in run(["nm", "-P", o]).stdout.splitlines()]
                        self.assertEqual([x[0] for x in lines if len(x) > 1 and x[1] in "Dd" and not re.match(r"_?(ltmp|l_|\.L)", x[0])], [], path)
            needed = undefined - defined
            self.assertEqual(sorted(x for x in needed - HAL_CAN if not VEHICLE_DATA.match(x) and not re.match(r"^(mem(cpy|set)|__stack_chk\w*)$", x)), [])
            self.assertEqual(HAL_CAN - needed, CAN_UNUSED, "functions of hal_can.h that nothing calls")

    def test_the_same_code_with_the_options_in_config_h(self):
        """What TestRoleInConfigH asks of lincp/, for j1939/: the role, the channels and the J1939 options may be on the command line or in config.h.
        Every header is read first in a source of its own, so that none relies on another having read config.h before it."""
        options = ("EV_CONFIG", "CH_A_ONLY", "J1939_ENABLE")

        def preprocessed(source, include, defines):
            r = run(["cc", "-std=c99", "-E", "-P"] + defines + ["-I" + include, "-I" + J1939, source])
            self.assertEqual(r.returncode, 0, r.stderr[-600:])
            return r.stdout

        with tempfile.TemporaryDirectory() as tmp:
            include = os.path.join(tmp, "include")
            shutil.copytree(INC, include)
            text = _read(os.path.join(INC, "config.h"))
            for n in options:
                text, found = re.subn(r"(?m)^//(#define %s)\b" % n, r"\1", text)
                self.assertEqual(found, 1, n)
            with open(os.path.join(include, "config.h"), "w", encoding="utf-8") as fh:
                fh.write(text.replace("#define J1939_ENABLE", "#define J1939_MANUFACTURER_CODE 0x555\n#define J1939_CHARGER_SA_B 74\n#define J1939_ENABLE", 1))
            sources = [p for p in j1939_files() if p.endswith(".c")]
            for header in [p for p in j1939_files() if p.endswith(".h")]:
                sources.append(os.path.join(tmp, os.path.basename(header) + ".c"))
                with open(sources[-1], "w", encoding="utf-8") as fh:
                    fh.write('#include "%s"\nint inlets = J1939_INLETS;\n' % os.path.basename(header))
            for source in sources:
                with self.subTest(source=os.path.basename(source)):
                    by_flag = preprocessed(source, INC, ["-D" + n for n in options] + ["-DJ1939_MANUFACTURER_CODE=0x555", "-DJ1939_CHARGER_SA_B=74"])
                    self.assertTrue(by_flag == preprocessed(source, include, []), "compiles to other code when config.h has the options")

    def test_only_j1939_and_the_ports_include_it(self):
        bad = []
        for top in ("lincp", "j1939", "ports"):
            for d, _s, files in os.walk(os.path.join(ROOT, top)):
                for f in files:
                    if f.endswith((".c", ".h")) and re.search(r'#\s*include\s+"hal_can\.h"', _read(os.path.join(d, f), errors="replace")):
                        bad.append(top)
        self.assertEqual(sorted(set(bad)), ["j1939", "ports"])


if __name__ == "__main__":
    unittest.main()
