# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      Makefile
#       Purpose :   Tests the 6502 on the PC, with tests that are downloaded at fixed versions : Klaus
#                   Dormann's functional test and interrupt test (assembled here with his as65), and
#                   SingleStepTests' of each opcode, documented or not
#       Date :      25th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************

ROOT = $(abspath ../../../..)
BUILD = $(ROOT)/build/cpu6502
DORMANN_VERSION = 7954e2dbb49c469ea286070bf46cdd71aeb29e4b
STEPS_VERSION = 2f6980a2d95757486c7bee24355c360e40e2a224
DORMANN = $(BUILD)/dormann-$(DORMANN_VERSION)
STEPS = $(BUILD)/steps-$(STEPS_VERSION).bin
INTERRUPT = $(BUILD)/6502_interrupt_test.bin
CC = gcc
CFLAGS = -O2 -Wall -Wno-unused-but-set-variable -I../include
SOURCES = harness.c memory_flat.c ../src/m6502_state.c
HEADERS = ../include/m6502_execute.h ../include/m6502_ops.h ../include/cpu6502.h

all: $(BUILD)/plain $(BUILD)/fast $(DORMANN) $(INTERRUPT) $(STEPS)
	$(BUILD)/plain $(DORMANN)/bin_files/6502_functional_test.bin $(INTERRUPT) $(STEPS)
	$(BUILD)/fast $(DORMANN)/bin_files/6502_functional_test.bin $(INTERRUPT) $(STEPS)

$(DORMANN):
	mkdir -p $(BUILD)
	git clone -q https://github.com/Klaus2m5/6502_65C02_functional_tests $(DORMANN)
	git -C $(DORMANN) checkout -q $(DORMANN_VERSION)

$(STEPS): fetch6502.py
	mkdir -p $(BUILD)
	python3 fetch6502.py $(STEPS_VERSION) $@

$(INTERRUPT): $(DORMANN) ihex2bin.py
	mkdir -p $(BUILD)/as65
	cd $(BUILD)/as65 ; unzip -o -q $(DORMANN)/as65_142.zip ; chmod +x as65
	cp $(DORMANN)/6502_interrupt_test.a65 $(BUILD)/as65
	cd $(BUILD)/as65 ; ./as65 -l -m -s2 -w -h0 6502_interrupt_test.a65 >/dev/null
	python3 ihex2bin.py $(BUILD)/as65/6502_interrupt_test.hex $@

#
#       The core is built both ways : a switch, and as the CreatiVision has it (see m6502_execute.h).
#
$(BUILD)/plain: $(SOURCES) $(HEADERS)
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ $(SOURCES)

$(BUILD)/fast: $(SOURCES) $(HEADERS)
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -DTEST_HOOKS -o $@ $(SOURCES)

.PHONY: all
