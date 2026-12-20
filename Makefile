# =============================================================================
# Temperature Controller Firmware - build automation (GNU Make, POSIX shell)
# Run from an MSYS2 UCRT64 shell (or Linux / WSL2).  `make help` lists targets.
# =============================================================================

TARGET      := temp_controller
BUILD_DIR   := build
REPORT_DIR  := reports
CC          := gcc
CEEDLING    ?= ceedling
EXE         := $(if $(filter Windows_NT,$(OS)),.exe,)

STD         := -std=c11
WARN        := -Wall -Wextra -Werror -pedantic -Wshadow -Wconversion \
               -Wstrict-prototypes -Wmissing-prototypes -Wcast-qual -Wundef
INC         := -Iinc
SRCS        := $(wildcard src/*.c platform/*.c)

RELEASE_CFLAGS := $(STD) $(WARN) $(INC) -O2
DEBUG_CFLAGS   := $(STD) $(WARN) $(INC) -O0 -g3
COV_DIR        := $(REPORT_DIR)/coverage

.PHONY: all run test coverage cppcheck sanitize debug clean check-tools help
.DEFAULT_GOAL := all

# ---- per-variant object/executable rules (release, debug) -------------------
define VARIANT
$(1)_OBJS := $$(addprefix $(BUILD_DIR)/$(1)/,$$(SRCS:.c=.o))
$(BUILD_DIR)/$(1)/%.o: %.c
	mkdir -p $$(dir $$@)
	$$(CC) $$($(2)_CFLAGS) -MMD -MP -c $$< -o $$@
$(BUILD_DIR)/$(1)/$(TARGET)$(EXE): $$($(1)_OBJS)
	$$(CC) $$($(2)_CFLAGS) $$^ -o $$@
-include $$($(1)_OBJS:.o=.d)
endef
$(eval $(call VARIANT,release,RELEASE))
$(eval $(call VARIANT,debug,DEBUG))

RELEASE_BIN := $(BUILD_DIR)/release/$(TARGET)$(EXE)
DEBUG_BIN   := $(BUILD_DIR)/debug/$(TARGET)$(EXE)

# ---- make : build firmware ---------------------------------------------------
all: $(RELEASE_BIN)

# ---- make run : run the simulation ------------------------------------------
run: $(RELEASE_BIN)
	./$(RELEASE_BIN)

# ---- make test : Unity + CMock via Ceedling ---------------------------------
test:
	@command -v $(CEEDLING) >/dev/null 2>&1 || { echo "ceedling not found - see docs/TOOLS.md (gem install ceedling)"; exit 127; }
	$(CEEDLING) test:all

# ---- make coverage : Ceedling gcov -> lcov -> genhtml -----------------------
coverage:
	@for t in $(CEEDLING) lcov genhtml; do command -v $$t >/dev/null 2>&1 || { echo "$$t not found - see docs/TOOLS.md (lcov may need WSL2)"; exit 127; }; done
	$(CEEDLING) gcov:all
	mkdir -p $(COV_DIR)
	lcov --capture --directory $(BUILD_DIR)/ceedling --output-file $(COV_DIR)/all.info --rc branch_coverage=1 $(LCOV_FLAGS)
	lcov --remove $(COV_DIR)/all.info '*/test/*' '*/build/*' '/ucrt64/*' '/usr/*' --output-file $(COV_DIR)/firmware.info --rc branch_coverage=1 --ignore-errors unused $(LCOV_FLAGS)
	genhtml $(COV_DIR)/firmware.info --output-directory $(COV_DIR)/html --branch-coverage
	lcov --summary $(COV_DIR)/firmware.info --rc branch_coverage=1 $(LCOV_FLAGS)
	@echo "HTML report: $(COV_DIR)/html/index.html"

# ---- make cppcheck : static analysis ----------------------------------------
cppcheck:
	@command -v cppcheck >/dev/null 2>&1 || { echo "cppcheck not found - see docs/TOOLS.md"; exit 127; }
	mkdir -p $(REPORT_DIR)
	cppcheck --std=c11 --enable=warning,style,performance,portability --inline-suppr \
	  --suppress=missingIncludeSystem --error-exitcode=1 -I inc \
	  --template='{file}:{line}: {severity}: {message} [{id}]' \
	  src platform test/stress 2> $(REPORT_DIR)/cppcheck.txt; rc=$$?; \
	  cat $(REPORT_DIR)/cppcheck.txt; \
	  if [ $$rc -eq 0 ]; then echo "cppcheck: no findings"; fi; exit $$rc

# ---- make sanitize : ASan + UBSan (falls back to UBSan-only if no ASan) -----
SAN_BIN := $(BUILD_DIR)/sanitize/$(TARGET)_san$(EXE)
STR_BIN := $(BUILD_DIR)/sanitize/stress_san$(EXE)
sanitize:
	@mkdir -p $(BUILD_DIR)/sanitize $(REPORT_DIR); : > $(REPORT_DIR)/sanitize.log
	@probe() { echo 'int main(void){return 0;}' | $(CC) -fsanitize=$$1 -x c - -o $(BUILD_DIR)/sanitize/probe$(EXE) >/dev/null 2>&1; }; \
	  if probe address,undefined; then SAN=address,undefined; \
	  elif probe undefined; then SAN=undefined; echo "[sanitize] ASan unavailable on this toolchain -> UBSan only (use WSL2 for ASan)"; \
	  else echo "[sanitize] no sanitizer runtime available - use WSL2/Linux"; exit 2; fi; \
	  echo "[sanitize] using -fsanitize=$$SAN"; \
	  SANFLAGS="$(STD) $(WARN) $(INC) -O1 -g -fno-omit-frame-pointer -fsanitize=$$SAN -fno-sanitize-recover=all"; \
	  { $(CC) $$SANFLAGS $(SRCS) -o $(SAN_BIN) && \
	    $(CC) $$SANFLAGS src/temp_controller.c src/status.c test/stress/stress_main.c -o $(STR_BIN) && \
	    echo "== firmware simulation ==" && ./$(SAN_BIN) && echo "== stress harness ==" && ./$(STR_BIN); } > $(REPORT_DIR)/sanitize.log 2>&1; rc=$$?; \
	  tail -n 25 $(REPORT_DIR)/sanitize.log; \
	  if [ $$rc -eq 0 ]; then echo "[sanitize] clean"; else echo "[sanitize] FAILED (rc=$$rc), full log: $(REPORT_DIR)/sanitize.log"; fi; exit $$rc

# ---- make debug : launch GDB on an -O0 -g3 build ----------------------------
debug: $(DEBUG_BIN)
	@command -v gdb >/dev/null 2>&1 || { echo "gdb not found - see docs/TOOLS.md"; exit 127; }
	gdb -q -x gdb/debug.gdb $(DEBUG_BIN)

# ---- make clean --------------------------------------------------------------
clean:
	rm -rf $(BUILD_DIR)/release $(BUILD_DIR)/debug $(BUILD_DIR)/sanitize $(BUILD_DIR)/ceedling $(REPORT_DIR)/*.txt $(REPORT_DIR)/*.log $(COV_DIR)
	find . -name '*.gcda' -o -name '*.gcno' -o -name '*.gcov' | xargs -r rm -f

# ---- make check-tools : which tools are installed? --------------------------
check-tools:
	@for t in gcc make git gdb cppcheck ceedling ruby lcov genhtml gcov; do \
	    if command -v $$t >/dev/null 2>&1; then printf '%-9s %s\n' $$t "$$($$t --version 2>&1 | head -n1)"; \
	    else printf '%-9s NOT FOUND\n' $$t; fi; done

help:
	@echo "make [all|run|test|coverage|cppcheck|sanitize|debug|clean|check-tools]"
