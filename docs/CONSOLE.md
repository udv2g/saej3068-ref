<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware -->

# The serial console

Each node has a debug console on a UART of the port: 115 200 bit/s, 8 data bits, no parity, 1 stop bit, no flow control. On the S12G96 it is
SCI2; on the XET256 board it is SCI4, through the board's USB-UART ([ports/s12xet256/README.md](../ports/s12xet256/README.md)). It prints what the
node does, and it takes commands that stand in for the product's own application during bring-up and testing: stop and resume charging, set the
SE's offer, set information codes, and read the LIN driver's counters. The pair bench drives the nodes through these same commands.

## Command format

A command is one line: it starts with `>`, and the line ends with CR LF (0x0D 0x0A). The node acts on nothing until the LF arrives, so set your
terminal to send CR LF on Enter, or write CR LF after each command from a script. A CR alone or a LF alone does not end a line: the node keeps
collecting, and when a CR LF finally comes, only the first command of what it collected runs. A line that does not start with `>` is ignored
without a reply. A line keeps its first 254 characters.

**Before your first command, send a bare CR LF.** It ends whatever the node may have received before (noise when the adapter is plugged in, a
character left from the loader's menu), which would otherwise become the start of your first line, so that line would be ignored. Then send
`>E:01#`: the answer `Error:01` shows that the node reads your lines. No character you type is echoed: turn on local echo in your terminal.

Within a line, the command's last field ends with `#` or with the CR LF itself; anything after a `#` is not read (for example
`>EU:82:S#stop for test 3`). Numbers are **two hexadecimal digits**, upper case. A channel suffix `:A` or `:B` is optional where shown; without it
the command applies to channel A. Fields are fixed width: `>SI:20#` is valid, `>SI:2#` is not.

| Command | Role | What it does |
|---|---|---|
| `>EU:hh:S#`, `>EU:hh:S:B#` | both | **stop**: set the charge-disable cause `hh` (below); the node stops charging for that reason |
| `>EU:hh:C#`, `>EU:hh:C:B#` | both | clear the cause `hh`; the node may charge again once no cause is left |
| `>SI:hh#`, `>SI:hh:B#` | SE | the current the SE may offer, `hh` amperes on every conductor (an energy-management request). `>SI:20#` is 32 A; `>SI:00#` is an ordinary stop, until a setting above 0 |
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
| `83` | internal fault (`lincp_report_fault`): once the supply is off, the status of the task in progress is Error until the cause is cleared | at once |
| `84` | residual current device tripped; shows as Deny_V, not as Error | at once |
| `85` | unlock requested (the EV's user ends the session); on the EV it stands until the connector is out, and a reset of the EV forgets it | ordinary stop: ramp-down, then Deny_V |

On the EV, any cause makes it write EvStatusOp = Deny_V and open S2. Information codes are the values of J3068 Table 15 (EV) and Table 16 (SE);
`lincp/include/info_codes.h` names them.

**With a load on the bench:** stopping the EV from its console interrupts the supply under load. The EV writes Deny_V at once, and the SE opens its
contactor within about 100 ms (74 ms on the pair bench), before the load has fallen to 1 A: J3068 9.7.4.1 asks the EV to bring it down first. This
is the known deviation in [CONFORMANCE.md](CONFORMANCE.md#known-deviations). Bring the load down first, or stop from the SE: `>EU:82:S#` on the SE
ramps the current to 0 for 6 s before Deny_V.

**Replies.**
* An accepted `>EU` or `>SI` prints nothing; watch its effect (on the SE, `>C:O` once the contactor opens).
* `>IC` prints the change it made, for example `>IA:S:15:S#MCU_Reset_Restart`: `S` or `E` for this node being the SE or the EV, the code, `S`, `P`
  or `C`, then the code's name (`:A` or `:B` before the `#` in a two-channel build). It prints nothing if the code was already set, or was not there
  to clear. The node prints the codes the other node adds or removes the same way, with the other node's letter.
* `>E:hh#` prints `Error:hh`; `>D:A#` prints the counters line below, or `>D:N#No LIN driver counters` when the port keeps none.
* Errors: `>E:01#Invalid Command` when the letter after `>` is not a command of this node's role (the EV answers `>SI` so);
  `>E:02#Malformed Command n` when a field is wrong (`n`, 1 to 27, is the check that failed).

## Commands of a port

A port may add commands of its own. It handles them before the application's console sees the line; every other line reaches the application
unchanged. Only the XET256 port has any.

**XET256: back to the resident loader.** Two lines, the second as the very next line and within 10 s of the first:

| Line | Reply | What happens |
|---|---|---|
| `>LOADER#` | `>LOADER:ARMED#Send >LOADER:YES# within 10 s to restart into the resident loader` | armed for 10 s |
| `>LOADER:YES#` | `>LOADER:GO#Restarting into the resident loader (its menu on this port)` | once the reply has left the console, the part restarts into the board's loader |
| `>LOADER:YES#`, not armed | `>LOADER:NOT ARMED#Send >LOADER# first` | nothing |

- Each line ends with CR LF, as every console line does; the `#` may be left out. Send a bare CR LF first (above).
- Any other line between the two disarms it, and so does the 10 s running out.
- The restart:
  1. clears the power-on reset flag;
  2. writes 0x09 to the loader's handshake byte 0x37F0 (stay in the loader, its menu on SCI4, this console);
  3. resets the part through the watchdog.

  The loader then waits on this console with its own menu. Send it nothing but CR until you mean to use it: its commands are single letters.
- The application's charging state is not wound down first: stop charging (`>EU:82:S#`) and wait for the contactor to open before you send it
  (the SE's console prints `>C:O`; an EV's console prints nothing for it).

The ports/s12xet256 [README](../ports/s12xet256/README.md#the-resident-loader) says how the loader is used.

## The LIN driver's counters

```
>D:A tick=07D0 brk=00000F3C rx=00000E11 tx=0000012B fe=00 ovr=00 nf=00 cs=00 rb=00 be=00 hd=00 sh=00 wk=00 mg=00 ls=00 tk=12C0 to=0D20 thr=A1 dec=12 st=02
```

(Illustrative values.) Every field is hexadecimal. `brk`, `rx` and `tx` are 32 bits and always print eight digits; the others are 16 bits (`st` 8)
and print two digits up to FF and four above, so a parser must not assume a width. They saturate at FFFF, except `tick`, which wraps.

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
| `tk`, `to` | the longest run of the application's tick since the start, and the longest in Operation of channel A (without its restarts, which clear every page buffer), in ticks of the 24 MHz timer counter (both ports): 9 600 (2580) is 400 µs | under 2580 ([TIMING.md](TIMING.md#the-interrupt-budget)) |
| `thr` | the longest engine run in an interrupt, in ticks of the 24 MHz timer counter (both ports): one byte at 19 200 bit/s is about 12 500 (30D4) | well under one byte time |
| `dec` | the longest wait from a PID to the decision to respond, in the same ticks | |
| `st` | the core's node state as the driver keeps it | |

[TIMING.md](TIMING.md#the-interrupt-budget) explains the budget these counters watch.

## What the nodes print

The console also prints, unasked:

| Line | Node | When |
|---|---|---|
| `Startup` | both | after `lincp_init()` |
| `tick period differs from LINCP_TICK_US by more than 1 %` | both | at start-up, when the port's tick is more than 1 % off |
| `Startup Timeout Expiry` | EV | its start-up delay is over; from now on it may charge |
| `Version Negotiation successful.  Chose Version: FC` | EV | the version it chose, in hexadecimal (FC = 252); the SE prints nothing for it |
| `Incorrect SE Status, V:00 I:00 O:00`, `Incorrect EV Status, ...` | EV, SE | in Ver, the other node's statuses are not at their start values |
| `Ver timeout ch A`, `Init timeout ch A` | SE | Tver or Tinit ran out |
| `LIN sleep ch A: 01` | both | the node goes to LIN sleep. EV: 01 the command after its request, 02 no header for more than TnoLIN after its request, 03 a command it did not ask for, 04 the station went on with its headers, 06 CP level 0 with the connector in, 07 a PWM pilot with S2 open. SE: 05 the EV asked, 08 its own internal fault, 09 nothing to offer |
| `EV ch A: controller not configured, all its limits are 0` | SE | the vehicle's charge controller answers on LIN and sends 0 for all its voltages, minimum currents and frequencies: nobody has entered its configuration, and it cannot charge over LIN until somebody does. Once in a connection |
| `PWM: instead of LIN`, `PWM: not for an EV that lists version 3 without 0` | SE built with `PWM_CHARGE_ENABLE` | after the line above: whether the SE offers PWM to such an EV |
| `PWM: the EV has chosen version 0` | SE built with `PWM_CHARGE_ENABLE` | schedule Ver stops and PWM begins (J3068 9.5.4) |
| `LIN wake ch A: 01` | both | the node wakes. EV: 01 headers, 03 it wants to charge again. SE: 02 a wake-up signal, 04 it wants to supply again, 06 S2 has closed, 07 its one timed wake-up. Both: 05 the pilot (CP level 0 is over; at the EV also: PWM begins) |
| `>C:C`, `>C:O` | SE | the contactor closed, opened (`:A` or `:B` added in a two-channel build) |
| `---VIN:...` or `---Serial:...`, then `---Manu:...`, then `====ID COMPLETE!!!!===` | both | the other node's identity; the identification stage complete |
| `====CERT COMPLETE!!!!===` | both | the certification stage complete |
| `>IA:...` | both | an information code set or cleared (Replies, above) |
| `Schedule Overflow` | both | a timer request was lost |

Neither the pilot nor the LIN-CP state machine prints its state changes (the EV's readiness checks only in a build with `DEBUG_J1772_STATES`).
The pair bench's checks read several of these lines; `PAIR_VERBOSE=1` shows both nodes' consoles after a scenario.
