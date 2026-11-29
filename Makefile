# Tegel build. Based on the SDK's Hello World example Makefile.
# See docs/designs/tegel.md, Technical Plan §13.

HEAP_SIZE      = 8388208
STACK_SIZE     = 61800

PRODUCT = Tegel.pdx

# Locate the SDK
SDK = ${PLAYDATE_SDK_PATH}
ifeq ($(SDK),)
	SDK = $(shell egrep '^\s*SDKRoot' ~/.Playdate/config | head -n 1 | cut -c9-)
endif

ifeq ($(SDK),)
$(error SDK path not found; set ENV value PLAYDATE_SDK_PATH)
endif

# Use the native Apple Silicon Arm GNU Toolchain from Homebrew when present.
# The old SDK-installed gcc 9 in /usr/local/bin is Intel-only and won't run here.
ifneq ($(wildcard /opt/homebrew/bin/arm-none-eabi-gcc),)
override GCC = /opt/homebrew/bin/
override OJBCPY = /opt/homebrew/bin/
endif

# Sources are paths from the project root: common.mk passes SRC straight to
# clang for the Simulator build, so VPATH would not help.
SRC = $(wildcard src/*/*.c)
UINCDIR = src

# One warning set for every build (device, Simulator, Mac tests, replay).
WARN = -Wall -Wextra -Werror -Wdouble-promotion -Wstrict-prototypes -ffp-contract=off

UDEFS = $(WARN)

# The speech synthesizer uses cosf and expf. common.mk links the Simulator with
# -lm but not the device, so add it here (before the include).
ULIBS = -lm

ifeq ($(DEBUG),1)
UDEFS += -DTEGEL_DEBUG=1
# Separate object folder so debug and release builds never share objects.
override OBJDIR = build-debug
endif

# Bench build: a debug build that runs Stress by itself and writes frame
# timings to bench.txt (src/platform/bench.c). Run it with `make bench`.
ifeq ($(BENCH),1)
UDEFS += -DTEGEL_BENCH=1
override OBJDIR = build-bench
endif

# Promo build: the game plays a staged scene by itself (src/promo/), for video.
ifeq ($(PROMO),1)
UDEFS += -DTEGEL_PROMO=1
override OBJDIR = build-promo
endif

# The git commit goes into debug builds (recordings) and replay through a
# generated header. It is rewritten only when the text changes, so it doesn't
# force rebuilds. "+" marks uncommitted changes under src/.
GIT_COMMIT := $(shell git rev-parse --short=8 HEAD 2>/dev/null || echo unknown)$(shell git diff --quiet HEAD -- src 2>/dev/null || echo +)
COMMIT_LINE := \#define TEGEL_COMMIT "$(GIT_COMMIT)"
$(shell mkdir -p src/platform; [ "`cat src/platform/commit.h 2>/dev/null`" = '$(COMMIT_LINE)' ] || echo '$(COMMIT_LINE)' > src/platform/commit.h)

# Defined before the include so `all` stays the default goal and the tests run first.
all: test

include $(SDK)/C_API/buildsupport/common.mk

# common.mk sets CLANGFLAGS with a plain `=`, so these must come after the include.
CLANGFLAGS += $(WARN)
ifeq ($(DEBUG),1)
CLANGFLAGS += -DTEGEL_DEBUG=1
endif
ifeq ($(BENCH),1)
CLANGFLAGS += -DTEGEL_BENCH=1
endif
ifeq ($(PROMO),1)
CLANGFLAGS += -DTEGEL_PROMO=1
endif

# common.mk rebuilds the Simulator library only when a .c file changes.
# Also rebuild it when a header or this Makefile changes.
$(OBJDIR)/pdex.${DYLIB_EXT}: $(wildcard src/*.h src/*/*.h) Makefile

# Run the Mac tests before compiling anything for the Simulator or device.
$(OBJS) $(OBJDIR)/pdex.${DYLIB_EXT}: | test

# ---- Mac tests and replay -------------------------------------------------

HOST_CC   = clang
HOST_FLAGS = -std=c11 $(WARN) -fsanitize=address,undefined -g -Isrc
TEST_SRC  = $(wildcard src/core/*.c src/levels/*.c src/speech/*.c tests/*.c)
CORE_SRC  = $(wildcard src/core/*.c src/levels/*.c)

.PHONY: bench test replay levelbot promo-sim install sim fetch-rec speech-wav

test:
	@if [ -d src/core ] && grep -rnE '\b(malloc|calloc|realloc|free|sinf|cosf|atan2f)[[:space:]]*\(' src/core; then \
		echo "error: allocation or trig call in src/core (see CONVENTIONS.md rules 2 and 12)"; exit 1; \
	fi
	@if [ -d src/speech ] && grep -rnE '\b(malloc|calloc|realloc|free)[[:space:]]*\(' src/speech; then \
		echo "error: allocation in src/speech (see CONVENTIONS.md rule 15)"; exit 1; \
	fi
	$(HOST_CC) $(HOST_FLAGS) $(TEST_SRC) -o tests/run_tests
	./tests/run_tests

replay:
	@if [ -z "$(REC)" ]; then echo "usage: make replay REC=recordings/<name>.dat [FRAME=N]"; exit 1; fi
	$(HOST_CC) $(HOST_FLAGS) $(CORE_SRC) tools/replay.c -o tools/replay
	./tools/replay $(REC) $(FRAME)

# Render every word with the default voice into build/speech/<name>.wav (Mac only).
speech-wav:
	mkdir -p build/speech
	$(HOST_CC) $(HOST_FLAGS) $(wildcard src/speech/*.c) tools/speech_wav.c -o tools/speech_wav -lm
	./tools/speech_wav

# Rank promo takes on the Mac (TAKES=n), or print one take's timeline (TAKE=n).
promo-sim:
	$(HOST_CC) -std=c11 $(WARN) -O2 -Isrc $(CORE_SRC) src/promo/promo.c tools/promo_sim.c -o tools/promo_sim
	@if [ -n "$(TAKE)" ]; then ./tools/promo_sim -1 $(TAKE); else ./tools/promo_sim $(TAKES); fi

# Play every level with a bot on the Mac and print how each one went.
levelbot:
	$(HOST_CC) -std=c11 $(WARN) -O2 -Isrc $(CORE_SRC) tools/levelbot.c -o tools/levelbot -lm
	./tools/levelbot

# Measure frame times on a USB-connected Playdate: build the bench version,
# install it, let it run Stress for a minute, copy bench.txt back and print it,
# then put the normal debug build back.
bench:
	$(MAKE) DEBUG=1 BENCH=1
	./tools/install.sh $(PRODUCT)
	./tools/bench.sh
	$(MAKE) DEBUG=1
	./tools/install.sh $(PRODUCT)

# Copy the built game to a USB-connected Playdate and start it.
install: all
	./tools/install.sh $(PRODUCT)

# Build, then open the game in the Playdate Simulator (restarting it if open).
# Quit a running Simulator and wait (up to 10 s) until it is gone, so the new
# one doesn't land on the instance that is still quitting. Right after it
# exits, macOS can still refuse the open (error -600) for a moment, so the
# open is retried for up to 5 s.
sim: all
	-osascript -e 'quit app "Playdate Simulator"' 2>/dev/null
	@for i in $$(seq 100); do pgrep -xq "Playdate Simulator" || break; sleep 0.1; done
	@for i in $$(seq 20); do \
		open -a "$(SDK)/bin/Playdate Simulator.app" $(PRODUCT) 2>/dev/null && exit 0; sleep 0.25; \
	done; echo "Could not open the Simulator"; exit 1

# Copy rec.dat from a USB-connected Playdate into recordings/<NAME>.dat.
fetch-rec:
	./tools/fetch_rec.sh $(NAME)
