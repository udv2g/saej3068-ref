# SPDX-License-Identifier: BSD-3-Clause
"""Wire-fact oracle: the LIN frame identifiers of the J3068 family, typed by hand from the standards.

Rule (conformance design, rules 1-3): this table is the oracle. It is NOT derived from any LDF, from generated
configuration, or from any header of this project; those are the things under test. If this file and a generated
artefact disagree, this file is right until the standard says otherwise.

Sources (clause numbers only, standards text paraphrased):
  base   SAE J3068     SEP2024  clause 8.4.1, Table 12 (pages 57-59 of the PDF)
  /1     SAE J3068/1   DEC2023  clause 5.2,   Table 1  (pages 20-22)
  /2     SAE J3068/2   JAN2024  clause 6.2,   Table 2  (pages 27-30)
  LIN    LIN 2.2A      clause 2.3.1.3 and Table 2.4 / section 2.8.2 (protected identifier = identifier + two parity bits)
  ISO    ISO 17987-3   5.2.2.5.3 (the same parity equations)

Facts used (paraphrased):
  * Frame names carry a prefix naming the publisher: Ca = cable assembly, Ev = EV, Se = supply equipment
    (base 8.4.1, /1 5.2, /2 6.2). The SE is the LIN commander; the EV and the cable assembly are responders (base 8.1, 8.2).
  * A response carries 8 data bytes (base 8.2); every row of the three tables lists bytes 0 to 7.
  * Identifiers 0..59 are available for unconditional frames (base 8.4.1.1); 60 is the go-to-sleep command (base 10.1).
  * Editions: base defines 0..14 (13 and 14 reserved; used in Protocol Version 1 only); /1 adds 15 and 16; /2 adds 21..25
    and, like /1, reserves the gap (17..20 in /2).

Names are not communicated over the data link (base 8.2): a name that differs from this table is reported as a finding,
an identifier that differs is a wire fault.
"""

SE, EV, CA = "SE", "EV", "CA"

BASE = "J3068 SEP2024 8.4.1 Table 12"
S1 = "J3068/1 DEC2023 5.2 Table 1"
S2 = "J3068/2 JAN2024 6.2 Table 2"

# id: (frame name, publisher, defined by, clause cite)
FRAMES = {
    0: ("SeVersionList", SE, "base", BASE + " p57; " + S1 + " p20; " + S2 + " p27"),
    1: ("EvVersionList", EV, "base", BASE + " p57; " + S1 + " p20; " + S2 + " p27"),
    2: ("SeStatus", SE, "base", BASE + " p57; " + S1 + " p20; " + S2 + " p28"),
    3: ("EvStatus", EV, "base", BASE + " p58; " + S1 + " p21; " + S2 + " p28"),
    4: ("EvPresentCurrents", EV, "base", BASE + " p58; " + S1 + " p21; " + S2 + " p28"),
    5: ("SeNomVoltages", SE, "base", BASE + " p58; " + S1 + " p21; " + S2 + " p28"),
    6: ("SeMaxCurrents", SE, "base", BASE + " p58; " + S1 + " p21; " + S2 + " p28"),
    7: ("EvMaxVoltages", EV, "base", BASE + " p58; " + S1 + " p21; " + S2 + " p28"),
    8: ("EvMinVoltages", EV, "base", BASE + " p58; " + S1 + " p21; " + S2 + " p28"),
    9: ("EvMaxMinCurrents", EV, "base", BASE + " p58; " + S1 + " p21; " + S2 + " p28"),
    10: ("CaProperties", CA, "base", BASE + " p59; " + S1 + " p21; " + S2 + " p29 (reserved for a future cable-assembly node, base 6.2.4)"),
    11: ("SeInfoList", SE, "base", BASE + " p59; " + S1 + " p22; " + S2 + " p29"),
    12: ("EvInfoList", EV, "base", BASE + " p59; " + S1 + " p22; " + S2 + " p29"),
    13: ("SeErrorList", SE, "base", BASE + " p59; " + S1 + " p22; " + S2 + " p29 (reserved; Protocol Version 1 only)"),
    14: ("EvErrorList", EV, "base", BASE + " p59; " + S1 + " p22; " + S2 + " p29 (reserved; Protocol Version 1 only)"),
    15: ("EvID", EV, "/1", S1 + " p22; " + S2 + " p29"),
    16: ("SeID", SE, "/1", S1 + " p22; " + S2 + " p29"),
    21: ("EvModeCtrl", EV, "/2", S2 + " p29"),
    22: ("SeModeCtrl", SE, "/2", S2 + " p30"),
    23: ("EvJ3072", EV, "/2", S2 + " p30"),
    24: ("SeJ3072", SE, "/2", S2 + " p30"),
    25: ("SeTargets1", SE, "/2", S2 + " p30"),
}

FRAME_LENGTH_BYTES = 8  # base 8.2

GO_TO_SLEEP_ID = 60  # base 8.4.1 Table 12 (row 60), base 10.1; LIN 2.2A 2.3.3.4 (the command frame)

# Identifier ranges that carry no J3068 frame, per edition (inclusive): (first, last, meaning)
RESERVED = {
    "base": [(15, 49, "reserved"), (50, 59, "application specific"), (61, 63, "not used in J3068")],
    "/1": [(17, 49, "reserved"), (50, 59, "application specific"), (61, 63, "not used in J3068")],
    "/2": [(17, 20, "reserved"), (26, 49, "reserved"), (50, 59, "application specific"), (61, 63, "not used in J3068")],
}

# Protected identifier (identifier + parity), typed from LIN 2.2A section 2.8.2 (Table 2.4) for every identifier above.
PID = {
    0: 0x80, 1: 0xC1, 2: 0x42, 3: 0x03, 4: 0xC4, 5: 0x85, 6: 0x06, 7: 0x47, 8: 0x08, 9: 0x49, 10: 0xCA,
    11: 0x8B, 12: 0x4C, 13: 0x0D, 14: 0x8E, 15: 0xCF, 16: 0x50, 21: 0x55, 22: 0xD6, 23: 0x97, 24: 0xD8,
    25: 0x99, 60: 0x3C,
}

# What a node publishes or subscribes to is decided by the publisher prefix and by the role of the node, not by the LDF:
# the SE publishes the Se* frames and subscribes to the Ev* and Ca* frames, the EV the reverse (cable assembly:
# publishes Ca*). Node names are the reference LDF's, mapped to roles by clause 8.1/8.2 (the commander is the SE).
NODE_ROLE = {"EVSE_Master": SE, "VehicleAC_charger_slave": EV, "Cable_Slave": CA}


def pid_from_id(frame_id):
    """The parity equations of LIN 2.2A 2.3.1.3 (P0 = ID0^ID1^ID2^ID4, P1 = not(ID1^ID3^ID4^ID5))."""
    b = [(frame_id >> i) & 1 for i in range(6)]
    p0 = b[0] ^ b[1] ^ b[2] ^ b[4]
    p1 = 1 ^ (b[1] ^ b[3] ^ b[4] ^ b[5])
    return (frame_id & 0x3F) | (p0 << 6) | (p1 << 7)


def frame_ids_by_name():
    return {name: fid for fid, (name, _pub, _ed, _cite) in FRAMES.items()}


# The two identifiers whose swap this oracle exists to catch.
EV_ID_FRAME_ID = 0x0F
SE_ID_FRAME_ID = 0x10
