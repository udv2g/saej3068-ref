<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware -->

# The serial console

Each node has a debug console: a UART of the port (on the S12G96, SCI2 at 115 200 bit/s, 8N1). It prints what the node does, and it takes
commands that stand in for the product's own application during bring-up and testing: stop and resume charging, set the SE's offer, set
information codes, and read the LIN driver's counters. The pair bench drives the nodes through these same commands.

## Command format

A command starts with `>` and ends with `#` (or CR LF). Numbers are **two hexadecimal digits**, upper case. A channel suffix `:A` or `:B` is
optional where shown; without it the command applies to channel A. Fields are fixed width: `>SI:20#` is valid, `>SI:2#` is not.

| Command | Role | What it does |
|---|---|---|
| `>EU:hh:S#`, `>EU:hh:S:B#` | both | **stop**: set the charge-disable cause `hh` (below); the node stops charging for that reason |
| `>EU:hh:C#`, `>EU:hh:C:B#` | both | clear the cause `hh`; the node may charge again once no cause is left |
| `>SI:hh#`, `>SI:hh:B#` | SE | the current the SE may offer, `hh` amperes on every conductor (an energy-management request). `>SI:20#` is 32 A |
| `>SI:h1:h2:h3:h4#`, `>SI:h1:h2:h3:h4:B#` | SE | the same per conductor: L1, L2, L3, N. The PWM offer is the smallest of the four |
| `>IC:hh:S#`, `>IC:hh:S:B#` | both | set information code `hh` in this node's information list |
| `>IC:hh:P#` | both | set it as a priority code |
| `>IC:hh:C#` | both | clear it |
| `>D:A#`, `>D:B#` | both | print the LIN driver's counters of interface A or B (`>D:B#` only in a two-channel build) |
| `>E:hh#` | both | prints `Error:hh` (a check that the console's input works) |

Charge-disable causes for `>EU:`:

| `hh` | Cause | How the SE stops |
|---|---|---|
| `81` | sleeping | ordinary stop: ramp-down, then Deny_V |
| `82` | on request (the user, or energy management) | ordinary stop: ramp-down, then Deny_V |
| `83` | error | at once |
| `84` | residual current device tripped | at once |
| `85` | unlock requested (the EV's user ends the session) | ordinary stop: ramp-down, then Deny_V |

On the EV, any cause makes it write EvStatusOp = Deny_V and open S2. Information codes are the values of J3068 Table 15 (EV) and Table 16 (SE);
`lincp/include/info_codes.h` names them.

**Replies.** `>E:01#Invalid Command` for an unknown command; `>E:02#Malformed Command n` for a known one with a bad field (`n` says which check
failed); `>D:N#No LIN driver counters` when the port has none.

## Commands of a port

A port may add commands of its own. It handles them before the application's console sees the line; every other line reaches the application
unchanged. Only the XET256 port has any.

**XET256: back to the resident loader.** Two lines, the second as the very next line and within 10 s of the first:

| Line | Reply | What happens |
|---|---|---|
| `>LOADER#` | `>LOADER:ARMED#Send >LOADER:YES# within 10 s to restart into the resident loader` | armed for 10 s |
| `>LOADER:YES#` | `>LOADER:GO#Restarting into the resident loader (its menu on this port)` | once the reply has left the console, the part restarts into the board's loader |
| `>LOADER:YES#`, not armed | `>LOADER:NOT ARMED#Send >LOADER# first` | nothing |

- Each line ends with CR LF, as every console line does; the `#` may be left out.
- Any other line between the two disarms it, and so does the 10 s running out.
- The restart:
  1. clears the power-on reset flag;
  2. writes 0x09 to the loader's handshake byte 0x37F0 (stay in the loader, its menu on SCI4, this console);
  3. resets the part through the watchdog.

  The loader then waits on this console with its own menu. Send it nothing but CR until you mean to use it: its commands are single letters.
- The application's charging state is not wound down first: stop charging (`>EU:82:S#`) and wait for the contactor to open before you send it.

The ports/s12xet256 [README](../ports/s12xet256/README.md#the-resident-loader) says how the loader is used.

## The LIN driver's counters

```
>D:A tick=07D0 brk=00000F3C rx=00000E11 tx=0000012B fe=0000 ovr=0000 nf=0000 cs=0000 rb=0000 be=0000 hd=0000 sh=0000 wk=0000 mg=0000 ls=0000 thr=00A1 dec=0012 st=0002
```

(Illustrative values.) Every field is hexadecimal. `brk`, `rx` and `tx` are 32 bits; the others are 16 bits and saturate, except `tick`, which wraps.

| Field | Meaning | Healthy |
|---|---|---|
| `tick` | the driver's 500 µs ticks | advances by 2000 (0x7D0) a second |
| `brk` | breaks recognised (the node's own included) | grows with the schedule |
| `rx`, `tx` | frames received and sent without error | grow |
| `fe`, `ovr`, `nf`, `cs` | framing errors, receive overruns, noise flags, checksum errors | 0 on a clean bus; **`ovr` that grows means the application's tick is too long** |
| `rb`, `be` | read-back errors, bit-error interrupts | 0 |
| `hd`, `sh` | sync or PID errors; responses cut short by the next break | 0 |
| `wk` | wake-ups seen | |
| `mg`, `ls` | driver ticks run late and merged; ticks the core's time-outs ran slow by | 0; **`mg` that grows means the tick is too long** |
| `thr` | the longest engine run in an interrupt (counter ticks) | well under one byte time |
| `dec` | the longest wait from a PID to the decision to respond (counter ticks) | |
| `st` | the core's node state as the driver keeps it | |

[TIMING.md](TIMING.md#the-interrupt-budget) explains the budget these counters watch.

## What the nodes print

The console also prints, unasked, what the node does: `Startup` after `lincp_init()`, the state changes of the pilot and of the LIN-CP state
machine, the version negotiation (`Version Negotiation successful`), the identification and certification stages (`ID COMPLETE`,
`CERT COMPLETE`), information codes received, and contactor changes (`>C:C` closed, `>C:O` open, with `:A` or `:B` in a two-channel build). The
pair bench's checks read several of these lines; `PAIR_VERBOSE=1` shows both nodes' consoles after a scenario.
