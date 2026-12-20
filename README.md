# Temperature Controller Firmware (Embedded C, software-simulated)

Hysteresis-based fan controller written in modular, defensive, MISRA-C-inspired
C11. There is no hardware: the sensor and fan are software simulators, and the
controller never knows the difference because it only talks to driver interfaces.

| Reading            | Fan action                                   |
|--------------------|----------------------------------------------|
| temp >= 30 °C      | ON                                           |
| temp <= 25 °C      | OFF                                          |
| 25 °C < temp < 30 °C | keep previous state (hysteresis)           |
| sensor failure     | fan OFF + `STATUS_ERR_SENSOR` (safe state)   |
| < -40 °C or > 125 °C | fan OFF + `STATUS_ERR_RANGE` (safe state)  |
| NULL pointer       | `STATUS_ERR_NULL`, no undefined behavior     |

## Quick start (MSYS2 UCRT64 shell)

```bash
make check-tools     # which tools are installed?
make                 # build with -Wall -Wextra -Werror -pedantic (+ more)
make run             # run the simulation (prints a 17-cycle table)
make test            # Unity + CMock via Ceedling      (needs Ceedling)
make coverage        # gcov -> lcov -> genhtml         (needs Ceedling + lcov)
make cppcheck        # static analysis                 (needs Cppcheck)
make sanitize        # ASan + UBSan (UBSan only if the toolchain has no ASan)
make debug           # GDB on an -O0 -g3 build         (needs GDB)
make clean
```

Install every tool: [docs/TOOLS.md](docs/TOOLS.md). Design: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).
Tests: [docs/TESTING.md](docs/TESTING.md).

## Layout

```
inc/        all headers (public interfaces + config.h)
src/        app, controller, thin drivers, status helpers
platform/   sensor_sim.c, fan_sim.c  (the "hardware")
test/       Unity tests (test_*.c) + stress/ harness for sanitizers
project.yml Ceedling config (Unity + CMock settings, gcov plugin)
Makefile    all automation targets
gdb/        GDB command script used by `make debug`
.vscode/    tasks, launch (GDB), MSYS2 terminal profile
build/ reports/   generated output (git-ignored)
```

## Verification status (read this before trusting anything)

This project was written and checked in a **Linux sandbox with GCC 13.3** that had
no network, no Ruby/Ceedling, no GDB, no Cppcheck and no lcov. It was **not** run
on Windows 11 / MSYS2 / GCC 16.2. The honest status per tool:

| # | Tool | Configured in project | Executed in my sandbox | Your MSYS2 run |
|---|------|:--:|:--:|:--:|
| 1 | GCC (C11, strict flags) | yes | **yes**, GCC 13.3, builds clean | fill in |
| 2 | GNU Make | yes | **yes**, `make`, `run`, `sanitize`, `clean`, `check-tools` | fill in |
| 3 | VS Code | yes (`.vscode/`) | no (JSON validated only) | fill in |
| 4 | MSYS2 UCRT64 | n/a | no (Linux sandbox) | fill in |
| 5 | Git | `.gitignore` | **yes**, `git status` confirmed artifacts are ignored | fill in |
| 6 | GitHub | instructions only | no | fill in |
| 7 | Unity | yes (bundled in Ceedling) | **no**, real Unity not available | fill in |
| 8 | CMock | yes (`project.yml`) | **no**, real mocks not generated | fill in |
| 9 | Ceedling | yes (`project.yml`) | **no** | fill in |
| 10 | gcov | yes (Ceedling plugin) | **yes**, on a stand-in test run (see below) | fill in |
| 11 | lcov | yes (`make coverage`) | **no** | fill in |
| 12 | genhtml | yes (`make coverage`) | **no** | fill in |
| 13 | Cppcheck | yes (`make cppcheck`) | **no** | fill in |
| 14 | GCC strict warnings | yes | **yes**, and they caught a real missing `#include <stddef.h>` | fill in |
| 15 | GDB | yes (`gdb/debug.gdb`) | **no** | fill in |
| 16 | AddressSanitizer | yes (`make sanitize`) | **yes**, Linux GCC 13 | likely unavailable on MSYS2, see TOOLS.md |
| 17 | UBSan | yes (`make sanitize`) | **yes**, Linux GCC 13 | fill in |

### What I actually ran

* `make` / `make run`: strict build succeeds; the simulation output matches the
  requirements (fan ON at 30, hysteresis retention, OFF at 25, safe state on the
  injected sensor failure and on 200 °C / -60 °C).
* `make sanitize`: ASan + UBSan clean on the firmware simulation and on a
  200,000-cycle randomized stress run compared against an independent reference
  model. I also confirmed the sanitizers do fire on deliberately buggy code, and
  that the stress harness fails when I break the `>=` threshold on purpose.
* **Unit tests: 31 tests (22 controller, 7 platform, 2 status) all passed, but
  NOT under real Unity/CMock.** To check the test logic at all, I ran the same
  test files against a throw-away hand-written stand-in for Unity and the two
  mocks (it lives only in my sandbox and is not part of this repo). Treat that as
  "the test logic is sound", not as "Ceedling passes". Mutation checks on the
  stand-in: changing `>=` to `>` made tests fail; removing the "only command the
  fan on change" guard made 5 tests fail.
* gcov on that stand-in run reported, for `src/temp_controller.c`: **100% of lines
  (45/45), 100% of branches executed and taken (28/28)**. These numbers are from
  GCC 13 + the stand-in, not from `make coverage`; your lcov numbers may differ
  slightly (different tooling, different counting of calls/branches).

### Likely first-run friction on your machine

1. `ceedling` generated mocks / `project.yml` keys can differ slightly by Ceedling
   version. If `make test` complains, paste me the exact error.
2. lcov (a Perl tool) is the hardest to get working natively on MSYS2; the fallback
   is WSL2 (documented).
3. ASan is generally not shipped with MinGW-w64 GCC; `make sanitize` detects this
   and runs UBSan only. Use WSL2 for ASan.
