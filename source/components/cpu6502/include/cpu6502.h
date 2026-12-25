// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      cpu6502.h
//      Purpose :   NMOS 6502 : its state, and the calls into it.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint8_t a,x,y,s,p;                                                              // Registers
    uint16_t pc;
    volatile uint8_t lines;                                                         // Interrupt lines, M6502_LINE_xxx
    bool jammed;                                                                    // An opcode that stops it : until a reset
    bool hold,pollI;                                                                // I has just changed : for now, an IRQ goes by pollI
    uint64_t totalCycles;                                                           // Cycles run since the reset.
} M6502STATE;

extern M6502STATE m6502;

#define M6502_LINE_IRQ        (0x01)                                                  // IRQ line asserted
#define M6502_LINE_NMI        (0x02)                                                  // NMI edge seen, not yet taken
#define M6502_LINE_STOP       (0x04)                                                  // M6502StopExecution() was called

#define M6502_P_N             (0x80)                                                  // Status register bits.
#define M6502_P_V             (0x40)
#define M6502_P_U             (0x20)                                                  // (Always 1)
#define M6502_P_B             (0x10)
#define M6502_P_D             (0x08)
#define M6502_P_I             (0x04)
#define M6502_P_Z             (0x02)
#define M6502_P_C             (0x01)

void M6502Reset(void);                                                                // In m6502_execute.h, so
int M6502Execute(int cycles);                                                         // in the application.
int M6502Disassemble(uint16_t address,uint8_t (*read)(uint16_t),char *buffer);      // One instruction : its length.
void M6502SetIRQ(bool asserted);                                                      // In the library.
void M6502NMI(void);
void M6502StopExecution(void);

extern const uint8_t m6502Cycles[256];                                                // Base cycles of each opcode
