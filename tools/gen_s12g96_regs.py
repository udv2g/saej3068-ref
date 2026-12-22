#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
"""Register header of the S12G96 for the registers our port uses: typed table below -> ports/s12g96/include/s12g96_regs.h, and every
typed register is checked against the reference manual's text.

    python3 -I tools/gen_s12g96_regs.py MC9S12GRMV1.txt ports/s12g96     (reads ports/s12g96/data/s12g96_device.json for the module bases)

The table is typed from the manual's register summaries (module base from Table 1-3 plus the register's offset; the port-integration
registers by absolute address). The check: for a register typed at offset O in a module with base B, the manual must show the name next
to the offset O (module-relative) or next to the absolute address. Three outcomes per register: CONFIRMED (found at our address),
UNCONFIRMED (the name is not found near any offset: reported, not an error: it needs a person with the manual open), CONTRADICTED
(the name is found next to other offsets in this module and not ours: the run fails).
"""
import json
import os
import re
import sys

# module key -> (name in Table 1-3 starts with, instance index among equal names) ; the base comes from the device JSON
MODULE_BASE_KEY = {"TIM": "TIM", "ADC": "ADC", "PWM": "PWM", "SCI0": "SCI0", "SCI1": "SCI1", "SCI2": "SCI2", "MMC": "MMC"}
# (name, module or None for absolute, offset-or-absolute address, width bytes)
REGS = []


def add(module, items, width=1):
    for name, off in items:
        REGS.append((name, module, off, width))


# port integration module: absolute addresses
add(None, [("PTT", 0x240), ("PTIT", 0x241), ("DDRT", 0x242), ("PERT", 0x244), ("PPST", 0x245),
           ("PTS", 0x248), ("PTIS", 0x249), ("DDRS", 0x24A), ("PERS", 0x24C), ("PPSS", 0x24D),
           ("PTP", 0x258), ("PTIP", 0x259), ("DDRP", 0x25A), ("PERP", 0x25C), ("PPSP", 0x25D), ("PIEP", 0x25E), ("PIFP", 0x25F),
           ("PTJ", 0x268), ("PTIJ", 0x269), ("DDRJ", 0x26A), ("PERJ", 0x26C), ("PPSJ", 0x26D), ("PIEJ", 0x26E), ("PIFJ", 0x26F),
           ("PT0AD", 0x270), ("PT1AD", 0x271), ("PTI0AD", 0x272), ("PTI1AD", 0x273), ("DDR0AD", 0x274), ("DDR1AD", 0x275),
           ("PER0AD", 0x278), ("PER1AD", 0x279), ("PPS0AD", 0x27A), ("PPS1AD", 0x27B), ("PIE0AD", 0x27C), ("PIE1AD", 0x27D),
           ("PIF0AD", 0x27E), ("PIF1AD", 0x27F)])
# memory map control
add("MMC", [("MMCCTL1", 0x03), ("PPAGE", 0x05)])  # offsets from the 0x0010 block: 0x0013, 0x0015
# timer
add("TIM", [("TIOS", 0x00), ("CFORC", 0x01), ("TSCR1", 0x06), ("TCTL1", 0x08), ("TCTL2", 0x09), ("TCTL3", 0x0A), ("TCTL4", 0x0B),
            ("TIE", 0x0C), ("TSCR2", 0x0D), ("TFLG1", 0x0E), ("TFLG2", 0x0F)])
add("TIM", [("TCNT", 0x04), ("TC0", 0x10), ("TC1", 0x12), ("TC2", 0x14), ("TC3", 0x16), ("TC4", 0x18), ("TC5", 0x1A), ("TC6", 0x1C), ("TC7", 0x1E)], 2)
# analog to digital
add("ADC", [("ATDCTL0", 0x00), ("ATDCTL1", 0x01), ("ATDCTL2", 0x02), ("ATDCTL3", 0x03), ("ATDCTL4", 0x04), ("ATDCTL5", 0x05),
            ("ATDSTAT0", 0x06), ("ATDDIENH", 0x0C), ("ATDDIENL", 0x0D)])
add("ADC", [("ATDDR0", 0x10), ("ATDDR1", 0x12), ("ATDDR2", 0x14), ("ATDDR3", 0x16)], 2)
# pulse width modulator
add("PWM", [("PWME", 0x00), ("PWMPOL", 0x01), ("PWMCLK", 0x02), ("PWMPRCLK", 0x03), ("PWMCAE", 0x04), ("PWMCTL", 0x05), ("PWMSCLA", 0x08)] +
    [("PWMPER%d" % n, 0x14 + n) for n in range(8)] + [("PWMDTY%d" % n, 0x1C + n) for n in range(8)])
# serial communication interfaces
for i in (0, 1, 2):
    add("SCI%d" % i, [("SCI%dBDH" % i, 0), ("SCI%dBDL" % i, 1), ("SCI%dCR1" % i, 2), ("SCI%dCR2" % i, 3), ("SCI%dSR1" % i, 4),
                      ("SCI%dSR2" % i, 5), ("SCI%dDRH" % i, 6), ("SCI%dDRL" % i, 7)])
# clock and power management: block 0x0034-0x003F (offsets from 0x34)
add("CPMU", [("CPMUSYNR", 0x00), ("CPMUREFDIV", 0x01), ("CPMUPOSTDIV", 0x02), ("CPMUFLG", 0x03), ("CPMUINT", 0x04), ("CPMUCLKS", 0x05),
             ("CPMUPLL", 0x06), ("CPMURTI", 0x07), ("CPMUCOP", 0x08), ("CPMUARMCOP", 0x0B)])
# the second CPMU block (0x02F0-0x02FF): absolute
add(None, [("CPMUOSC", 0x2FA), ("CPMUPROT", 0x2FB)])


# registers the text check cannot see (the manual shows them in a layout it does not match); each was read by hand in the manual
HAND_CONFIRMED = {
    **{"TC%d" % n: "timer register map: TC0H at module base + 0x0010, TC4H at + 0x0018 (two bytes each, so TCn = 0x10 + 2n)" for n in range(8)},
    "CPMUSYNR": "CPMU 10.3.2.1: address 0x0034", "CPMUREFDIV": "CPMU 10.3.2.2: address 0x0035",
    "CPMUPOSTDIV": "CPMU 10.3.2.3: address 0x0036", "CPMUARMCOP": "CPMU 10.3.2.12: address 0x003F",
}


def module_base(device, key):
    wanted = {"MMC": 0x10, "CPMU": 0x34, "TIM": 0x40, "ADC": 0x70, "PWM": 0xA0, "SCI0": 0xC8, "SCI1": 0xD0, "SCI2": 0xE8}[key]
    blocks = [b for b in device["register_blocks"] if b["first"] == wanted]
    if not blocks:
        raise SystemExit("no register block at 0x%04X in the device JSON for module %s" % (wanted, key))
    return blocks[0]["first"], blocks[0]["last"]


def near_offsets(text, name):
    """Offsets (hex numbers) the manual shows within three lines of the register name, as the first offset on that line."""
    found = set()
    pat = re.compile(r"(?<![A-Z0-9_])%s\d?(?![A-Za-z_])" % re.escape(name))
    for i, line in enumerate(text):
        if not pat.search(line):
            continue
        for j in range(max(0, i - 3), min(len(text), i + 2)):
            m = re.match(r"^\s*(?:[A-Z]\s+)?(?:Module Base\s*\+\s*)?0x([0-9A-F]{4})\b", text[j])
            if m:
                found.add(int(m.group(1), 16))
    return found


def main(argv):
    if len(argv) != 3:
        sys.stderr.write(__doc__)
        return 2
    text = open(argv[1], encoding="utf-8").read().split("\n")
    out = argv[2]
    device = json.load(open(os.path.join(out, "data", "s12g96_device.json"), encoding="utf-8"))
    rows, confirmed, unconfirmed, contradicted, hand = [], [], [], [], []
    seen = {}
    for name, module, off, width in REGS:
        if name in seen and seen[name] != (module, off):
            raise SystemExit("register %s typed twice differently" % name)
        seen[name] = (module, off)
        if module is None:
            addr, rel = off, off
        else:
            lo, hi = module_base(device, "CPMU" if module == "CPMU" else module)
            addr, rel = lo + off, off
            if addr + width - 1 > hi:
                raise SystemExit("register %s at 0x%04X lies outside its module block 0x%04X-0x%04X" % (name, addr, lo, hi))
        rows.append((name, addr, width))
        want = {addr, rel}
        got = near_offsets(text, name)
        if got & want:
            confirmed.append(name)
        elif got and all(g not in want for g in got) and (module is None or any(0 <= g <= 0xFF for g in got)):
            # the name is shown next to other offsets: contradicted unless every one of them lies in a different module's range
            contradicted.append((name, hex(addr), sorted(hex(g) for g in got)))
        elif name in HAND_CONFIRMED:
            hand.append(name)
        else:
            unconfirmed.append(name)
    h = ["/* SPDX-License-Identifier: BSD-3-Clause */",
         "/* Generated by tools/gen_s12g96_regs.py from the S12G reference manual register summaries (module bases of Table 1-3). Do not edit. */",
         "#ifndef S12G96_REGS_H", "#define S12G96_REGS_H", "", "#include <stdint.h>", "",
         "#ifdef S12G96_HOST_REGFILE",
         "/* host tests: the register file is an array the test owns; addresses index into it */",
         "extern volatile uint8_t s12g96_regfile[0x400];",
         "#define S12G96_REG8(a)  (s12g96_regfile[(a)])",
         "#define S12G96_REG16(a) (*(volatile uint16_t *)(void *)&s12g96_regfile[(a)])",
         "#else",
         "#define S12G96_REG8(a)  (*(volatile uint8_t *)(a))",
         "#define S12G96_REG16(a) (*(volatile uint16_t *)(a))",
         "#endif", ""]
    for name, addr, width in rows:
        h.append("#define S12G_%-12s S12G96_REG%d(0x%04XU)" % (name, 8 * width, addr))
        h.append("#define S12G_%s_ADDR 0x%04XU" % (name, addr))
    h += ["", "#endif /* S12G96_REGS_H */", ""]
    with open(os.path.join(out, "include", "s12g96_regs.h"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(h))
    print("%d registers: %d confirmed by the text check, %d read by hand in the manual, %d unconfirmed, %d contradicted" % (
        len(rows), len(confirmed), len(hand), len(unconfirmed), len(contradicted)))
    if unconfirmed:
        print("unconfirmed (check by hand): " + " ".join(unconfirmed))
    for c in contradicted:
        print("CONTRADICTED: %s typed at %s, the manual shows offsets %s" % c)
    with open(os.path.join(out, "data", "s12g96_regs_check.json"), "w", encoding="utf-8", newline="\n") as fh:
        json.dump({"confirmed": sorted(confirmed), "hand_confirmed": {n: HAND_CONFIRMED[n] for n in sorted(hand)}, "unconfirmed": sorted(unconfirmed), "contradicted": contradicted}, fh, indent=1)
        fh.write("\n")
    return 1 if contradicted else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
