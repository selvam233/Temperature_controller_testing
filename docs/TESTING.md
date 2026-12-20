# Testing

## How the pieces fit

* **Unity** provides `TEST_ASSERT_*` macros and the test runner.
* **CMock** reads `inc/sensor_driver.h` and `inc/fan_driver.h` and generates
  `mock_sensor_driver.*` / `mock_fan_driver.*`. A test that `#include`s
  `mock_fan_driver.h` automatically gets that mock linked instead of the real driver.
* **Ceedling** scans `test/test_*.c`, generates runners and mocks, compiles, runs.
  Config: `project.yml`. Command: `make test` (= `ceedling test:all`).

### CMock features used (`project.yml`)

| Setting | Why |
|---------|-----|
| `:expect_any_args` plugin | `sensor_driver_read_ExpectAnyArgsAndReturn()`: we don't care about the pointer value |
| `:return_thru_ptr` plugin | `sensor_driver_read_ReturnThruPtr_temp_c()`: mock "writes" the temperature through the out-parameter |
| `:enforce_strict_ordering` | sensor-then-fan call order is checked |
| `:treat_as` (`status_t`, `fan_state_t` -> INT) | compare our enums as integers |

Behavior to remember: an **unexpected** mock call fails the test, and an **expected
call that never happens** fails the test at verify time. That is how "fan must NOT
be touched" cases (retention, NULL) are proven with no explicit assertion.

## Test files

| File | Mocks | Covers |
|------|-------|--------|
| `test_temp_controller.c` (22) | sensor_driver, fan_driver | every scenario in the spec |
| `test_platform_sim.c` (7) | none (real sims + drivers) | simulator script, driver NULL/param checks |
| `test_status.c` (2) | none | status names, unknown value |

### Spec scenario -> test

| Scenario | Test |
|----------|------|
| Fan ON at 30 | `test_fan_turns_on_at_30C` |
| Fan ON above 30 | `test_fan_turns_on_above_30C` |
| Fan OFF at 25 | `test_fan_turns_off_at_25C` |
| Fan OFF below 25 | `test_fan_turns_off_below_25C` |
| Hysteresis | `test_full_hysteresis_cycle_toggles_only_at_thresholds` |
| Fan state retention | `test_fan_stays_off/on_inside_band_*` |
| Sensor failure | `test_sensor_failure_turns_fan_off_and_returns_error` |
| Invalid temperature | `test_temperature_above_max_*`, `test_temperature_below_min_*` |
| Min / max valid | `test_minimum_valid_*`, `test_maximum_valid_*` |
| NULL pointer | `test_init_null_*`, `test_update_with_null_*`, `test_getters_are_fail_safe_for_null` |
| Safe-state behavior | `test_safe_state_reasserts_*`, `test_controller_recovers_*`, `test_actuator_failure_*`, `test_failure_to_command_fan_off_*` |
| Repeated updates | `test_repeated_identical_updates_command_the_fan_only_once` |

## Beyond unit tests

`test/stress/stress_main.c` (not a Ceedling test) runs 200,000 randomized cycles
of the real controller against an independent reference model. `make sanitize`
builds and runs it under ASan/UBSan.

## Reading Ceedling output

`PASSED: n  FAILED: 0  IGNORED: 0` at the end means success. A failure shows
`file:line:test_name:FAIL: Expected 1 Was 0`. CMock failures read like
`Called more times than expected` (unexpected call) or `Called fewer times than expected`.
