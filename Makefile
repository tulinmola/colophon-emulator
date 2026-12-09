CC ?= cc
CFLAGS = -std=c99 -Wall -Wextra -Werror -O2 -g
BUILD = build

Z80_C = src/z80.c
MONITOR_C = src/monitor.c
KEYBOARD_C = src/keyboard.c
TAPE_C = src/tape.c
TZX_C = src/tzx.c
AY38910_C = src/ay38910.c
SHARED_C = $(Z80_C) $(MONITOR_C) $(KEYBOARD_C) $(TAPE_C) $(TZX_C) $(AY38910_C)

CRTC_C = src/crtc.c
GATE_ARRAY_C = src/gate_array.c
PPI_C = src/ppi.c
UPD765_C = src/upd765.c
DRIVE_C = src/drive.c
FLOPPY_C = src/floppy.c src/dsk.c
CPC_C = src/cpc.c
CPC_SNAPSHOT_C = src/cpc_snapshot.c
CPC_OWN_C = $(CRTC_C) $(GATE_ARRAY_C) $(PPI_C) $(UPD765_C) $(DRIVE_C) $(FLOPPY_C) $(CPC_C) \
            $(CPC_SNAPSHOT_C)
CPC_CORE_C = $(SHARED_C) $(CPC_OWN_C)

ULA_C = src/ula.c
SPECTRUM_C = src/spectrum.c
SPECTRUM_SNAPSHOT_C = src/spectrum_snapshot.c
INFLATE_C = src/inflate.c
SPECTRUM_OWN_C = $(ULA_C) $(SPECTRUM_C) $(SPECTRUM_SNAPSHOT_C) $(INFLATE_C)
SPECTRUM_CORE_C = $(SHARED_C) $(SPECTRUM_OWN_C)

# A host that offers a choice of machines links every one of them.
ALL_CORES_C = $(SHARED_C) $(CPC_OWN_C) $(SPECTRUM_OWN_C)

PNG_C = cli/png.c
WAV_C = cli/wav.c
CLI_C = cli/main.c

# The line art docs/ shows, drawn from the machines.
DIAGRAMS_C = tools/diagrams.c

# What every host compiles and the machine never sees.
RESAMPLER_C = lib/resampler.c

Z80_TEST_C = test/z80_test.c
CRTC_TEST_C = test/crtc_test.c
GATE_ARRAY_TEST_C = test/gate_array_test.c
MONITOR_TEST_C = test/monitor_test.c
PPI_TEST_C = test/ppi_test.c
AY38910_TEST_C = test/ay38910_test.c
KEYBOARD_TEST_C = test/keyboard_test.c
TAPE_TEST_C = test/tape_test.c
TZX_TEST_C = test/tzx_test.c
INFLATE_TEST_C = test/inflate_test.c
ULA_TEST_C = test/ula_test.c
FLOPPY_TEST_C = test/floppy_test.c
DRIVE_TEST_C = test/drive_test.c
UPD765_TEST_C = test/upd765_test.c
PNG_TEST_C = test/png_test.c test/png_read.c
WAV_TEST_C = test/wav_test.c
RESAMPLER_TEST_C = test/resampler_test.c
COMMAND_LINE_TEST_C = test/command_line_test.c test/png_read.c
CPC_TEST_C = test/cpc_test.c
CPC_SNAPSHOT_TEST_C = test/cpc_snapshot_test.c
CPC_TIMING_TEST_C = test/cpc_timing_test.c
CPC_FIRMWARE_TEST_C = test/cpc_firmware_test.c
SPECTRUM_TEST_C = test/spectrum_test.c
SPECTRUM_TIMING_TEST_C = test/spectrum_timing_test.c
SPECTRUM_INTERRUPT_TEST_C = test/spectrum_interrupt_test.c
SPECTRUM_SNAPSHOT_TEST_C = test/spectrum_snapshot_test.c
SPECTRUM_FIRMWARE_TEST_C = test/spectrum_firmware_test.c
SPECTRUM_PROGRAMS_TEST_C = test/spectrum_programs_test.c
SHAKER_TEST_C = test/shaker_test.c test/shaker_trace.c
DEMO_TEST_C = test/demo_test.c
BENCH_C = test/bench.c
Z80_SINGLE_STEP_C = test/z80_single_step_test.c test/json.c
Z80_EXERCISER_C = test/z80_exerciser_test.c

# Taken by wildcard so a file cannot be added and left out of the formatter
# or the linter.
HEADERS = $(wildcard src/*.h) $(wildcard lib/*.h) $(wildcard cli/*.h) $(wildcard test/*.h)
SOURCES = $(wildcard src/*.c) $(wildcard lib/*.c) $(wildcard cli/*.c) $(wildcard test/*.c) \
          $(wildcard tools/*.c)

SINGLE_STEP_DATA = test/data/SingleStepTests/z80/v1
EXERCISER_DATA = test/data/ZEXALL
# Groups of the exerciser to run by default; 0 runs all 67, which takes a while.
EXERCISER_GROUPS ?= 12

# Which of Shaker's modules to walk, and which group of one. MODULE=E runs
# that module alone; MODULE=E GROUP=6 runs one group of it and keeps the
# beam path of every screen it draws, which is a megabyte apiece. A group
# needs the module it belongs to. SHAKER_TRACE=prefix in the environment
# writes what each group does as it does it; test/shaker_trace.h has the rest.
MODULE ?=
GROUP ?=

# Which of Shaker's versions to walk, each against records of its own: 27, or
# 26 before it, the version Shakerland's photographs of real machines show
# wherever their text tells the two apart.
SHAKER ?= 27
ifeq ($(filter $(SHAKER),26 27),)
$(error SHAKER=$(SHAKER) names no version this tier walks; it walks 26 and 27)
endif

# Frames of the demo the benchmark plays; empty takes its own default.
BENCH_FRAMES ?=

# Frames of the demo the software tier plays; empty takes the whole demo,
# which is what the record holds.
DEMO_FRAMES ?=

# Which CRTC the machine is built with, which decides what Shaker runs and the
# record each tier is set against. Only type 0 behaves as itself here; CRTC=N
# builds a machine a program names a type N and runs the groups that belong to
# one. Every type has a Shaker record under each version, and types 0 and 1
# have a demo record; test-demos on any other type plays the whole demo and
# then fails, finding no record to set it against.
CRTC ?= 0
ifeq ($(filter $(CRTC),0 1 2 3 4),)
$(error CRTC=$(CRTC) names no CRTC; the types are 0 to 4)
endif

OBJDUMP ?= objdump
CLANG_FORMAT ?= $(shell command -v clang-format 2>/dev/null || echo xcrun clang-format)
CLANG_TIDY ?= $(shell command -v clang-tidy 2>/dev/null || command -v /opt/homebrew/opt/llvm/bin/clang-tidy 2>/dev/null || echo clang-tidy)

all: $(BUILD)/emulator $(BUILD)/diagrams $(BUILD)/z80_test $(BUILD)/tape_test $(BUILD)/tzx_test $(BUILD)/inflate_test $(BUILD)/crtc_test $(BUILD)/gate_array_test $(BUILD)/monitor_test $(BUILD)/ppi_test $(BUILD)/ay38910_test $(BUILD)/keyboard_test $(BUILD)/ula_test $(BUILD)/spectrum_test $(BUILD)/spectrum_snapshot_test $(BUILD)/spectrum_timing_test $(BUILD)/spectrum_interrupt_test $(BUILD)/cpc_test $(BUILD)/cpc_timing_test $(BUILD)/cpc_snapshot_test $(BUILD)/floppy_test $(BUILD)/drive_test $(BUILD)/upd765_test $(BUILD)/png_test $(BUILD)/wav_test $(BUILD)/resampler_test $(BUILD)/command_line_test $(BUILD)/z80_single_step_test $(BUILD)/z80_exerciser_test $(BUILD)/cpc_firmware_test $(BUILD)/spectrum_firmware_test $(BUILD)/spectrum_programs_test $(BUILD)/shaker_test $(BUILD)/demo_test $(BUILD)/bench

# Each source compiles once, to an object every binary naming it links.
# Beside each object the compiler lists the project's headers it read, so an
# edit to one recompiles what read it.
OBJECTS_OF = $(patsubst %.c,$(BUILD)/%.o,$(1))

$(BUILD)/%.o: %.c $(BUILD)/flags
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP $(INCLUDES) -c $< -o $@

# What a source may include beyond its own directory: the core and lib/
# nothing, the command line those two, the tests all three.
$(BUILD)/src/%.o $(BUILD)/lib/%.o: INCLUDES =
$(BUILD)/cli/%.o: INCLUDES = -Isrc -Ilib
$(BUILD)/tools/%.o: INCLUDES = -Isrc
$(BUILD)/test/%.o: INCLUDES = -Isrc -Ilib -Icli

# The compiler and its flags, in a file rewritten only when they change, so
# that a build with different ones recompiles every object rather than mix
# the two.
COMPILER_AND_FLAGS_QUOTED = '$(subst ','\'',$(CC) $(CFLAGS))'

$(BUILD)/flags: FORCE
	@mkdir -p $(BUILD)
	@printf '%s\n' $(COMPILER_AND_FLAGS_QUOTED) | cmp -s - $@ || printf '%s\n' $(COMPILER_AND_FLAGS_QUOTED) > $@

FORCE:

# After the all rule: make's default is the first target it reads, and these
# files name targets of their own.
-include $(patsubst %.c,$(BUILD)/%.d,$(SOURCES))

# The command line. The core allocates nothing and does no I/O; everything
# that does lives in cli/.
$(BUILD)/emulator: $(call OBJECTS_OF,$(ALL_CORES_C) $(RESAMPLER_C) $(PNG_C) $(WAV_C) $(CLI_C))
	$(CC) $(CFLAGS) $^ -lm -o $@

$(BUILD)/diagrams: $(call OBJECTS_OF,$(ALL_CORES_C) $(DIAGRAMS_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/z80_test: $(call OBJECTS_OF,$(Z80_C) $(Z80_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/crtc_test: $(call OBJECTS_OF,$(CRTC_C) $(CRTC_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/gate_array_test: $(call OBJECTS_OF,$(GATE_ARRAY_C) $(GATE_ARRAY_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/monitor_test: $(call OBJECTS_OF,$(MONITOR_C) $(MONITOR_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/ppi_test: $(call OBJECTS_OF,$(PPI_C) $(PPI_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/ay38910_test: $(call OBJECTS_OF,$(AY38910_C) $(AY38910_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/keyboard_test: $(call OBJECTS_OF,$(KEYBOARD_C) $(KEYBOARD_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/tape_test: $(call OBJECTS_OF,$(TAPE_C) $(TAPE_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/tzx_test: $(call OBJECTS_OF,$(TZX_C) $(TZX_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/inflate_test: $(call OBJECTS_OF,$(INFLATE_C) $(INFLATE_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/bench: $(call OBJECTS_OF,$(CPC_CORE_C) $(BENCH_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/demo_test: $(call OBJECTS_OF,$(CPC_CORE_C) $(PNG_C) $(DEMO_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/shaker_test: $(call OBJECTS_OF,$(CPC_CORE_C) $(PNG_C) $(SHAKER_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/ula_test: $(call OBJECTS_OF,$(ULA_C) $(ULA_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/spectrum_test: $(call OBJECTS_OF,$(SPECTRUM_CORE_C) $(SPECTRUM_TEST_C))
	$(CC) $(CFLAGS) $^ -lm -o $@

$(BUILD)/spectrum_snapshot_test: $(call OBJECTS_OF,$(SPECTRUM_CORE_C) $(SPECTRUM_SNAPSHOT_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/cpc_test: $(call OBJECTS_OF,$(CPC_CORE_C) $(CPC_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/cpc_firmware_test: $(call OBJECTS_OF,$(CPC_CORE_C) $(CPC_FIRMWARE_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/spectrum_firmware_test: $(call OBJECTS_OF,$(SPECTRUM_CORE_C) $(SPECTRUM_FIRMWARE_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/spectrum_programs_test: $(call OBJECTS_OF,$(SPECTRUM_CORE_C) $(SPECTRUM_PROGRAMS_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/spectrum_interrupt_test: $(call OBJECTS_OF,$(SPECTRUM_CORE_C) $(SPECTRUM_INTERRUPT_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/spectrum_timing_test: $(call OBJECTS_OF,$(SPECTRUM_CORE_C) $(SPECTRUM_TIMING_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/cpc_timing_test: $(call OBJECTS_OF,$(CPC_CORE_C) $(CPC_TIMING_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/cpc_snapshot_test: $(call OBJECTS_OF,$(CPC_CORE_C) $(CPC_SNAPSHOT_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/floppy_test: $(call OBJECTS_OF,$(FLOPPY_C) $(FLOPPY_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/drive_test: $(call OBJECTS_OF,$(FLOPPY_C) $(DRIVE_C) $(DRIVE_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/upd765_test: $(call OBJECTS_OF,$(FLOPPY_C) $(DRIVE_C) $(UPD765_C) $(UPD765_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/png_test: $(call OBJECTS_OF,$(PNG_C) $(INFLATE_C) $(PNG_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

# Links no machine: it runs the command line's own binary, which the fast tier
# builds for it.
$(BUILD)/command_line_test: $(call OBJECTS_OF,$(INFLATE_C) $(COMMAND_LINE_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/wav_test: $(call OBJECTS_OF,$(WAV_C) $(WAV_TEST_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/resampler_test: $(call OBJECTS_OF,$(RESAMPLER_C) $(RESAMPLER_TEST_C))
	$(CC) $(CFLAGS) $^ -lm -o $@

$(BUILD)/z80_single_step_test: $(call OBJECTS_OF,$(Z80_C) $(Z80_SINGLE_STEP_C))
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/z80_exerciser_test: $(call OBJECTS_OF,$(Z80_C) $(Z80_EXERCISER_C))
	$(CC) $(CFLAGS) $^ -o $@

# The fast tier: hermetic, no network, runs on every change.
test: sources-agree no-shared-variables docs-check $(BUILD)/z80_test $(BUILD)/crtc_test $(BUILD)/gate_array_test $(BUILD)/monitor_test $(BUILD)/ppi_test $(BUILD)/ay38910_test $(BUILD)/keyboard_test $(BUILD)/tape_test $(BUILD)/tzx_test $(BUILD)/inflate_test $(BUILD)/ula_test $(BUILD)/spectrum_test $(BUILD)/spectrum_snapshot_test $(BUILD)/spectrum_timing_test $(BUILD)/spectrum_interrupt_test $(BUILD)/cpc_test $(BUILD)/cpc_timing_test $(BUILD)/cpc_snapshot_test $(BUILD)/floppy_test $(BUILD)/drive_test $(BUILD)/upd765_test $(BUILD)/png_test $(BUILD)/wav_test $(BUILD)/resampler_test $(BUILD)/emulator $(BUILD)/command_line_test
	@$(BUILD)/z80_test
	@$(BUILD)/crtc_test
	@$(BUILD)/gate_array_test
	@$(BUILD)/monitor_test
	@$(BUILD)/ppi_test
	@$(BUILD)/ay38910_test
	@$(BUILD)/keyboard_test
	@$(BUILD)/tape_test
	@$(BUILD)/tzx_test
	@$(BUILD)/inflate_test
	@$(BUILD)/ula_test
	@$(BUILD)/spectrum_test
	@$(BUILD)/spectrum_snapshot_test
	@$(BUILD)/spectrum_timing_test
	@$(BUILD)/spectrum_interrupt_test
	@$(BUILD)/cpc_test
	@$(BUILD)/cpc_timing_test
	@$(BUILD)/cpc_snapshot_test
	@$(BUILD)/floppy_test
	@$(BUILD)/drive_test
	@$(BUILD)/upd765_test
	@$(BUILD)/png_test $(BUILD)/png_test_output.png
	@$(BUILD)/wav_test $(BUILD)/wav_test_output.wav
	@$(BUILD)/resampler_test
	@mkdir -p $(BUILD)/command_line
	@$(BUILD)/command_line_test $(BUILD)/emulator $(BUILD)/command_line

# Every source the build names, against every source there is. The build's
# lists are hand-written and the formatter's are a wildcard, so without this a
# new file is formatted and linted and built into nothing, silently.
BUILT_C = $(ALL_CORES_C) $(RESAMPLER_C) $(PNG_C) $(WAV_C) $(CLI_C) $(DIAGRAMS_C) \
          $(Z80_TEST_C) $(CRTC_TEST_C) $(GATE_ARRAY_TEST_C) $(MONITOR_TEST_C) $(PPI_TEST_C) \
          $(AY38910_TEST_C) $(KEYBOARD_TEST_C) $(TAPE_TEST_C) $(TZX_TEST_C) $(INFLATE_TEST_C) $(ULA_TEST_C) \
          $(FLOPPY_TEST_C) $(DRIVE_TEST_C) $(UPD765_TEST_C) $(PNG_TEST_C) $(WAV_TEST_C) \
          $(RESAMPLER_TEST_C) $(COMMAND_LINE_TEST_C) $(CPC_TEST_C) \
          $(CPC_SNAPSHOT_TEST_C) $(CPC_TIMING_TEST_C) $(CPC_FIRMWARE_TEST_C) \
          $(SPECTRUM_TEST_C) $(SPECTRUM_SNAPSHOT_TEST_C) $(SPECTRUM_TIMING_TEST_C) \
          $(SPECTRUM_INTERRUPT_TEST_C) \
          $(SPECTRUM_FIRMWARE_TEST_C) $(SPECTRUM_PROGRAMS_TEST_C) $(SHAKER_TEST_C) $(DEMO_TEST_C) $(BENCH_C) \
          $(Z80_SINGLE_STEP_C) $(Z80_EXERCISER_C)

sources-agree:
	@mkdir -p $(BUILD)
	@printf '%s\n' $(BUILT_C) | sort -u > $(BUILD)/.built
	@printf '%s\n' $(SOURCES) | sort -u > $(BUILD)/.present
	@diff $(BUILD)/.built $(BUILD)/.present || \
	  { echo "the build's lists and the sources on disk disagree"; exit 1; }

# The pages under docs/, held to what a reader can follow: no paragraph or
# page past its length, every link, heading and picture named found where it
# is named, and no two siblings in one place. Then every C example on a page
# compiled against the headers, so a signature cannot change under one.
DOCS = $(sort $(shell find docs -name '*.md'))
DOCS_PICTURES = $(sort $(shell find docs -name '*.png' -o -name '*.svg'))

docs-check:
	@mkdir -p $(BUILD)
	@LC_ALL=C awk -v pictures="$(DOCS_PICTURES)" -f tools/docs-check.awk $(DOCS)
	@LC_ALL=C awk -f tools/docs-examples.awk $(DOCS) > $(BUILD)/docs_examples.c
	@$(CC) $(CFLAGS) -Wno-unused-variable -Isrc -Itest -fsyntax-only $(BUILD)/docs_examples.c

# No object of the core's may hold a variable that is not constant: every
# machine in the process would share it, and one might write it while another
# read.
# The objects are looked at only in a build whose CFLAGS are the ones at the
# head of this file and whose CC carries no flags of its own: other flags may
# have the compiler put variables of its own in an object, as -fsanitize does,
# or keep the core's out of it, as -flto does.
no-shared-variables: $(call OBJECTS_OF,$(wildcard src/*.c))
ifeq ($(origin CFLAGS)$(filter -%,$(CC)),file)
	@LC_ALL=C $(OBJDUMP) -h -t $^ | awk -v expected=$(words $^) -f tools/shared-variables.awk
else
	@echo "no-shared-variables: skipped; it reads only objects built with the CFLAGS at the head of the Makefile and a CC without flags"
endif

# The fast tier again with the sanitizers on. A read past the end of an image
# is the kind of fault a passing test cannot see, so the guards against one
# are graded here or nowhere.
SANITIZERS = -fsanitize=address,undefined -fno-sanitize-recover=all

test-sanitized:
	@$(MAKE) --no-print-directory test BUILD=$(BUILD)/sanitized \
	  CFLAGS="$(filter-out -O2,$(CFLAGS)) -O1 $(SANITIZERS)"

# The firmware images, fetched and pinned by hash. Needed to run a machine,
# not to build one or to test the parts.
roms:
	@sh tools/fetch-roms.sh

# Every disc image the tiers read, fetched and pinned by hash like the
# firmware.
discs:
	@sh tools/fetch-discs.sh

# Every program the tiers use, tapes and snapshots, likewise.
programs:
	@sh tools/fetch-programs.sh

# The machine tier: the real firmware, booted and typed at, and a real disc
# catalogued. Needs the ROM and disc images, so it fetches them first.
test-firmware: $(BUILD)/cpc_firmware_test $(BUILD)/spectrum_firmware_test
	@sh tools/fetch-roms.sh
	@sh tools/fetch-discs.sh shaker27.dsk
	@$(BUILD)/cpc_firmware_test roms test/data/discs
	@$(BUILD)/spectrum_firmware_test roms

# The pictures the documentation shows, taken afresh by the command line,
# and its diagrams, drawn afresh from the parts they show. They are
# committed, so run this after a change that moves what a machine draws or
# does and look at what moved.
figures: $(BUILD)/emulator $(BUILD)/diagrams
	@sh tools/fetch-roms.sh
	@sh tools/figures.sh $(BUILD)/emulator roms .
	@$(BUILD)/diagrams roms .

# And the check that they were: every picture taken again and held, byte for
# byte, to the one beside its page, and no picture under docs/ that was not
# taken so.
test-figures: $(BUILD)/emulator $(BUILD)/diagrams
	@sh tools/fetch-roms.sh
	@rm -rf $(BUILD)/figures
	@sh tools/figures.sh $(BUILD)/emulator roms $(BUILD)/figures
	@$(BUILD)/diagrams roms $(BUILD)/figures
	@(cd $(BUILD)/figures && find docs -name '*.png' -o -name '*.svg' | sort) > $(BUILD)/figures/.taken
	@find docs -name '*.png' -o -name '*.svg' | sort > $(BUILD)/figures/.kept
	@diff $(BUILD)/figures/.taken $(BUILD)/figures/.kept || \
	  { echo "the pictures make figures makes (<) and the pictures under docs/ (>) are not the same ones"; exit 1; }
	@for picture in $$(cat $(BUILD)/figures/.kept); do \
		cmp -s $(BUILD)/figures/$$picture $$picture || \
		  { echo "$$picture is not what the machine draws today; make figures takes it again"; exit 1; }; \
	done
	@echo "figures: $$(find $(BUILD)/figures/docs -name '*.png' -o -name '*.svg' | wc -l | tr -d ' ') pictures, as the machines draw them"

# Programs written by others to test a Spectrum's timing, each judged by
# what a real machine showed: on the 48K Floating Spy's floating bus self
# test, a suite of timing tests, the border and screen tests a table of
# measurements records, and an interrupt test held to photographs of two
# 48Ks, from its tape and its .z80; on the +2 that self test again, two
# programs held to photographs of a grey +2, and a screen switch held to a
# recorded run. And a +3's .z80, which the +2 must refuse.
test-spectrum-programs: $(BUILD)/spectrum_programs_test
	@sh tools/fetch-roms.sh
	@sh tools/fetch-programs.sh
	@$(BUILD)/spectrum_programs_test roms test/data/programs

# Shaker: Longshot's CRTC acid tests, walked module by module, and what they
# said set against the copy on record in test/, one to a version and a type.
# Passing means nothing moved, and not that the machine is right: most groups
# state their verdict in a picture, and a group is graded only once its
# convention has been read off its own output.
test-shaker: $(BUILD)/shaker_test
	@sh tools/fetch-roms.sh
	@sh tools/fetch-discs.sh shaker$(SHAKER).dsk
	@mkdir -p $(BUILD)/shaker$(SHAKER)/crtc$(CRTC)
	@$(BUILD)/shaker_test roms test/data/discs $(BUILD)/shaker$(SHAKER)/crtc$(CRTC) test/shaker$(SHAKER)-scoreboard-crtc$(CRTC).txt "$(MODULE)" "$(GROUP)" "$(CRTC)" "$(SHAKER)"

# The software tier: a demo played from end to end, every frame kept at the
# monitor's retrace and hashed. It grades nothing — it says whether anything
# the machine draws has moved since a human last set those frames against a
# capture of the demo on real hardware. DEMO_FRAMES shortens a run for a
# quick look; the record is written from a whole one.
test-demos: $(BUILD)/demo_test
	@sh tools/fetch-roms.sh
	@sh tools/fetch-discs.sh batman-forever.dsk
	@mkdir -p $(BUILD)/demos/crtc$(CRTC)
	@$(BUILD)/demo_test roms test/data/discs $(BUILD)/demos/crtc$(CRTC) test/demo-batman-forever-crtc$(CRTC).txt "$(CRTC)" "$(DEMO_FRAMES)"

# How fast the machine runs, on the demo the tier above plays. It asserts
# nothing: a speed is worth the machine it was measured on, and what it is
# for is the before and after of one change. BENCH_FRAMES shortens it.
bench: $(BUILD)/bench
	@sh tools/fetch-roms.sh
	@sh tools/fetch-discs.sh batman-forever.dsk
	@$(BUILD)/bench roms test/data/discs "$(BENCH_FRAMES)"

# The conformance tier: the complete SingleStepTests corpus, fetched on first
# use. Run it before committing anything that touches the CPU.
test-single-step: $(BUILD)/z80_single_step_test
	@sh tools/fetch-tests.sh
	@$(BUILD)/z80_single_step_test $(SINGLE_STEP_DATA)/*.json

# The acceptance tier: a real program exercising the CPU for hours of its own
# time. EXERCISER_GROUPS=0 runs every group.
test-exerciser: $(BUILD)/z80_exerciser_test
	@sh tools/fetch-exerciser.sh
	@$(BUILD)/z80_exerciser_test $(EXERCISER_DATA)/zexdoc.com $(EXERCISER_GROUPS)
	@$(BUILD)/z80_exerciser_test $(EXERCISER_DATA)/zexall.com $(EXERCISER_GROUPS)

# Every record the tiers keep, whatever the command line asked for — each
# version on each CRTC, and the whole demo on both types that have a record of
# it — run from the loops below rather than as prerequisites, because make
# runs a target once, and one already named on the command line would stand
# for its record with whatever values that command line gave it. A variable
# given there reaches every make below this one, so each is named again where
# the loops call them.
test-all: test test-sanitized test-firmware test-figures test-spectrum-programs test-single-step test-exerciser
	@for version in 27 26; do \
		for type in 0 1 2 3 4; do \
			$(MAKE) --no-print-directory test-shaker SHAKER=$$version CRTC=$$type MODULE= GROUP= || exit 1; \
		done; \
	done
	@for type in 0 1; do \
		$(MAKE) --no-print-directory test-demos CRTC=$$type DEMO_FRAMES= || exit 1; \
	done

format:
	$(CLANG_FORMAT) -i $(SOURCES) $(HEADERS)

format-check:
	$(CLANG_FORMAT) --dry-run --Werror $(SOURCES) $(HEADERS)

lint:
	$(CLANG_TIDY) $(SOURCES) -- $(CFLAGS) -Isrc -Ilib -Icli -Itest

clean:
	rm -rf $(BUILD)

.PHONY: all roms discs programs figures test-figures sources-agree no-shared-variables docs-check FORCE bench test test-sanitized test-firmware test-spectrum-programs test-shaker test-demos test-single-step test-exerciser test-all format format-check lint clean
