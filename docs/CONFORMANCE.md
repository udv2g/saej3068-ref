<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- Copyright (c) 2026, Systems and Standards Group, Institute of Energy Conversion, University of Delaware -->

# Conformance

For test laboratories, reviewers and the standards committee: what is checked against which clause, how, and where the implementation is known
to fall short. It covers SAE J3068 (September 2024), J3068/1 (December 2023), J3068/2 (January 2024) and the LIN specification 2.2A.

**Limits of this evidence.** Everything in the tables below is shown on the host: the application of both roles, against each other, on a modelled
bus and pilot line. No row rests on a board: the bench runs of the XET256 port so far (bench builds with proximity checking off, no mains voltage) are
described in [TESTING.md](TESTING.md#runs-on-a-bench), and nothing here is a claim about a product or about interoperation. Each requirement is
summarised and cited by clause number; some rows follow the standard's wording. The clause itself is what counts, not the row.

## How the evidence is built

1. **The oracle is typed from the standards, apart from the code.** `oracle/j3068_frames.py` (identifiers, publishers, schedules),
   `oracle/j3068_layouts.py` (each signal's byte, bit, width and values) and `oracle/init_compat.py` (the Initialization compatibility conditions)
   were written from the standards' tables. They read no description file and no source. `tests/test_oracle_vs_pdf.py` compares the frame tables
   with the standards' own PDFs where they are available.
2. **The configuration is checked against the oracle.** The generated LIN configuration of each role must carry exactly the oracle's identifiers,
   publishers and signal positions (`test_frame_ids.py`, `test_frame_layouts.py`). A compile-time guard (`lincp/include/lincp_frame_ids.h`)
   stops a build whose description file moves a frame.
3. **The behaviour is checked on the wire.** The pair bench runs an SE and an EV against each other and checks what crosses the bus and what each
   node does (pilot states, S2, the contactor, the currents) against the oracle and the clauses' timers ([TESTING.md](TESTING.md#the-pair-bench)).
   It runs on three builds: the bus model's own LIN driver, and the real S12 SCI driver on register-level models, once with the S12G96 port's glue
   and once with the XET256 port's.
4. **Each requirement names its tests, and each test names its requirements.** A test that shows a requirement carries its tag, and the table below
   is generated from the tags. `tools/req_coverage.py` fails on a tag that names no requirement, and `tests/test_req_coverage.py` runs it, so a typo
   in a tag cannot hide a gap.

## Requirements and their tests

<!-- BEGIN GENERATED requirements (tools/gen_docs.py): do not edit by hand -->
182 requirement rows are typed in `oracle/requirements.py`; 182 of them have at least one test. Statements are summaries, and some follow the standard's wording: the clause itself is what counts. *Evidence* says how the row is shown (the legend is under the table).

| Requirement | Kind | Statement (summary) | Tests that show it | Evidence |
|---|---|---|---|---|
| J3068 8.1 | fact | The SE is the LIN commander; the EV and the cable assembly are responders. | `pair/pair_main.c:sc_ev_never_sends_headers`; `pair/pair_main.c:sc_publishers`; `test_frame_ids: GeneratedAgainstStandard.test_se_is_the_commander_and_ev_the_responder` | 3 builds, host |
| J3068 8.2 | fact | A frame response carries 8 data bytes. | `pair/pair_main.c:sc_wire_is_valid`; `test_frame_ids: GeneratedAgainstStandard.test_both_roles_match_the_oracle` | 3 builds, host |
| J3068 8.4.1.1 | shall | Every frame is an unconditional frame; identifiers 0..59 are available for them. | `pair/pair_main.c:sc_wire_is_valid`; `test_frame_ids: OracleSelfCheck.test_ids_unique_in_range_and_prefix_matches_publisher` | 3 builds, host |
| J3068 8.4.1 | fact | Table 12 assigns identifiers 0..14 and the go-to-sleep command 60; 13 and 14 are reserved. | `pair/pair_main.c:sc_publishers`; `pair/pair_main.c:sc_wire_is_valid`; `test_frame_ids: GeneratedAgainstStandard.test_both_roles_match_the_oracle`; `test_frame_ids: GeneratedAgainstStandard.test_generated_c_tables_carry_the_standards_identifiers` | 3 builds, host |
| J3068 8.3.6.2 | shall | An EV built to take current only single-phase, between L1 and N, reports equal values in EvMaxCurrentL1 and EvMaxCurrentN and Not Available in EvMaxCurrentL2 and EvMaxCurrentL3. | `pair/pair_main.c:sc_current_signals` | variant only |
| J3068 8.3.9.1 | shall | EvMinCurrentX is Not Available for a contact the EV does not wire. | `pair/pair_main.c:sc_current_signals` | variant only |
| J3068 8.3.12.3 | shall | EvPresentCurrentX is zero for a contact the EV does not wire. | `pair/pair_main.c:sc_current_signals` | variant only |
| J3068 8.3.13.2 | shall | EvRequestedCurrentX is zero for a conductor that cannot draw current. | `pair/pair_main.c:sc_current_signals` | variant only |
| J3068 8.3.21.2 | shall | SeAvailableCurrentX is Not Available for a contact the SE does not provide. | `pair/pair_main.c:sc_current_signals` | variant only |
| J3068 8.3.21.3 | shall | Unless the SE meets 5.3.2.1, no SeAvailableCurrentX exceeds 63 A, except that SeAvailableCurrentL1 and SeAvailableCurrentN may go up to 70 A while SeAvailableCurrentL2 and SeAvailableCurrentL3 are both 0 or Not Available. | `pair/pair_main.c:sc_current_coding`; `pair/pair_main.c:sc_current_signals` | 3 builds |
| J3068 8.3.26.1 | shall | SeMaxCurrentX is never Not Available: the SE gives every contact a valid value. | `pair/pair_main.c:sc_current_signals` | 3 builds |
| J3068 8.3.7.1 | shall | With contact 4 wired, EvMaxVoltageL1N is a valid value other than 0. | `pair/pair_main.c:sc_init_values_are_valid` | 3 builds |
| J3068 8.3.7.2 | shall | Where EvMaxVoltageL1N does not apply (for example contact 4 not wired) it is Not Available; so is EvMinVoltageL1N (8.3.10.2). | `pair/pair_main.c:sc_init_values_are_valid` | vacuous: every run's EV wires every contact |
| J3068 8.3.8.1 | shall | With contact 2, contact 3 or both wired besides contact 1, EvMaxVoltageLL is a valid value other than 0. | `pair/pair_main.c:sc_init_values_are_valid` | 3 builds |
| J3068 8.3.8.2 | shall | Where EvMaxVoltageLL does not apply (for example contacts 2 and 3 not wired) it is Not Available; so is EvMinVoltageLL (8.3.11.2). | `pair/pair_main.c:sc_init_values_are_valid` | vacuous: every run's EV wires every contact |
| J3068 8.3.10.2 | shall | EvMinVoltageL1N is Not Available when the EV does not wire contact 4 (see 8.3.7.2). | `pair/pair_main.c:sc_init_values_are_valid` | vacuous: every run's EV wires every contact |
| J3068 8.3.11.2 | shall | EvMinVoltageLL is Not Available when the EV does not wire contacts 2 and 3 (see 8.3.8.2). | `pair/pair_main.c:sc_init_values_are_valid` | vacuous: every run's EV wires every contact |
| J3068 8.3.28.1 | shall | An SE that supplies voltage to contact 1 only sets SeNomVoltageLL to Not Available. | `pair/pair_main.c:sc_init_values_are_valid` | vacuous: no run has an SE that supplies contact 1 only |
| J3068/2 6.1.1 | fact | EvGridCodeStatus takes the values of its table (0 to 4, 7000 to 7FFA, 7FFE, 7FFF); its start value is 7FFF. | `pair/pair_main.c:sc_j3068_2_values` | 3 builds |
| J3068/2 6.1.2 | fact | EvGridCodeStatusMod is 0 or 1; its start value is 1. | `pair/pair_main.c:sc_j3068_2_values` | 3 builds |
| J3068/2 6.1.3 | fact | EvInverterState takes the values of its table (0 to 5, E, F). | `pair/pair_main.c:sc_j3068_2_values` | 3 builds |
| J3068/2 6.1.6 | fact | EvPwrCtrlModesAvail is 0 or an or of the seven mode bits of its table. | `pair/pair_main.c:sc_j3068_2_values` | 3 builds |
| J3068/2 6.1.7 | fact | EvPwrCtrlModeAck takes one of the mode codes of its table (FF, B4, A3, 9A, 8D, 72, 39, 17, 00), never a reserved code; its start value is FF. | `pair/pair_main.c:sc_j3068_2_values` | 3 builds |
| J3068/2 6.1.8 | fact | EvPwrCtrlUnitsAvail is FFFF or an or of the seven unit bits of its table. | `pair/pair_main.c:sc_j3068_2_values` | 3 builds |
| J3068/2 6.1.9 | fact | SeGridCodeRequest takes the values of its table (1 to 4, 7000 to 7FFA, 7FFE, 7FFF). | `pair/pair_main.c:sc_j3068_2_values` | 3 builds |
| J3068/2 6.1.10 | fact | SeInverterRequest is 0 to 4 or F. | `pair/pair_main.c:sc_j3068_2_values` | 3 builds |
| J3068/2 6.1.13 | fact | SePwrCtrlAuth is F, A, 5 or 0; its start value is F. | `pair/pair_main.c:sc_j3068_2_values` | 3 builds |
| J3068/2 6.1.14 | fact | SePwrCtrlMode takes one of the mode codes of its table, never a reserved code. | `pair/pair_main.c:sc_j3068_2_values` | 3 builds |
| J3068/2 6.1.15 | fact | SePwrCtrlUnits takes the values of its table (0, 1, 2, 8, 9, A, B, F); its start value is F. | `pair/pair_main.c:sc_j3068_2_values` | 3 builds |
| J3068/2 6.1.16 | fact | SeTargets1ElementX is 0 to FAFF or FFFF. | `pair/pair_main.c:sc_j3068_2_values` | 3 builds |
| J3068/2 6.1.17 | fact | SeTimeStamp is 0 to 240 or FF. | `pair/pair_main.c:sc_j3068_2_values` | 3 builds |
| J3068/2 6.2 | fact | In frames 21 and 22 the reserved bits are ones (byte 2 bits 4 to 7 of both, bit 0 of frame 22, its bytes 5 and 6). | `pair/pair_main.c:sc_j3068_2_values`; `pair/pair_main.c:sc_wire_is_valid`; `test_frame_ids: GeneratedAgainstStandard.test_both_roles_match_the_oracle`; `test_frame_ids: GeneratedAgainstStandard.test_ev_id_and_se_id_in_generated_frames_json` | 3 builds, host |
| J3068/2 9.5.2.1 | shall | The EV offers in EvPwrCtrlModesAvail only modes it can operate at that time, their grid codes configured (so none, if it operates none). | `pair/pair_main.c:sc_no_power_control_offered` | 3 builds |
| J3068/2 7.3.2 | fact | EvCertificationDate is a 56-bit number: seconds since midnight, 1 January 1970. | `pair/pair_main.c:sc_j3072_times` | 3 builds |
| J3068/2 7.3.16 | fact | EvUpdateTime is a 56-bit number: seconds since midnight, 1 January 1970. | `pair/pair_main.c:sc_j3072_times` | 3 builds |
| J3068/2 7.3.49 | fact | SeUpdateTimeEVSE is a 56-bit number: seconds since midnight, 1 January 1970. | `pair/pair_main.c:sc_j3072_times` | 3 builds |
| J3068/2 7.4.2 | fact | The EV's certification fields lie in the pages and bytes of Table 7 (EvInverterSMN characters 1-7, 8-14, 15-21, 22-28, 29-32: the table's "21-28" is read as 22-28). | `pair/pair_main.c:sc_j3072_pages_on_wire` | 3 builds |
| J3068/2 7.4.5 | fact | The SE's certification fields lie in the pages and bytes of Table 10. | `pair/pair_main.c:sc_j3072_pages_on_wire` | 3 builds |
| J3068/2 8.4.1.3 | shall | EvJ3072ByteX that a page's table does not define are Not Available (FF). | `pair/pair_main.c:sc_j3072_pages_on_wire` | 3 builds |
| J3068/2 8.4.2.3 | shall | SeJ3072ByteX that a page's table does not define are Not Available (FF). | `pair/pair_main.c:sc_j3072_pages_on_wire` | 3 builds |
| J3068 9.7.3.2 | shall | When an energy management system lowers the available supply current, the SE writes the new SeAvailableCurrentX within TSEadapt (10 s). | `pair/pair_main.c:sc_current_adaptation`; `pair/pair_main.c:sc_setting_stays` | 3 builds |
| J3068 9.7.3.3 | shall | The EV does not draw more load current than SeAvailableCurrentX. | `pair/pair_main.c:sc_current_adaptation` | 3 builds |
| J3068 9.7.3.6 | shall | When the SE lowers SeAvailableCurrentX below the load current, the EV adapts within TEVadapt (5 s). | `pair/pair_main.c:sc_current_adaptation` | 3 builds |
| J3068 9.7.4.1 | shall | Before it interrupts the supply, the EV normally brings its load current to 1 A or less. | `pair/pair_main.c:sc_ev_ramp_down` | FAILS: known deviation |
| J3068 9.7.5.1 | shall | Before it interrupts the supply, the SE normally writes every SeAvailableCurrentX = 0 and waits Trampdown (6 s), or less if every EvPresentCurrentX reads 1 A or less, before SeStatusOp = Deny_V. | `pair/pair_main.c:sc_se_limits_below_ev_minimum`; `pair/pair_main.c:sc_se_ramp_down`; `pair/pair_main.c:sc_setting_of_zero` | 3 builds |
| J3068 9.8.2.1 | shall | When the user ends the session while the supply is on, the EV commands the interruption as in 9.7.4 (EvStatusOp = Deny_V and S2 open). | `pair/pair_main.c:sc_session_end_by_user`; `pair/pair_main.c:sc_user_stop_outlasts_a_restart` | 3 builds |
| J3068 10.6.1.1 | shall | After a watchdog reset the SE restarts the control sequence from 9.4.1.2 (start values, schedule Ver within TSEstart). | `pair/pair_main.c:sc_watchdog_reset_se` | macOS only |
| J3068 10.6.1.2 | shall | When the SE restarts after a watchdog reset, the EV continues as in 10.2.2.3. | `pair/pair_main.c:sc_watchdog_reset_se` | macOS only |
| J3068 10.6.2.1 | shall | After a watchdog reset the EV restarts the control sequence from 9.4.1.3 (start values). | `pair/pair_main.c:sc_sleep_reset_ev`; `pair/pair_main.c:sc_watchdog_reset_ev` | macOS only |
| J3068 10.6.2.2 | shall | When the EV restarts after a watchdog reset, the SE continues as in 10.2.1.3. | `pair/pair_main.c:sc_watchdog_reset_ev` | macOS only |
| J3068 11.1 | fact | Table 16: 0x15 is the SE's restart after an MCU reset; values with an asterisk may be sent during schedule Ver after they occurred within the connection session (not to a later one). | `pair/pair_main.c:sc_many_code_changes`; `pair/pair_main.c:sc_watchdog_reset_se`; `pair/pair_main.c:sc_watchdog_reset_se_nothing_connected` | 3 builds |
| J3068/1 5.2 | fact | Table 1 assigns EvID 15 (0x0F) and SeID 16 (0x10). | `pair/pair_main.c:sc_wire_is_valid`; `test_frame_ids: GeneratedAgainstStandard.test_both_roles_match_the_oracle`; `test_frame_ids: GeneratedAgainstStandard.test_ev_id_and_se_id_in_generated_frames_json`; `test_frame_ids: GeneratedAgainstStandard.test_generated_c_tables_carry_the_standards_identifiers`; `test_frame_ids: GeneratedAgainstStandard.test_guard_compiles_on_the_reference_tables`; `test_frame_ids: OracleSelfCheck.test_the_two_identifiers_this_oracle_exists_for` | 3 builds, host |
| J3068/2 6.2 | fact | Table 2 assigns identifiers 21..25 (EvModeCtrl, SeModeCtrl, EvJ3072, SeJ3072, SeTargets1). | `pair/pair_main.c:sc_j3068_2_values`; `pair/pair_main.c:sc_wire_is_valid`; `test_frame_ids: GeneratedAgainstStandard.test_both_roles_match_the_oracle`; `test_frame_ids: GeneratedAgainstStandard.test_ev_id_and_se_id_in_generated_frames_json` | 3 builds, host |
| LIN 2.2A 2.3.1.3 | fact | The protected identifier is the identifier plus two parity bits (P0, P1 as defined). | `pair/pair_main.c:sc_wire_is_valid`; `test_frame_ids: GeneratedAgainstStandard.test_both_roles_match_the_oracle`; `test_frame_ids: OracleSelfCheck.test_pid_table_equals_the_parity_equations` | 3 builds, host |
| J3068 8.4.1.2 | shall | Signal positions in a frame are those of the standard's frame table (byte, bit, width). | `test_frame_layouts: GeneratedAgainstOracle.test_ev_layout`; `test_frame_layouts: GeneratedAgainstOracle.test_se_layout` | host |
| J3068 9.4.1.2 | shall | On a change of CP level from 12 to 9 (also on the restarts of Section 10) the SE sets every signal it publishes and every signal it subscribes to back to its start value and begins the Ver schedule within TSEstart (0.5 s). | `pair/pair_main.c:sc_first_pages_after_a_restart`; `pair/pair_main.c:sc_se_init_restart_storm`; `pair/pair_main.c:sc_se_starts_ver_in_time`; `pair/pair_main.c:sc_sleep_s2_toggle`; `pair/pair_main.c:sc_sleep_unplugged` | 3 builds |
| J3068 9.4.1.3 | shall | When the CP level changes from 0 (also on the restarts of Section 10) the EV sets every signal it publishes and every signal it subscribes to back to its start value and is ready to respond to headers within TEVstart (1.0 s). | `pair/pair_main.c:sc_ev_reads_level_0`; `pair/pair_main.c:sc_ev_ready_in_time`; `pair/pair_main.c:sc_new_connection_after_failure`; `pair/pair_main.c:sc_old_init_frames`; `pair/pair_main.c:sc_replug`; `pair/pair_main.c:sc_stopped_ev_takes_part_again` | 3 builds |
| J3068 8.3.31.2 | shall | The SE does not write SeStatusOp = Permit_V unless the schedule is Op. | `pair/pair_main.c:sc_status_signals` | 3 builds |
| J3068 8.3.17.2 | shall | The EV does not write EvStatusOp = Permit_V unless SeStatusVer and SeStatusInit are Complete. | `pair/pair_main.c:sc_status_signals` | 3 builds |
| J3068 8.3.30.1 | shall | The SE does not set SeStatusInit to Not Available during normal operation. | `pair/pair_main.c:sc_status_signals` | 3 builds |
| J3068 8.3.31.1 | shall | The SE does not set SeStatusOp to Not Available during normal operation. | `pair/pair_main.c:sc_status_signals` | 3 builds |
| J3068 8.3.32.1 | shall | The SE does not set SeStatusVer to Not Available during normal operation. | `pair/pair_main.c:sc_status_signals` | 3 builds |
| J3068 8.3.16.1 | shall | The EV does not set EvStatusInit to Not Available during normal operation. | `pair/pair_main.c:sc_status_signals` | 3 builds |
| J3068 8.3.17.1 | shall | The EV does not set EvStatusOp to Not Available during normal operation. | `pair/pair_main.c:sc_status_signals` | 3 builds |
| J3068 8.3.18.1 | shall | The EV does not set EvStatusVer to Not Available during normal operation. | `pair/pair_main.c:sc_status_signals` | 3 builds |
| J3068 5.3.1.4 | shall | An SE that offers both LIN and PWM tries LIN first after a plug-in, and may start PWM if LIN communication fails. | `pair/pair_main.c:sc_pwm_and_an_ev_on_lin`; `pair/pair_main.c:sc_pwm_fallback`; `pair/pair_main.c:sc_pwm_not_after_a_dip`; `pair/pair_main.c:sc_pwm_session` | variant only |
| J3068 5.3.2.2 | shall | No PWM-CP at a nominal supply above 480Y/277 V; LIN-CP is used there. | `pair/pair_main.c:sc_pwm_fallback` | variant only |
| J3068 6.2.3.1 | shall | In PWM-CP the SE signals no more current than the rating of the lowest rated conductor, the neutral included. | `pair/pair_main.c:sc_pwm_session` | variant only |
| J3068 9.5.2.5 | shall | An SE that reads EvSelectedVersion = 0 goes on with the sequence to start PWM-CP (9.5.4). | `pair/pair_main.c:sc_ev_chooses_pwm` | variant only |
| J3068 9.5.4.1 | shall | After the EV has chosen version 0 the SE sends SeSelectedVersion = 0 for at least one cycle of schedule Ver. | `pair/pair_main.c:sc_ev_chooses_pwm` | variant only |
| J3068 9.5.4.2 | shall | Then the SE stops schedule Ver and, when it is willing and able to supply, starts PWM at 10 to 96 %. | `pair/pair_main.c:sc_ev_chooses_pwm`; `pair/pair_main.c:sc_pwm_random`; `pair/pair_main.c:sc_pwm_stop` | variant only |
| J3068 B.1.4.1.1 | shall | The SE measures the current coding all the time and keeps the current it offers on the pilot, by PWM or LIN, within the ratings of Table B1 during the control sequence. | `pair/pair_main.c:sc_pwm_session` | variant only |
| J3068/1 4.2.2.1 | shall | No PWM-CP at an EV that lists protocol version 3 and not version 0. | `pair/pair_main.c:sc_pwm_and_an_ev_on_lin`; `pair/pair_main.c:sc_unconfigured_ev_pwm` | variant only |
| J3068 9.5.2.2 | shall | An SE that also offers PWM and gets no LIN response switches to PWM between Tpwm_min (1.3 s) and Tpwm_max (1.5 s) after its first header. | `pair/pair_main.c:sc_pwm_and_an_ev_on_lin`; `pair/pair_main.c:sc_pwm_fallback` | variant only |
| J3068 9.5.2.4 | shall | Once SeStatusVer is Complete it stays Complete for the rest of the control sequence. | `pair/pair_main.c:sc_choice_at_tver`; `pair/pair_main.c:sc_status_signals` | 3 builds |
| J3068 9.5.3.3 | shall | Once EvStatusVer is Complete it stays Complete for the rest of the control sequence. | `pair/pair_main.c:sc_status_signals` | 3 builds |
| J3068 9.6.2.6 | shall | Once SeStatusInit is Complete it stays Complete for the rest of the control sequence. | `pair/pair_main.c:sc_status_signals` | 3 builds |
| J3068 9.6.3.2 | shall | Once EvStatusInit is Complete it stays Complete for the rest of the control sequence. | `pair/pair_main.c:sc_status_signals` | 3 builds |
| J3068 9.5.1.3 | shall | The Ver schedule carries the frames the standard's Table 13 lists for it. | `pair/pair_main.c:sc_schedule_frames` | 3 builds |
| J3068 9.6.1.3 | shall | The Init schedule carries the frames Table 13 lists for it. | `pair/pair_main.c:sc_schedule_frames` | 3 builds |
| J3068 9.7.1.3 | shall | The Op schedule carries the frames Table 13 lists for it. | `pair/pair_main.c:sc_op_frames_by_version`; `pair/pair_main.c:sc_schedule_frames` | 3 builds |
| J3068 10.7.1.1 | shall | With S2 closed and no LIN header for more than TnoLIN (2 s, also the least the EV waits, Table 14) the EV commands interruption of the AC supply within TEVopen (3 s) of the last header. | `pair/pair_main.c:sc_ev_no_headers_s2_closed`; `pair/pair_main.c:sc_sleep_unasked` | 3 builds |
| J3068 10.7.1.2 | shall | With S2 open, no sleep agreed and no header for more than TnoLIN, the EV restarts (9.4.1.3) and is ready when the SE resumes headers. | `pair/pair_main.c:sc_ev_no_headers_s2_open`; `pair/pair_main.c:sc_headers_stop_s2_open`; `pair/pair_main.c:sc_sleep_command_lost`; `pair/pair_main.c:sc_stopped_ev_takes_part_again` | 3 builds |
| J3068 10.7.2.1 | shall | With the contactor closed and no LIN response for more than TnoLIN (2 s, also the least the SE waits, Table 14) the SE interrupts the AC supply within TSEopen (3 s) of the last response. | `pair/pair_main.c:sc_se_no_responses_contactor_closed` | 3 builds |
| J3068 10.7.2.2 | shall | With the contactor open and no response for more than TnoLIN the SE restarts (9.4.1.2) and is ready to continue when the EV resumes responding. Here it does so when the pilot is back, not while CP is at level 0 (project decision, 2026-12-24). | `pair/pair_main.c:sc_dead_bus_at_level_0`; `pair/pair_main.c:sc_old_responses_after_a_restart`; `pair/pair_main.c:sc_se_no_responses_contactor_open` | 3 builds |
| J3068 10.8.4.1 | shall | The SE that detects CP level 12 with the contactor closed opens it within TSE_12 (100 ms) and writes SeStatusOp = Deny_V. | `pair/pair_main.c:sc_cp_level_12_while_charging`; `pair/pair_main.c:sc_cp_level_held` | 3 builds |
| J3068 8.5.1.2 | shall | Every schedule has a repetition period that is not a whole number of periods of the mains. | `pair/pair_main.c:sc_schedule_repetition` | 3 builds |
| J3068 8.5.1.3 | shall | In the Op schedule SeStatus and EvStatus are sent at least nine times per second. | `pair/pair_main.c:sc_schedule_repetition` | 3 builds |
| J3068/2 6.3.1.1 | shall | EvModeCtrl, SeModeCtrl and SeTargets1 are sent at least four times per second. | `pair/pair_main.c:sc_schedule_repetition` | 3 builds |
| J3068/1 6.2.2 | fact | The EV's identification strings lie in the pages and bytes of Table 4 (ASCII7, terminated with 00 when shorter than the field). | `pair/pair_main.c:sc_id_content` | 3 builds |
| J3068/1 6.2.5 | fact | The SE's identification strings lie in the pages and bytes of Table 7 (ASCII7, terminated with 00 when shorter than the field). | `pair/pair_main.c:sc_id_content` | 3 builds |
| J3068/1 6.2.3 | fact | The EV's data fields lie in the pages, bytes and bits of Table 5 (the table's byte F for the three status fields of page 109 is read as G: F is taken by the 16-bit field before them). | `pair/pair_main.c:sc_data_pages_on_wire` | 3 builds |
| J3068/1 6.2.6 | fact | The SE's data fields lie in the pages, bytes and bits of Table 8. | `pair/pair_main.c:sc_data_pages_on_wire` | 3 builds |
| J3068/1 7.2.2.4 | shall | A device's control page gives its ID status, the number of ID pages it will send, the first page and the last page. | `pair/pair_main.c:sc_id_protocol` | 3 builds |
| J3068/1 7.2.2.5 | shall | The data of the ID pages does not change once the ID status is ID_INCOMPLETE. | `pair/pair_main.c:sc_id_protocol` | 3 builds |
| J3068/1 7.2.2.6 | shall | ID pages are sent in order of page number within a cycle. | `pair/pair_main.c:sc_id_protocol` | 3 builds |
| J3068/1 7.2.3.2 | shall | A device that has set ID_COMPLETE goes on to DATA once the other shows ID_COMPLETE or DATA; read as allowing the move in the same pass, so ID_COMPLETE need not be on the wire, and every receiver accepts DATA in its place (project decision, 2026-12-02). Never before the other shows ID_COMPLETE or DATA. | `pair/pair_main.c:sc_id_protocol` | 3 builds |
| J3068/1 7.2.4.2 | shall | In the data stage a page that has been sent is sent in every later cycle. | `pair/pair_main.c:sc_id_protocol` | 3 builds |
| J3068/1 6.2.1 | fact | The EV's control page carries EvCrcStatus in byte E; its CRC page (251) carries EvCrc32 in bytes A to D, byte A the least significant. | `pair/pair_main.c:sc_crc_pages`; `test_paged_crc: PagedCrc.test_the_standards_example` | 3 builds, host |
| J3068/1 6.2.4 | fact | The SE's control page carries SeCrcStatus in byte E; its CRC page (251) carries SeCrc32 in bytes A to D, byte A the least significant. | `pair/pair_main.c:sc_crc_pages` | 3 builds |
| J3068/1 7.2.2.7 | shall | A device that sends a CRC sends the CRC page (251) after the cycle's ID pages. | `pair/pair_main.c:sc_crc_pages` | 3 builds |
| J3068/1 7.3.1.1 | shall | The EV's CRC covers the page number and every data byte of the cycle's pages, in the order sent, without the control page. | `pair/pair_main.c:sc_crc_pages`; `test_paged_crc: PagedCrc.test_against_zlib`; `test_paged_crc: PagedCrc.test_the_standards_example` | 3 builds, host |
| J3068/1 7.3.1.2 | shall | The EV's CRC page is not sent unless it holds a valid CRC. | `pair/pair_main.c:sc_crc_pages` | 3 builds |
| J3068/1 7.3.1.3 | shall | EvCrcStatus tells the SE whether the EV sends a CRC, whether it checks the SE's, and what the last check gave (values of 6.1.10). | `pair/pair_main.c:sc_crc_data_stage`; `pair/pair_main.c:sc_crc_faults`; `pair/pair_main.c:sc_crc_pages` | 3 builds |
| J3068/1 7.4.1.1 | shall | The SE's CRC covers the page number and every data byte of the cycle's pages, in the order sent, without the control page. | `pair/pair_main.c:sc_crc_pages`; `test_paged_crc: PagedCrc.test_against_zlib` | 3 builds, host |
| J3068/1 7.4.1.2 | shall | The SE's CRC page is not sent unless it holds a valid CRC. | `pair/pair_main.c:sc_crc_pages` | 3 builds |
| J3068/1 7.4.1.3 | shall | SeCrcStatus tells the EV whether the SE sends a CRC, whether it checks the EV's, and what the last check gave (values of 6.1.63). | `pair/pair_main.c:sc_crc_data_stage`; `pair/pair_main.c:sc_crc_faults`; `pair/pair_main.c:sc_crc_pages` | 3 builds |
| J3068/2 8.1.1.1 | shall | The multiplexed exchange of the J3072 pages follows every requirement of J3068/1's exchange (certification for identification, SunSpec for data). | `pair/pair_main.c:sc_crc_faults`; `pair/pair_main.c:sc_j3072_protocol` | 3 builds |
| J3068/2 8.4.1.1 | shall | EvJ3072 pages are not sent outside the stage they are defined for. | `pair/pair_main.c:sc_j3072_protocol` | 3 builds |
| J3068/2 8.4.2.1 | shall | SeJ3072 pages are not sent outside the stage they are defined for. | `pair/pair_main.c:sc_j3072_protocol` | 3 builds |
| J3068/2 8.2.2.1 | shall | The EvJ3072 CRC covers the page number and every data byte of the certification cycle's pages, in the order sent, without the control page. | `pair/pair_main.c:sc_crc_pages` | 3 builds |
| J3068/2 8.2.2.2 | shall | The EvJ3072 CRC page is not sent unless it holds a valid CRC. | `pair/pair_main.c:sc_crc_pages` | 3 builds |
| J3068/2 8.2.2.3 | shall | EvJ3072CrcStatus tells the SE whether the EV sends a CRC, whether it checks the SE's, and what the last check gave (values of 7.3.9). | `pair/pair_main.c:sc_crc_faults`; `pair/pair_main.c:sc_crc_pages` | 3 builds |
| J3068/2 8.3.2.1 | shall | The SeJ3072 CRC covers the page number and every data byte of the certification cycle's pages, in the order sent, without the control page. | `pair/pair_main.c:sc_crc_pages` | 3 builds |
| J3068/2 8.3.2.2 | shall | The SeJ3072 CRC page is not sent unless it holds a valid CRC. | `pair/pair_main.c:sc_crc_pages` | 3 builds |
| J3068/2 8.3.2.3 | shall | SeJ3072CrcStatus tells the EV whether the SE sends a CRC, whether it checks the EV's, and what the last check gave (values of 7.3.38). | `pair/pair_main.c:sc_crc_faults`; `pair/pair_main.c:sc_crc_pages` | 3 builds |
| J3068 10.5.1.1 | shall | When the SE's control power fails during charging and the EV sees CP level 0 with the proximity circuit connected, the EV prepares to restart; when CP is not 0 again it wakes and proceeds as in 9.4. | `pair/pair_main.c:sc_dead_bus_at_level_0`; `pair/pair_main.c:sc_se_power_outage`; `pair/pair_main.c:sc_sleep_power_loss`; `pair/pair_main.c:sc_v1_se_session` | 3 builds |
| J3068 9.6.2.3 | shall | The SE's Complete follows the EV's: only when it has received all of the EV's Init frames and sees EvStatusInit = Complete does the SE run its compatibility check (at least one voltage, L1-N or line to line, valid on both sides, nominal voltages against the EV's range, its maximum currents against EvMinCurrentX, frequencies; an SE with a socket-outlet also the plug's coding), and it writes SeStatusInit = Complete once the check passes. | `pair/pair_main.c:sc_init_handshake`; `pair/pair_main.c:sc_init_outcome`; `test_pair_bench: PairBenchInitMatrix.test_init_matrix` | 3 builds |
| J3068 9.6.3.1 | shall | The EV writes EvStatusInit = Complete only after it has verified that the EV and the SE are compatible. | `pair/pair_main.c:sc_init_handshake`; `pair/pair_main.c:sc_init_outcome`; `test_pair_bench: PairBenchInitMatrix.test_init_matrix` | 3 builds |
| J3068 8.3.19.1 | shall | At least one EvSupportedVersionX entry holds a valid non-zero version. | `pair/pair_main.c:sc_signal_values` | 3 builds |
| J3068 8.3.33.1 | shall | At least one SeSupportedVersionX entry holds a valid non-zero version. | `pair/pair_main.c:sc_signal_values` | 3 builds |
| J3068 9.5.1.4 | shall | The SE and the EV support Protocol Version 2, except application-specific installations built for a closed set of vehicles not meant for public use, and where the standard says otherwise. | `pair/pair_main.c:sc_signal_values` | 3 builds |
| J3068 8.3.1.1 | shall | The EV writes EvAwake = 1 when it wants to stay awake. | `pair/pair_main.c:sc_signal_values`; `pair/pair_main.c:sc_sleep_wish_crosses` | 3 builds |
| J3068 9.5.2.3 | shall | When the SE reads EvStatusVer = Complete and a valid EvSelectedVersion that is in its list, it sets SeSelectedVersion to it and writes SeStatusVer = Complete. | `pair/pair_main.c:sc_choice_without_complete`; `pair/pair_main.c:sc_signal_values` | 3 builds |
| J3068 9.5.3.2 | shall | The EV reads the SE's supported versions in all pages, selects one, and writes EvSelectedVersion and EvStatusVer = Complete. | `pair/pair_main.c:sc_signal_values`; `pair/pair_main.c:sc_v1_se_session` | 3 builds |
| J3068/1 5.3 | shall | With Protocol Version 3 the SE's Op schedule is the base Op schedule plus the frames J3068/1 adds (EvID, SeID). | `pair/pair_main.c:sc_op_frames_by_version` | 3 builds |
| J3068/2 6.3 | fact | With Protocol Version 252 the SE uses Op252, which adds the J3068/2 frames to the J3068/1 Op schedule. | `pair/pair_main.c:sc_op_frames_by_version` | 3 builds |
| J3068 8.3.3.1 | shall | The EV provides a valid EvFrequencies value for the frequencies it is rated for. | `pair/pair_main.c:sc_init_values_are_valid` | 3 builds |
| J3068 8.3.23.2 | shall | An SE that can supply more than one frequency keeps SeFrequency Not Available until it has read EvFrequencies (8.3.23.1); from then on, and from the start for a single-frequency SE, it gives a valid SeFrequency for its supply. | `pair/pair_main.c:sc_init_values_are_valid` | 3 builds |
| J3068 8.3.2 | fact | EvConnectionType takes the values of its table (0 to 6, FE, FF). | `pair/pair_main.c:sc_init_values_are_valid` | 3 builds |
| J3068 8.3.22 | fact | SeConnectionType takes the values of its table (0 to 6, FE, FF). | `pair/pair_main.c:sc_init_values_are_valid` | 3 builds |
| J3068 10.1.1.1 | shall | With S2 open, an EV that wants LIN sleep writes EvAwake = 0. | `pair/pair_main.c:sc_pwm_sleep`; `pair/pair_main.c:sc_sleep_battery_full`; `pair/pair_main.c:sc_sleep_ev_wakes` | 3 builds |
| J3068 10.1.1.2 | shall | An SE that supports sleep and reads EvAwake = 0 ends its schedule, sends the go-to-sleep command, sets every signal it publishes and every signal it subscribes to back to its start value and sleeps. | `pair/pair_main.c:sc_sleep_after_failure`; `pair/pair_main.c:sc_sleep_asked_while_supplying`; `pair/pair_main.c:sc_sleep_ev_wakes`; `pair/pair_main.c:sc_sleep_stuck_request` | 3 builds |
| J3068 10.1.1.3 | shall | A go-to-sleep command puts the EV to sleep, with every signal it publishes and every signal it subscribes to back at its start value. | `pair/pair_main.c:sc_sleep_command_lost`; `pair/pair_main.c:sc_sleep_ev_wakes`; `pair/pair_main.c:sc_sleep_random`; `pair/pair_main.c:sc_sleep_unasked` | 3 builds |
| J3068 10.1.2.1 | shall | An EV that wants to end the sleep sends LIN wake-up signals (ISO 17987-2). | `pair/pair_main.c:sc_sleep_ev_wakes`; `pair/pair_main.c:sc_sleep_reset_ev` | 3 builds |
| J3068 10.1.2.2 | shall | A LIN wake-up signal wakes the SE; it starts the Ver schedule and goes on with the version selection. | `pair/pair_main.c:sc_sleep_early_signal`; `pair/pair_main.c:sc_sleep_ev_wakes`; `pair/pair_main.c:sc_sleep_random` | 3 builds |
| J3068 10.1.3.1 | shall | An SE that wants to end the sleep starts the Ver schedule and goes on with the version selection. | `pair/pair_main.c:sc_sleep_se_own_reason`; `pair/pair_main.c:sc_sleep_se_wakes`; `pair/pair_main.c:sc_sleep_supply_returns` | 3 builds |
| J3068 10.1.3.2 | shall | LIN headers wake the EV, and it goes on with the version selection. | `pair/pair_main.c:sc_sleep_never_let`; `pair/pair_main.c:sc_sleep_random`; `pair/pair_main.c:sc_sleep_se_wakes`; `pair/pair_main.c:sc_sleep_vehicle_silent`; `pair/pair_main.c:sc_sleep_without_consent` | 3 builds |
| J3068 10.2.1.3 | shall | An SE that reads EvSelectedVersion = Not Available while SeStatusVer is Complete stops its schedule, sets every signal it publishes and every signal it subscribes to back to its start value and starts the Ver schedule. | `pair/pair_main.c:sc_se_restarts_on_ev_not_available` | 3 builds |
| J3068 10.2.2.3 | shall | An EV that reads SeSelectedVersion = Not Available while EvStatusVer is Complete stops drawing current, sets every signal it publishes and every signal it subscribes to back to its start value and waits for the SE to start Ver. | `pair/pair_main.c:sc_ev_restarts_on_se_not_available`; `pair/pair_main.c:sc_old_timer_ends_with_the_sequence`; `pair/pair_main.c:sc_se_restart_ends_the_hold`; `pair/pair_main.c:sc_stopped_ev_takes_part_again` | 3 builds |
| J3068 10.3.1.1 | shall | An EV whose Protocol Version selection has not succeeded within Tver (5 s) writes EvStatusVer = Error. | `pair/pair_main.c:sc_ev_waits_for_tver`; `pair/pair_main.c:sc_v1_ev_interrupted`; `pair/pair_main.c:sc_ver_outcome` | 3 builds |
| J3068 10.3.2.1 | shall | An SE whose Protocol Version selection has not succeeded within Tver (5 s) writes SeStatusVer = Error. | `pair/pair_main.c:sc_choice_at_tver`; `pair/pair_main.c:sc_choice_without_complete`; `pair/pair_main.c:sc_late_choice_keeps_the_error`; `pair/pair_main.c:sc_old_responses_after_a_restart`; `pair/pair_main.c:sc_se_silent_ev_from_plug_in`; `pair/pair_main.c:sc_ver_outcome` | 3 builds |
| J3068 10.4.1.1 | shall | An EV whose Initialization has not succeeded within Tinit (5 s) writes EvStatusInit = Error. | `pair/pair_main.c:sc_ev_init_failure_retries`; `pair/pair_main.c:sc_init_fails_at_the_se`; `pair/pair_main.c:sc_init_outcome`; `pair/pair_main.c:sc_v1_ev_interrupted` | 3 builds |
| J3068 10.4.2.1 | shall | An SE whose Initialization has not succeeded within Tinit (5 s) writes SeStatusInit = Error. | `pair/pair_main.c:sc_ev_init_failure_retries`; `pair/pair_main.c:sc_init_fails_at_the_se`; `pair/pair_main.c:sc_init_outcome`; `pair/pair_main.c:sc_se_init_restart_storm`; `pair/pair_main.c:sc_unconfigured_ev`; `pair/pair_main.c:sc_unconfigured_ev_pwm` | 3 builds |
| J3068 9.7.2.4 | shall | When both statuses are Permit_V (and the SE's Ver and Init are Complete) the EV closes S2 within TEVclose (3 s). | `pair/pair_main.c:sc_closing_times`; `pair/pair_main.c:sc_ev_stops_and_resumes` | 3 builds |
| J3068 9.7.2.5 | shall | When both statuses are Permit_V and the SE detects CP level 6 in the Op schedule it closes the contactor within TSEclose (3 s). | `pair/pair_main.c:sc_closing_times`; `pair/pair_main.c:sc_ev_stops_and_resumes` | 3 builds |
| J3068 9.7.2.6 | shall | While EvStatusOp = Permit_V and every other condition for a closed contactor still holds, a CP level 9 (or 3) that lasts no longer than Tglitch (at most 1 s) does not make the SE open the contactor. | `pair/pair_main.c:sc_cp_0_for_a_second`; `pair/pair_main.c:sc_cp_glitch_is_ignored`; `pair/pair_main.c:sc_cp_level_glitch`; `pair/pair_main.c:sc_cp_level_held`; `pair/pair_main.c:sc_pwm_diode_lost`; `pair/pair_main.c:sc_state_passes_in_one_tick` | 3 builds |
| J3068 9.7.4.2 | shall | When the SE reads EvStatusOp = Deny_V or detects CP level 9 it opens the contactor within TSEopen (3 s). | `pair/pair_main.c:sc_cp_level_9_stays`; `pair/pair_main.c:sc_cp_level_held`; `pair/pair_main.c:sc_ev_stops_and_resumes`; `pair/pair_main.c:sc_session_end_by_user`; `pair/pair_main.c:sc_v1_ev_session`; `pair/pair_main.c:sc_v1_random` | 3 builds |
| J3068 9.7.4.3 | shall | An EV that is ready again writes EvStatusOp = Permit_V; with the SE's Permit_V the sequence of 9.7.2.4 follows. | `pair/pair_main.c:sc_ev_stops_and_resumes` | 3 builds |
| J3068 9.7.5 | fact | The SE interrupts the AC supply by writing SeStatusOp = Deny_V and opening the contactor. | `pair/pair_main.c:sc_se_fault_stop`; `pair/pair_main.c:sc_se_stops` | 3 builds |
| J3068 9.7.5.2 | shall | On reading SeStatusOp = Deny_V the EV brings its current to zero as far as it is able, and opens S2 within TEVopen (3 s) unless S2 is already open. | `pair/pair_main.c:sc_ev_follows_deny_v` | variant only |
| J3068 9.7.5.3 | shall | The SE opens the contactor within TSEopen (3 s) of the EV opening S2; it may open it Trampdown after SeAvailableCurrentX = 0 if the EV has not responded. | `pair/pair_main.c:sc_ev_follows_deny_v`; `pair/pair_main.c:sc_v1_ev_session` | variant only |
| J3068 9.7.5.4 | shall | An SE that is ready to supply again writes SeStatusOp = Permit_V; with the EV's Permit_V and CP level 6 the sequence of 9.7.2.5 follows. | `pair/pair_main.c:sc_se_limits_below_ev_minimum`; `pair/pair_main.c:sc_se_resumes_during_ramp_down` | 3 builds |
| J3068 8.3.12.2 | shall | An EV that neither measures nor estimates its load current gives EvPresentCurrentX as Not Available. | `pair/pair_main.c:sc_current_signals` | 3 builds |
| J3068 8.3.13.1 | shall | An EV without the requested-current function gives EvRequestedCurrentX as Not Available for every conductor that can draw current. | `pair/pair_main.c:sc_current_signals` | 3 builds |
| J3068 8.3.21.1 | shall | The SE gives a valid SeAvailableCurrentX for every contact that is connected. | `pair/pair_main.c:sc_current_signals`; `pair/pair_main.c:sc_offer_limits` | 3 builds |
| J3068 8.4.1.3 | shall | Every node answers the frames assigned to it as publisher, with at least the start values of their signals. | `pair/pair_main.c:sc_publishers` | 3 builds |
| J3068 8.5.1.1 | shall | The SE runs the schedules the standard's Table 13 defines. | `pair/pair_main.c:sc_schedule_frames` | 3 builds |
| J3068 9.5.1.1 | shall | While SeStatusVer is Incomplete or Error, both nodes carry out the Protocol Version selection. | `pair/pair_main.c:sc_schedule_frames` | 3 builds |
| J3068 9.5.1.2 | shall | During the Protocol Version selection the SE runs schedule Ver. | `pair/pair_main.c:sc_schedule_frames` | 3 builds |
| J3068 9.6.1.1 | shall | While SeStatusVer is Complete and SeStatusInit is Incomplete or Error, both nodes carry out the Initialization. | `pair/pair_main.c:sc_schedule_frames` | 3 builds |
| J3068 9.6.1.2 | shall | During the Initialization the SE runs schedule Init. | `pair/pair_main.c:sc_schedule_frames` | 3 builds |
| J3068 9.6.2.5 | shall | Once SeStatusInit is Complete, the SE does not lower SeAvailableCurrentX below EvMinCurrentX in Op while power is available (0, the ramp-down of 9.7.5.1, aside). | `pair/pair_main.c:sc_offer_limits`; `pair/pair_main.c:sc_se_keeps_ev_minimum`; `pair/pair_main.c:sc_se_limits_below_ev_minimum`; `pair/pair_main.c:sc_setting_of_zero`; `pair/pair_main.c:sc_setting_per_contact` | 3 builds |
| J3068 9.7.1.1 | shall | While SeStatusVer and SeStatusInit are Complete, both nodes carry out the Operation. | `pair/pair_main.c:sc_schedule_frames` | 3 builds |
| J3068 9.7.1.2 | shall | During the Operation the SE runs schedule Op. | `pair/pair_main.c:sc_schedule_frames` | 3 builds |
| J3068 9.7.2.2 | shall | An EV that wants AC voltage writes EvStatusOp = Permit_V. | `pair/pair_main.c:sc_status_signals` | 3 builds |
| J3068 9.7.2.3 | shall | An SE that is willing to supply AC voltage writes SeStatusOp = Permit_V. | `pair/pair_main.c:sc_status_signals` | 3 builds |
| J3068 9.7.3.1 | shall | While the contactor is closed the SE writes SeAvailableCurrentX, the largest load current the EV may draw (constant or varying). | `pair/pair_main.c:sc_current_signals`; `pair/pair_main.c:sc_offer_limits`; `pair/pair_main.c:sc_setting_stays` | 3 builds |
| J3068/1 7.2.3.1 | shall | A device sets ID_COMPLETE once it holds the identification it needs from the other (here: one whole cycle of the other's ID pages). | `pair/pair_main.c:sc_crc_faults`; `pair/pair_main.c:sc_id_protocol` | 3 builds |
| J3068 9.7.3.4 | shall | The EV draws no more than the coupler's current coding shows, unless the connection types rule out an EV cable assembly and a dumb adapter (the 32 A and 63 A / 70 A codings: 'or higher if permitted by LIN signals', Table 10). | `pair/pair_main.c:sc_coding_tracks`; `pair/pair_main.c:sc_current_coding`; `pair/pair_main.c:sc_j1772_proximity`; `pair/pair_main.c:sc_plug_codings` | 3 builds |
| J3068 9.7.3.5 | shall | The SE offers no more than its connector's current coding shows, unless it is case C and the connection types rule out a dumb adapter. | `pair/pair_main.c:sc_coding_tracks`; `pair/pair_main.c:sc_current_coding`; `pair/pair_main.c:sc_offer_limits`; `pair/pair_main.c:sc_plug_codings`; `pair/pair_main.c:sc_pwm_duty_cap`; `pair/pair_main.c:sc_se_limits_below_ev_minimum` | 3 builds |
| J3068 10.4.1 | may | An EV whose Initialization fails may request a restart (10.2.1), for a limited number of retries. | `pair/pair_main.c:sc_ev_init_failure_retries`; `pair/pair_main.c:sc_new_connection_after_failure`; `pair/pair_main.c:sc_sleep_after_failure` | variant only |
| J3068 10.2.1.2 | may | With S2 open the EV may request a restart by setting every signal to its start value; the SE answers EvSelectedVersion = Not Available by restarting. | `pair/pair_main.c:sc_ev_init_failure_retries` | variant only |
| J3068 9.5.3.1 | shall | The EV waits for the SE's start values (SeStatusVer and SeStatusInit Incomplete, SeStatusOp Deny_V) before it goes on. Read with 9.5.1.1 (project decision, 2026-12-01): other values are no failure until Tver runs out. | `pair/pair_main.c:sc_ev_waits_for_tver` | variant only |
| J3068 10.1.1.4 | shall | When the user ends the session while the EV is in LIN sleep, the EV does as 9.8.1 says (it unlocks the inlet). | `pair/pair_main.c:sc_sleep_user_unlocks` | variant only |
| J3068 10.5.1.2 | shall | When the SE's control power returns and it detects CP level 9, it restarts the control sequence from 9.4.1.2. | `pair/pair_main.c:sc_dead_bus_at_level_0`; `pair/pair_main.c:sc_sleep_power_loss` | 3 builds |
| J3068 10.5.1.3 | shall | When the user ends the session during an outage of the SE's control power, the EV does as 9.8.1 says (it unlocks the inlet). | `pair/pair_main.c:sc_sleep_user_unlocks` | variant only |
| J3068 10.8.1.1 | shall | An EV whose own tests say that charging is not possible, with S2 open, writes Error in its status signal for the task in progress (EvStatusVer, EvStatusInit or EvStatusOp). | `pair/pair_main.c:sc_internal_fault` | 3 builds |
| J3068 10.8.1.2 | shall | An EV whose own tests say that charging has to stop, with S2 closed, commands the interruption of the supply as in 9.7.4 and then does as 10.8.1.1 says. | `pair/pair_main.c:sc_internal_fault` | 3 builds |
| J3068 10.8.2.1 | shall | An SE whose own hardware tests say that charging is not possible, with the contactor open, writes Error in its status signal for the task in progress (SeStatusVer, SeStatusInit or SeStatusOp). | `pair/pair_main.c:sc_internal_fault`; `pair/pair_main.c:sc_sleep_se_own_reason` | 3 builds |
| J3068 10.8.2.2 | shall | An SE whose own hardware tests say that charging has to stop, with the contactor closed, interrupts the supply as in 9.7.5 and then does as 10.8.2.1 says. | `pair/pair_main.c:sc_internal_fault`; `pair/pair_main.c:sc_rcd_trip` | 3 builds |
| J3068 10.8.3.1 | shall | The SE that detects CP level 0 with the contactor closed interrupts the AC supply (9.7.5) and then restarts (9.4). Here it interrupts after 1 s at level 0 and restarts when the pilot is back, not while CP is at level 0 (project decisions, 2026-12-24). | `pair/pair_main.c:sc_cp_0_for_a_second`; `pair/pair_main.c:sc_cp_level_0_while_charging`; `pair/pair_main.c:sc_cp_level_held`; `pair/pair_main.c:sc_pwm_cp_level_held` | 3 builds |
<!-- END GENERATED requirements -->

"Kind" is how the clause states it: *shall*, *may*, or *fact* (a table or definition the standard states without a *shall*). A test named
`pair/pair_main.c:sc_NAME` is the pair-bench scenario `NAME`. *Evidence* says how the row is shown:

* **3 builds**: by a pair-bench scenario that runs on all three builds (the bus model's driver; the real S12 SCI driver with the S12G96 port's glue;
  the same with the XET256 port's), sanitizers on, in the default configuration. Some rows have a part that only a variant's
  configuration reaches (for example the 70 A of 8.3.21.3); the scenario's sentence in [TESTING.md](TESTING.md#the-scenarios) says so.
* **host**: by a host test outside the pair bench (the frame tables and layouts against the oracle).
* **variant only** / **variant builds**: only by a scenario run on a build of the layer with one change (`VARIANTS` in `tests/test_pair_bench.py`),
  because only that build runs the scenario or reaches the row's check, or by the Initialization matrix's builds; bus model, no sanitizers.
* **macOS only**: only by a watchdog-reset scenario, which needs the RAM-sections build (macOS).
* **vacuous**: the check exists, but no run reaches the condition it guards; the reason is given.
* **FAILS: known deviation**: the row's scenario shows that the code does not meet it ([Known deviations](#known-deviations)).

**What the table does not cover.**

<!-- BEGIN GENERATED coverage (tools/gen_docs.py): do not edit by hand -->
The three standards number their requirements at the fourth level: 204 in J3068, 50 in J3068/1, 79 in J3068/2, 333 in all. J3068/1's own index lists 47: it leaves out 5.1.2.1, 5.1.6.1 and 7.2.3.1, which its body numbers.

The table has rows for 143 of them (J3068 116, J3068/1 14, J3068/2 13), and 39 more rows for tables and clauses without a number. `tools/req_gaps.py` lists, from the standards' text in `std/`, every numbered requirement without a row, by clause number (its output is not published: the standards are not distributed).
<!-- END GENERATED coverage -->

Whole areas have no row: the couplers, wiring and circuits of J3068 clauses 5 to 7; J3068/2 power control, V2X and the SunSpec tunnel (clauses 9
to 11, but for 9.5.2.1: the EV offers no mode); the pilot of PWM charging as SAE J1772 specifies it (a build option; J3068's own clauses on PWM have rows); the second channel; the inlet lock; the cable assembly as a LIN
node (CaProperties).

## Known deviations

Where the application does something the standard does not allow, and the bench shows it, the failing check is listed here with the reason. The
test suite requires each listed check to keep failing (so a fix must remove it from the list) and every other check to pass.

<!-- BEGIN GENERATED deviations (tools/gen_docs.py): do not edit by hand -->
| Scenario | The check that fails | Why |
|---|---|---|
| `ev_ramp_down` | the supply was interrupted | Asked to stop charging, the EV writes EvStatusOp = Deny_V at once (and hands its application a limit of 0); the SE, reading Deny_V, opens the contactor 74 ms later, while the bench's charger (20 A/s) still draws nearly 30 A. 9.7.4.1 has the EV bring the load to 1 A or less before it interrupts: that needs a load-current reading the HAL does not have, or a fixed wait the standard does not give (still open). |
<!-- END GENERATED deviations -->

## Known non-conformances

Where the code does something the standard does not allow, or leaves out something it requires, and the bench does not show it (no scenario
reaches the case), it is listed here, as the code is today. Each is a known item of work, not a reading.

<!-- BEGIN GENERATED non-conformances (tools/gen_docs.py): do not edit by hand -->
| Clause | What the code does | Why the bench does not show it |
|---|---|---|
| J3068 9.6.2.3 | An SE with a socket-outlet does not compare EvMinCurrentX with the coding of the plug of the cable assembly in it. | The reference SE has a connector on a cable (case C); the check is for socket-outlets only. |
<!-- END GENERATED non-conformances -->

## Readings of the standard

Where a clause can be read more than one way, or appears to contain an error, this implementation follows the reading below. Each one is a
project decision, dated. Where a reading has been proposed to SAE as an erratum, its row says "proposed as an erratum", and cites the erratum
by its public number once it has one. A test laboratory or another implementer may read a clause differently; the scenario named shows the
behaviour.

| Clause | The question | This implementation | Shown by |
|---|---|---|---|
| J3068/1 6.1.45, 7.2.2.4, 7.2.3.1; J3068/2 7.3.12 | Does the page count on the control page include the control page itself? | No. Senders announce only the pages after the control page (EV 22, 12, 11; SE 38, 2, 9). Receivers complete only on exactly that many; there is no dual acceptance (project decision, 2026-11-29) | `id_protocol`, `j3072_protocol`, `data_values` |
| J3068/1 7.2.2.7, 7.2.3.1, 6.1.36, 6.1.45 | Are the CRC page's number and presence part of the page count and of the last page on the control page? | No. Both speak of the ID (or data) pages and end at 250, and the CRC page is 251 and comes after them. A cycle announces the same count with and without a CRC (project decision, 2026-12-24) | `id_protocol`, `crc_pages` |
| J3068/1 7.3.1.1, 7.4.1.1, 6.1.10; J3068/2 8.2.2.1, 8.3.2.1 | The CRC covers the pages "transmitted in the stage": of the whole stage so far, or of one cycle? | Of one cycle: 6.1.10 compares the data and the CRC of the last cycle, and the example has one cycle's pages (project decision, 2026-12-24) | `crc_pages` |
| J3068/1 7.2.3.1, 7.2.4.1, 6.1.10 | What does a receiver do when the CRC does not match? The clause only says that such a cycle does not complete the identification | It reports the mismatch in its CrcStatus, takes nothing from the cycle and waits for the next one, without a limit. In the data stage the application keeps the values of the last cycle that matched. Charging does not depend on it (project decision, 2026-12-24) | `crc_faults`, `crc_data_stage` |
| J3068/1 7.2.3.1, 6.1.10, 6.1.63 | What if the other device sends no CRC? | Its control page says so (high nibble other than 1). A cycle then completes with its last page, as without this function, and this device's CrcStatus says that it checks none (low nibble 0). A page 251 that is not announced is ignored (project decision, 2026-12-24) | `crc_faults`, `crc_pages` |
| J3068/1 3.13, 7.2.3.1, 6.1.10 | What if a CRC page is announced and does not arrive? | The cycle is not complete, so nothing is taken from it, and CrcStatus keeps what the last complete cycle gave (F before the first) (project decision, 2026-12-24) | `crc_faults` |
| J3068/2 7.3.8, 7.3.37, Tables 7 and 10 | In which order do the four bytes of the certification stage's CRC travel? | Byte A is the least significant, as J3068/1 6.2 has it for EvCrc32 and SeCrc32 (project decision, 2026-12-24) | `crc_pages` |
| J3068/2 6.1.5, 6.1.12; 8.2.2, 8.3.2 | The page signals' tables reserve the numbers from 8 (EV) and 5 (SE) to 253, to be ignored, but the certification pages go further and the CRC page is 251 | The certification clauses and Tables 7 to 11 apply (project decision, 2026-12-24) | `crc_pages`, `j3072_pages_on_wire` |
| J3068/1 7.2.3.2; J3068/2 8.1.1.1 | Must ID_COMPLETE appear on the wire before a device moves to DATA? | No. A device that has set ID_COMPLETE moves to DATA as soon as the other side shows ID_COMPLETE or DATA, even in the same pass, and every receiver accepts DATA in place of ID_COMPLETE. A device never moves before the other side shows one of the two (project decision, 2026-12-02) | `id_protocol`, `j3072_protocol` |
| J3068 9.5.2.1 | Must the SE wait for EvStatusVer = Incomplete before it completes the selection? | No. The literal wait is read as an error in the text. The SE accepts EvStatusVer = Complete together with a valid EvSelectedVersion (project decision, 2026-11-25) | `signal_values`, `watchdog_reset_se` |
| J3068 10.2.2.3 | When does the EV's restart on SeSelectedVersion = Not Available apply? | Only during Initialization and Operation: the clause sits in 10.2, intentional restarts during those phases. During version selection, a restart by the SE looks to the EV like a new plug-in (project decision, 2026-11-25) | `ev_restarts_on_se_not_available` |
| J3068 9.5.2.1, 10.3.2.1 | Is an EV status other than the start values an immediate failure for the SE? | No. The SE waits; only Tver running out writes SeStatusVer = Error. An EV that shows EvStatusVer = Complete with a valid choice is still accepted (the reading of 2026-11-25 above) (project decision, 2026-12-20) | `ver_outcome` |
| J3068 10.7.2.2, 10.3.2.1, 9.5.2.1 | Does the SE's restart on no LIN responses apply before the EV has ever answered? | No. It applies once the SE has read valid values from the EV in the control sequence; until then the sequence has not started. Then the EV's first response arms TnoLIN, and every later response in Ver, Init and Op rearms it. An EV that never answers gets SeStatusVer = Error when Tver runs out, with no restart before it (project decision, 2026-12-20) | `se_silent_ev_from_plug_in`, `se_no_responses_contactor_open` |
| J3068 10.3.2.1, 9.4.1.2 | How long does the SE keep SeStatusVer = Error before it acts, and what then? | 10.3.2.1 lets communication "continue for a limited time" after a failed selection. The SE holds its Error on the wire for 2 s (T_VER_HOLD), then restarts the control sequence (9.4.1.2) with Version_Restart. This covers an Error from Tver and one from an invalid choice. Without a limit, an EV that answers only after the SE's Error, and has meanwhile restarted on its own Tver, would wait on the SE's Error while the SE waits on the EV (project decision, 2026-12-21) | `se_silent_ev_from_plug_in` |
| J3068 9.5.3.1, 9.5.1.1 | Is an SE status other than the start values an immediate failure for the EV? | No. The EV waits; only Tver running out writes EvStatusVer = Error (project decision, 2026-12-01) | `ev_waits_for_tver` |
| J3068 10.1.1.2 | The clause has the SE send go-to-sleep "commands": how many? | One (project decision, 2026-12-24). A lost command is covered: an EV that has asked takes more than TnoLIN without a header as agreed, so 10.7.1.2, which speaks of "no sleep agreed", does not restart it (project decision, 2026-12-24) | `sleep_ev_wakes`, `sleep_command_lost` |
| J3068 10.1.1.2 | An EV shows EvAwake = 0 from its first answer in a control sequence. Does it ask for sleep? | Not at once: it may have kept the value from its last sleep. The SE negotiates first, and lets the EV sleep once nothing has come of the session for 3 s (a failed negotiation, or in Op one side does not want). After an EvAwake = 1 in the same control sequence the SE obeys at once (project decision, 2026-12-24) | `sleep_stuck_request` |
| J3068 10.1.1.2, 10.1.3.1 | May the SE start LIN sleep by itself, and wake the EV by itself? | Yes: 2 s after the Error of an internal fault, or after 60 s with nothing to offer. It wakes the EV when it can supply again, and once 60 s after a request that came before Initialization had completed (project decision, 2026-12-24) | `sleep_se_own_reason`, `sleep_after_failure`, `sleep_se_wakes` |
| J3068 10.1.3.2 | Does every header wake a sleeping EV? | Every one, except after the EV has gone to sleep without the station's consent (it had asked for 10 s and headers still came). Then headers that simply go on do not wake it, only headers after more than TnoLIN of silence (project decision, 2026-12-24) | `sleep_without_consent`, `sleep_never_let` |
| J3068 10.3, 10.4 | From when do Tver and Tinit run? | Each runs from the first header of its own schedule (project decision, 2026-12-06) | `ver_outcome`, `init_outcome` |
| J3068 9.5.2.3, 9.5.3.2 | When does the SE return the EV's choice in SeSelectedVersion? 9.5.2.3 has it do so when it reads EvStatusVer = Complete, and 9.5.3.2 has the EV write the choice and Complete together | As soon as it reads a choice that it supports, also while EvStatusVer is still Incomplete. Its own SeStatusVer = Complete, and schedule Init, come only once it reads EvStatusVer = Complete. If the EV changes its choice before that, the SE follows. The reason: an EV may wait to see its choice returned before it writes Complete, as version 1's EV does, and each side would wait for the other until Tver. An EV that writes both together, as version 2's does, sees no difference (project decision, 2026-12-24) | `v1_ev_session`, `choice_without_complete` |
| J3068 10.8.3.1, 9.7.2.6 | How fast does the SE react to CP level 0? 10.8.3.1 names no time, and Tglitch in 9.7.2.6 is written for CP levels 9 and 3 | It rides through 0 V for 1 s (`T_GLITCH`), like every voltage but CP level 12, which keeps its 100 ms (10.8.4.1). With the contactor closed there is one time for the whole absence from CP level 6, also when the voltage changes meanwhile; then the contactor opens. With the contactor open, in version selection, Initialization or Operation, 0 V for longer than 1 s ends the control sequence, and a shorter dip changes nothing. The EV rides through 1 s as well (9.7.2.7), and before, the time was only the delay of the filter. The cost: in a real short circuit of the pilot the supply stays on for about 1 s, and the pilot cannot show an unplugged connector meanwhile (two project decisions, 2026-12-24) | `cp_0_for_a_second`, `cp_level_glitch`, `cp_level_held` |
| J3068 10.8.3.1, 10.7.2.2 | While CP is at level 0, does the SE restart the control sequence, as 10.8.3.1 asks after it has interrupted the supply and 10.7.2.2 after more than TnoLIN without an answer? | No, it waits for the pilot. A restart, whatever its reason, is put off until CP is back and then comes within TSEstart (0.5 s), with start values and schedule Ver; at CP level 12 the connector is out, and the next plug-in starts it. The contactor never closes again in a control sequence that CP level 0 has interrupted. If the pilot is back within 1 s and nothing asked for a restart meanwhile, the control sequence goes on. An EV that has lost the pilot does not answer, so its silence is no news. This departs from the printed text (two project decisions, 2026-12-24) | `cp_level_0_while_charging`, `cp_level_held`, `dead_bus_at_level_0` |
| J3068 10.4.1.1, 9.6.3.1 | An EV has written EvStatusInit = Complete, and the SE does not complete. Has the EV's Initialization succeeded? | No. The EV's Tinit runs until the SE has completed too; when it runs out the EV writes EvStatusInit = Error in place of its Complete, holds it and restarts, as after any failed Initialization (project decision, 2026-12-23) | `init_fails_at_the_se` |
| J3068 10.4.2, 10.4.2.1 | How long does the SE keep SeStatusInit = Error, and what then? | 10.4.2.1 lets communication "continue for a limited time", and 10.4.2 allows a limited number of restarts. The SE holds its Error on the wire for 2 s (`T_INIT_HOLD`), then restarts the control sequence, at most 3 times per connection (`SE_RESTART_RETRIES`). After the last its Error stays until the EV restarts or the connector is out (project decision, 2026-12-23) | `init_fails_at_the_se`, `init_outcome` |
| J3068 10.4.2, 9.5.4 | An EV controller answers on LIN but has not been configured: it sends 0 for all its voltages, minimum currents and frequencies. Does the SE start over, as after any failed Initialization? | No: 10.4.2 allows restarts and does not require them, and none can help here. When all three limit frames of the control sequence have shown 0 for 1 s (`SE_UNCONFIGURED_TIME`), the SE keeps SeStatusInit = Error, says on its console why, and starts over once valid values come. Built with PWM charging (`PWM_CHARGE_ENABLE`), it leaves LIN instead and offers PWM until the connector is out, because on a plain PWM pilot the same vehicle can charge. The standard does not describe that: 9.5.4 has PWM only as an outcome of version selection. An EV that lists version 3 and not version 0 stays without PWM, as J3068/1 4.2.2.1 asks (two project decisions, 2026-12-24) | `unconfigured_ev`, `unconfigured_ev_pwm` |
| J3068 9.7.3.4, 9.7.3.5, Tables 10 and 11 | When may the 32 A and 63 A codings be exceeded, and what is the fallback? | Only when the connection types rule out an EV cable assembly and an adapter without coding (J1772 pairs with CCS1, J3068 AC6 with CCS2). Otherwise the coding applies: 63 A with more than two wires, 70 A with two (project decision, 2026-12-02) | `current_coding`, `coding_tracks`, `plug_codings` |
| J3068/1 6.2.3, Table 5 | Page 109 puts the three status fields at byte F, which the 16-bit field before them already uses | Read as byte G (project decision, 2026-11-25) | `data_pages_on_wire` |
| J3068/2 7.3.2, 7.3.16, 7.3.49, Tables 7 and 10 | In which order do the seven bytes of a 56-bit time travel? J3068/2 states no order for these pages | Byte A is the least significant, as J3068/1 has it for the multi-byte fields of the ID pages that are not text, and as LIN 2.2A encodes signals (project decision, 2026-12-23) | `j3072_times` |
| J3068/2 7.4.2, Table 7 | Table 7 gives EvInverterSMN characters "21-28" on page 11 | Read as 22-28 (project decision, 2026-11-25) | `j3072_pages_on_wire` |

Still open, with no reading yet: how a CP sample taken during LIN traffic is read (J3068 6.3.3.1 with 9.7.2.6). The bench's pilot model
carries no LIN, so this is a check for the board.

Also open until a board has been measured: the voltages at which one CP level ends and the next begins. Table 9 recommends 4.5, 7.5 and 10.5 V. The
layer's bands are narrower, with gaps between them: on the bench's pilot model level 6 reads from 4.8 to 7.2 V, level 9 from 8.2 to 9.9 V and level 12
from 11.1 V. A voltage in a gap opens the contactor after Tglitch. So 10.6 to 11.0 V, level 12 by Table 9, opens it after 1.04 s and not within TSE_12
(100 ms).

## Choices the standard leaves open

These are not readings of an unclear clause. They are values or behaviours the standard leaves to the implementation, and this is what this one
does. Each is a constant or a configuration option, so a product can choose differently.

| Clause | What is left open | This implementation |
|---|---|---|
| J3068 10.3.1.1, 10.4.1.1, 10.4.1 | how long an EV holds its Error before it restarts, and how many restarts | holds it 2 s (`EV_FAIL_HOLD`), then restarts with every signal at its start value, at most 3 times per connection (`EV_RESTART_RETRIES`); the count starts again at CP level 0 and after an Initialization that both sides completed; after the last, the EV requests sleep (EvAwake = 0) and stops. A restart by the SE ends the hold and the stop: the EV starts over at once (10.2.2.3), without a new count, so one that has used up its restarts makes one attempt |
| J3068 9.4.1.3, 6.3.2.1, Table 9 | when the EV takes CP for level 0, and what that ends | under 4.5 V in 10 of 12 samples for longer than Tglitch (1 s), in every state; CP is back when at most 2 of 12 samples read it. S2 opens without a ramp-down (nobody would hear a Deny_V), every signal goes to its start value, and the restarts count afresh |
| J3068 9.8.2.1, 10.5.1.3 | how long the user's request to end the session holds | until the proximity circuit has shown no connector for longer than Tglitch. Restarts, missing headers, CP level 0 and LIN sleep do not end it. In a build that does not read proximity (`DISABLE_PROX_CHECKING`) CP level 0 takes its place, so an outage of the SE's control power ends it there. A reset of the EV's MCU forgets it |
| J3068 10.8.1, 10.8.2 | what follows an internal fault | the Error stays in the status of the task in progress for as long as the product reports the fault (`lincp_report_fault`), or until the node goes to LIN sleep. While the pair charges, the supply is interrupted first: the SE opens the contactor at once and writes Deny_V, and its Error follows when S2 is open, at the latest after TSEopen (3 s). When the fault is gone the node starts over in Ver and Init, with info code 0x18 and without counting it as a restart after a failed negotiation; in Op it goes on. A residual-current trip is not an internal fault: it shows as Deny_V |
| J3068 9.7.5.1, 9.7.5.3 | when, within the ramp-down, the SE ends it | it writes every SeAvailableCurrentX = 0, keeps Permit_V and the contactor for Trampdown (6 s) counted from the first SeStatus frame that carried the zeros, then writes Deny_V; the contactor opens when S2 opens or after TSEopen. The early end when every EvPresentCurrentX reads 1 A or less (a *may*) is not used |
| J3068 9.7.5.1 | which stops are ordinary and which are exceptional | an error or a residual-current trip opens at once; every other cause (console, energy management) ramps down. A setting of 0 A is such a stop, with info code 0x19, and not an offer of 0 A: when every line contact is at 0, or a contact that the SE supplies and on which the EV needs current. Otherwise that contact is offered 0 and the others their setting |
| J3068 9.7.5.1, 9.7.5.4 | SeAvailableCurrentX while the SE does not want to supply | 0, through the ramp-down, Deny_V and after it, until it wants to supply again |
| J3068 9.7.2.6, 9.7.4.2, Table 9 | how long a CP level other than 6 is ridden through with the contactor closed, and what counts as one | 1 s, the longest Tglitch allows (`T_GLITCH`), for every voltage that the filter does not read as CP level 6, whether or not another level's band fits it. 0 V is one of them (the reading of 10.8.3.1 above); only CP level 12 opens the contactor sooner, within TSE_12. A voltage steadily under 4.5 V when the second is over is CP level 0 (Table 9): the SE opens the contactor and waits for the pilot (the reading of 10.8.3.1 above) |
| J3068 9.7.5, 9.7.2.6 | when Deny_V goes out if the SE stops because of the CP level | with the opening of the contactor, not before: an earlier Deny_V would make the EV stop during a glitch. After CP level 9 the SE keeps its Permit_V, so the EV can go on (9.7.4.3) |
| J3068 9.7.3.1, 9.7.3.2 | how long a current setting of the energy management holds | until the management changes it, or the SE is reset. It belongs to the station, not to the vehicle: it outlasts a pause, a restart and an unplug |
| J3068 9.5.2.2, 5.3.1.4; J3068/1 4.2.2.1 | with PWM built in, whether an EV that answers on LIN and has not chosen a version by Tpwm gets PWM | not at Tpwm: LIN communication is established once its start values have been read, and it has until Tver (5 s) to choose. If it has not chosen then, and version 0 is in its list, PWM takes the place of the restart, after the 2 s of the Error. An EV that has answered and does not list version 0 stays on LIN, whether or not it lists version 3 |
| J3068 9.5.4.2, 9.7.5 | with PWM built in, how an ordinary stop ends the supply | the pilot goes steady, and the contactor opens when the EV has opened S2, at the latest after Trampdown (6 s): an EV has up to 5 s to follow a change of the pilot. A stop that has begun is finished, and PWM begins again only after 3 s of steady pilot, because an EV may ignore a shorter pause or leave S2 open after it (SAE J1772, Appendix E). A fault or a residual-current trip opens the contactor at once |
| J3068 6.2.3.3; SAE J1772 4.2.1.3.8, Appendix E.1 | with PWM built in, whether the diode of the EV is checked while the pair charges | yes, beside the check before the contactor closes: a negative half that is not at -12 V opens the contactor after 1 s, like a wrong voltage of the positive half. J1772 asks for the pilot and the ground to be monitored and names neither the diode nor a time |
| J3068 9.7.3.5, Table 10 | the PWM duty above 80 A | the SE's PWM never signals more than 80 A (`PWM_MAX_AMPS`) |
| J3068 8.3.9, 9.6.2.5 | an SE limit of the cable or connector (heat) below EvMinCurrentX | offered as it is, unless the EV reports a fixed load (info code 0x25); then the SE stops as in 9.7.5.1 and resumes when the limit allows the minimum (`lincp_se_set_safety_limit`) |
| J3068/1 7.2.2.7, 6.1.9; J3068/2 8.2.2 | whether a device sends a CRC, and whether it checks the other's | it sends one in every cycle of every stage that has one (a build option, `SEND_CRC_PAGES`, on by default), and checks every CRC the other device announces |
| J3068 8.3.12.3, 8.3.26.2 | the single-phase unit | a build option (`SINGLE_PHASE`): the SE supplies contact 1 only, the EV draws single-phase only ([CONFIGURATION.md](CONFIGURATION.md)) |

## Reproducing the evidence

```sh
python3 -I tools/open_stack.py fetch
python3 -I -m unittest discover -s tests          # every result above; the pair bench's output per scenario goes to host/build/pair/results/
python3 -I tools/req_coverage.py                  # the requirement table, as text
J3068_STANDARDS_DIR=/path/to/your/standards python3 -I -m unittest discover -s tests -p "test_oracle_vs_pdf.py"
```

Reports of a disagreement with the standard are welcome ([CONTRIBUTING.md](../CONTRIBUTING.md)). Please cite the clause and the scenario or test
that shows it.
