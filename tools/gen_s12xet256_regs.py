#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware
"""Register header of the MC9S12XET256 for the registers our port uses: the typed table below -> ports/s12xet256/include/s12xet256_regs.h, and every
typed register is checked against the S12XE reference manual's text (outcomes as in tools/gen_s12g96_regs.py: CONFIRMED, UNCONFIRMED, CONTRADICTED;
a contradicted register fails the run). The check is stricter than the S12G96's: a register's address is the one on its own summary row (the line
that names it, or the address line at most two lines above it, the R line of the row), so the neighbouring row's address cannot confirm it.

    python3 -I tools/gen_s12xet256_regs.py std/MC9S12XEP100RMV1.txt ports/s12xet256     (reads data/s12xet256_device.json for the module bases)

Module registers are typed as an offset from the module's base (Table 1-1); the manual's register summaries show the offset, the port integration
module's map shows absolute addresses. Where the summary names a register generically (the SCI chapter's SCICR2 for every SCI instance) the check
looks for that name.
"""
import json
import os
import re
import sys

# module key -> base (the first address of its block in Table 1-1, checked against the device JSON)
BASES = {"MMC": 0x0010, "CRG": 0x0034, "ECT": 0x0040, "SCI2": 0x00B8, "SCI0": 0x00C8, "SCI1": 0x00D0, "INT": 0x0120, "SCI4": 0x0130,
         "ATD0": 0x02C0, "PWM": 0x0300, "PIT": 0x0340}
REGS = []   # (our name, module or None for absolute, offset or absolute address, width in bytes, the manual's name)


def add(module, items, width=1):
    for item in items:
        name, off = item[0], item[1]
        REGS.append((name, module, off, width, item[2] if len(item) > 2 else name))


# port integration module: absolute addresses (2.3.1)
add(None, [("PORTA", 0x0000), ("PORTB", 0x0001), ("DDRA", 0x0002), ("DDRB", 0x0003), ("PORTE", 0x0008), ("DDRE", 0x0009), ("PUCR", 0x000C),
           ("PORTK", 0x0032), ("DDRK", 0x0033),
           ("PTT", 0x0240), ("PTIT", 0x0241), ("DDRT", 0x0242),
           ("PTP", 0x0258), ("PTIP", 0x0259), ("DDRP", 0x025A), ("PERP", 0x025C), ("PPSP", 0x025D), ("PIEP", 0x025E), ("PIFP", 0x025F),
           ("PTH", 0x0260), ("PTIH", 0x0261), ("DDRH", 0x0262), ("PERH", 0x0264), ("PPSH", 0x0265), ("PIEH", 0x0266), ("PIFH", 0x0267),
           ("PTJ", 0x0268), ("PTIJ", 0x0269), ("DDRJ", 0x026A), ("PERJ", 0x026C), ("PIEJ", 0x026E), ("PIFJ", 0x026F),
           ("PT0AD0", 0x0270), ("PT1AD0", 0x0271), ("DDR0AD0", 0x0272), ("DDR1AD0", 0x0273), ("PER0AD0", 0x0276), ("PER1AD0", 0x0277)])
# memory mapping control (3.3.1)
add("MMC", [("PPAGE", 0x05), ("RPAGE", 0x06)])
# clocks and reset generator (11.3.1)
add("CRG", [("SYNR", 0x00), ("REFDV", 0x01), ("POSTDIV", 0x02), ("CRGFLG", 0x03), ("CRGINT", 0x04), ("CLKSEL", 0x05), ("PLLCTL", 0x06),
            ("RTICTL", 0x07), ("COPCTL", 0x08), ("ARMCOP", 0x0B)])
# enhanced capture timer (14.3.1)
add("ECT", [("TIOS", 0x00), ("TSCR1", 0x06), ("TCTL1", 0x08), ("TCTL2", 0x09), ("TIE", 0x0C), ("TSCR2", 0x0D), ("TFLG1", 0x0E), ("TFLG2", 0x0F),
            ("OCPD", 0x2C)])
add("ECT", [("TCNT", 0x04), ("TC3", 0x16)], 2)
# analog-to-digital converter ATD0 (13.3.1)
add("ATD0", [("ATDCTL0", 0x00), ("ATDCTL1", 0x01), ("ATDCTL2", 0x02), ("ATDCTL3", 0x03), ("ATDCTL4", 0x04), ("ATDCTL5", 0x05), ("ATDSTAT0", 0x06)])
add("ATD0", [("ATDDR0", 0x10)], 2)
# pulse width modulator (19.3.1)
add("PWM", [("PWME", 0x00), ("PWMPOL", 0x01), ("PWMCLK", 0x02), ("PWMPRCLK", 0x03), ("PWMCAE", 0x04), ("PWMCTL", 0x05), ("PWMSCLA", 0x08), ("PWMSCLB", 0x09),
            ("PWMPER6", 0x1A), ("PWMDTY6", 0x22), ("PWMSDN", 0x24)])
# serial communication interfaces (20.3.1): the summary names them SCIxxx for every instance
for sci in (0, 1, 2, 4):
    add("SCI%d" % sci, [("SCI%dBDH" % sci, 0, "SCIBDH"), ("SCI%dBDL" % sci, 1, "SCIBDL"), ("SCI%dCR1" % sci, 2, "SCICR1"), ("SCI%dCR2" % sci, 3, "SCICR2"),
                        ("SCI%dSR1" % sci, 4, "SCISR1"), ("SCI%dSR2" % sci, 5, "SCISR2"), ("SCI%dDRH" % sci, 6, "SCIDRH"), ("SCI%dDRL" % sci, 7, "SCIDRL")])
# interrupt module (6.3.1): absolute in its summary
add("INT", [("IVBR", 0x01), ("INT_CFADDR", 0x07)] + [("INT_CFDATA%d" % n, 0x08 + n) for n in range(8)])
# periodic interrupt timer (18.3.1): to switch off what an earlier program left enabled, and to see how long ago the LIN driver's tick was due
add("PIT", [("PITCFLMT", 0x00), ("PITCE", 0x02), ("PITINTE", 0x04), ("PITTF", 0x05)])
add("PIT", [("PITCNT0", 0x0A)], 2)

ADDR = re.compile(r"^\s*0x([0-9A-Fa-f]{4})\b")


def row_addresses(text, name):
    """The addresses of the summary rows whose register name is `name` (the first word of the line after an address and an R or W, or the first
    word of a line just below the row's address line; in the SCI summary a footnote digit after the name is allowed)."""
    found = set()
    for i, line in enumerate(text):
        words = line.split()
        k = 0
        if words and ADDR.match(words[0]):          # an address line: the name follows the address (and an R or W); a line that starts with R or W is a bit row
            k = 1
            while k < len(words) and words[k] in ("R", "W"):
                k += 1
        footnote = r"\d?" if name.startswith("SCI") else ""      # the SCI summary marks some names with a footnote digit; elsewhere a digit is a bit (PTIT7)
        if k >= len(words) or not re.fullmatch(re.escape(name) + footnote, words[k]):
            continue
        if ADDR.match(line):
            found.add(int(ADDR.match(line).group(1), 16))
            continue
        for j in (i - 1, i - 2):
            if j >= 0 and ADDR.match(text[j]):
                found.add(int(ADDR.match(text[j]).group(1), 16))
                break
    return found


# registers the text check cannot see, each read by hand in the manual
HAND_CONFIRMED = {}   # none needed today: every register is found on its own summary row


def main(argv):
    if len(argv) != 3:
        sys.stderr.write(__doc__)
        return 2
    text = open(argv[1], encoding="utf-8").read().split("\n")
    out = argv[2]
    device = json.load(open(os.path.join(out, "data", "s12xet256_device.json"), encoding="utf-8"))
    blocks = {b["first"]: b for b in device["register_blocks"]}
    rows, confirmed, unconfirmed, contradicted, hand = [], [], [], [], []
    seen = {}
    for name, module, off, width, manual_name in REGS:
        if name in seen:
            raise SystemExit("register %s typed twice" % name)
        seen[name] = (module, off)
        if module is None:
            addr = off
        else:
            base = BASES[module]
            if base not in blocks:
                raise SystemExit("no register block at 0x%04X in the device JSON for module %s" % (base, module))
            addr = base + off
            if addr + width - 1 > blocks[base]["last"]:
                raise SystemExit("register %s at 0x%04X lies outside its module block 0x%04X-0x%04X" % (name, addr, base, blocks[base]["last"]))
        rows.append((name, addr, width))
        want = {addr, off}
        got = row_addresses(text, manual_name)
        if got & want:
            confirmed.append(name)
        elif name in HAND_CONFIRMED:
            hand.append(name)
        elif got:
            contradicted.append((name, hex(addr), sorted(hex(g) for g in got)))
        else:
            unconfirmed.append(name)
    h = ["/* SPDX-License-Identifier: BSD-3-Clause */",
         "/* Generated by tools/gen_s12xet256_regs.py from the S12XE reference manual register summaries (module bases of Table 1-1). Do not edit. */",
         "#ifndef S12XET256_REGS_H", "#define S12XET256_REGS_H", "", "#include <stdint.h>", "",
         "#ifdef S12XET256_HOST_REGFILE",
         "/* host tests: the register file is an array the test owns; addresses index into it */",
         "extern volatile uint8_t s12xet256_regfile[0x400];",
         "#define S12XET256_REG8(a)  (s12xet256_regfile[(a)])",
         "#define S12XET256_REG16(a) (*(volatile uint16_t *)(void *)&s12xet256_regfile[(a)])",
         "#else",
         "#define S12XET256_REG8(a)  (*(volatile uint8_t *)(a))",
         "#define S12XET256_REG16(a) (*(volatile uint16_t *)(a))",
         "#endif", ""]
    for name, addr, width in rows:
        h.append("#define S12XE_%-12s S12XET256_REG%d(0x%04XU)" % (name, 8 * width, addr))
        h.append("#define S12XE_%s_ADDR 0x%04XU" % (name, addr))
    h += ["", "#endif /* S12XET256_REGS_H */", ""]
    with open(os.path.join(out, "include", "s12xet256_regs.h"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(h))
    print("%d registers: %d confirmed by the text check, %d read by hand in the manual, %d unconfirmed, %d contradicted" % (
        len(rows), len(confirmed), len(hand), len(unconfirmed), len(contradicted)))
    if unconfirmed:
        print("unconfirmed (check by hand): " + " ".join(unconfirmed))
    for c in contradicted:
        print("CONTRADICTED: %s typed at %s, the manual shows offsets %s" % c)
    with open(os.path.join(out, "data", "s12xet256_regs_check.json"), "w", encoding="utf-8", newline="\n") as fh:
        json.dump({"confirmed": sorted(confirmed), "hand_confirmed": {n: HAND_CONFIRMED[n] for n in sorted(hand)}, "unconfirmed": sorted(unconfirmed),
                   "contradicted": contradicted}, fh, indent=1)
        fh.write("\n")
    return 1 if contradicted else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
