// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      memory_flat.c
//      Purpose :   The 6502 core in flat 64K memory, for the tests. A write to $BFFC is the
//                  interrupt test's feedback port : bit 0 low asserts IRQ, bit 1 going low
//                  is an NMI (open collector, as the test's default set up).
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include <stdint.h>
#include <stdbool.h>
#include "cpu6502.h"

uint8_t flatMemory[0x10000];
bool feedbackPort = false;                                                          // $BFFC is the feedback port.

static void _Feedback(uint8_t data) {
    uint8_t old = flatMemory[0xBFFC];
    flatMemory[0xBFFC] = data;
    M6502SetIRQ((data & 0x01) != 0);
    if ((old & 0x02) == 0 && (data & 0x02) != 0) M6502NMI();
}

#define M6502_READ(a)         (flatMemory[a])
#define M6502_WRITE(a,d)      { if ((a) == 0xBFFC && feedbackPort) { _Feedback(d);M6502_RELOAD_LINES(); } else flatMemory[a] = (d); }
#ifdef TEST_HOOKS                                                                   // The fast
#define M6502_READ_ZP(a)      (flatMemory[a])                                         // paths, threaded, as the CreatiVision.
#define M6502_WRITE_ZP(a,d)   { flatMemory[a] = (d); }
#define M6502_READ_STACK(a)   (flatMemory[a])
#define M6502_WRITE_STACK(a,d) { flatMemory[a] = (d); }
#define M6502_LOCAL_LINES
#define M6502_THREADED
#endif
#include "m6502_execute.h"
