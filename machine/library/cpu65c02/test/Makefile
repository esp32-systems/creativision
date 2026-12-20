# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      Makefile
#       Purpose :   Tests the 65C02 core on the PC with Klaus Dormann's tests, downloaded at a
#                   fixed version : the 6502 functional test, the 65C02 extended opcodes test
#                   and the interrupt test (assembled here with his as65, for a CMOS part :
#                   D_clear = 1), and times them.
#       Date :      20th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************

BUILD = build
TESTS_VERSION = 7954e2dbb49c469ea286070bf46cdd71aeb29e4b
TESTS = $(BUILD)/dormann-$(TESTS_VERSION)
INTERRUPT = $(BUILD)/6502_interrupt_test.bin
CC = gcc
CFLAGS = -O2 -Wall -I../include $(EXTRA)

all: $(BUILD)/harness $(TESTS) $(INTERRUPT)
	$(BUILD)/harness $(TESTS)/bin_files $(INTERRUPT)

$(TESTS):
	mkdir -p $(BUILD)
	git clone -q https://github.com/Klaus2m5/6502_65C02_functional_tests $(TESTS)
	git -C $(TESTS) checkout -q $(TESTS_VERSION)

$(INTERRUPT): $(TESTS) ihex2bin.py
	mkdir -p $(BUILD)/as65
	cd $(BUILD)/as65 ; unzip -o -q ../dormann-$(TESTS_VERSION)/as65_142.zip ; chmod +x as65
	sed 's/^D_clear     = 0 /D_clear     = 1 /' $(TESTS)/6502_interrupt_test.a65 >$(BUILD)/as65/6502_interrupt_test.a65
	cd $(BUILD)/as65 ; ./as65 -l -m -s2 -w -h0 6502_interrupt_test.a65 >/dev/null
	python3 ihex2bin.py $(BUILD)/as65/6502_interrupt_test.hex $@

$(BUILD)/harness: harness.c memory_flat.c ../src/c02_state.c ../include/c02_execute.h ../include/c02_ops.h ../include/cpu65c02.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ harness.c memory_flat.c ../src/c02_state.c

clean:
	rm -rf $(BUILD)

.PHONY: all clean
