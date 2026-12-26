/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * pair_node.c - the harness of one node of the pair bench. Compiled once per role with `-include <role>_rename.h` (every global name of the
 * role's lincp, core, tables and host HAL renamed) and -DPAIR_NODE_GETTER=<role>_pair_node, so that what it calls is that role's copy.
 */
#include "pair_node.h"
#include "lincp.h"
#include "scheduler.h"
#include "lin-cp.h"
#include "ids_handler.h"
#include "globals.h"
#include "evse_smarts.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#ifdef PAIR_REAL_DRIVER
#include "vbus.h"
void sim_cpu_busy_until(vb_time_t t);
#endif

extern SCHEDULE_PICKER SchedulePicker[2];

static void n_reset(void) { hal_host_reset(); }
static void n_init(void) { lincp_init(); }
static void n_tick(void) { lincp_tick(); }
static void n_main_step(void) { lincp_main_step(); }
static void n_edge(uint8_t ch, bool rising, uint16_t counter, uint16_t late) { lincp_pilot_edge(ch, rising, counter, late); }
static void n_window(void) { lincp_pilot_window_expired(); }
static void n_console_rx(uint8_t c) { lincp_console_rx(c); }
static void n_timeout(unsigned ifc) { lin_lld_timeout_service((l_ifc_handle)ifc); }
static uint8_t n_picker(uint8_t ch) { return (uint8_t)SchedulePicker[ch]; }
static void n_status(uint8_t ch) { PrintLinCPStatus(ch); }
static int n_own_status_op(void) {
#ifdef ROLE_EV
    return -1;
#else
    return (int)l_u8_rd_LI0_SeStatusOp_SeStatus();
#endif
}
static void n_poke_selected_version(uint8_t v) {
#ifdef ROLE_EV
    l_u8_wr_LI0_EvSelectedVersion(v);
#else
    l_u8_wr_LI0_SeSelectedVersion(v);
#endif
}
static void n_poke_info_page(unsigned page, const unsigned char e[6]) {
#ifdef ROLE_EV
    l_u8_wr_LI0_EvInfoPageNumber(page);
    l_u8_wr_LI0_EvInfoEntry1(e[0]); l_u8_wr_LI0_EvInfoEntry2(e[1]); l_u8_wr_LI0_EvInfoEntry3(e[2]);
    l_u8_wr_LI0_EvInfoEntry4(e[3]); l_u8_wr_LI0_EvInfoEntry5(e[4]); l_u8_wr_LI0_EvInfoEntry6(e[5]);
#else
    l_u8_wr_LI0_SeInfoPageNumber(page);
    l_u8_wr_LI0_SeInfoEntry1(e[0]); l_u8_wr_LI0_SeInfoEntry2(e[1]); l_u8_wr_LI0_SeInfoEntry3(e[2]);
    l_u8_wr_LI0_SeInfoEntry4(e[3]); l_u8_wr_LI0_SeInfoEntry5(e[4]); l_u8_wr_LI0_SeInfoEntry6(e[5]);
#endif
}
static void n_cpu_busy_us(unsigned us) {
#ifdef PAIR_REAL_DRIVER
    sim_cpu_busy_until(vb_now_ns() + (vb_time_t)us * 1000ULL);
#else
    (void)us;
#endif
}
static int n_flag(unsigned id) {
    switch (id) {
#ifdef ROLE_EV
    case 0: return (int)l_flg_tst_LI0_SeVersionList_flag();
    case 1: return (int)l_flg_tst_LI0_EvVersionList_flag();
#else
    case 0: return (int)l_flg_tst_LI0_SeVersionList_flag();
    case 1: return (int)l_flg_tst_LI0_EvVersionList_flag();
#endif
    default: return -1;
    }
}

/* ---- the data stage: what the application writes for the peer, and what the peer's layer holds of it ---------------------------------------------------------------------
   Both structures are defined for both roles (ids_handler.h). The layer's own buffers: the application writes the values of the next cycle into the inactive transmit
   buffer (it becomes the active one at the end of the cycle in progress); the receive side swaps a cycle's values into the inactive receive buffer when it has seen all of them. */
#ifdef ROLE_EV
extern se_data_t * _FAR_ inact_data_rcv[];
#else
extern ev_data_t * _FAR_ inact_data_rcv[];
#endif

typedef struct { const char *name, *std; unsigned off, size, mask_bits; } dfield_t;   /* the layer's member, the standard's name of the field, where it lies, how many bits it can hold on the wire */
#define DF(T, f, bits) { #f, #f, (unsigned)offsetof(T, f), (unsigned)sizeof(((T *)0)->f), bits }
#define DFA(T, f, stdname, bits) { #f, stdname, (unsigned)offsetof(T, f), (unsigned)sizeof(((T *)0)->f), bits }
static const dfield_t EV_FIELDS[] = {
    DF(ev_data_vars_t, EvOdometer, 32), /* latch, override and lock are the EV's own state: not the product's to write */
    DFA(ev_data_vars_t, EvHVESSDishargeCapacity, "EvHVESSDschCapacity", 24), DF(ev_data_vars_t, EvHVESSChargeCapacity, 24), DF(ev_data_vars_t, EvHVESSRange, 16), DF(ev_data_vars_t, EvFuelRange, 16), DFA(ev_data_vars_t, EvEVTimeToEnergyForDept, "EVTimeToEnergyForDept", 16),
    DF(ev_data_vars_t, EvDurMin, 16), DF(ev_data_vars_t, EvChaDurMax, 16), DF(ev_data_vars_t, EvDschDurMax, 16), DF(ev_data_vars_t, EvTimeReqNum, 8), DFA(ev_data_vars_t, EvEVTimeToRange, "EVTimeToRange", 16),
    DFA(ev_data_vars_t, EvEVTimeToEnergy, "EVTimeToEnergy", 16), DF(ev_data_vars_t, EvHVESSVoltage, 16), DF(ev_data_vars_t, EvHVESSCurrent, 16), DF(ev_data_vars_t, EvHVESSHealth, 8), DF(ev_data_vars_t, EvHVESSUserSOC, 8),
    DF(ev_data_vars_t, EvACActivePower, 16), DF(ev_data_vars_t, EvACReactivePower, 16), DF(ev_data_vars_t, EvACFrequency, 8), DF(ev_data_vars_t, EvL1NVolts, 16), DF(ev_data_vars_t, EvL2NVolts, 16),
    DF(ev_data_vars_t, EvL3NVolts, 16), DF(ev_data_vars_t, EvAmbientTemp, 16), DF(ev_data_vars_t, EvCabinTemp, 16), DF(ev_data_vars_t, EvHVESSCellTemp, 16), DF(ev_data_vars_t, EvMaxHVESSTemp, 16),
    DF(ev_data_vars_t, EvMinHVESSTemp, 16), DF(ev_data_vars_t, EvHVESSElecTemp, 8), DF(ev_data_vars_t, EvMaxHVESSCellVolt, 16), DF(ev_data_vars_t, EvMinHVESSCellVolt, 16),
    DF(ev_data_vars_t, EvNumHVESSCellBalancing, 16), DF(ev_data_vars_t, EvStatusCellVoltDiff, 4), DF(ev_data_vars_t, EvStatusCellBal, 2), DF(ev_data_vars_t, EvActiveCellBal, 2),
    DF(ev_data_vars_t, EvChargerTemp, 16), DF(ev_data_vars_t, EvMaxChargerTemp, 16), DF(ev_data_vars_t, EvInletTemp, 8), DF(ev_data_vars_t, EvHVESSTemp, 8),
};
static const dfield_t SE_FIELDS[] = {
    DF(se_data_vars_t, SeRmtMgmtStatus, 8), DF(se_data_vars_t, SeEvTripStatus, 8), DF(se_data_vars_t, SeSeTripStatus, 8), DF(se_data_vars_t, SeExptTripPerct, 8),
    DF(se_data_vars_t, SeTimeReqNum, 8), DF(se_data_vars_t, SeHVESSRangeCalc, 16), DF(se_data_vars_t, SeHVESSEnergyCalc, 24),
};

/* the widths of the fields that share a byte of a page with others (the first three of page 97, the three cell-balancing status fields) are the pages' bits, not the members' types */
/* the value a field of the sender's structure is given for a seed: every byte of it different, never 0 and never all ones (which the layer uses for "not written") */
static unsigned long d_value(unsigned idx, unsigned seed, unsigned bits) {
    unsigned long v = ((unsigned long)(idx + 0x21U + seed) * 0x01010101UL) ^ 0x0A0B0C0DUL;
    v &= 0xFFFFFFFFUL;
    if (bits < 32U) v &= (1UL << bits) - 1UL;
    if (bits == 2U) v = 1U + (idx + seed) % 2U;          /* 1, 2 (3 is "not available") */
    if (bits == 4U) v = 1U + (idx + seed) % 14U;         /* 1..14 (15 is "not available") */
    if (bits == 3U) v = 1U + (idx + seed) % 6U;          /* 1..6 (7 is the "not available" of the 3-bit enum) */
    if (v == 0 || (bits < 32U && v == (1UL << bits) - 1UL)) v = 1U;
    return v;
}
static void d_put(void *base, const dfield_t *f, unsigned long v) {
    unsigned i;
    unsigned char *p = (unsigned char *)base + f->off;
    for (i = 0; i < f->size; i++) p[i] = 0;
    for (i = 0; i < f->size; i++) p[i] = (unsigned char)((v >> (8U * i)) & 0xFFU);   /* the host is little-endian; the size is that of the member */
}
static unsigned long d_get(const void *base, const dfield_t *f) {
    unsigned i;
    unsigned long v = 0;
    const unsigned char *p = (const unsigned char *)base + f->off;
    for (i = 0; i < f->size; i++) v |= (unsigned long)p[i] << (8U * i);
    return v;
}
static void n_data_tx(unsigned seed) {
    unsigned i;
#ifdef ROLE_EV
    for (i = 0; i < sizeof EV_FIELDS / sizeof EV_FIELDS[0]; i++) d_put(&inact_data_xmit[0]->v, &EV_FIELDS[i], d_value(i, seed, EV_FIELDS[i].mask_bits));
#else
    for (i = 0; i < sizeof SE_FIELDS / sizeof SE_FIELDS[0]; i++) d_put(&inact_data_xmit[0]->v, &SE_FIELDS[i], d_value(i, seed, SE_FIELDS[i].mask_bits));
#endif
}
/* the value this node's n_data_tx(seed) gave the field the standard calls std_name (0: the layer has no such member) */
static int n_data_expect(const char *std_name, unsigned seed, unsigned long *v) {
    unsigned i, n;
#ifdef ROLE_EV
    const dfield_t *tab = EV_FIELDS; n = (unsigned)(sizeof EV_FIELDS / sizeof EV_FIELDS[0]);
#else
    const dfield_t *tab = SE_FIELDS; n = (unsigned)(sizeof SE_FIELDS / sizeof SE_FIELDS[0]);
#endif
    for (i = 0; i < n; i++) {
        if (strcmp(tab[i].std, std_name) == 0) { *v = d_value(i, seed, tab[i].mask_bits); return 1; }
    }
    return 0;
}
/* how many fields of the peer's data structure the layer holds with the value the peer's n_data_tx(seed) gave them; the names of the fields that differ go to `bad` */
static unsigned n_data_rx(unsigned seed, char *bad, unsigned bad_size, unsigned *total) {
    unsigned i, good = 0, n;
    const dfield_t *tab;
    const void *rx = &inact_data_rcv[0]->v;
    if (bad_size) bad[0] = 0;
#ifdef ROLE_EV
    tab = SE_FIELDS; n = (unsigned)(sizeof SE_FIELDS / sizeof SE_FIELDS[0]);
#else
    tab = EV_FIELDS; n = (unsigned)(sizeof EV_FIELDS / sizeof EV_FIELDS[0]);
#endif
    for (i = 0; i < n; i++) {
        unsigned long want = d_value(i, seed, tab[i].mask_bits), got = d_get(rx, &tab[i]);
        if (got == want) good++;
        else if (strlen(bad) + strlen(tab[i].name) + 24U < bad_size) { char one[48]; snprintf(one, sizeof one, "%s%s=%lX/%lX", bad[0] ? " " : "", tab[i].name, got, want); strcat(bad, one); }
    }
    if (total) *total = n;
    return good;
}

/* ---- the J3072 certification values -----------------------------------------------------------------------------------------------------------------------------------
   The structures of the layer's j3072_handler.c are not in a header; these are copies (the layer's types must be laid out exactly like them: a difference shows as values that do not arrive in pair_main.c). */
typedef struct { uint16_t EvPwrCtrlModesSpt, EvSupGridCode1, EvVRefL1N, EvVRefLL, EvWMaxRtg, EvVAMaxRtg, EvIvarMaxRtg, EvAvarMaxRtg, EvChaWMaxRtg, EvChaVAMaxRtg; } t_ev_cert_vars;
typedef struct { uint8_t EvInverterSMN[33]; } t_ev_cert_strings;
typedef struct { uint8_t EvCertificationDate[7], EvUpdateTime[7]; } t_ev_cert_times;
typedef struct {
    uint16_t SePwrCtrlModesSpt, SeWMaxEVSE, SeChaWMaxEVSE, SeIvarMaxEVSE, SeAvarMaxEVSE;
    uint8_t SeFreqOver1FreqA; uint16_t SeFreqOver1TimeA; uint8_t SeFreqOver2FreqA; uint16_t SeFreqOver2TimeA;
    uint8_t SeFreqUnder1FreqA; uint16_t SeFreqUnder1TimeA; uint8_t SeFreqUnder2FreqA; uint16_t SeFreqUnder2TimeA;
    uint16_t SeLV3hLV2lLNA, SeLV3TimeA, SeLV2hLV1lLNA, SeLV2TimeA, SeLV1hLNA, SeLV1TimeA, SeHV1lLNA, SeHV1TimeA, SeHV1hHV2lLNA, SeHV2TimeA;
} t_se_cert_vars;
typedef struct { uint8_t SeUpdateTimeEVSE[7]; } t_se_cert_times;
typedef struct { t_ev_cert_strings s; t_ev_cert_times t; t_ev_cert_vars v; } t_ev_cert;
typedef struct { t_se_cert_times t; t_se_cert_vars v; } t_se_cert;
#ifdef ROLE_EV
typedef t_ev_cert t_own_cert;
extern t_se_cert *inact_cert_rcv[2];
extern t_ev_cert *act_cert_xmit[2], *inact_cert_xmit[2];
#define CERT_VARS(T, f, std) { #f, std, (unsigned)offsetof(T, v.f), (unsigned)sizeof(((T *)0)->v.f), 0 }
#define CERT_STR(T, f, std) { #f, std, (unsigned)offsetof(T, s.f), (unsigned)sizeof(((T *)0)->s.f), 1 }
static const struct { const char *name, *std; unsigned off, size; int is_string; } CERT_FIELDS[] = {
    CERT_VARS(t_ev_cert, EvPwrCtrlModesSpt, "EvPwrCtrlModesSpt"), CERT_VARS(t_ev_cert, EvSupGridCode1, "EvSupGridCode1"), CERT_VARS(t_ev_cert, EvVRefL1N, "EvVRefL1N"), CERT_VARS(t_ev_cert, EvVRefLL, "EvVRefLL"),
    CERT_VARS(t_ev_cert, EvWMaxRtg, "EvWMaxRtg"), CERT_VARS(t_ev_cert, EvVAMaxRtg, "EvVAMaxRtg"), CERT_VARS(t_ev_cert, EvIvarMaxRtg, "EvIvarMaxRtg"), CERT_VARS(t_ev_cert, EvAvarMaxRtg, "EvAvarMaxRtg"),
    CERT_VARS(t_ev_cert, EvChaWMaxRtg, "EvChaWMaxRtg"), CERT_VARS(t_ev_cert, EvChaVAMaxRtg, "EvChaVAMaxRtg"),
    CERT_STR(t_ev_cert, EvInverterSMN, "EvInverterSMN"),
};
#else
typedef t_se_cert t_own_cert;
extern t_ev_cert *inact_cert_rcv[2];
extern t_se_cert *act_cert_xmit[2], *inact_cert_xmit[2];
#define CERT_VARS(T, f, std) { #f, std, (unsigned)offsetof(T, v.f), (unsigned)sizeof(((T *)0)->v.f), 0 }
#define CERT_STR(T, f, std) { #f, std, (unsigned)offsetof(T, s.f), (unsigned)sizeof(((T *)0)->s.f), 1 }
static const struct { const char *name, *std; unsigned off, size; int is_string; } CERT_FIELDS[] = {
    CERT_VARS(t_se_cert, SePwrCtrlModesSpt, "SePwrCtrlModesSpt"), CERT_VARS(t_se_cert, SeWMaxEVSE, "SeWMaxEVSE"), CERT_VARS(t_se_cert, SeChaWMaxEVSE, "SeChaWMaxEVSE"), CERT_VARS(t_se_cert, SeIvarMaxEVSE, "SeIvarMaxEVSE"),
    CERT_VARS(t_se_cert, SeAvarMaxEVSE, "SeAvarMaxEVSE"), CERT_VARS(t_se_cert, SeFreqOver1FreqA, "SeFreqOver1FreqA"), CERT_VARS(t_se_cert, SeFreqOver1TimeA, "SeFreqOver1TimeA"),
    CERT_VARS(t_se_cert, SeFreqOver2FreqA, "SeFreqOver2FreqA"), CERT_VARS(t_se_cert, SeFreqOver2TimeA, "SeFreqOver2TimeA"), CERT_VARS(t_se_cert, SeFreqUnder1FreqA, "SeFreqUnder1FreqA"),
    CERT_VARS(t_se_cert, SeFreqUnder1TimeA, "SeFreqUnder1TimeA"), CERT_VARS(t_se_cert, SeFreqUnder2FreqA, "SeFreqUnder2FreqA"), CERT_VARS(t_se_cert, SeFreqUnder2TimeA, "SeFreqUnder2TimeA"),
    CERT_VARS(t_se_cert, SeLV3hLV2lLNA, "SeLV3hLV2lNLA"), CERT_VARS(t_se_cert, SeLV3TimeA, "SeLV3TimeA"), CERT_VARS(t_se_cert, SeLV2hLV1lLNA, "SeLV2hLV1lNLA"), CERT_VARS(t_se_cert, SeLV2TimeA, "SeLV2TimeA"),
    CERT_VARS(t_se_cert, SeLV1hLNA, "SeLV1hNLA"), CERT_VARS(t_se_cert, SeLV1TimeA, "SeLV1TimeA"), CERT_VARS(t_se_cert, SeHV1lLNA, "SeHV1lLNA"), CERT_VARS(t_se_cert, SeHV1TimeA, "SeHV1TimeA"),
    CERT_VARS(t_se_cert, SeHV1hHV2lLNA, "SeHV1hHV2lLNA"), CERT_VARS(t_se_cert, SeHV2TimeA, "SeHV2TimeA"),
};
#endif
#define N_CERT_FIELDS (sizeof CERT_FIELDS / sizeof CERT_FIELDS[0])

static void cert_fill(t_own_cert *c, unsigned seed) {
    unsigned i, k;
    unsigned char *base = (unsigned char *)c;
    for (i = 0; i < N_CERT_FIELDS; i++) {
        if (CERT_FIELDS[i].is_string) {
            unsigned len = CERT_FIELDS[i].size - 1U;     /* the last byte is the terminator */
            for (k = 0; k < len; k++) base[CERT_FIELDS[i].off + k] = pair_cert_char(k, seed);
            base[CERT_FIELDS[i].off + len] = 0;
        } else {
            unsigned long v = d_value(i + 100U, seed, 8U * CERT_FIELDS[i].size);
            for (k = 0; k < CERT_FIELDS[i].size; k++) base[CERT_FIELDS[i].off + k] = (unsigned char)((v >> (8U * k)) & 0xFFU);
        }
    }
}
static void n_cert_tx(unsigned seed) {
    unsigned ch;
    for (ch = 0; ch < 1; ch++) {
        if (act_cert_xmit[ch]) cert_fill(act_cert_xmit[ch], seed);
        if (inact_cert_xmit[ch]) cert_fill(inact_cert_xmit[ch], seed);
    }
}
/* the three times are the port's (hal_certification_time()), not the application's: cert_tx() leaves them alone, and what must be on the wire is the number the
   host port was given (ports/host/hal_host.h) */
static int n_cert_time(const char *std_name, unsigned long long *v) {
#ifdef ROLE_EV
    if (strcmp(std_name, "EvCertificationDate") == 0) { *v = HAL_HOST_EV_CERTIFICATION_TIME; return 1; }
    if (strcmp(std_name, "EvUpdateTime") == 0) { *v = HAL_HOST_EV_UPDATE_TIME; return 1; }
#else
    if (strcmp(std_name, "SeUpdateTimeEVSE") == 0) { *v = HAL_HOST_SE_UPDATE_TIME; return 1; }
#endif
    return 0;
}
/* what the layer holds of the peer's times, read least significant byte first */
static int n_cert_time_rx(const char *std_name, unsigned long long *v) {
    const uint8_t *p = NULL;
    unsigned i;
    if (!inact_cert_rcv[0]) return 0;
#ifdef ROLE_EV
    if (strcmp(std_name, "SeUpdateTimeEVSE") == 0) p = inact_cert_rcv[0]->t.SeUpdateTimeEVSE;
#else
    if (strcmp(std_name, "EvCertificationDate") == 0) p = inact_cert_rcv[0]->t.EvCertificationDate;
    if (strcmp(std_name, "EvUpdateTime") == 0) p = inact_cert_rcv[0]->t.EvUpdateTime;
#endif
    if (!p) return 0;
    *v = 0;
    for (i = 0; i < 7U; i++) *v |= (unsigned long long)p[i] << (8U * i);
    return 1;
}
static int n_cert_expect(const char *std_name, unsigned seed, unsigned long *v) {
    unsigned i;
    unsigned long long t;
    if (n_cert_time(std_name, &t)) { *v = (unsigned long)t; return 1; }
    for (i = 0; i < N_CERT_FIELDS; i++) {
        if (strcmp(CERT_FIELDS[i].std, std_name) != 0) continue;
        if (CERT_FIELDS[i].is_string) return 2;
        *v = d_value(i + 100U, seed, 8U * CERT_FIELDS[i].size);
        return 1;
    }
    return 0;
}

/* a watchdog reset of this node: its MCU's RAM cleared (the start-up clears RAM and copies nothing down), then the reset entry runs again (n_reset, n_init).
   Only in a build made with tools/build_pair.py --ram-sections, where the role's writable data lie in sections of their own. */
#ifdef PAIR_RAM_SECTIONS
/* arrays of unknown size: with a sized object the fortified memset would check the length against it */
#ifdef ROLE_EV
extern char ram_data_start[] __asm("section$start$__DATA$__evdata"), ram_data_end[] __asm("section$end$__DATA$__evdata");
extern char ram_bss_start[] __asm("section$start$__DATA$__evbss"), ram_bss_end[] __asm("section$end$__DATA$__evbss");
#else
extern char ram_data_start[] __asm("section$start$__DATA$__sedata"), ram_data_end[] __asm("section$end$__DATA$__sedata");
extern char ram_bss_start[] __asm("section$start$__DATA$__sebss"), ram_bss_end[] __asm("section$end$__DATA$__sebss");
#endif
static unsigned long n_ram_clear(void) {
    size_t nd = (size_t)((uintptr_t)ram_data_end - (uintptr_t)ram_data_start), nb = (size_t)((uintptr_t)ram_bss_end - (uintptr_t)ram_bss_start);
    memset(ram_data_start, 0, nd);
    memset(ram_bss_start, 0, nb);
    return (unsigned long)(nd + nb);
}
#else
static unsigned long n_ram_clear(void) { return 0; }
#endif

static void n_reset_cause(uint8_t cause) { lincp_reset_cause(cause); }

static int n_avail_amps(unsigned contact) {
#ifdef ROLE_EV
    return lincp_ev_current_limit(0, (uint8_t)contact);   /* the layer's limit for its application (SeAvailableCurrentX, SeMaxCurrentX, the coding: 9.7.3.3, 9.7.3.4) */
#else
    (void)contact;
    return -1;
#endif
}

static int n_set_coding(unsigned amps) {
#ifdef ROLE_EV
    (void)amps;
    return -1;
#elif defined(LINCP_SE_CONNECTOR_CODING)
    return lincp_se_set_connector_coding(0, (uint8_t)amps) ? 1 : 0;
#else
    (void)amps;
    return 0;                         /* a layer without the connector-coding change: refused */
#endif
}

static int n_set_safety_limit(unsigned amps) {
#ifdef ROLE_EV
    (void)amps;
    return -1;
#elif defined(LINCP_SE_SAFETY_LIMIT)
    return lincp_se_set_safety_limit(0, (uint8_t)amps) ? 1 : 0;
#else
    (void)amps;
    return 0;
#endif
}

static int n_set_fixed_load(int needs) {
#if !defined(ROLE_EV)
    (void)needs;
    return -1;
#elif defined(LINCP_EV_FIXED_LOAD)
    return lincp_ev_set_fixed_load(0, needs != 0) ? 1 : 0;
#else
    (void)needs;
    return 0;
#endif
}

static void n_poke_max_volts(unsigned v) {
#ifdef ROLE_EV
    l_u16_wr_LI0_EvMaxVoltageL1N((l_u16)v); l_u16_wr_LI0_EvMaxVoltageLL((l_u16)v);
#else
    (void)v;
#endif
}

static void n_poke_limits(const unsigned v[8]) {
#ifdef ROLE_EV
    l_u16_wr_LI0_EvMaxVoltageL1N((l_u16)v[0]); l_u16_wr_LI0_EvMaxVoltageLL((l_u16)v[1]);
    l_u16_wr_LI0_EvMinVoltageL1N((l_u16)v[2]); l_u16_wr_LI0_EvMinVoltageLL((l_u16)v[3]);
    l_u8_wr_LI0_EvMinCurrentL1((l_u8)v[4]); l_u8_wr_LI0_EvMinCurrentL2((l_u8)v[5]); l_u8_wr_LI0_EvMinCurrentL3((l_u8)v[6]);
    l_u8_wr_LI0_EvFrequencies((l_u8)v[7]);
#else
    (void)v;
#endif
}

static void n_own_status(int o[4]) {
#ifdef ROLE_EV
    o[0] = (int)l_u8_rd_LI0_EvStatusVer_EvStatus(); o[1] = (int)l_u8_rd_LI0_EvStatusInit_EvStatus(); o[2] = (int)l_u8_rd_LI0_EvStatusOp_EvStatus(); o[3] = (int)l_u8_rd_LI0_EvSelectedVersion_EvStatus();
#else
    o[0] = (int)l_u8_rd_LI0_SeStatusVer_SeStatus(); o[1] = (int)l_u8_rd_LI0_SeStatusInit_SeStatus(); o[2] = (int)l_u8_rd_LI0_SeStatusOp_SeStatus(); o[3] = (int)l_u8_rd_LI0_SeSelectedVersion_SeStatus();
#endif
}

static void n_state_pass(void) {
#ifdef ROLE_EV
    DetermineEvState(0, NO_CODE);
#else
    DetermineEvseState(0, NO_CODE);
#endif
}

static void n_clock_step(void) { update_delay_count(); }

static int n_present_current(const unsigned char amps[4]) {
#ifdef LINCP_EV_PRESENT_CURRENT
    return lincp_ev_present_current_set(0, amps) ? 1 : 0;
#else
    (void)amps;
    return 0;
#endif
}

static int n_set_vehicle(int says) {
#ifdef LINCP_EV_VEHICLE
    return lincp_ev_set_vehicle(0, (uint8_t)says) ? 1 : 0;
#else
    (void)says;
    return 0;                         /* a layer without the call */
#endif
}

static int n_start_mark(int set) {
#ifdef ROLE_EV
    (void)set;
    return -1;
#else
    if (set) l_u8_wr_LI0_SeTimeStamp(0x55);
    return l_u8_rd_LI0_SeTimeStamp() == 0x55;
#endif
}
static void n_restart(void) {
#ifndef ROLE_EV
    SchedulePicker[0] = StartVer;
#endif
}

static int n_report_fault(int fault) {
#ifdef LINCP_REPORT_FAULT
    return lincp_report_fault(0, fault != 0) ? 1 : 0;
#else
    (void)fault;
    return 0;                         /* a layer without the call */
#endif
}

static int n_pwm_duty_for(unsigned amps) {
#ifdef ROLE_EV
    (void)amps;
    return -1;
#else
    struct evse_state_t copy = evse_state[0];
    three_phase_currents_t c;
    c.pwm = c.C1_L1 = c.C2_L2 = c.C3_L3 = c.C4_N = (uint8_t)amps;
    evse_set_c(&copy, c);
    return copy.duty;
#endif
}

static int n_vehicle_set(unsigned group, const void *values) {
#ifdef ROLE_EV
    if (values) lincp_ev_vehicle_group_set(0, (lincp_vehicle_group_t)group, values);
    else lincp_ev_vehicle_group_clear(0, (lincp_vehicle_group_t)group);
    return 1;
#else
    (void)group; (void)values;
    return 0;
#endif
}
static int n_consent(int allowed) {
#ifdef ROLE_EV
    lincp_ev_charge_consent_set(0, (bool)(allowed != 0));
    return 1;
#else
    (void)allowed;
    return 0;
#endif
}
static int n_vin_wanted(void) {
#ifdef ROLE_EV
    return lincp_ev_vin_wanted(0) ? 1 : 0;
#else
    return 0;
#endif
}
static int n_vin_answer(const char *vin) {
#ifdef ROLE_EV
    if (vin) return lincp_ev_vin_set(0, vin) ? 1 : 0;
    lincp_ev_vin_unavailable(0);
    return 1;
#else
    (void)vin;
    return 0;
#endif
}
static int n_ev_status(lincp_ev_status_t *out) {
#ifdef ROLE_EV
    lincp_ev_status_get(0, out);
    return 1;
#else
    (void)out;
    return 0;
#endif
}
static int n_rx_field(const char *std_name, unsigned long *v) {
    unsigned i, n;
    const dfield_t *tab;
#ifdef ROLE_EV
    tab = SE_FIELDS; n = (unsigned)(sizeof SE_FIELDS / sizeof SE_FIELDS[0]);
#else
    static const dfield_t INLET[] = { DF(ev_data_vars_t, EvStatusInletLatch, 2), DF(ev_data_vars_t, EvStatusInletOverride, 2), DF(ev_data_vars_t, EvStatusInletLock, 3) };
    for (i = 0; i < 3U; i++) if (strcmp(INLET[i].std, std_name) == 0) { *v = d_get(&inact_data_rcv[0]->v, &INLET[i]); return 1; }
    tab = EV_FIELDS; n = (unsigned)(sizeof EV_FIELDS / sizeof EV_FIELDS[0]);
#endif
    for (i = 0; i < n; i++) if (strcmp(tab[i].std, std_name) == 0) { *v = d_get(&inact_data_rcv[0]->v, &tab[i]); return 1; }
    return 0;
}

#ifdef ROLE_EV
#define NODE_NAME "EV"
#else
#define NODE_NAME "SE"
#endif

const pair_node_t *PAIR_NODE_GETTER(void) {
    static const pair_node_t node = { NODE_NAME, &hal_host, n_reset, n_init, n_tick, n_main_step, n_edge, n_window, n_console_rx, n_timeout, n_picker, n_status, n_own_status_op, n_poke_selected_version, n_cpu_busy_us, n_flag, n_data_tx, n_data_rx, n_cert_tx, n_cert_expect, n_data_expect, n_avail_amps, n_ram_clear, n_reset_cause, n_set_coding, n_set_safety_limit, n_set_fixed_load, n_poke_info_page, n_cert_time_rx, n_poke_max_volts, n_poke_limits, n_own_status, n_state_pass, n_clock_step, n_restart, n_start_mark, n_set_vehicle, n_present_current, n_report_fault, n_pwm_duty_for, n_vehicle_set, n_consent, n_vin_wanted, n_vin_answer, n_ev_status, n_rx_field };
    return &node;
}
