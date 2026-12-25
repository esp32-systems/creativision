// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      m6502_state.c
//      Purpose :   NMOS 6502 : its state, interrupt lines and cycle table.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include "cpu6502.h"

M6502STATE m6502;

/**
 * @brief      Set the IRQ line (level : held until the device clears it).
 */
void M6502SetIRQ(bool asserted) {
    if (asserted) m6502.lines |= M6502_LINE_IRQ; else m6502.lines &= ~M6502_LINE_IRQ;
}

/**
 * @brief      An NMI (edge : taken once).
 */
void M6502NMI(void) {
    m6502.lines |= M6502_LINE_NMI;
}

/**
 * @brief      End M6502Execute() after the instruction running now.
 */
void M6502StopExecution(void) {
    m6502.lines |= M6502_LINE_STOP;
}

//
//      Base cycles of each opcode (NMOS 6502). Added when run : a page crossed by an indexed read, a
//      branch taken (and to another page).
//
#ifdef ESP_PLATFORM
#include "esp_attr.h"
DRAM_ATTR                                                                           // (Read every instruction : RAM.)
#endif
const uint8_t m6502Cycles[256] = {
//  0 1 2 3 4 5 6 7 8 9 A B C D E F
    7,6,2,8,3,3,5,5,3,2,2,2,4,4,6,6,                                                // 0x
    2,5,2,8,4,4,6,6,2,4,2,7,4,4,7,7,                                                // 1x
    6,6,2,8,3,3,5,5,4,2,2,2,4,4,6,6,                                                // 2x
    2,5,2,8,4,4,6,6,2,4,2,7,4,4,7,7,                                                // 3x
    6,6,2,8,3,3,5,5,3,2,2,2,3,4,6,6,                                                // 4x
    2,5,2,8,4,4,6,6,2,4,2,7,4,4,7,7,                                                // 5x
    6,6,2,8,3,3,5,5,4,2,2,2,5,4,6,6,                                                // 6x
    2,5,2,8,4,4,6,6,2,4,2,7,4,4,7,7,                                                // 7x
    2,6,2,6,3,3,3,3,2,2,2,2,4,4,4,4,                                                // 8x
    2,6,2,6,4,4,4,4,2,5,2,5,5,5,5,5,                                                // 9x
    2,6,2,6,3,3,3,3,2,2,2,2,4,4,4,4,                                                // Ax
    2,5,2,5,4,4,4,4,2,4,2,4,4,4,4,4,                                                // Bx
    2,6,2,8,3,3,5,5,2,2,2,2,4,4,6,6,                                                // Cx
    2,5,2,8,4,4,6,6,2,4,2,7,4,4,7,7,                                                // Dx
    2,6,2,8,3,3,5,5,2,2,2,2,4,4,6,6,                                                // Ex
    2,5,2,8,4,4,6,6,2,4,2,7,4,4,7,7,                                                // Fx
};
