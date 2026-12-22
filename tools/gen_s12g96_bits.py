#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""Bit and field masks of the S12G96 registers our port uses: typed table below -> ports/s12g96/include/s12g96_bits.h, and every typed
field is checked against the register summary figures of the reference manual's text.

    python3 -I tools/gen_s12g96_bits.py MC9S12GRMV1.txt ports/s12g96

The check, per field: the manual's summary row of the register (in the chapter of the module the part has) is read in its text layout; each
word of the row is assigned to the bit columns it covers (the header line "Bit 7 6 5 4 3 2 1 Bit 0" gives the column positions); the field
must be found as a word, or as a word with a bit range ("SYNDIV[5:0]"), over exactly its bits. Three outcomes: CONFIRMED, UNCONFIRMED
(the row is laid out in a way the check cannot read: needs a person with the manual open; hand-confirmed entries carry their citation),
CONTRADICTED (the name is found over other bits: the run fails).
"""
import json
import os
import re
import sys

# module -> (first line pattern, last line pattern) delimiting the chapter's register summary in the text; searched after the table of contents
REGIONS = {
    "CPMU": (r"S12CPMU Register Summary|CPMU Register Summary", r"10\.3\.2 +Register Descriptions"),
    "ADC": (r"ADC10B12C Register Summary \(Sheet 1 of 3\)", r"13\.3\.2 +Register Descriptions"),
    "PWM": (r"The scalable PWM Register Summary", r"^19\.3\.2\.1 "),
    "SCI": (r"SCI Register Summary \(Sheet 1 of 2\)", r"^20\.3\.2\.1 "),
    "TIM": (r"TIM16B8CV3 Register Summary \(Sheet 1 of 2\)", r"^23\.3\.2\.1 "),
    "PIM": (r"Table 2-19\. Block Register Map \(G1\)", r"Table 2-2[1-9]\."),  # the PIM block register map lists every pin of every port by name
}

# (module, register, [(field, hi bit, lo bit, [alternative words the summary may use])]); single bits have hi == lo
FIELDS = []


def reg(module, name, offset, fields):
    FIELDS.append((module, name, offset, fields))


# ---- clock and power management: 10.3.2
reg("CPMU", "CPMUSYNR", 0x0034, [("VCOFRQ", 7, 6, ["VCOFRQ[1:0]"]), ("SYNDIV", 5, 0, ["SYNDIV[5:0]"])])
reg("CPMU", "CPMUREFDIV", 0x0035, [("REFFRQ", 7, 6, ["REFFRQ[1:0]"]), ("REFDIV", 3, 0, ["REFDIV[3:0]"])])
reg("CPMU", "CPMUPOSTDIV", 0x0036, [("POSTDIV", 4, 0, ["POSTDIV[4:0]"])])
reg("CPMU", "CPMUFLG", 0x0037, [("RTIF", 7, 7, []), ("PORF", 6, 6, []), ("LVRF", 5, 5, []), ("LOCKIF", 4, 4, []), ("LOCK", 3, 3, []), ("ILAF", 2, 2, []), ("OSCIF", 1, 1, []), ("UPOSC", 0, 0, [])])
reg("CPMU", "CPMUINT", 0x0038, [("RTIE", 7, 7, []), ("LOCKIE", 4, 4, []), ("OSCIE", 1, 1, [])])
reg("CPMU", "CPMUCLKS", 0x0039, [("PLLSEL", 7, 7, []), ("PSTP", 6, 6, []), ("PRE", 3, 3, []), ("PCE", 2, 2, []),
                         ("RTIOSCSEL", 1, 1, ["OSCSEL"])])  # the summary splits the name over two lines: "RTI" above "OSCSEL"
reg("CPMU", "CPMURTI", 0x003B, [("RTDEC", 7, 7, []), ("RTR6", 6, 6, []), ("RTR5", 5, 5, []), ("RTR4", 4, 4, []), ("RTR3", 3, 3, []), ("RTR2", 2, 2, []),
                        ("RTR1", 1, 1, []), ("RTR0", 0, 0, [])])
reg("CPMU", "CPMUCOP", 0x003C, [("WCOP", 7, 7, []), ("RSBCK", 6, 6, []), ("WRTMASK", 5, 5, []), ("CR2", 2, 2, []), ("CR1", 1, 1, []), ("CR0", 0, 0, [])])
reg("CPMU", "CPMUOSC", 0x02FA, [("OSCE", 7, 7, [])])
reg("CPMU", "CPMUPROT", 0x02FB, [("PROT", 0, 0, [])])

# ---- ADC10B12C (the part's ADC: 10 bit, 12 channels): 13.3.2
reg("ADC", "ATDCTL1", 0x0001, [("SRES", 6, 5, ["SRES1", "SRES0"]), ("SMP_DIS", 4, 4, [])])
reg("ADC", "ATDCTL3", 0x0003, [("DJM", 7, 7, []), ("S8C", 6, 6, []), ("S4C", 5, 5, []), ("S2C", 4, 4, []), ("S1C", 3, 3, []), ("FIFO", 2, 2, [])])
reg("ADC", "ATDCTL4", 0x0004, [("SMP", 7, 5, ["SMP2", "SMP1", "SMP0"]), ("PRS", 4, 0, ["PRS[4:0]"])])
reg("ADC", "ATDCTL5", 0x0005, [("SC", 6, 6, []), ("SCAN", 5, 5, []), ("MULT", 4, 4, []), ("CD", 3, 3, []), ("CC", 2, 2, []), ("CB", 1, 1, []), ("CA", 0, 0, [])])
reg("ADC", "ATDSTAT0", 0x0006, [("SCF", 7, 7, [])])

# ---- PWM: 19.3.2
reg("PWM", "PWMPRCLK", 0x0003, [("PCKB", 6, 4, ["PCKB2", "PCKB1", "PCKB0"]), ("PCKA", 2, 0, ["PCKA2", "PCKA1", "PCKA0"])])

# ---- SCI: 20.3.2
reg("SCI", "SCIxCR1", 0x0002, [("LOOPS", 7, 7, []), ("SCISWAI", 6, 6, []), ("RSRC", 5, 5, []), ("M", 4, 4, []), ("WAKE", 3, 3, []), ("ILT", 2, 2, []), ("PE", 1, 1, []), ("PT", 0, 0, [])])
reg("SCI", "SCIxCR2", 0x0003, [("TIE", 7, 7, []), ("TCIE", 6, 6, []), ("RIE", 5, 5, []), ("ILIE", 4, 4, []), ("TE", 3, 3, []), ("RE", 2, 2, []), ("RWU", 1, 1, []), ("SBK", 0, 0, [])])
reg("SCI", "SCIxSR1", 0x0004, [("TDRE", 7, 7, []), ("TC", 6, 6, []), ("RDRF", 5, 5, []), ("IDLE", 4, 4, []), ("OR", 3, 3, []), ("NF", 2, 2, []), ("FE", 1, 1, []), ("PF", 0, 0, [])])

# ---- timer TIM16B8C: 23.3.2
reg("TIM", "TSCR1", 0x0006, [("TEN", 7, 7, []), ("TSWAI", 6, 6, []), ("TSFRZ", 5, 5, []), ("TFFCA", 4, 4, []), ("PRNT", 3, 3, [])])
reg("TIM", "TSCR2", 0x000D, [("TOI", 7, 7, []), ("TCRE", 3, 3, []), ("PR", 2, 0, ["PR2", "PR1", "PR0"])])

# registers the text check cannot read, each read by hand in the manual (what was read, where)
HAND_CONFIRMED = {
    ("CPMUCLKS", "RTIOSCSEL"): "10.3.2.6, Table 10-5: bit 1, 'RTI Clock Select', 0 = IRCCLK, 1 = OSCCLK; summary shows the name split over two lines",
}

# Pin registers of the port integration module: bit n of PTx / DDRx / PERx / PPSx / PIEx / PIFx is pin n. Checked by name below.
PIN_REGS = [("PTT", 0x240), ("DDRT", 0x242), ("PTS", 0x248), ("DDRS", 0x24A), ("PTP", 0x258), ("PTIP", 0x259), ("DDRP", 0x25A), ("PPSP", 0x25D),
            ("PIEP", 0x25E), ("PIFP", 0x25F), ("PTJ", 0x268), ("PTIJ", 0x269), ("DDRJ", 0x26A), ("PT0AD", 0x270), ("DDR0AD", 0x274)]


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


def columns(header_line):
    """Centre column of each bit 7..0 from a 'Bit 7 6 5 4 3 2 1 Bit 0' header line, or None."""
    m = re.search(r"Bit 7\s+6\s+5\s+4\s+3\s+2\s+1\s+Bit 0", header_line)
    if not m:
        return None
    seg = header_line[m.start():m.end()]
    cols = [m.start() + t.start() for t in re.finditer(r"\d", seg)]
    return cols[:8] if len(cols) >= 8 else None


ADDR = re.compile(r"^\s*0x([0-9A-Fa-f]{4})\b")


def rows_at(lines, lo_i, hi_i, offset):
    """All summary rows of the register at `offset`, each a list of (word, bits it covers): the lines from the one starting with that address
    to the next address line (at most four lines), plus the line above (read-only bits are drawn on the row's R line), in the column layout of
    the nearest header above."""
    cols = None
    rows = []
    for i in range(lo_i, hi_i):
        c = columns(lines[i])
        if c:
            cols = c
        m = ADDR.match(lines[i])
        if not (m and int(m.group(1), 16) == offset and cols):
            continue
        centre = {b: cols[7 - b] for b in range(8)}
        words = []
        first = i - 1 if i > lo_i and not ADDR.match(lines[i - 1]) else i
        for j in range(first, min(hi_i, i + 4)):
            if j > i and ADDR.match(lines[j]):
                break
            for w in re.finditer(r"\S+", lines[j]):
                t = w.group(0)
                if t in ("R", "W") or re.match(r"^0x[0-9A-Fa-f]+$", t):
                    continue
                covered = {b for b, cx in centre.items() if w.start() - 2 <= cx <= w.end() + 1}
                words.append((t, covered))
        rows.append(words)
    return rows


def check_field(rows, field, hi, lo, alts):
    """CONFIRMED when some row shows the field's name over exactly its bits, CONTRADICTED when it is shown only over other bits, else UNCONFIRMED."""
    if not rows:
        return "UNCONFIRMED", "no row at that address"
    want = set(range(lo, hi + 1))
    accept = {field} | set(alts)
    seen = set()
    for words in rows:
        got = set()
        for w, covered in words:
            rng = re.search(r"\[(\d+):(\d+)\]$", w)
            if rng and re.sub(r"\[\d+:\d+\]$", "", w) in accept and covered:
                # "SYNDIV[5:0]": the range is the field's own bit numbering (its width), and the word is drawn centred over the field
                width = int(rng.group(1)) - int(rng.group(2)) + 1
                if width == hi - lo + 1 and abs(sum(covered) / len(covered) - (hi + lo) / 2.0) <= 0.75:
                    got |= want
                else:
                    got |= covered
            elif w in accept:
                got |= covered
        if want <= got:
            return "CONFIRMED", None
        seen |= got
    if seen:
        return "CONTRADICTED", "the manual shows %s over bits %s" % (field, sorted(seen))
    return "UNCONFIRMED", None


def pin_reg_ok(rows, name):
    """A pin register's row lists NAME7 ... NAME0 in that order (every pin of the port by its own name)."""
    want = ["%s%d" % (name, n) for n in range(7, -1, -1)]
    return any([w for w, _ in words if re.fullmatch(name + r"\d", w)] == want for words in rows)


def main(argv):
    if len(argv) != 3:
        sys.stderr.write(__doc__)
        return 2
    text = open(argv[1], encoding="utf-8").read()
    out = argv[2]
    reg_map, lines = regions(text)
    confirmed, hand, unconfirmed, contradicted = [], [], [], []
    header = ["/* SPDX-License-Identifier: BSD-3-Clause */",
              "/* Generated by tools/gen_s12g96_bits.py from the S12G reference manual register summaries. Do not edit.",
              "   For a field F of register R: S12G_R_F_MASK, S12G_R_F_SHIFT; a single bit also S12G_R_F (the mask). */",
              "#ifndef S12G96_BITS_H", "#define S12G96_BITS_H", "", "#define S12G_BIT(n) (1U << (n))", ""]
    body = []
    pin_status = []
    for name, addr in PIN_REGS:
        lo_i, hi_i = reg_map["PIM"]
        rows = rows_at(lines, lo_i, hi_i, addr)
        pin_status.append((name, addr, [] if pin_reg_ok(rows, name) else list(range(8))))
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
            r = regname.replace("SCIx", "SCI")  # one set of names for the three SCI instances: S12G_SCI_CR1_..., see s12g96_regs.h for the per-instance registers
            if r.startswith("SCI"):
                r = "SCI_" + r[3:]
            body.append("#define S12G_%s_%s_MASK  0x%02XU" % (r, field, mask))
            body.append("#define S12G_%s_%s_SHIFT %d" % (r, field, lo))
            if hi == lo:
                body.append("#define S12G_%s_%s      0x%02XU" % (r, field, mask))
    pin_bad = [(n, hex(a), bad) for n, a, bad in pin_status if bad]
    print("pin registers: %d of %d confirmed bit by bit (bit n of PTx is pin n)%s" % (len(pin_status) - len(pin_bad), len(pin_status),
          "" if not pin_bad else "; not confirmed: " + ", ".join("%s at %s bits %s" % x for x in pin_bad)))
    pins_note = ["", "/* Pin registers (PTT, DDRT, PTP, DDRP, PPSP, PIEP, PIFP, PTJ, DDRJ, PTIJ, PT0AD, DDR0AD, PTS, DDRS): bit n of each is pin n; use S12G_BIT(n). */", "",
                 "#endif /* S12G96_BITS_H */", ""]
    with open(os.path.join(out, "include", "s12g96_bits.h"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(header + body + pins_note))
    print("%d fields: %d confirmed by the text check, %d read by hand, %d unconfirmed, %d contradicted" % (
        len(confirmed) + len(hand) + len(unconfirmed) + len(contradicted), len(confirmed), len(hand), len(unconfirmed), len(contradicted)))
    if unconfirmed:
        print("unconfirmed (check by hand): " + " ".join(unconfirmed))
    for c in contradicted:
        print("CONTRADICTED: " + c)
    with open(os.path.join(out, "data", "s12g96_bits_check.json"), "w", encoding="utf-8", newline="\n") as fh:
        json.dump({"confirmed": sorted(confirmed), "hand_confirmed": {"%s.%s" % k: v for k, v in HAND_CONFIRMED.items() if "%s.%s" % k in hand},
                   "unconfirmed": sorted(unconfirmed), "contradicted": contradicted}, fh, indent=1)
        fh.write("\n")
    return 1 if contradicted else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
