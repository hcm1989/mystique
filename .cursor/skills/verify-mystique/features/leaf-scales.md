# Leaf scales

Leaf scales turn a Countis register word into the number published on `qe/asteroid-m/mystique/<leaf>`. Power is raw times 10 watts. Voltage, current, and frequency use their divisors. Energy is whole kilowatt-hours times 1000, plus the residual tenths.

## Sub-features

- `power-lcd` maps raw 37 to 370 W.
- `vif-factors` map 100 counts to 1 V, 1000 counts to 1 A, and 100 counts to 1 Hz.
- `energy-coarse` maps whole kWh 6120 to 6120000 Wh.
- `energy-fine` maps Ea+ 6288 and residual 2308 to 6288230 Wh.
- `topics` keep the prefix `qe/asteroid-m/mystique/`.

## How to get to it (user POV)

- Helder reads `power_w`, `voltage_v`, `current_a`, `frequency_hz`, and `energy_wh` on the broker and compares them with the Countis LCD.
- An agent reads the same numbers from `include/leaf_contract.h` by running the host test. The host test is the path this file drives.

## Driving it with pio

Preconditions:

- `python3 scripts/check_leaf_contract.py` prints `leaf contract check passed`.
- No `pio test` is already running in this checkout.

- **Run the witnesses.** Run `pio test -e native -f test_leaf_contract`. Exit code 0. The log names `test_power_matches_lcd_pair`, `test_energy_coarse_is_whole_kwh_times_1000`, and `test_energy_fine_matches_bench`.
- **Proof.** Run `mkdir -p /tmp/mystique-verify-evidence` and `pio test -e native -f test_leaf_contract | tee /tmp/mystique-verify-evidence/leaf-scales.log`. The log file exists after the command and contains `test_leaf_contract`.

## Gotchas

- `pio run -t upload` flashes the board. Do not run it.
- A missing `include/secrets.h` does not fail this test. The native environment does not compile `src/`.
- The host numbers are the LCD pairs from `fd3a3b9`, `1c46587`, and the `b1c7688` bench. They are not a live meter reading.
- If the leaf check fails, fix `include/leaf_contract.h` and the generated README rows before trusting the Unity result.
