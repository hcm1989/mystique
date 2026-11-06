# Mystique verification map

This directory is the host-side map for Mystique. Read it before driving a test. The device path (flash, serial, MQTT to the live broker) is outside this map.

## Baseline preconditions

- Work from a checkout that contains `platformio.ini` with `[env:native]`.
- Run `python3 scripts/check_leaf_contract.py` and require `leaf contract check passed`.
- Require `MYSTIQUE_FW_VERSION` `1.23.0` in `platformio.ini`.
- Do not flash. Do not open a serial port. Do not start a second `pio test` in the same `.pio` directory.

## Driving conventions

- Start from the repo root.
- Treat each `pio test` command as literal.
- One feature file is one test folder.
- A failed witness is a failed proof. Do not skip the assertion to make the run pass.

## Proof and skip reporting

- Capture the command and the Unity output, not only the exit code.
- Record the feature id and the `-f` filter in the evidence log.
- The host run does not observe the Countis LCD. Say that when you report the result.
- If a feature file names a device step, report it blocked. Do not substitute a host test and call the device step verified.

## Feature entry contract

Each feature file uses four H2 sections, in order: `Sub-features`, `How to get to it (user POV)`, `Driving it with pio`, `Gotchas`.

## Features

- [Leaf scales](./leaf-scales.md) locks power, voltage, current, frequency, and energy_wh against the LCD and bench pairs.
- [Energy floor](./energy-floor.md) locks the retained energy_wh floor so a publish never decreases.
- [Power cadence](./power-cadence.md) locks power every 2 s and the full cycle every 10 s.
