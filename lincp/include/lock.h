/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware */
/* Ported from the reference implementation (udv2g/saej3068-ref, commit 83b9ff0): Project/Sources/lock.h, mechanically (rewrites R1-R6 of tools/port_slice.py), then edited by hand. */
#include "lincp_platform.h"

#ifndef _LOCK_H
#define _LOCK_H

#define DRIVE_TIME              500
#define RETRY_DELAY             1000
#define UNVERIFIED_UNLOCK_DELAY 5000

typedef enum {
  unknown,
  locked,
  unlocked,
  locking,
  unlocking,
  presumedLocked,
  presumedUnlocked
} lock_status_t;


lock_status_t getLockStatus(uint8_t);
bool getIsLocked(uint8_t ch);

bool getLockStatusMismatch(uint8_t ch);

void startDrivingLock(uint8_t);
void startDrivingUnlock(uint8_t);
uint32_t endDrivingA(void *);
uint32_t endDrivingB(void *);

uint32_t setPresumedLockedA(void *);
uint32_t setPresumedLockedB(void *);
uint32_t setPresumedUnlockedA(void *);
uint32_t setPresumedUnlockedB(void *);

uint32_t retryLockA(void *);
uint32_t retryLockB(void *);
uint32_t retryUnlockA(void *);
uint32_t retryUnlockB(void *);

uint32_t verifyLockAStatus(void *);
uint32_t verifyLockBStatus(void *);

void lock(uint8_t);
void lock_if_unlocked(uint8_t);
void unlock(uint8_t);
void unlock_if_locked(uint8_t);

#endif