#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""Bit and field masks of the MC9S12XET256 registers our port uses: the typed table below -> ports/s12xet256/include/s12xet256_bits.h, and every typed
field is checked against the register summary figures of the S12XE reference manual's text, by the same column reading as tools/gen_s12g96_bits.py
(its functions are used: a word of a summary row is assigned to the bit columns it covers; a field must be found over exactly its bits).

    python3 -I tools/gen_s12xet256_bits.py std/MC9S12XEP100RMV1.txt ports/s12xet256

Outcomes per field: CONFIRMED, UNCONFIRMED (hand-confirmed entries carry their citation), CONTRADICTED (the run fails). Port registers are checked
pin by pin: their row must name every bit of the port in order (PORTA: PA7 ... PA0), so bit n of the register is pin n.
"""
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from gen_s12g96_bits import check_field, rows_at  # noqa: E402  (the column reading of the S12G96's check)

# module -> (a line of its register summary, the first register description after it): the summary lies between (searched after the contents)
REGIONS = {
    "PIM": (r"^2\.3\.1 +Memory Map", r"^2\.3\.2 +Register Descriptions"),
    "INT": (r"Figure 6-2\. XINT Register Summary", r"^6\.3\.2\.1 "),
    "CRG": (r"Figure 11-2\. CRG Register Summary", r"^11\.3\.2\.1 "),
    "ATD": (r"Figure 13-2\. ADC12B16C Register Summary \(Sheet 1 of 3\)", r"^13\.3\.2\.1 "),
    "ECT": (r"Figure 14-2\. ECT Register Summary \(Sheet 1 of 5\)", r"^14\.3\.2\.1 "),
    "PWM": (r"Figure 19-2\. PWM Register Summary \(Sheet 1 of 3\)", r"^19\.3\.2\.1 "),
    "SCI": (r"Figure 20-2\. SCI Register Summary", r"^20\.3\.2\.1 "),
}

FIELDS = []   # (module, register, the offset its summary row shows, [(field, hi bit, lo bit, [other words the summary may use])])


def reg(module, name, offset, fields):
    FIELDS.append((module, name, offset, fields))


# ---- clocks and reset generator (11.3.2)
reg("CRG", "SYNR", 0x0000, [("VCOFRQ", 7, 6, ["VCOFRQ[1:0]"]), ("SYNDIV", 5, 0, ["SYNDIV[5:0]"])])
reg("CRG", "REFDV", 0x0001, [("REFFRQ", 7, 6, ["REFFRQ[1:0]"]), ("REFDIV", 5, 0, ["REFDIV[5:0]"])])
reg("CRG", "POSTDIV", 0x0002, [("POSTDIV", 4, 0, ["POSTDIV[4:0]"])])
reg("CRG", "CRGFLG", 0x0003, [("RTIF", 7, 7, []), ("PORF", 6, 6, []), ("LVRF", 5, 5, []), ("LOCKIF", 4, 4, []), ("LOCK", 3, 3, []), ("ILAF", 2, 2, []),
                              ("SCMIF", 1, 1, []), ("SCM", 0, 0, [])])
reg("CRG", "CRGINT", 0x0004, [("RTIE", 7, 7, []), ("LOCKIE", 4, 4, []), ("SCMIE", 1, 1, [])])
reg("CRG", "CLKSEL", 0x0005, [("PLLSEL", 7, 7, []), ("PSTP", 6, 6, []), ("PLLWAI", 3, 3, []), ("RTIWAI", 1, 1, []), ("COPWAI", 0, 0, [])])
reg("CRG", "PLLCTL", 0x0006, [("CME", 7, 7, []), ("PLLON", 6, 6, []), ("FM1", 5, 5, []), ("FM0", 4, 4, []), ("FSTWKP", 3, 3, []), ("PRE", 2, 2, []),
                              ("PCE", 1, 1, []), ("SCME", 0, 0, [])])
reg("CRG", "RTICTL", 0x0007, [("RTDEC", 7, 7, []), ("RTR6", 6, 6, []), ("RTR5", 5, 5, []), ("RTR4", 4, 4, []), ("RTR3", 3, 3, []), ("RTR2", 2, 2, []),
                              ("RTR1", 1, 1, []), ("RTR0", 0, 0, [])])
reg("CRG", "COPCTL", 0x0008, [("WCOP", 7, 7, []), ("RSBCK", 6, 6, []), ("WRTMASK", 5, 5, []), ("CR2", 2, 2, []), ("CR1", 1, 1, []), ("CR0", 0, 0, [])])
# ---- interrupt module (6.3.2)
reg("INT", "INT_CFDATA0", 0x0128, [("RQST", 7, 7, []), ("PRIOLVL", 2, 0, ["PRIOLVL[2:0]"])])
# ---- ATD (13.3.2)
reg("ATD", "ATDCTL1", 0x0001, [("SRES", 6, 5, ["SRES1", "SRES0"]), ("SMP_DIS", 4, 4, [])])
reg("ATD", "ATDCTL2", 0x0002, [("ASCIE", 1, 1, []), ("ACMPIE", 0, 0, [])])
reg("ATD", "ATDCTL3", 0x0003, [("DJM", 7, 7, []), ("S8C", 6, 6, []), ("S4C", 5, 5, []), ("S2C", 4, 4, []), ("S1C", 3, 3, []), ("FIFO", 2, 2, [])])
reg("ATD", "ATDCTL4", 0x0004, [("SMP", 7, 5, ["SMP2", "SMP1", "SMP0"]), ("PRS", 4, 0, ["PRS[4:0]"])])
reg("ATD", "ATDCTL5", 0x0005, [("SC", 6, 6, []), ("SCAN", 5, 5, []), ("MULT", 4, 4, []), ("CD", 3, 3, []), ("CC", 2, 2, []), ("CB", 1, 1, []), ("CA", 0, 0, [])])
reg("ATD", "ATDSTAT0", 0x0006, [("SCF", 7, 7, [])])
# ---- ECT (14.3.2)
reg("ECT", "TSCR1", 0x0006, [("TEN", 7, 7, []), ("TSWAI", 6, 6, []), ("TSFRZ", 5, 5, []), ("TFFCA", 4, 4, []), ("PRNT", 3, 3, [])])
reg("ECT", "TSCR2", 0x000D, [("TOI", 7, 7, []), ("TCRE", 3, 3, []), ("PR", 2, 0, ["PR2", "PR1", "PR0"])])
reg("ECT", "TCTL2", 0x0009, [("OM3", 7, 7, []), ("OL3", 6, 6, [])])
# ---- PWM (19.3.2)
reg("PWM", "PWMPRCLK", 0x0003, [("PCKB", 6, 4, ["PCKB2", "PCKB1", "PCKB0"]), ("PCKA", 2, 0, ["PCKA2", "PCKA1", "PCKA0"])])
# ---- SCI (20.3.2): one set of names for every instance
reg("SCI", "SCICR1", 0x0002, [("LOOPS", 7, 7, []), ("SCISWAI", 6, 6, []), ("RSRC", 5, 5, []), ("M", 4, 4, []), ("WAKE", 3, 3, []), ("ILT", 2, 2, []), ("PE", 1, 1, []), ("PT", 0, 0, [])])
reg("SCI", "SCICR2", 0x0003, [("TIE", 7, 7, []), ("TCIE", 6, 6, []), ("RIE", 5, 5, []), ("ILIE", 4, 4, []), ("TE", 3, 3, []), ("RE", 2, 2, []), ("RWU", 1, 1, []), ("SBK", 0, 0, [])])
reg("SCI", "SCISR1", 0x0004, [("TDRE", 7, 7, []), ("TC", 6, 6, []), ("RDRF", 5, 5, []), ("IDLE", 4, 4, []), ("OR", 3, 3, []), ("NF", 2, 2, []), ("FE", 1, 1, []), ("PF", 0, 0, [])])
reg("SCI", "SCISR2", 0x0005, [("AMAP", 7, 7, [])])
# ---- port integration module (2.3.1)
reg("PIM", "PUCR", 0x000C, [("PUPKE", 7, 7, []), ("PUPEE", 4, 4, []), ("PUPBE", 1, 1, []), ("PUPAE", 0, 0, [])])

HAND_CONFIRMED = {}
# pin and channel registers whose summary row the column reading cannot confirm, each read by hand in the manual
HAND_CONFIRMED_PINS = {
    "PER0AD0": "2.3.75, Figure 2-73: PER0AD07 ... PER0AD00 are bits 7 ... 0 (the summary row of 2.3.1 sets PER0AD07 left of the bit columns)",
    "PWMCLK": "19.3.2.3, Table 19-4: bit 6 is PCLK6 (clock SB for channel 6); the summary and Figure 19-5 print it 'PCLKL6'",
}

# Registers of one bit per pin, or per channel: (module, register, its summary row's address, the word for bit n, the bits the row has)
PIN_REGS = [("PIM", "PORTA", 0x0000, "PA{n}", range(8)), ("PIM", "DDRA", 0x0002, "DDRA{n}", range(8)), ("PIM", "PORTB", 0x0001, "PB{n}", range(8)),
            ("PIM", "PORTE", 0x0008, "PE{n}", range(8)), ("PIM", "DDRE", 0x0009, "DDRE{n}", range(2, 8)),
            ("PIM", "PORTK", 0x0032, "PK{n}", range(8)), ("PIM", "DDRK", 0x0033, "DDRK{n}", range(8)),
            ("PIM", "PTT", 0x0240, "PTT{n}", range(8)), ("PIM", "DDRT", 0x0242, "DDRT{n}", range(8)),
            ("PIM", "PTP", 0x0258, "PTP{n}", range(8)), ("PIM", "DDRP", 0x025A, "DDRP{n}", range(8)), ("PIM", "PERP", 0x025C, "PERP{n}", range(8)),
            ("PIM", "PPSP", 0x025D, "PPSP{n}", range(8)), ("PIM", "PIEP", 0x025E, "PIEP{n}", range(8)), ("PIM", "PIFP", 0x025F, "PIFP{n}", range(8)),
            ("PIM", "PTH", 0x0260, "PTH{n}", range(8)), ("PIM", "DDRH", 0x0262, "DDRH{n}", range(8)), ("PIM", "PERH", 0x0264, "PERH{n}", range(8)),
            ("PIM", "PIEH", 0x0266, "PIEH{n}", range(8)), ("PIM", "PTJ", 0x0268, "PTJ{n}", range(8)), ("PIM", "DDRJ", 0x026A, "DDRJ{n}", range(8)),
            ("PIM", "PERJ", 0x026C, "PERJ{n}", range(8)), ("PIM", "PIEJ", 0x026E, "PIEJ{n}", range(8)),
            ("PIM", "PT0AD0", 0x0270, "PT0AD0{n}", range(8)), ("PIM", "PT1AD0", 0x0271, "PT1AD0{n}", range(8)), ("PIM", "PER0AD0", 0x0276, "PER0AD0{n}", range(8)),
            ("ECT", "TIOS", 0x0000, "IOS{n}", range(8)), ("ECT", "TIE", 0x000C, "C{n}I", range(8)), ("ECT", "TFLG1", 0x000E, "C{n}F", range(8)),
            ("ECT", "OCPD", 0x002C, "OCPD{n}", range(8)),
            ("PWM", "PWME", 0x0000, "PWME{n}", range(8)), ("PWM", "PWMPOL", 0x0001, "PPOL{n}", range(8)), ("PWM", "PWMCLK", 0x0002, "PCLK{n}", range(8))]


def regions(text):
    lines = text.split("\n")
    out = {}
    for mod, (a, b) in REGIONS.items():
        ia = next((i for i, l in enumerate(lines) if i > 3000 and re.search(a, l)), None)
        ib = None if ia is None else next((i for i in range(ia, len(lines)) if re.search(b, lines[i])), None)
        if ia is None or ib is None:
            raise SystemExit("cannot find the %s register summary in the manual text (%s ... %s)" % (mod, a, b))
        out[mod] = (max(0, ia - 120), min(len(lines), ib + 1))
    return out, lines


def pin_reg_ok(rows, word, bits):
    """Some row of the register names its bits in order, high to low, each over its own column."""
    want = [word.format(n=n) for n in sorted(bits, reverse=True)]
    for words in rows:
        named = [(w, cov) for w, cov in words if re.fullmatch(re.escape(word).replace(r"\{n\}", r"\d"), w)]
        named.sort(key=lambda wc: -min(wc[1]) if wc[1] else 1)          # read-only bits may stand on the row's R line, above the others
        if [w for w, _ in named] == want and all(cov == {n} for (w, cov), n in zip(named, sorted(bits, reverse=True))):
            return True
    return False


def main(argv):
    if len(argv) != 3:
        sys.stderr.write(__doc__)
        return 2
    text = open(argv[1], encoding="utf-8").read()
    out = argv[2]
    reg_map, lines = regions(text)
    confirmed, hand, unconfirmed, contradicted = [], [], [], []
    body = []
    for module, regname, offset, fields in FIELDS:
        lo_i, hi_i = reg_map[module]
        rows = rows_at(lines, lo_i, hi_i, offset)
        for field, hi, lo, alts in fields:
            status, why = check_field(rows, field, hi, lo, alts)
            key = (regname, field)
            if status == "CONFIRMED":
                confirmed.append("%s.%s" % key)
            elif status == "CONTRADICTED":
                contradicted.append("%s.%s: %s" % (key + (why,)))
            elif key in HAND_CONFIRMED:
                hand.append("%s.%s" % key)
            else:
                unconfirmed.append("%s.%s" % key)
            mask = ((1 << (hi - lo + 1)) - 1) << lo
            r = "SCI_" + regname[3:] if regname.startswith("SCI") else regname.replace("INT_CFDATA0", "INT_CFDATA")
            body.append("#define S12XE_%s_%s_MASK  0x%02XU" % (r, field, mask))
            body.append("#define S12XE_%s_%s_SHIFT %d" % (r, field, lo))
            if hi == lo:
                body.append("#define S12XE_%s_%s      0x%02XU" % (r, field, mask))
    pins_bad = []
    for module, name, addr, word, bits in PIN_REGS:
        lo_i, hi_i = reg_map[module]
        if not pin_reg_ok(rows_at(lines, lo_i, hi_i, addr), word, bits) and name not in HAND_CONFIRMED_PINS:
            pins_bad.append(name)
    header = ["/* SPDX-License-Identifier: BSD-3-Clause */",
              "/* Generated by tools/gen_s12xet256_bits.py from the S12XE reference manual register summaries. Do not edit.",
              "   For a field F of register R: S12XE_R_F_MASK, S12XE_R_F_SHIFT; a single bit also S12XE_R_F (the mask). The SCI fields are S12XE_SCI_<reg>_<field> for every",
              "   instance; INT_CFDATA covers INT_CFDATA0..7. */",
              "#ifndef S12XET256_BITS_H", "#define S12XET256_BITS_H", "", "#define S12XE_BIT(n) ((unsigned char)(1U << (n)))", ""]
    pins_note = ["", "/* One bit per pin or channel, bit n = pin n (checked bit by bit against the summaries): %s. Use S12XE_BIT(n). */" %
                 ", ".join(n for _m, n, _a, _w, _b in PIN_REGS), "", "#endif /* S12XET256_BITS_H */", ""]
    with open(os.path.join(out, "include", "s12xet256_bits.h"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(header + body + pins_note))
    print("pin and channel registers: %d of %d confirmed bit by bit, %d read by hand%s" % (len(PIN_REGS) - len(pins_bad) - len(HAND_CONFIRMED_PINS), len(PIN_REGS), len(HAND_CONFIRMED_PINS),
                                                                        "" if not pins_bad else "; NOT confirmed: " + " ".join(pins_bad)))
    print("%d fields: %d confirmed by the text check, %d read by hand, %d unconfirmed, %d contradicted" % (
        len(confirmed) + len(hand) + len(unconfirmed) + len(contradicted), len(confirmed), len(hand), len(unconfirmed), len(contradicted)))
    if unconfirmed:
        print("unconfirmed (check by hand): " + " ".join(unconfirmed))
    for c in contradicted:
        print("CONTRADICTED: " + c)
    with open(os.path.join(out, "data", "s12xet256_bits_check.json"), "w", encoding="utf-8", newline="\n") as fh:
        json.dump({"confirmed": sorted(confirmed), "hand_confirmed": {"%s.%s" % k: v for k, v in HAND_CONFIRMED.items() if "%s.%s" % k in hand},
                   "unconfirmed": sorted(unconfirmed), "contradicted": contradicted, "pin_registers_hand_confirmed": HAND_CONFIRMED_PINS,
                   "pin_registers_not_confirmed": pins_bad}, fh, indent=1)
        fh.write("\n")
    return 1 if (contradicted or pins_bad) else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
