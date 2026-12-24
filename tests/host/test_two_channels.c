/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/*
 * Host test of the two list handlers on both channels: what is received on one channel must not reach the other. The generated configuration has one LIN
 * interface, so the pair bench runs channel A only; here lincp is built without CH_A_ONLY and its signal names are variables, one set per channel
 * (tests/test_two_channels.py writes them), which this test fills as a received frame would. Nothing here is a LIN session on channel B.
 */
#include <stdio.h>
#include <string.h>
#include "lin-cp.h"
#include "info_code_handler.h"
#include "info_codes.h"
#include "protocol_version_handler.h"
#include "lincp.h"
#include "hal_host.h"

#ifdef ROLE_EV
#define PEER_INFO(x) SeInfo##x
#define PEER_VER(x)  Se##x
#define PEER         "S"
#define ROOM         18U   /* pages of the receive buffer: twice the SE's 54 codes, six to a page */
#define ROLE_NAME    "EV"
#else
#define PEER_INFO(x) EvInfo##x
#define PEER_VER(x)  Ev##x
#define PEER         "E"
#define ROOM         12U   /* twice the EV's 36 codes */
#define ROLE_NAME    "SE"
#endif

static int checks, failures;
#define CHECK(cond, ...) do { checks++; if (!(cond)) { failures++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void info_page(uint8_t ch, unsigned page, unsigned e1, unsigned e2, unsigned e6) {
    LW(ch, l_u8, PEER_INFO(PageNumber), page);
    LW(ch, l_u8, PEER_INFO(Entry1), e1);
    LW(ch, l_u8, PEER_INFO(Entry2), e2);
    LW(ch, l_u8, PEER_INFO(Entry3), 0xFF);
    LW(ch, l_u8, PEER_INFO(Entry4), 0xFF);
    LW(ch, l_u8, PEER_INFO(Entry5), 0xFF);
    LW(ch, l_u8, PEER_INFO(Entry6), e6);
    rcv_info_code_page(ch);
}
static void version_page(uint8_t ch, unsigned v1, unsigned v2) {
    LW(ch, l_u8, PEER_VER(VersionPageNumber), 0);
    LW(ch, l_u8, PEER_VER(SupportedVersion1), v1);
    LW(ch, l_u8, PEER_VER(SupportedVersion2), v2);
    LW(ch, l_u8, PEER_VER(SupportedVersion3), 0xFF);
    LW(ch, l_u8, PEER_VER(SupportedVersion4), 0xFF);
    LW(ch, l_u8, PEER_VER(SupportedVersion5), 0xFF);
    (void)rcv_protocol_version_page(ch);
}
static void tell(void) { unsigned i; for (i = 0; i < 40U; i++) tell_info_code_changes(); }   /* as the main loop does, a line at a time */
static void clear_console(void) { hal_host.console_len = 0; hal_host.console[0] = '\0'; }
static unsigned printed(const char *what) {
    unsigned n = 0;
    const char *p;
    for (p = strstr(hal_host.console, what); p; p = strstr(p + 1, what)) n++;
    return n;
}
#define LINE(code, op, ch) ">IA:" PEER ":" code ":" op ":" ch "#"

static void test_information_codes(void) {
    clear_console();
    info_page(B, 0, 0x25, 0xFF, 0xFF);
    CHECK(check_remote_code(B, 0x25) && !check_remote_code(A, 0x25), "a code received on B: B %d, A %d", check_remote_code(B, 0x25), check_remote_code(A, 0x25));
    tell();
    CHECK(printed(LINE("25", "S", "B")) == 1 && printed(">IA:") == 1, "B's code, reported once: %s", hal_host.console);
    clear_console();
    info_page(A, 0, 0x26, 0xFF, 0xFF);
    CHECK(check_remote_code(A, 0x26) && !check_remote_code(B, 0x26) && check_remote_code(B, 0x25), "a code received on A changed B's set");
    tell();
    CHECK(printed(LINE("26", "S", "A")) == 1 && printed(">IA:") == 1, "A's list was compared with another than A's last one: %s", hal_host.console);
    clear_console();
    info_page(B, 0, 0xFF, 0xFF, 0xFF);           /* B's peer clears its last code */
    CHECK(!check_remote_code(B, 0x25) && check_remote_code(A, 0x26), "an empty list on B: B still %d, A %d", check_remote_code(B, 0x25), check_remote_code(A, 0x26));
    tell();
    CHECK(printed(LINE("25", "C", "B")) == 1 && printed(">IA:") == 1, "the clearing on B, reported once: %s", hal_host.console);
}

/* pages 0 to ROOM on each channel; the last is one past the buffer (on B, past the end of the array: the sanitizer sees a store) */
static void test_page_past_the_buffer(void) {
    uint8_t ch;
    unsigned p;
    for (ch = 0; ch < 2; ch++) {
        clear_console();
        for (p = 0; p < ROOM; p++) info_page(ch, p, 0x27, 0x28, 0x28);
        info_page(ch, ROOM, 0x2A, 0xFF, 0xFF);
        info_page(ch, 255, 0x2A, 0xFF, 0xFF);
        CHECK(printed(">IA:") == 0 && !check_remote_code(ch, 0x27) && !check_remote_code(ch, 0x2A), "channel %u: a page past the buffer completed a list: %s", ch, hal_host.console);
        info_page(ch, 0, 0x2A, 0xFF, 0xFF);      /* the next list is received as usual */
        CHECK(check_remote_code(ch, 0x2A) && !check_remote_code(ch, 0x27), "channel %u: the list after it was not received", ch);
    }
}

static void test_version_lists(void) {
    version_page(B, 2, 3);
    CHECK(check_rcvd_pvers(B, 2) && check_rcvd_pvers(B, 3), "B's version list was not kept for B");
    CHECK(!check_rcvd_pvers(A, 2) && !check_rcvd_pvers(A, 3), "B's version list reached A");
    version_page(A, 2, 0xFF);
    CHECK(check_rcvd_pvers(A, 2) && !check_rcvd_pvers(A, 3), "A's version list");
    CHECK(check_rcvd_pvers(B, 3), "A's version list replaced B's");
}

int main(void) {
    hal_host_reset();
    lincp_data_init();
    test_information_codes();
    test_page_past_the_buffer();
    test_version_lists();
    printf(ROLE_NAME " two channels: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
