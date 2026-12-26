/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* Ported from the reference implementation (udv2g/saej3068-ref, commit 83b9ff0): Project/Sources/info_code_handler.c, mechanically (rewrites R1-R6 of tools/port_slice.py), then edited by hand. */
#include "lin-cp.h"
#include "globals.h"
#include "info_codes.h"
#include "info_code_handler.h"
#include "utils.h"

# include "InfoCodeStrings.h" //not a proper header, be careful

#ifdef EV_CONFIG
#define XMIT_BUFFER_SIZE     MAX_EVINFOENTRIES
#define RCV_BUFFER_SIZE      (MAX_SEINFOENTRIES * 2) //We know exactly how many codes we can possibly send, but can't know what we might receive
#define XMIT_INFOENTRY_EMPTY EVINFOENTRY_EMPTY
#define RCV_INFOENTRY_EMPTY  SEINFOENTRY_EMPTY
#define XMIT_INFO(x)         EvInfo##x
#define RCV_INFO(x)          SeInfo##x
#define MY_ID                "EV"
#define OTHER_ID             "SE"
#define MY_ID_BOOL           FALSE
#else
#define XMIT_BUFFER_SIZE     MAX_SEINFOENTRIES
#define RCV_BUFFER_SIZE      (MAX_EVINFOENTRIES * 2)
#define XMIT_INFOENTRY_EMPTY SEINFOENTRY_EMPTY
#define RCV_INFOENTRY_EMPTY  EVINFOENTRY_EMPTY
#define XMIT_INFO(x)         SeInfo##x
#define RCV_INFO(x)          EvInfo##x
#define MY_ID                "SE"
#define OTHER_ID             "EV"
#define MY_ID_BOOL           TRUE
#endif

//The first page of each buffer starts as Empty (set by info_code_data_init(): the S12G96 start-up has no copy-down); later pages are zero
static uint8_t info_codes_xmit_buff_1[2][XMIT_BUFFER_SIZE];
static uint8_t info_codes_xmit_buff_2[2][XMIT_BUFFER_SIZE];

//No need for double buffering as we directly control parsing
static uint8_t info_codes_rcv_buff[2][RCV_BUFFER_SIZE];

/* Codes to remove once a transmitted page has carried them (clear_info_code_when_sent), and what the last page written to the signals held: when the
   list frame's flag says that page has gone out, the codes it held have been sent once. */
#define CLEAR_WHEN_SENT_SLOTS 6
static uint8_t clear_when_sent[2][CLEAR_WHEN_SENT_SLOTS];
static uint8_t written_page[2][6];

void info_code_data_init(void) {
  uint8_t ch;
  for (ch = 0; ch < 2; ch++) {
    mem_init(clear_when_sent[ch], CLEAR_WHEN_SENT_SLOTS, XMIT_INFOENTRY_EMPTY);
    mem_init(written_page[ch], 6, XMIT_INFOENTRY_EMPTY);
    mem_init(info_codes_xmit_buff_1[ch], 6, XMIT_INFOENTRY_EMPTY);
    mem_init(info_codes_xmit_buff_2[ch], 6, XMIT_INFOENTRY_EMPTY);
    mem_init(info_codes_rcv_buff[ch], 6, RCV_INFOENTRY_EMPTY);
  }
}

static uint8_t xmit_page[2]  = {0,0};
static uint8_t rcvd_pages[2] = {0,0};

static uint8_t current_rcvd_codes[2][32] = {0};   /* per channel: the codes of the last complete list received, one bit each */

void copy_buffer(uint8_t source[], uint8_t destination[], uint8_t size) {
  uint8_t i, j;
  uint8_t index;
  size /= 6; //we know size is evenly divisible by 6

  for (i = 0; i < size; i++) {
    for (j = 0; j < 6; j++) {
      index              = i * 6 + j;
      destination[index] = source[index];
    }
    if (source[index] == XMIT_INFOENTRY_EMPTY) return;
  }
}

bool set_info_code(uint8_t ch, uint8_t code) {
  uint8_t i, j;
  uint8_t index;
  int8_t inserted = -1;
  uint8_t size    = XMIT_BUFFER_SIZE / 6; //we know size is evenly divisible by 6

  for (i = 0; i < size; i++) {
    for (j = 0; j < 6; j++) {
      index = i * 6 + j;
      if (inserted < 0 && info_codes_xmit_buff_1[ch][index] == code) return FALSE;   /* once inserted, what follows is not the list: a page that has not been cleared */
      if (inserted >= 0) {
        info_codes_xmit_buff_1[ch][index] = XMIT_INFOENTRY_EMPTY;
      } else {
        if (info_codes_xmit_buff_1[ch][index] == XMIT_INFOENTRY_EMPTY) {
          info_codes_xmit_buff_1[ch][index] = code;
          inserted                          = j;
        }
      }
    }
    if (inserted == 5) {
      inserted = 0;
    } else if (inserted >= 0) {
      print_info_code_change(ch, MY_ID_BOOL, code, TRUE);
      return TRUE;
    }
  }
  return FALSE; //how did we get here?
}

//Insert at the beginning of the list.  Returns false if the code is already in the list.  It will be moved to the beginning.
bool set_priority_info_code(uint8_t ch, uint8_t code) {
  uint8_t i, j;
  uint8_t index;
  uint8_t prev = code, curr;
  bool end     = FALSE;
  uint8_t size = XMIT_BUFFER_SIZE / 6; //we know size is evenly divisible by 6

  for (i = 0; i < size; i++) {
    for (j = 0; j < 6; j++) {
      index = i * 6 + j;
      curr  = prev;
      prev  = info_codes_xmit_buff_1[ch][index];
      if (curr == XMIT_INFOENTRY_EMPTY) end = TRUE;   /* what follows is not the list: a page that has not been cleared */
      if (!end && (index != 0) && (curr == code)) return FALSE;
      info_codes_xmit_buff_1[ch][index] = end ? XMIT_INFOENTRY_EMPTY : curr;
    }
    if (end) {
      print_info_code_change(ch, MY_ID_BOOL, code, PRIORITY);
      return TRUE;
    }
  }
  return FALSE; //how did we get here?
}

bool clear_info_code(uint8_t ch, uint8_t code) {
  uint8_t i, j;
  uint8_t index;
  bool removed = FALSE, end = FALSE;
  uint8_t size = XMIT_BUFFER_SIZE / 6; //we know size is evenly divisible by 6

  for (i = 0; i < size; i++) {
    for (j = 0; j < 6; j++) {
      index = i * 6 + j;
      if (!removed && info_codes_xmit_buff_1[ch][index] == XMIT_INFOENTRY_EMPTY) return FALSE;   /* the end of the list: the code is not in it */
      if (info_codes_xmit_buff_1[ch][index] == code)  {
        print_info_code_change(ch, MY_ID_BOOL, code, FALSE);
        removed = TRUE;
      }
      if (removed) {
        if (end) {
          info_codes_xmit_buff_1[ch][index] = XMIT_INFOENTRY_EMPTY;
        } else {
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C5909 //Assignment in condition.  Fully intentional
#endif
          if ((info_codes_xmit_buff_1[ch][index] = (index + 1U < XMIT_BUFFER_SIZE) ? info_codes_xmit_buff_1[ch][index + 1] : XMIT_INFOENTRY_EMPTY) == XMIT_INFOENTRY_EMPTY) end = TRUE;
        }
      }
    }
    if (end) return removed;
  }

  return removed;
}

void clear_all_info_codes(uint8_t ch) {
  //Fill the first page with "Empty."  Any codes in later pages will be treated as uninitialized memory.
  mem_init(info_codes_xmit_buff_1[ch], 6, XMIT_INFOENTRY_EMPTY);
  mem_init(clear_when_sent[ch], CLEAR_WHEN_SENT_SLOTS, XMIT_INFOENTRY_EMPTY);
}

/* The same, but a code that says why the control sequence has restarted stays (Tables 15 and 16: 0x13 to 0x18): it is news of this restart, and may not have been sent yet */
void clear_info_codes_but_restarts(uint8_t ch) {
  uint8_t k = 0, code;
  while (k < XMIT_BUFFER_SIZE) {
    code = info_codes_xmit_buff_1[ch][k];
    if (code == XMIT_INFOENTRY_EMPTY) return;   /* what follows the first empty entry is not initialised */
    if ((code >= 0x13U && code <= 0x18U) || !clear_info_code(ch, code)) k++;   /* clearing one moves the rest up */
  }
}

/* Remove `code` once it has been sent: at once if it is not in the list, otherwise after the first transmitted page that carries it. For codes that report a past
   event (a restart's cause, J3068 11.1): removing them at once could leave them never sent when the schedule that carries the list is short. */
void clear_info_code_when_sent(uint8_t ch, uint8_t code) {
  uint8_t k, free_slot = CLEAR_WHEN_SENT_SLOTS;
  bool listed = FALSE;
  for (k = 0; k < XMIT_BUFFER_SIZE && info_codes_xmit_buff_1[ch][k] != XMIT_INFOENTRY_EMPTY; k++) {   /* the list ends at its first empty entry: a walk over the whole buffer for each code made a long tick (docs/TIMING.md) */
    if (info_codes_xmit_buff_1[ch][k] == code) { listed = TRUE; break; }
  }
  if (!listed) return;
  for (k = 0; k < CLEAR_WHEN_SENT_SLOTS; k++) {
    if (clear_when_sent[ch][k] == code) return;
    if ((clear_when_sent[ch][k] == XMIT_INFOENTRY_EMPTY) && (free_slot == CLEAR_WHEN_SENT_SLOTS)) free_slot = k;
  }
  if (free_slot < CLEAR_WHEN_SENT_SLOTS) {
    clear_when_sent[ch][free_slot] = code;
  } else {
    (void)clear_info_code(ch, code);   /* no room to wait: as before */
  }
}

//We must handle empties between valid codes as the standard does not disallow this
void parse_info_codes(uint8_t ch) {
  uint8_t i, j;
  uint8_t index;
  uint8_t size     = RCV_BUFFER_SIZE / 6; //we know size is evenly divisible by 6
  uint8_t new_rcvd_codes[32] = {0};

#define set_rcvd_code(code) new_rcvd_codes[(code) >> 3] |= (1 << ((code) & 0b00000111))

  for (i = 0; i < size; i++) {
    for (j = 0; j < 6; j++) {
      index = i * 6 + j;
      if (info_codes_rcv_buff[ch][index] != RCV_INFOENTRY_EMPTY) {
        set_rcvd_code(info_codes_rcv_buff[ch][index]);
      }
    }
    if (info_codes_rcv_buff[ch][index] == RCV_INFOENTRY_EMPTY) break;
  }

  mem_copy(new_rcvd_codes, current_rcvd_codes[ch], 32);   /* an empty list too: the other side has cleared its last code. tell_info_code_changes() prints what is new */
}

/* From the main loop: prints one change of the other side's codes in each call. Two full lists that differ make over 100 lines, far too many for the tick, which reads the lists. A code that comes and goes
   before its turn is not shown. */
void tell_info_code_changes(void) {
  static uint8_t told[2][32];
  uint8_t ch, i, j, now, changed;
#ifdef CH_A_ONLY
  for (ch = 0; ch < 1U; ch++) {
#else
  for (ch = 0; ch < 2U; ch++) {
#endif
    for (i = 0; i < 32U; i++) {
      now = current_rcvd_codes[ch][i];
      changed = (uint8_t)(now ^ told[ch][i]);
      for (j = 0; changed != 0U && j < 8U; j++) {
        uint8_t bit = (uint8_t)(1U << j);
        if (changed & bit) {
          told[ch][i] ^= bit;
          print_info_code_change(ch, !MY_ID_BOOL, (uint8_t)((i << 3) | j), (now & bit) ? TRUE : FALSE);
          return;
        }
      }
    }
  }
}

static void codes_sent(uint8_t ch) {
  uint8_t k, j;
  /* the list frame has gone out with the page written last time: the codes waiting for that are now sent */
  for (k = 0; k < CLEAR_WHEN_SENT_SLOTS; k++) {
    if (clear_when_sent[ch][k] == XMIT_INFOENTRY_EMPTY) continue;
    for (j = 0; j < 6; j++) {
      if (written_page[ch][j] == clear_when_sent[ch][k]) {
        (void)clear_info_code(ch, clear_when_sent[ch][k]);
        clear_when_sent[ch][k] = XMIT_INFOENTRY_EMPTY;
        break;
      }
    }
  }
}

static void write_code_page(uint8_t ch) {
  uint8_t j;
  if (xmit_page[ch] == 0) {
    copy_buffer(info_codes_xmit_buff_1[ch], info_codes_xmit_buff_2[ch], XMIT_BUFFER_SIZE);
  }

#ifdef __HIWARE__
#pragma MESSAGE DISABLE C2705 //possible loss of data.is this the flags again? FIXME
#endif
  LW(ch, l_u8, XMIT_INFO(PageNumber), xmit_page[ch]);
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C2705 //possible loss of data.is this the flags again? FIXME
#endif
  LW(ch, l_u8, XMIT_INFO(Entry1), info_codes_xmit_buff_2[ch][xmit_page[ch] * 6]);
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C2705 //possible loss of data.is this the flags again? FIXME
#endif
  LW(ch, l_u8, XMIT_INFO(Entry2), info_codes_xmit_buff_2[ch][xmit_page[ch] * 6 + 1]);
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C2705 //possible loss of data.is this the flags again? FIXME
#endif
  LW(ch, l_u8, XMIT_INFO(Entry3), info_codes_xmit_buff_2[ch][xmit_page[ch] * 6 + 2]);
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C2705 //possible loss of data.is this the flags again? FIXME
#endif
  LW(ch, l_u8, XMIT_INFO(Entry4), info_codes_xmit_buff_2[ch][xmit_page[ch] * 6 + 3]);
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C2705 //possible loss of data.is this the flags again? FIXME
#endif
  LW(ch, l_u8, XMIT_INFO(Entry5), info_codes_xmit_buff_2[ch][xmit_page[ch] * 6 + 4]);
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C2705 //possible loss of data.is this the flags again? FIXME
#endif
  LW(ch, l_u8, XMIT_INFO(Entry6), info_codes_xmit_buff_2[ch][xmit_page[ch] * 6 + 5]);
  for (j = 0; j < 6; j++) written_page[ch][j] = info_codes_xmit_buff_2[ch][xmit_page[ch] * 6 + j];

  if (info_codes_xmit_buff_2[ch][(++xmit_page[ch]) * 6 - 1] == XMIT_INFOENTRY_EMPTY) xmit_page[ch] = 0;

  //clear flag
  LFC(ch, XMIT_INFO(List));
}

void xmit_info_code_page(uint8_t ch) {
  codes_sent(ch);
  write_code_page(ch);
}

/* A new control sequence begins (J3068 9.4.1.2, 9.4.1.3, 8.3.24): its first list holds the codes that are valid then. The page that was written last may be from the sequence before, or for another
   connection. Until a list frame has gone out, a change of the codes still goes into it */
enum { LIST_RUNS = 0, LIST_BEGINS, LIST_WAITS };
static uint8_t list_start[2];
void info_codes_new_start(uint8_t ch) { list_start[ch] = LIST_BEGINS; }

/* in every pass: the next page once the one before has gone out */
void info_code_pages(uint8_t ch) {
  uint8_t j;
  bool sent = (bool)LFT(ch, XMIT_INFO(List));
  if (sent) {
    codes_sent(ch);
    if (list_start[ch] == LIST_WAITS) list_start[ch] = LIST_RUNS;
  }
  if (list_start[ch] == LIST_RUNS) {
    if (sent) write_code_page(ch);
    return;
  }
  if (!sent && list_start[ch] == LIST_WAITS) {
    for (j = 0; j < 6U && written_page[ch][j] == info_codes_xmit_buff_1[ch][j]; j++) { }
    if (j == 6U) return;                       /* as written */
  }
  list_start[ch] = LIST_WAITS;
  xmit_page[ch] = 0;
  write_code_page(ch);
}

void rcv_info_code_page(uint8_t ch) {
  uint8_t rcv_page = LR(ch, l_u8, RCV_INFO(PageNumber));

  if (rcv_page >= RCV_BUFFER_SIZE / 6) {   /* the other side chooses the number: a page the buffer has no room for is dropped, and cannot complete the list */
    LFC(ch, RCV_INFO(List));
    return;
  }

  rcvd_pages[ch]++;
  if (rcv_page == 0) rcvd_pages[ch] = 1; //make sure we can resynchronize

  info_codes_rcv_buff[ch][rcv_page * 6]     = LR(ch, l_u8, RCV_INFO(Entry1));
  info_codes_rcv_buff[ch][rcv_page * 6 + 1] = LR(ch, l_u8, RCV_INFO(Entry2));
  info_codes_rcv_buff[ch][rcv_page * 6 + 2] = LR(ch, l_u8, RCV_INFO(Entry3));
  info_codes_rcv_buff[ch][rcv_page * 6 + 3] = LR(ch, l_u8, RCV_INFO(Entry4));
  info_codes_rcv_buff[ch][rcv_page * 6 + 4] = LR(ch, l_u8, RCV_INFO(Entry5));
  info_codes_rcv_buff[ch][rcv_page * 6 + 5] = LR(ch, l_u8, RCV_INFO(Entry6));

  if ((rcv_page + 1 == rcvd_pages[ch]) && (info_codes_rcv_buff[ch][rcv_page * 6 + 5] == RCV_INFOENTRY_EMPTY)) {
    parse_info_codes(ch);
    rcvd_pages[ch] = 0;
  }

  //clear flag
  LFC(ch, RCV_INFO(List));
}

// >IA:<SE [S] or EV [E]>:<Hexadecimal code>:<set [S], or clear [C]>(:<channel>)(#Comment)
// >IA:E:19:C#Internal Fault
void print_info_code_change(uint8_t ch, uint8_t id, uint8_t code, uint8_t op){	//id TRUE->SE, FALSE->EV; op 0->clear, 1-> set, 2->priority set (local only)
	int8_t xmit_buffer1[] = ">IA:X:";
#ifdef CH_A_ONLY
	int8_t xmit_buffer2[] = ":Y#";
#else
	int8_t xmit_buffer2[] = ":Y:Z#";
#endif

	xmit_buffer1[4] = id ? 'S' : 'E';
	xmit_buffer2[1] = op ? ((op == 2) ? 'P': 'S') : 'C';

#ifndef CH_A_ONLY
	xmit_buffer2[3] = ch ? 'B' : 'A';
#endif

	PrintCmdsString( (char *) xmit_buffer1,0);
	PrintCmdsHex(code);
	PrintCmdsString(xmit_buffer2,0);
	if (id)	{
		PrintCmdsString((signed char *const)(SE_Info_Codes[code]),0);
	}	else	{
		PrintCmdsString((signed char *const)(EV_Info_Codes[code]),0);
	}
	PrintCmdsString("\r\n",0);
}

//We must handle empties between valid codes as the standard does not disallow this
void print_all_info_codes_int(uint8_t ch, uint8_t id, uint8_t * buffer, uint8_t buffer_size) {
  uint8_t i, j;
  uint8_t index;
  uint8_t size     = buffer_size / 6; //we know size is evenly divisible by 6
  bool valid_codes = FALSE;

  for (i = 0; i < size; i++) {
    for (j = 0; j < 6; j++) {
      index = i * 6 + j;
      if (buffer[index] != RCV_INFOENTRY_EMPTY) {
        if (!valid_codes) {
          PrintConsoleString("Set ", 0);
          if (id) {
            PrintConsoleString("SE", 0);
          } else{
            PrintConsoleString("EV", 0);
          }
          PrintConsoleString(" Channel:", 0);
          PrintConsoleChar(ch? 'B': 'A');
          PrintConsoleString(" Codes:\r\n", 0);
          valid_codes = TRUE;
        }
        PrintConsoleString("\t", 0);
        PrintConsoleHex(buffer[index]);
        PrintConsoleString("\t", 0);
        if (id)	{
          PrintConsoleString((signed char *const)(SE_Info_Codes[buffer[index]]),0);
        }	else	{
          PrintConsoleString((signed char *const)(EV_Info_Codes[buffer[index]]),0);
        }
        PrintConsoleString("\r\n", 0);
      }
    }
    if (buffer[index] == RCV_INFOENTRY_EMPTY) break;
  }
  if (valid_codes) PrintConsoleString("\r\n", 0);
#ifdef __HIWARE__
#pragma MESSAGE DISABLE C12056 //debug info incorrect because of optimization or inline assembler
#endif
}

void print_all_info_codes(uint8_t ch) {
  print_all_info_codes_int(ch, MY_ID_BOOL, &(info_codes_xmit_buff_2[ch][0]), XMIT_BUFFER_SIZE);
  print_all_info_codes_int(ch, !MY_ID_BOOL, &(info_codes_rcv_buff[ch][0]), RCV_BUFFER_SIZE);
}

#ifdef __HIWARE__
#pragma INLINE
#endif
bool check_remote_code(uint8_t ch, uint8_t code)  {
  return !!(current_rcvd_codes[ch][code >> 3] & (1 << (code & 0b00000111)));
}
