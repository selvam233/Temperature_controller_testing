# Architecture

```
          +--------------------+
          |  main.c / app.c    |  Application layer: loop + logging
          +---------+----------+
                    | temp_controller_update()
          +---------v----------+
          |  temp_controller.c |  Controller layer: hysteresis + safe state
          +----+----------+----+  (pure logic, no hardware, no printf)
               |          |
   sensor_driver.h     fan_driver.h        <- interfaces (CMock replaces these)
               |          |
          +----v----+ +---v-----+
          |sensor_  | |fan_     |  Driver layer (src/): validates args, forwards
          |driver.c | |driver.c |
          +----+----+ +---+-----+
               |          |
          +----v----+ +---v-----+
          |sensor_  | |fan_     |  Platform layer (platform/): the simulators
          |sim.c    | |sim.c    |
          +---------+ +---------+
```

The Testing layer (`test/`) swaps the driver layer for generated mocks, so the
controller is verified with no simulator at all.

## Responsibilities

| File | Responsibility |
|------|----------------|
| `inc/config.h` | Thresholds and valid range (single source of truth) |
| `inc/status.h`, `src/status.c` | Shared `status_t` codes + `status_to_string()` |
| `src/temp_controller.c` | Decision logic, safe state, NULL handling |
| `src/sensor_driver.c`, `src/fan_driver.c` | Hardware abstraction; swap for real ADC/GPIO code later |
| `platform/sensor_sim.c` | Scripted scenario incl. failure and invalid readings |
| `platform/fan_sim.c` | Stores the commanded fan state |
| `src/app.c`, `src/main.c` | Control loop, logging, wiring (composition root) |

## Key design decisions

* **Controller owns the rules; the sensor reports facts.** The simulator returns
  200 °C as a successful read, like an ADC would. Range checking is the controller's job.
* **Safe state = fan OFF + error returned, not latched.** The OFF command is
  re-issued every time (even if believed OFF). The next valid reading clears it.
  A real product might latch after N consecutive faults; that is a deliberate
  simplification here.
* **Hardware is touched only on a change** (or when entering safe state), which
  also makes "fan state retention" directly testable: an unexpected mock call fails the test.
* **`fan_state` is the last commanded state**, not a measured one. There is no
  feedback sensor.
* **Actuator failure is an error too** (`STATUS_ERR_ACTUATOR`): if the fan cannot
  be commanded, the controller retries OFF and reports it.
* **NULL controller:** `update`/`init` return `STATUS_ERR_NULL` with no side
  effects; the getters return the fail-safe values (fan OFF, safe = true).
* **Whole degrees Celsius in `int16_t`** keep the example simple. A real sensor
  would use tenths of a degree.
* **No dynamic memory, no globals except private `static` simulator state.**
* **Known limitation:** passing an *uninitialised* (not NULL) controller struct is
  not detected; `temp_controller_init()` must be called first.
