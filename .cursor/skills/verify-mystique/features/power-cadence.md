# Power cadence

Power publishes about every 2 seconds. Voltage, current, frequency, and energy stay on the 10 second cycle. When both are due, the full cycle runs once and the extra power read is skipped.

## Sub-features

- `power-2s` returns a power action between full cycles.
- `full-10s` returns one full cycle about every 10 seconds.
- `no-double` skips the extra power read when the full cycle is due.
- `seed-window` still allows power while energy waits.

## How to get to it (user POV)

- Helder subscribes to `qe/asteroid-m/mystique/power_w` and sees a new value about every 2 seconds, and to `energy_wh` about every 10 seconds.
- An agent runs the scheduler tests. This file drives that host path.

## Driving it with pio

Preconditions:

- `python3 scripts/check_leaf_contract.py` prints `leaf contract check passed`.
- No `pio test` is already running in this checkout.

- **Run the scheduler.** Run `pio test -e native -f test_poll_sched`. Exit code 0. The log names `test_power_ticks_between_fulls` and `test_no_double_p_when_both_due`.
- **Proof.** Run `pio test -e native -f test_poll_sched | tee /tmp/mystique-verify-evidence/power-cadence.log`. The log contains those test names and a passing summary.

## Gotchas

- The scheduler decides one action per call. A test that expects two Modbus transactions from one `next` call does not match the firmware.
- Host time is a `uint32_t` passed into `Scheduler::next`. The test does not sleep for 2 seconds.
- Do not point this run at a serial port to watch the real cadence.
