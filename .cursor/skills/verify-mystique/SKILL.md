---
name: verify-mystique
description: Drive Mystique host tests for the energy floor, the 2 s / 10 s poll cadence, and Countis leaf scales. Use when changing a register, a scale, an MQTT leaf, the energy floor, or the poll scheduler. Never flash the ESP-01.
---

# Verify Mystique

Mystique is ESP-01 firmware. The host surface is `pio test -e native`. That runs the pure energy floor, the poll scheduler, and the leaf-scale witnesses. The device surface is an MQTT session against a Countis E03. This skill does not flash, does not run esptool, and does not open a serial port.

## Launch

From the repo root:

```bash
pio test -e native
```

Ready when the process exits 0 and the summary line reports the native tests passed. There is no server and no port. The native environment compiles only `test/` and the pure headers. It does not compile `src/` and it does not upload.

Do not run `pio run -t upload`, `esptool`, or `pio device monitor`. Those talk to a board or a serial port.

Teardown is in Cleanup. A failed run still ends when the `pio` process exits.

## Doctor

Run this before a drive when a previous test looked wrong. It is read-only.

```bash
python3 scripts/check_leaf_contract.py
grep -q '\[env:native\]' platformio.ini
grep -q 'MYSTIQUE_FW_VERSION=\\"1.23.0\\"' platformio.ini
```

Doctor passes when the leaf check prints `leaf contract check passed`, `platformio.ini` has the native environment, and the firmware version string is `1.23.0`. Doctor does not open a device. If `include/secrets.h` is missing, doctor still passes. The native tests do not read it.

## Drive

The harness is `pio test -e native`. Filter one test folder with `-f`.

```bash
pio test -e native -f test_leaf_contract
pio test -e native -f test_energy_seed
pio test -e native -f test_poll_sched
```

A passing filter exits 0. A failing witness prints the Unity assertion and exits non-zero.

Use the feature files for the user-visible claim each folder locks. Drive one feature end to end, then stop, unless the change touches more than one.

## Evidence

Write the log here:

```bash
mkdir -p /tmp/mystique-verify-evidence
pio test -e native -f test_leaf_contract | tee /tmp/mystique-verify-evidence/leaf-scales.log
```

The proof is the command and the Unity summary in that log. A log that only shows the final `OK` line is weak. Keep the assertion names. The native tests do not publish MQTT and do not read the meter LCD. A green host run does not replace Helder's LCD comparison.

## Cleanup

`pio test` exits on its own. Do not kill processes by name. Do not delete `/tmp/mystique-verify-evidence`. You may delete `.pio/build/native` if you need the disk space. Leave the evidence log in place.

## Helpers

`scripts/check_leaf_contract.py` is the leaf-contract doctor. Run it as `python3 scripts/check_leaf_contract.py`. It exits 1 when `README.md`, `AGENTS.md`, `src/modbus_power.cpp`, or `include/mqtt_contract.h` disagrees with `include/leaf_contract.h`.
