# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""The conversion of the reference port's static initialisers to code (lincp_data_init()) keeps every value, byte for byte.

tests/data/initial_values_<role>.json holds the bytes of each object as the reference port's initialisers left them (made with
`tools/dump_initial_values.py <role> --no-init` from the port before it was converted), except the two that changed on 2026-12-23:
the version list (252 is a build option) and the certification buffers (the times are numbers of 7 bytes, and the host port's). The S12G96 start-up clears RAM and has no
copy-down, so here: zeroed data, then lincp_data_init(), then compare. A second test shows the start state really comes from the
code: without lincp_data_init() only the four constant tables hold their values.
Skipped where there is no C compiler, no `patch` or no export of the open LIN stack (tools/open_stack.py fetch); the patched core is made here.
"""
import importlib.util
import json
import os
import re
import shutil
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
CC = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")
sys.path.insert(0, os.path.join(ROOT, "tools"))
import open_stack  # noqa: E402
READY = bool(CC and shutil.which("patch") and not open_stack.problems())
CONSTANT_TABLES = {"ids_handler.c:id_pages_to_send", "ids_handler.c:data_pages_to_send", "j3072_handler.c:cert_pages_to_send",
                   "protocol_version_handler.c:pversions_list"}


def tool(name):
    spec = importlib.util.spec_from_file_location(name, os.path.join(ROOT, "tools", name + ".py"))
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


@unittest.skipUnless(READY, "needs a C compiler, patch and the open LIN stack (tools/open_stack.py fetch)")
class InitialValues(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        open_stack.core(os.path.join(ROOT, "host", "core"))   # a fresh tree has none yet: the dump builds against it
        cls.dump = staticmethod(tool("dump_initial_values").dump)

    def golden(self, role):
        with open(os.path.join(HERE, "data", "initial_values_%s.json" % role), encoding="utf-8") as fh:
            return json.load(fh)

    def check_role(self, role):
        gold, got = self.golden(role), self.dump(role, True)
        for k in IDS_BUFFERS:      # the reference filled the rest of a text with FF and sent 00 for it; here zeros end the text, and FF means that there is none (2026-12-25)
            gold[k] = re.sub(r"(?i)ff", "00", gold[k])
        self.assertEqual(sorted(got), sorted(gold), "the set of reported objects changed")
        wrong = [k for k in sorted(gold) if got[k] != gold[k]]
        self.assertEqual(wrong, [], "objects whose start value changed: %s" % wrong)

    def test_se_values_kept(self):
        self.check_role("se")

    def test_ev_values_kept(self):
        self.check_role("ev")

    def test_start_state_comes_from_code(self):
        for role in ("se", "ev"):
            gold, bare = self.golden(role), self.dump(role, False)
            holding = {k for k in gold if bare[k] == gold[k]}
            self.assertEqual(holding, CONSTANT_TABLES, "%s: without lincp_data_init() these objects still hold their start value" % role)
            for k in set(gold) - CONSTANT_TABLES:
                self.assertEqual(set(bare[k]), {"0"}, "%s: %s is not zero before lincp_data_init()" % (role, k))


# field layout of the identification strings (ids_handler.h) and the certification string (j3072_handler.c): name -> size in bytes, last is the NUL
IDS_FIELDS = {"ev": [("EV_VIN", 18), ("EV_SERIAL", 43), ("EV_VEHICLE_NAME", 22), ("EV_FIRMWARE", 29), ("EV_MANUFACTURER", 43)],
              "se": [("SE_EVSE_ID", 41), ("SE_SECC_ID", 71), ("SE_SERIAL", 43), ("SE_FIRMWARE", 29), ("SE_MANUFACTURER", 43), ("SE_PUBLIC_NAME", 43)]}
CERT_FIELDS = {"ev": [("CERT_EV_INVERTER_SMN", 33)], "se": []}
# the certification times that follow it: 7 bytes each, least significant first, no terminator (hal_certification_time())
TIME_FIELDS = {"ev": ["TIME_EV_CERTIFICATION", "TIME_EV_UPDATE"], "se": ["TIME_SE_UPDATE"]}
IDS_BUFFERS = ["ids_handler.c:ids_xmit_buff_%s" % n for n in ("1_A", "2_A", "1_B", "2_B")]
CERT_BUFFERS = ["j3072_handler.c:cert_xmit_buff_%s" % n for n in ("1_A", "2_A", "1_B", "2_B")]


@unittest.skipUnless(READY, "needs a C compiler, patch and the open LIN stack (tools/open_stack.py fetch)")
class IdentityStrings(unittest.TestCase):
    """The product's identity strings come from the port (hal_identity_string()); the layer lays them out in the transmit buffers:
    the text cut to size-1, then zeros up to the end of the field. Without a text the field is FF up to its last byte (Not Available)."""

    @classmethod
    def setUpClass(cls):
        open_stack.core(os.path.join(ROOT, "host", "core"))
        mod = tool("dump_initial_values")
        cls.dumpers = {role: mod.Dumper(role, True) for role in ("se", "ev")}  # one compile per role, one run per case

    @classmethod
    def tearDownClass(cls):
        for d in cls.dumpers.values():
            d.close()

    def fields(self, role, kind, raw):
        table = (IDS_FIELDS if kind == "ids" else CERT_FIELDS)[role]
        out, o = {}, 0
        for name, n in table:
            out[name] = raw[o:o + n]
            o += n
        for name in TIME_FIELDS[role] if kind == "cert" else []:
            out[name] = raw[o:o + 7]
            o += 7
        return out

    def run_case(self, role, identity):
        got = self.dumpers[role].run(identity)
        ids = [bytes.fromhex(got[k]) for k in IDS_BUFFERS]
        cert = [bytes.fromhex(got[k]) for k in CERT_BUFFERS]
        self.assertTrue(all(b == ids[0] for b in ids), "the four identification buffers differ")
        self.assertTrue(all(b == cert[0] for b in cert), "the four certification buffers differ")
        return self.fields(role, "ids", ids[0]), self.fields(role, "cert", cert[0])

    def test_short_exact_long_and_missing(self):
        for role in ("se", "ev"):
            for kind, table, none in (("ids", IDS_FIELDS, b"\xff"), ("cert", CERT_FIELDS, b"\xff")):
                if not table[role]:
                    continue        # the SE's certification pages carry no text
                name, n = table[role][0]
                cases = {"short": ("X", b"X" + b"\x00" * (n - 1)),
                         "exact fit": ("A" * (n - 1), b"A" * (n - 1) + b"\x00"),
                         "too long": ("B" * (n + 9), b"B" * (n - 1) + b"\x00"),
                         "none": ("@null", none * (n - 1) + b"\x00"),
                         "empty text": ("", none * (n - 1) + b"\x00")}
                for label, (text, want) in cases.items():
                    got = self.run_case(role, {name: text})[0 if kind == "ids" else 1][name]
                    self.assertEqual(got, want, "%s %s %s" % (role, kind, label))

    def test_a_changed_string_leaves_the_others_alone(self):
        for role in ("se", "ev"):
            base_ids, base_cert = self.run_case(role, {})
            for name, _n in IDS_FIELDS[role]:
                ids, cert = self.run_case(role, {name: "Z"})
                self.assertEqual({k: v for k, v in ids.items() if k != name}, {k: v for k, v in base_ids.items() if k != name}, "%s %s" % (role, name))
                self.assertEqual(ids[name][0:1], b"Z")
                self.assertEqual(cert, base_cert)
            for name, _n in CERT_FIELDS[role]:
                ids, cert = self.run_case(role, {name: "Z"})
                self.assertEqual({k: v for k, v in cert.items() if k != name}, {k: v for k, v in base_cert.items() if k != name}, "%s %s" % (role, name))
                self.assertEqual(ids, base_ids)

    def test_every_field_is_asked_for(self):
        """Each of the role's fields takes its own string, not a neighbour's (a distinct text per field, found again at the right offset)."""
        for role in ("se", "ev"):
            identity = {n: "<%s>" % n for n, _ in IDS_FIELDS[role] + CERT_FIELDS[role]}
            ids, cert = self.run_case(role, identity)
            for name, size in IDS_FIELDS[role]:
                want = ("<%s>" % name)[:size - 1].encode()
                self.assertTrue(ids[name].startswith(want), "%s %s" % (role, name))
            for name, size in CERT_FIELDS[role]:
                want = ("<%s>" % name)[:size - 1].encode()
                self.assertTrue(cert[name].startswith(want), "%s %s" % (role, name))


    def test_times_are_seven_bytes_as_the_port_gives_them(self):
        """Every byte value a text copy would change or stop at goes through: 00, FF, and the standard's Not Available (all FF) and Error (FE in the last byte)."""
        for role in ("se", "ev"):
            base_ids, base_cert = self.run_case(role, {})
            for name in TIME_FIELDS[role]:
                for value in ("01020304050607", "00ff00ff00ff00", "ffffffffffffff", "000000000000fe"):
                    ids, cert = self.run_case(role, {name: value})
                    self.assertEqual(cert[name], bytes.fromhex(value), "%s %s" % (role, name))
                    self.assertEqual({k: v for k, v in cert.items() if k != name}, {k: v for k, v in base_cert.items() if k != name}, "%s %s" % (role, name))
                    self.assertEqual(ids, base_ids)


class SplitInit(unittest.TestCase):
    """tools/lin_cfg_split_init.py on text in the form lingen writes."""
    SRC = ("#include \"lin_cfg.h\"\n\n/* ---- Frame data buffer ---- */\nvolatile l_u8 g_lin_frame_data_buffer[LIN_FRAME_BUF_SIZE] =\n{\n"
           "    /* LI0 id 0 A, bytes 0..7 */\n    0xFFU, 0x81U,\n    0x00U, 0xFFU\n};\n\nstatic const l_u8 other[2] = {1, 2};\n")

    @classmethod
    def setUpClass(cls):
        cls.split = staticmethod(tool("lin_cfg_split_init").split)

    def test_buffer_becomes_zero_plus_rom_image(self):
        out, changed = self.split(self.SRC)
        self.assertTrue(changed)
        self.assertIn("volatile l_u8 g_lin_frame_data_buffer[LIN_FRAME_BUF_SIZE];\n", out)
        self.assertIn("static const l_u8 s_lin_frame_data_init[LIN_FRAME_BUF_SIZE] =", out)
        self.assertIn("0xFFU, 0x81U,\n    0x00U, 0xFFU", out)  # the bytes are carried over untouched
        self.assertIn("void lin_cfg_init_data(void)", out)
        self.assertIn("static const l_u8 other[2] = {1, 2};", out)  # the rest of the file is left alone

    def test_idempotent(self):
        once, _ = self.split(self.SRC)
        twice, changed = self.split(once)
        self.assertFalse(changed)
        self.assertEqual(once, twice)

    def test_unknown_form_is_an_error(self):
        with self.assertRaises(SystemExit):
            self.split("volatile l_u8 g_lin_frame_data_buffer[8];\n")

    def test_generator_that_emits_the_function_is_left_alone(self):
        text = "void lin_cfg_init_data(void) { }\n"
        self.assertEqual(self.split(text), (text, False))


if __name__ == "__main__":
    unittest.main()
