# Tools: install, configure, run, interpret

Everything below assumes an **MSYS2 UCRT64** shell (the one whose prompt shows
`UCRT64`). WSL2 alternatives are given where Windows has limitations.
Package names are the usual MSYS2 ones; if `pacman` says "target not found", use
`pacman -Ss <name>` to search. Status of each tool in my own testing: see the table in `README.md`.

One-shot install (all MSYS2-native tools):

```bash
pacman -Syu                      # update first; close/reopen the shell if asked
pacman -S --needed \
  mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-gdb \
  mingw-w64-ucrt-x86_64-cppcheck mingw-w64-ucrt-x86_64-ruby \
  make git perl
gem install ceedling             # bundles Unity and CMock
make check-tools                 # shows what is installed
```

One-shot WSL2 install (Ubuntu): `wsl --install -d Ubuntu` in PowerShell, then:

```bash
sudo apt update && sudo apt install -y build-essential make git gdb cppcheck lcov ruby ruby-dev
sudo gem install ceedling
```

---

## A. Development and build tools

### 1. GCC
* **Purpose:** compiles the C11 firmware.
* **Install:** `pacman -S mingw-w64-ucrt-x86_64-gcc`. Check: `gcc --version`.
* **Config:** flags live in the `Makefile` (`STD`, `WARN`, `*_CFLAGS`).
* **Run:** `make` (or `make run`).
* **Output:** no output on success; any warning is an error (see tool 14).
* **Limits:** I tested GCC 13.3 on Linux, not your GCC 16.2. A newer GCC can add
  new warnings that `-Werror` turns into errors; fix the code rather than
  dropping `-Werror`.

### 2. GNU Make
* **Purpose:** one entry point for build, test, coverage, analysis, debug.
* **Install:** `pacman -S make`.
* **Run:** `make help`, `make check-tools`.
* **Output:** each target prints the commands it runs. Non-zero exit means failure.
* **Limits:** use the MSYS2 `make`, not `mingw32-make`, because recipes use POSIX shell syntax. Run from the UCRT64 shell, not cmd/PowerShell.

### 3. VS Code
* **Purpose:** editing, tasks, GDB debugging UI.
* **Install:** `winget install Microsoft.VisualStudioCode`, then extensions *C/C++* (`ms-vscode.cpptools`) and optionally *Ruby*/*YAML*.
* **Config:** `.vscode/settings.json` (MSYS2 UCRT64 terminal profile), `tasks.json` (build/test tasks run through MSYS2 bash), `launch.json` (GDB), `c_cpp_properties.json` (IntelliSense).
* **Run:** open the folder, `Ctrl+Shift+B` builds, `F5` debugs.
* **Limits:** paths assume MSYS2 in `C:\msys64`. Edit them if installed elsewhere. Not tested by me.

### 4. MSYS2 UCRT64
* **Purpose:** POSIX-like shell + native Windows GCC toolchain.
* **Install:** from msys2.org, default path `C:\msys64`; open "MSYS2 UCRT64" from the Start menu.
* **Check:** `echo $MSYSTEM` prints `UCRT64`.
* **Limits:** MinGW-w64 lacks some Linux-only runtime libraries (notably ASan), see tools 16/17.

### 5. Git
* **Purpose:** version control. **Install:** `pacman -S git` (or Git for Windows).
* **Config:** `git config --global user.name "Your Name"`, `git config --global user.email you@example.com`, `git config --global core.autocrlf input`. `.gitignore` already excludes `build/`, `reports/`, objects, coverage files.
* **Run:**
  ```bash
  git init && git add . && git commit -m "Temperature controller firmware"
  ```
* **Output:** `git status` should list only source/config files, never `build/` or `reports/` content.

### 6. GitHub
* **Purpose:** remote repo / collaboration.
* **Run (web):** create an empty repo on github.com, then
  ```bash
  git branch -M main
  git remote add origin https://github.com/<you>/temp-controller-firmware.git
  git push -u origin main
  ```
  **(CLI):** `pacman -S mingw-w64-ucrt-x86_64-github-cli`, `gh auth login`, `gh repo create temp-controller-firmware --public --source=. --push`.
* **Limits:** authentication happens in your browser/token. A CI workflow is not included (next step if you want it).

## B. Unit testing and mocking

### 7. Unity
* **Purpose:** C test framework (`TEST_ASSERT_*`, runner).
* **Install:** nothing separate: bundled inside the Ceedling gem.
* **Config:** `:unity:` section can be added to `project.yml` for options; defaults used here.
* **Output:** see tool 9.

### 8. CMock
* **Purpose:** generates mock implementations from headers (`mock_fan_driver.h`...) so the controller is tested in isolation.
* **Install:** bundled inside Ceedling.
* **Config:** `:cmock:` in `project.yml` (plugins `expect_any_args`, `return_thru_ptr`, strict ordering, `treat_as` for the enums).
* **Run:** automatic: Ceedling generates mocks into `build/ceedling/mocks/` for every `mock_*.h` a test includes.
* **Output/diagnosis:** "Called more times than expected" = controller made an unexpected driver call; "fewer times" = a call you expected never happened.

### 9. Ceedling
* **Purpose:** drives Unity + CMock: finds tests, generates mocks and runners, builds, runs.
* **Install:** `pacman -S mingw-w64-ucrt-x86_64-ruby` then `gem install ceedling`. Check: `ceedling version`.
* **Config:** `project.yml`.
* **Run:** `make test` (= `ceedling test:all`); one file: `ceedling test:test_temp_controller`.
* **Output:** per-test PASS/FAIL list and `PASSED/FAILED/IGNORED` totals.
* **Limits:** Ceedling on native Windows Ruby generally works but is less common than Linux. If it misbehaves, use WSL2 (same commands). `project.yml` keys can vary between Ceedling versions; if validation errors appear, report the exact message.

## C. Code coverage

### 10. gcov
* **Purpose:** records which lines/branches ran. GCC instruments code with `--coverage`.
* **Install:** ships with GCC.
* **Run:** `ceedling gcov:all` (invoked by `make coverage`) compiles tests with coverage flags and prints a per-file summary (`:gcov: :summaries: TRUE`). Manual: `gcov -b -c file.gcda`.
* **Output:** "Lines executed: x% of n" and "Taken at least once: y% of m" for branches. Lines marked `#####` in a `.gcov` file never ran.
* **Limits:** branch % counts compiler-generated branches too (e.g. for `&&`/`||`), so 100% needs care; do not chase it blindly.

### 11. lcov
* **Purpose:** collects/merges/filters gcov data into one `.info` file.
* **Install:** try `pacman -Ss lcov`. If MSYS2 has no package, the practical route is WSL2: `sudo apt install lcov`. (lcov is Perl with several module dependencies, which is the most fragile tool here on native Windows.)
* **Run:** `make coverage`. It calls `lcov --capture` on `build/ceedling`, removes test/system files, and prints a summary.
* **Config:** variable `LCOV_FLAGS` in the Makefile call: e.g. `make coverage LCOV_FLAGS="--ignore-errors mismatch,inconsistent"` if lcov 2.x is strict about your GCC's data.
* **Output:** `reports/coverage/firmware.info` and a summary with lines/functions/branches %.

### 12. genhtml
* **Purpose:** turns the `.info` into a browsable HTML report. Installed with lcov.
* **Run:** part of `make coverage`. Open `reports/coverage/html/index.html`.
* **Output:** green = covered, red = not executed; the per-file view shows hit counts and branch markers.
* **Alternative if lcov won't install:** `pip install gcovr` then `gcovr -r . --html-details -o reports/coverage/index.html` (not wired into the Makefile).

## D. Static analysis

### 13. Cppcheck
* **Purpose:** finds bugs without running code (NULL derefs, uninitialised variables, out-of-bounds, style issues).
* **Install:** `pacman -S mingw-w64-ucrt-x86_64-cppcheck`. Check: `cppcheck --version`.
* **Run:** `make cppcheck`. Output also saved to `reports/cppcheck.txt`.
* **Output:** lines like `src/x.c:12: warning: ... [nullPointer]`; exit code non-zero if anything is found. Silence a false positive inline: `// cppcheck-suppress <id>` with a justification.
* **Limits:** no MISRA addon is enabled (it needs a separately licensed rules text); the project is only MISRA-*inspired*.

### 14. GCC strict warnings
* **Purpose:** the compiler is the first static analyser.
* **Flags (Makefile `WARN`):** `-Wall -Wextra -Werror -pedantic` plus `-Wshadow -Wconversion -Wstrict-prototypes -Wmissing-prototypes -Wcast-qual -Wundef`.
* **Run:** every `make`. Ceedling test builds use `-Wall -Wextra` only (no `-Werror`), because Unity/CMock generated code is not warning-clean.
* **Output:** a failing build with `error: ... [-Werror=<flag>]`; the flag named is what to fix.
* **Real example from this project:** the strict build rejected a use of `NULL` without `<stddef.h>`.

## E. Debugging

### 15. GDB
* **Purpose:** step through code, breakpoints, inspect variables.
* **Install:** `pacman -S mingw-w64-ucrt-x86_64-gdb`.
* **Config:** `gdb/debug.gdb` (breakpoints on `temp_controller_update`, which traces each cycle, and on `enter_safe_state`, which stops and prints the backtrace and controller struct).
* **Run:** `make debug` (builds `-O0 -g3`, starts GDB). At the `(gdb)` prompt: `next`, `step`, `finish`, `continue`, `print temp_c`, `print *ctrl`, `bt`, `quit`.
  In VS Code: choose "Debug firmware (GDB, MSYS2 UCRT64)" and press F5.
* **Output to expect:** `update(): fan=0 safe=0` per cycle, and a stop with `SAFE STATE entered, cause=3` at the injected sensor failure (cause codes are in the script).
* **Limits:** not run by me (no GDB in my sandbox). Always debug the `-O0` build; optimised builds hide variables.

## F. Runtime error detection

### 16. AddressSanitizer (ASan)
* **Purpose:** detects out-of-bounds, use-after-free, leaks at runtime.
* **Install:** with GCC on Linux/WSL2 it is built in.
* **Run:** `make sanitize`. It probes the toolchain first.
* **Output:** clean run ends with `[sanitize] clean`; a finding prints `ERROR: AddressSanitizer: heap-buffer-overflow ...` with a stack trace, and the full log is in `reports/sanitize.log`.
* **Limits:** MinGW-w64 GCC (UCRT64) typically does **not** ship the ASan runtime. `make sanitize` then prints that it fell back to UBSan only. **Use WSL2/Linux for ASan.** (MSYS2's CLANG64 environment may offer ASan; untested.)

### 17. UndefinedBehaviorSanitizer (UBSan)
* **Purpose:** detects signed overflow, bad shifts, misaligned/invalid accesses, etc.
* **Run:** `make sanitize` (flags `-fsanitize=address,undefined -fno-sanitize-recover=all`, so the first UB aborts with non-zero exit).
* **Output:** `file.c:LINE:COL: runtime error: signed integer overflow: ...`.
* **What it runs on:** the firmware simulation plus `test/stress/stress_main.c` (200,000 randomised cycles checked against a reference model).
* **Limits:** only code paths that actually execute are checked, which is why the stress harness exists. Whether UBSan links on your UCRT64 GCC is untested by me; the Makefile reports clearly if it doesn't.
