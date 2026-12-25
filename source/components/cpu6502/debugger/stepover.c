// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      stepover.c
//      Purpose :   6502 debugger : where stepping over an instruction stops.
//      Date :      13th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include "common_module.h"
#include "cpu6502.h"
#include "cpu_debugger.h"
#include "debugger_local.h"

/**
 * @brief      Where step over stops : after a JSR.
 *
 * @param[in]  address  The instruction
 *
 * @return     The address after it, or -1 if it is not one.
 */
int32_t DBGStepOverAddress(uint16_t address) {
    return (dbgPeek(address) == 0x20) ? (address + 3) & 0xFFFF : -1;
}
