<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware -->

# The seam: `hal.h` and `lincp.h`

Everything that passes between the J3068 application (`lincp/`) and a port (`ports/<mcu>/`). A port implements every function of `hal.h` and
calls the functions of `lincp.h`. The headers are the authority; this page states each contract in full, says from which context the application
calls it, and what the S12G96 and host ports do ([the XET256 port's README](../ports/s12xet256/README.md) covers the third). Channel numbers are 0 for channel A and 1 for channel B; a single-channel build (`CH_A_ONLY`) only
ever passes 0.

`hal.h` is two halves, so that what any microcontroller provides stands apart from the board's J3068 hardware. A port for another board with the
same microcontroller keeps its `hal_core.h` half and writes the other again.

* **`hal_core.h`, the machine:** the interrupt mask and atomic helpers, the tick period, a busy-wait, the console, and the LIN driver's counters.
* **`hal_j3068.h`, the board and the product:** the control pilot (drive, the EV's state pins, samples, edge capture), proximity, the contactor,
  the charge LED, the vehicle wake line, the inlet lock, the identity texts and the certification times.

A third part, `hal_can.h`, is optional and stands beside `hal.h`: [the CAN controllers](#the-can-controllers-hal_canh). `lincp/` never uses it.

`lincp/` includes `hal.h` and never a half; `tests/test_seam_structure.py` checks that, that each function is in exactly one half, that the core
half needs nothing of the other, and that no file of `lincp/` touches a register or includes a device header.

<!-- BEGIN GENERATED hal (tools/gen_docs.py): do not edit by hand -->
24 functions: 8 in `hal_core.h` (the machine), 16 in `hal_j3068.h` (the board's J3068 hardware and the product). A port implements every one.

| Half | Declaration |
|---|---|
| core | [`hal_irq_state_t hal_irq_save(void)`](#hal_irq_save) |
| core | [`void hal_irq_restore(hal_irq_state_t previous)`](#hal_irq_restore) |
| core | [`bool hal_test_and_set(volatile uint8_t *flags, uint8_t mask)`](#hal_test_and_set) |
| core | [`void hal_set_bits(volatile uint8_t *flags, uint8_t mask)`](#hal_set_bits) |
| core | [`uint32_t hal_tick_period_us(void)`](#hal_tick_period_us) |
| core | [`void hal_delay_us(uint16_t us)`](#hal_delay_us) |
| core | [`bool hal_console_putc(char c)`](#hal_console_putc) |
| core | [`bool hal_lin_diag_get(uint8_t ch, hal_lin_diag_t *out)`](#hal_lin_diag_get) |
| J3068 | [`void hal_pilot_drive(uint8_t ch, hal_pilot_mode_t mode, uint8_t duty_percent)`](#hal_pilot_drive) |
| J3068 | [`void hal_ev_state_set(uint8_t ch, char state)`](#hal_ev_state_set) |
| J3068 | [`uint8_t hal_pilot_sample(uint8_t ch)`](#hal_pilot_sample) |
| J3068 | [`uint8_t hal_prox_sample(uint8_t ch)`](#hal_prox_sample) |
| J3068 | [`uint32_t hal_counter_hz(void)`](#hal_counter_hz) |
| J3068 | [`void hal_pilot_edge_arm(uint8_t ch, bool rising)`](#hal_pilot_edge_arm) |
| J3068 | [`void hal_pilot_edge_disarm(uint8_t ch)`](#hal_pilot_edge_disarm) |
| J3068 | [`void hal_pilot_window_restart(void)`](#hal_pilot_window_restart) |
| J3068 | [`void hal_contactor_set(uint8_t ch, bool closed)`](#hal_contactor_set) |
| J3068 | [`void hal_charge_led_set(uint8_t ch, bool on)`](#hal_charge_led_set) |
| J3068 | [`void hal_vmu_wakeup_set(bool asserted)`](#hal_vmu_wakeup_set) |
| J3068 | [`void hal_lock_drive(uint8_t ch, hal_lock_drive_t what)`](#hal_lock_drive) |
| J3068 | [`hal_lock_state_t hal_lock_sense(uint8_t ch)`](#hal_lock_sense) |
| J3068 | [`bool hal_stop_button(uint8_t ch)`](#hal_stop_button) |
| J3068 | [`const char * hal_identity_string(hal_identity_t which)`](#hal_identity_string) |
| J3068 | [`void hal_certification_time(hal_cert_time_t which, uint8_t seconds[HAL_CERT_TIME_BYTES])`](#hal_certification_time) |
<!-- END GENERATED hal -->

## Rules that hold for every function

* **One interrupt level.** Every context that calls into `lincp/` runs at one priority ([ARCHITECTURE.md](ARCHITECTURE.md#execution-contexts)).
  A HAL function may therefore be called from an interrupt routine or from the main loop, and must not unmask interrupts.
* **No blocking.** Nothing may wait for ever. Where hardware can fail to answer (an ADC conversion, a PLL lock), the wait is bounded; the
  S12G96 port lets the watchdog end a wait that never completes.
* **Start-up state.** Before `lincp_init()` the port brings every output to its safe state: the pilot driven to its positive level (SE), the
  EV's state pins at state A, the contactor open, the lock coasting, the wake line low. `lincp_init()` drives the pilot again. An EV does not drive
  the pilot: in both ports the EV's pilot pins stay inputs with their PWM channels off, and `hal_pilot_drive()` does nothing.
* **Polarity is the port's.** The application passes logical states (closed, locked, asserted); the port applies its board's pin polarity.

## The machine (`hal_core.h`)

### hal_irq_save

`hal_irq_state_t hal_irq_save(void)`: mask interrupts and return the mask as it was. **Nesting-safe**: a save inside a saved region, and its
restore, leave the mask masked. Called by the scheduler around the updates of its table that the tick also touches, and by the calls and console
commands of the main loop that change what the tick reads.
S12G96: reads the CCR's I bit, then `SEI`. Host: counts the depth; the tests require it to be 0 whenever the application returns.

### hal_irq_restore

`void hal_irq_restore(hal_irq_state_t previous)`: put back what `hal_irq_save` returned. It unmasks only if the mask was clear at the save.

### hal_test_and_set

`bool hal_test_and_set(volatile uint8_t *flags, uint8_t mask)`: atomically set the bits of `mask` in `*flags`; return true if **none** of them
was set before. The scheduler uses it to claim a timer slot between the main loop and the tick. Any port can build it from `hal_irq_save`;
a part with an atomic bit test-and-set instruction may use that.

### hal_set_bits

`void hal_set_bits(volatile uint8_t *flags, uint8_t mask)`: atomically set bits (the cancel flag of a timer slot, from either context).

### hal_tick_period_us

`uint32_t hal_tick_period_us(void)`: the period, in microseconds, at which the port actually calls `lincp_tick()`. It should be
`LINCP_TICK_US` (1000). `lincp_init()` prints a warning on the console if it differs by more than 1 %; the scheduler keeps time in true
microseconds from this value, so a tick of 999 or 1001 µs does not make the timers drift. The LIN schedule's time base is 1 ms and does not adapt:
a different tick stretches every schedule slot. S12G96: the real-time interrupt on the 12 MHz oscillator, 12 000 cycles, exactly 1000 µs.

### hal_delay_us

`void hal_delay_us(uint16_t us)`: busy-wait at least `us` microseconds. Used only for the settling time between a pilot edge and its voltage sample
(`EDGE_BACKOFF_TIME_US`, 6 µs), inside the edge interrupt routine, so it must not be much longer than asked.

### hal_console_putc

`bool hal_console_putc(char c)`: queue one character for the debug console. Never block with interrupts masked; drop the character rather than wait
for ever, and return false when it was dropped. Receive is the port's own business: it calls `lincp_console_rx()` for each received character.
S12G96: a ring buffer emptied by the SCI2 transmit interrupt, 115 200 bit/s.

### hal_lin_diag_get

`bool hal_lin_diag_get(uint8_t ch, hal_lin_diag_t *out)`: fill `*out` with the LIN driver's counters for interface `ch`; return false when the port
keeps no such counters or the interface is not in the build. Safe from any context. The console command `>D:A#` prints them
([CONSOLE.md](CONSOLE.md)). The fields: breaks seen, frames received and sent, the driver's 500 µs tick (it must advance 2000 a second),
framing errors, overruns, noise flags, checksum errors, read-back errors, bit errors, header errors, responses cut short, wake-ups, ticks merged
and lost, the longest engine run and the longest wait from a PID to the decision, and the node state. **Overruns or merged ticks that grow during
a soak mean the application's tick is too long** ([TIMING.md](TIMING.md#the-interrupt-budget)). S12G96: the open S12 SCI port's `LINP_DiagGet`,
field by field (`ports/s12g96/src/lin_driver/hal_lin_diag.c`).

`tick_run_max` is not the LIN driver's: it is the longest run of `lincp_tick()` since the start, in ticks of the counter whose rate `hal_counter_hz()` gives. The port reads that counter before
and after its call of `lincp_tick()` and keeps the largest difference (both S12 ports do, with their 24 MHz timer). `tick_run_max_op` is the longest of the
runs that began and ended in Operation (`lincp_in_operation()`). A port that does not measure them gives 0.

## The board and the product (`hal_j3068.h`)

### hal_pilot_drive

`void hal_pilot_drive(uint8_t ch, hal_pilot_mode_t mode, uint8_t duty_percent)`: SE only. Drive the control pilot:

| `mode` | Pin | Used for |
|---|---|---|
| `HAL_PILOT_HIGH` | PWM stopped, pin at the positive level | state A, and the steady level LIN-CP runs on |
| `HAL_PILOT_LOW` | PWM stopped, pin at the negative level | a pilot held at -12 V |
| `HAL_PILOT_PWM` | 1 kHz PWM at `duty_percent` (1 to 99) | the PWM current offer |
| `HAL_PILOT_OFF` | PWM stopped, pin left as it was | a duty outside 6 to 97 %, as the reference did |

The port maps the duty to its compare value. Called from the SE's pilot state machine (the tick). S12G96: PWM channel 5 (A) or 4 (B) with the pilot
switch enabled by a low on port AD; in an EV build the switches are off (high).

### hal_ev_state_set

`void hal_ev_state_set(uint8_t ch, char state)`: EV only. Present state `'A'`, `'B'` or `'C'` to the pilot through the resistor and diode network
(S2 open is B, S2 closed is C). Called from the EV's pilot state machine. S12G96: two port T pins per channel.

### hal_pilot_sample

`uint8_t hal_pilot_sample(uint8_t ch)`: one 8-bit ADC conversion of the pilot sense input, taken now, on the reference board's scale:
count = 128 + V × 95/12, kept within 0..255 (0x21 at −12 V, 0x80 at 0 V, 0xDF at +12 V). The application's constants
(`lincp/include/adc_constants.h`, part of `lincp/` and not edited) turn it into a CP level; a board with another divider converts in its HAL, as the
XET256 port does. Called from the edge routine and the window routine: 6 µs (`EDGE_BACKOFF_TIME_US`) after the edge routine starts, and the
converter's sample must be taken before the pilot's next edge. The shortest phases are 40 µs low at the SE's highest duty (96 %, 80 A) and, for an
EV measuring another SE, 30 µs low at 97 % and 50 µs high at 5 %: keep the call's sample phase within about 20 µs, plus whatever time the edge
routine waits behind other interrupts. S12G96: 10-bit converter read at 8 bits (left-justified, high byte), longest sample time, discharge before
sampling, bounded wait; at its 6 MHz conversion clock the sample is held 4 to 5 µs after the call and the result is there within about 6.5 µs.

### hal_prox_sample

`uint8_t hal_prox_sample(uint8_t ch)`: the same for the proximity input, on the scale count = V × 255/5 (0 to 5 V). Called from the tick every
second millisecond.

### hal_counter_hz

`uint32_t hal_counter_hz(void)`: the frequency of the free-running 16-bit counter that timestamps pilot edges. `lincp_init()` derives the pilot's
period limits from it (a 1 kHz pilot with twice the standard's tolerance: 960 to 1040 Hz). The counter's low 16 bits time-stamp the edges, and
the layer measures the period and the high time as 16-bit differences, so one pilot period must be fewer than 65 536 counts: `hal_counter_hz()` at
most 62.9 MHz (hz / 960 < 65 536); prescale a faster timer. At least a few hundred kHz keeps the duty to 1 %. At 24 MHz a period is 24 000 counts.
S12G96 and XET256: the timer at 24 MHz.

### hal_pilot_edge_arm

`void hal_pilot_edge_arm(uint8_t ch, bool rising)`: report the next rising (true) or falling (false) edge of the channel's pilot detect input,
by calling `lincp_pilot_edge(ch, rising, counter, late)` with the counter value read **first** in the interrupt routine. `late` is how many counts earlier
the edge may have come, because another interrupt routine ran when it did; 0 when the interrupt came at once. An EV that is not told takes a pulse for
longer than it is, and draws more than the station offers ([TIMING.md](TIMING.md#pilot-measurement)). Also clears stale edge flags of both channels. Called from the tick (to start a measurement) and from the edge routine (to wait for the opposite edge).

### hal_pilot_edge_disarm

`void hal_pilot_edge_disarm(uint8_t ch)`: stop reporting edges of the channel.

### hal_pilot_window_restart

`void hal_pilot_window_restart(void)`: (re)start the sample-timeout window, about 1.3 ms. If it expires before it is restarted, the port calls
`lincp_pilot_window_expired()`; that call restarts the window itself. S12G96: an output compare on timer channel 1.

### hal_contactor_set

`void hal_contactor_set(uint8_t ch, bool closed)`: SE only. Close or open the supply contactor (logical state; some boards invert the pin).
Called from the SE's pilot state machine. S12G96: a port T pin, high = closed.

### hal_charge_led_set

`void hal_charge_led_set(uint8_t ch, bool on)`: a charge indicator. A port without one implements it as a no-op, as the S12G96 port does (the reference board has no charge LED).

### hal_vmu_wakeup_set

`void hal_vmu_wakeup_set(bool asserted)`: EV only. The line that wakes the vehicle's controller. The main loop asserts it for 60 s
(`VMU_WAKEUP_TIME`) after a supply equipment is first seen. S12G96: port J bit 2.

### hal_lock_drive

`void hal_lock_drive(uint8_t ch, hal_lock_drive_t what)`: EV only. The inlet lock's H-bridge: `HAL_LOCK_COAST` (both sides off),
`HAL_LOCK_LOCK` (forward), `HAL_LOCK_UNLOCK` (reverse). The application drives pulses (`LOCK_PULSE`, `LOCK_PAUSE`) and coasts between them. The port must
switch **break before make** (what goes off goes off first) so the bridge never shorts. With `INLET_LOCK_TYPE NONE` (the default) it is not called.

### hal_lock_sense

`hal_lock_state_t hal_lock_sense(uint8_t ch)`: what the lock's own monitoring says (J3068 5.5.2.8): `HAL_LOCK_LOCKED`, `HAL_LOCK_UNLOCKED`, or `HAL_LOCK_NOT_KNOWN` while it cannot tell,
for example while the lock moves. The port applies the pin polarity. The application reads it every 10 ms, not while it drives the lock, and takes an answer that comes three times in a row; "not known" is no news for 1 s. The answer only
confirms a pulse: "locked" counts after one that locks, and "unlocked" not after one, so a switch that has failed does not hold the connector. Not called with
`INLET_LOCK_TYPE NONE`.

### hal_stop_button

`bool hal_stop_button(uint8_t ch)`: EV only. TRUE while the button at the inlet is pressed. The application debounces it. A board without one returns false. Called only with `EV_INLET_STOP_BUTTON`.

### hal_identity_string

`const char *hal_identity_string(hal_identity_t which)`: the product's own text for one identification or certification field (VIN, serial,
vehicle name, firmware, manufacturer; EVSE ID, SECC ID, public name; the inverter's SMN). Return a
NUL-terminated string, or NULL for none. Called from `lincp_init()` once per string of the node's own role; the application copies what it needs
and does not keep the pointer. A string longer than its field is cut (the fields are the standard's maxima); a missing one leaves the field empty.
**The pointer must be readable as a plain data pointer**: on a banked part, in unpaged ROM or EEPROM, not on a banked page. S12G96:
`ports/s12g96/src/identity_ref.c` holds placeholders that a product replaces.

### hal_certification_time

`void hal_certification_time(hal_cert_time_t which, uint8_t seconds[HAL_CERT_TIME_BYTES])`: one of the three times of the J3072 certification
pages (J3068/2 7.3.2, 7.3.16, 7.3.49): the EV's certification time, the EV's update time, the SE's update time. Write a 56-bit number of seconds
since midnight, 1 January 1970, **least significant byte first**, into the seven bytes. All FF means Not Available; FE in the last byte means Error.
Called from `lincp_init()`, once per time of the node's own role; the layer sends the seven bytes as they are. Both reference ports return Not
Available (`identity_ref.c`); a product writes its own.

## The CAN controllers (`hal_can.h`)

For any use of CAN, not only J1939: two controllers at once, 11-bit and 29-bit identifiers, filters from the caller. `j1939/` uses one controller
([ARCHITECTURE.md](ARCHITECTURE.md#the-vehicles-can-bus-j1939)); a product may use another for a bus of its own. A port without CAN leaves the file out.
**No port implements it yet**; on the host `ports/host/hal_can_host.c` connects it to the software buses of the tests. Every function is called from the main
loop, and its first argument `can` is the controller, 0 to `HAL_CAN_COUNT` - 1. The port defines that number; its board file says which controller of the
part, which pins and which standby line each one is. With a number that does not exist a function does nothing, and returns false if it returns a `bool`.

| Function | Contract |
|---|---|
| `hal_can_open(can, bit_rate, filters, count)` | start the controller, the transceiver in its normal mode on return. False: no such controller, a bit rate the board does not have, or more than `HAL_CAN_FILTERS` (4) filters |
| `hal_can_send(can, f)` | hand over a frame; false when no transmit buffer is free. Never waits. The controller repeats a frame that nobody acknowledges until it is taken back. Frames with the same identifier leave in the order given |
| `hal_can_receive(can, f)` | the oldest received frame; false when there is none. The controller's own frames are not among them, and remote frames are dropped by the port |
| `hal_can_abort(can)` | take back every frame that waits, by abort request, without leaving normal operation: a controller that is put into its initialisation mode while a frame is on the wire cuts it off. A frame on the wire at that moment still ends, and counts if it is acknowledged |
| `hal_can_status_get(can, out)` | the counters, which wrap at 65536, and the state. **`tx` counts frames that another unit has acknowledged**, not frames handed over: it is how `j1939_net.c` learns that somebody is there |
| `hal_can_transceiver_set(can, on)` | the transceiver's standby line, true for normal mode, whatever its polarity. Not called yet |

* **Filters are a promise in one direction.** Every frame that matches one of them arrives. Others may arrive too, because the hardware compares fewer
  bits: with four filters of 16 bits all 11 bits of a short identifier, but only bits 28 to 15 of a long one. The caller checks the whole identifier.
* **One reader per controller.** A frame is received once, by whoever asks first. A product that wants other frames from the bus J1939 is on reads the
  controller itself and hands the frames to `j1939_net_frame()` (`j1939/j1939_net.h`).
* **One sender per controller.** Only `j1939/` may send on the controller it uses, also when the product reads it: `hal_can_abort()` takes back every
  waiting frame, and `tx` counts every acknowledged one, whoever handed it over.
* **The controllers share nothing.** A bus-off, a full buffer or an abort on one leaves the other alone.
* **The receive interrupt takes one frame per entry** into the controller's own ring of 8 and does nothing else, so that a waiting LIN interrupt gets in
  between two frames. The interrupts of all controllers in use count in [the interrupt budget](TIMING.md#the-interrupt-budget).
* **Bus-off:** the controller recovers by itself. The port counts it in `bus_off`; `j1939_net.c` then claims the address again.
* **Open, for the time when a port has a driver:** `j1939_net.c` does not look at `overrun` and `ring_full` yet. A lost frame may have been another unit's claim
  to our address, so the address should be claimed again when one of them has counted up.

## What the port calls (`lincp.h`)

<!-- BEGIN GENERATED entry-points (tools/gen_docs.py): do not edit by hand -->
16 functions in `lincp/include/lincp.h`:

* `void lincp_init(void)`
* `void lincp_data_init(void)`
* `void lincp_tick(void)`
* `bool lincp_in_operation(void)`
* `void lincp_main_step(void)`
* `void lincp_pilot_edge(uint8_t ch, bool rising, uint16_t counter, uint16_t late)`
* `void lincp_pilot_window_expired(void)`
* `void lincp_console_rx(uint8_t rcv)`
* `void lincp_reset_cause(uint8_t cause)`
* `uint8_t lincp_ev_current_limit(uint8_t ch, uint8_t contact)`
* `bool lincp_se_set_connector_coding(uint8_t ch, uint8_t coded_amps)`
* `bool lincp_se_set_safety_limit(uint8_t ch, uint8_t amps)`
* `bool lincp_ev_present_current_set(uint8_t ch, const uint8_t amps[4])`
* `bool lincp_ev_set_fixed_load(uint8_t ch, bool needs_ev_min)`
* `bool lincp_ev_set_vehicle(uint8_t ch, uint8_t says)`
* `bool lincp_report_fault(uint8_t ch, bool fault)`
<!-- END GENERATED entry-points -->

| Function | Context | Contract |
|---|---|---|
| `lincp_init` | start-up, interrupts masked, after the port's hardware set-up | sets every object of the layer (`lincp_data_init` first) and the start-up state; prints `Startup` |
| `lincp_data_init` | called by `lincp_init`; public for the host tests | sets each object to the value the reference initialised it with |
| `lincp_tick` | the periodic interrupt, every `LINCP_TICK_US` (1000 µs) | the state machines, sampling, the SE's LIN schedule, the scheduler's clock ([ARCHITECTURE.md](ARCHITECTURE.md#execution-contexts)) |
| `lincp_main_step` | the main loop, as often as it comes round | console commands, the scheduler's due callbacks, the EV's wake line |
| `lincp_pilot_edge(ch, rising, counter, late)` | the edge interrupt, after `hal_pilot_edge_arm` | `counter` is the free-running counter read first in the routine; the edge came up to `late` counts before it |
| `lincp_pilot_window_expired` | the window timer's interrupt | restarts the window itself |
| `lincp_console_rx(c)` | the console's receive interrupt | one character; a line ends with CR LF, and nothing else ends it (a `#` alone does not). After a reset, send a bare CR LF before the first command ([CONSOLE.md](CONSOLE.md#command-format)) |
| `lincp_reset_cause(cause)` | start-up, after `lincp_init`, before interrupts are unmasked | `LINCP_RESET_POWER_ON` (power-on or low voltage) or `LINCP_RESET_SYSTEM` (watchdog, clock monitor, illegal address, reset pin). An SE that restarts after a system reset reports it in schedule Ver of the session that spanned the reset (J3068 10.6.1, Table 16 value 0x15) |
| `lincp_ev_current_limit(ch, contact)` | EV application, any time | the most load current (A) the vehicle may draw on contact 0 = L1, 1 = L2, 2 = L3, 3 = N now: SeAvailableCurrentX, capped by SeMaxCurrentX and by the coupler's current coding unless the connection types allow more (J3068 9.7.3.3, 9.7.3.4); 0 while the supply is not permitted. The SE returns 0 |
| `lincp_ev_present_current_set(ch, amps)` | EV application, main loop | the load current now on L1, L2, L3 and N, in whole amperes rounded up, 255 where it is not known. An ordinary stop waits for at most 1 A on every wired contact (J3068 9.7.4.1) |
| `lincp_se_set_connector_coding(ch, amps)` | SE application | a new reading of the current coding of its connector (13, 20, 32 or 63 A, J3068 Table 10), or for a socket-outlet SE of the plug in it (Table B1, also 48 A, and `LINCP_CODING_0_A` for 0 A, which stops the supply in order once it has lasted for 1 s). The PWM duty follows at once, SeAvailableCurrentX at its next write (J3068 9.7.3.5). Any other value, the EV, or a channel other than 0 or 1: false, nothing changed |
| `lincp_se_set_safety_limit(ch, amps)` | SE application | a limit of the cable or connector for a reason other than its coding (for example heat); 255 removes it. Never exceeded; 0 stops the supply at once, in order, until it is removed. Otherwise offered even below EvMinCurrentX unless the EV reports a fixed load (info code 0x25): then the SE stops as in J3068 9.7.5.1 and resumes when the limit allows EvMinCurrentX. Not for a reduction of the SE's own, which follows 9.6.2.5 |
| `lincp_report_fault(ch, fault)` | the application, both roles | the product's own tests say that charging is not possible or has to stop (J3068 10.8.1, 10.8.2), or, with false, that it is possible again. A supply that is on is interrupted first; then the status of the task in progress is Error for as long as the fault lasts. A channel other than 0 or 1: false |
| `lincp_ev_set_vehicle(ch, says)` | EV application | what the vehicle says: `LINCP_VEHICLE_WANTS` (at the start), `LINCP_VEHICLE_DOES_NOT` (S2 opens, and later the EV asks for LIN sleep) or `LINCP_VEHICLE_SILENT` (its controllers do not answer: the same, but a station that wakes the EV gives the vehicle time to answer). The SE, another value, or a channel other than 0 or 1: false |
| `lincp_ev_set_fixed_load(ch, on)` | EV application | whether the vehicle needs at least EvMinCurrentX now to supply a fixed load such as a refrigerated trailer (J3068 8.3.9, Table 15 info code 0x25). The SE returns false |

## The host port

`ports/host/hal_host.c` is not a simulator: it records what the application did (pilot mode and duty, EV state, contactor, lock drive, edge
arming, the console text, the mask depth) in a structure `hal_host`, and returns what a test put there (samples, lock sense, tick period, counter
frequency, identity strings, LIN counters). `tests/host/test_seam.c` and the pair bench drive the application through it.

## What the EV's product gives and asks (`lincp_vehicle.h`)

An EV that knows its vehicle, over a vehicle bus or in the same controller, can tell the layer more than it needs for charging, and ask it what the vehicle needs to know. All of it is optional, and all calls are for
the main loop. The header is the authority.

| Function | Use |
|---|---|
| `lincp_ev_vehicle_group_set(ch, group, values)` | battery voltage and current, state of charge, energy, temperatures, cell voltages, odometer, fuel range: the fields of the data stage (J3068/1 6.2.3) that a vehicle bus usually carries, in twelve groups, in the units and codes of J3068/1. A group is taken as a whole. Its values go out with the next cycle of pages, so a cycle never mixes two moments |
| `lincp_ev_vehicle_group_clear(ch, group)` | the values are too old or their source is gone: from the next cycle on they are Not Available |
| `lincp_ev_charge_consent_set(ch, allowed)` | the vehicle allows charging, or no longer does. It counts only in a build with `EV_VEHICLE_CONSENT_REQD`: there nothing charges before the first "allowed", and a consent withdrawn is an ordinary stop. Whether the vehicle wants to charge is `lincp_ev_set_vehicle()`: give both |
| `lincp_ev_vin_wanted(ch)`, `lincp_ev_vin_set(ch, vin)`, `lincp_ev_vin_unavailable(ch)` | in a build with `EV_VIN_FROM_VEHICLE`: the EV asks for the VIN once in every connection and holds its identification back until one of the two answers, 6 s at most (J3068/1 7.2.2.2). Characters that are not to be shown are left out or are `*` before the call (J3068/1 6.1.59.1) |
| `lincp_ev_status_get(ch, out)` | is a supply connected, on LIN or PWM; may the vehicle draw current, and how much on each contact; the nominal voltages and the frequency; the inlet's latch, lock and stop button; is a connector in |

The layer has no timeouts of its own for these values: whoever sets a group also clears it. The state of the inlet's latch, lock and override switch goes to the SE without the product's help (J3068/1 6.1.50 to 6.1.52).
