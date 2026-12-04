##
# @file    Makefile
# @brief   Local build and simulation of TTS V2 (not used by Wokwi)
#
# @note    make               -> build/tts.elf and build/tts.hex (avr-gcc)
#          make size          -> memory usage
#          make sim           -> runs firmware in simavr and checks task timing
#          make arduino       -> builds with arduino-cli (same as wokwi.com)
#          make wokwi         -> runs avr-gcc firmware in Wokwi and checks timing
#          make wokwi-arduino -> runs arduino-cli firmware in Wokwi and checks timing
#          make test          -> all of them
#          make clean
#
# @note    AVR_ROOT points to toolchain extracted from Ubuntu packages
#          (gcc-avr, binutils-avr, avr-libc, libsimavr-dev) without root
# @note    Wokwi targets need WOKWI_CLI_TOKEN in environment
#
# @author  Leonardo Rezende (2024102899)
# @author  Leonardo Roxo (2024101213)
# @date    04/12/2026
##

AVR_ROOT ?= $(HOME)/.local/opt/avr/usr
MCU      = atmega328p
F_CPU    = 16000000UL
SIMTIME  ?= 11.1

# simavr library location. Debian/Ubuntu packages use lib/<multiarch>
# (e.g. lib/x86_64-linux-gnu). For simavr built from source use
# make SIMAVR_LIB=/usr/local/lib LIBELF=-lelf
MULTIARCH  ?= $(shell gcc -print-multiarch 2>/dev/null)
SIMAVR_LIB ?= $(AVR_ROOT)/lib/$(MULTIARCH)
SIMAVR_INC ?= $(AVR_ROOT)/include/simavr
LIBELF     ?= -l:libelf.so.1

WOKWI    ?= $(HOME)/.wokwi/bin/wokwi-cli
ARDUINO  ?= $(HOME)/.local/opt/arduino-cli/arduino-cli
FQBN     = arduino:avr:uno

CC       = $(AVR_ROOT)/bin/avr-gcc
OBJCOPY  = $(AVR_ROOT)/bin/avr-objcopy
SIZE     = $(AVR_ROOT)/bin/avr-size
CFLAGS   = -mmcu=$(MCU) -DF_CPU=$(F_CPU) -std=gnu99 -Os -Wall -Wextra -pedantic

SRC      = main.c tt_tasks.c systick.c led.c seg7.c adc.c uart.c
HDR      = tt_tasks.h systick.h led.h seg7.h adc.h uart.h
BUILD    = build

all: $(BUILD)/tts.hex

$(BUILD)/tts.elf: $(SRC) $(HDR)
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ $(SRC)

$(BUILD)/tts.hex: $(BUILD)/tts.elf
	$(OBJCOPY) -O ihex $< $@

size: $(BUILD)/tts.elf
	$(SIZE) --mcu=$(MCU) -C $<

$(BUILD)/sim_harness: test/sim_harness.c
	mkdir -p $(BUILD)
	gcc -O2 -I$(SIMAVR_INC) -I$(SIMAVR_INC)/avr \
	    -o $@ $< $(SIMAVR_LIB)/libsimavr.a $(LIBELF) -lpthread

sim: $(BUILD)/tts.elf $(BUILD)/sim_harness
	$(BUILD)/sim_harness $(BUILD)/tts.elf $(SIMTIME)

# arduino-cli needs a folder with the same name of the .ino file
$(BUILD)/arduino/sketch.ino.elf: sketch.ino $(SRC) $(HDR)
	rm -rf $(BUILD)/sketch
	mkdir -p $(BUILD)/sketch
	cp sketch.ino $(SRC) $(HDR) $(BUILD)/sketch/
	$(ARDUINO) compile -b $(FQBN) --warnings all --build-path $(BUILD)/arduino $(BUILD)/sketch

arduino: $(BUILD)/arduino/sketch.ino.elf

# $(1) = firmware, $(2) = suffix of output files (each target has its own
# files, so make -j can run both targets at the same time)
define WOKWI_RUN
	$(WOKWI) -q --elf $(1) --diagram-file test/diagram_test.json \
	    --scenario test/wokwi_scenario.yaml --timeout 15000 \
	    --serial-log-file $(BUILD)/wokwi_$(2).log --vcd-file $(BUILD)/wokwi_$(2).vcd .
	python3 test/vcd_check.py $(BUILD)/wokwi_$(2).vcd
endef

wokwi: $(BUILD)/tts.elf
	$(call WOKWI_RUN,$<,gcc)

wokwi-arduino: $(BUILD)/arduino/sketch.ino.elf
	$(call WOKWI_RUN,$<,arduino)

test: sim wokwi wokwi-arduino

clean:
	rm -rf $(BUILD)

.PHONY: all size sim arduino wokwi wokwi-arduino test clean
