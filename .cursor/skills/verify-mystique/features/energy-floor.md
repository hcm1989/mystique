# Energy floor

The energy floor is the retained `energy_wh` value Mystique will not publish below after a reboot. A live sample under the floor republishes the floor. A cycle with no live sample publishes nothing.

## Sub-features

- `parse-retained` accepts 1 to 12 digits and rejects junk, zero, and an embedded NUL.
- `floor-span` keeps a retained seed that is at most 999 Wh above the live sample.
- `no-decrease` republishes the floor when the live sample is still below it.
- `no-candidate` publishes nothing when the meter read failed.

## How to get to it (user POV)

- Helder watches `qe/asteroid-m/mystique/energy_wh` across a reboot. The first value is at least the previous retained value, and later values do not go down.
- An agent runs the host tests that encode those rules. This file drives that host path.

## Driving it with pio

Preconditions:

- `python3 scripts/check_leaf_contract.py` prints `leaf contract check passed`.
- No `pio test` is already running in this checkout.

- **Run the floor tests.** Run `pio test -e native -f test_energy_seed`. Exit code 0. The log names `test_republish_then_catch_up` and `test_never_below_floor_without_seed`.
- **Proof.** Run `pio test -e native -f test_energy_seed | tee /tmp/mystique-verify-evidence/energy-floor.log`. The log contains those two test names and a passing summary.

## Gotchas

- The seed window subscribes to the existing `energy_wh` topic. Do not add a topic.
- The host test does not connect to the broker. A green run does not show a live retained payload.
- Two undecided windows decide "no seed". A test that stops after one window is not this feature.
