// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      crv_cpu.c
//      Purpose :   The CreatiVision's CPU, and what is on its bus.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      $0000-$0FFF     RAM, 1K, four times (A10 and A11 are not decoded)
//      $1000-$1FFF     The PIA : A0-A1 are the register
//      $2000-$2FFF     The video chip, read : A0 is 0 for VRAM, 1 for the status
//      $3000-$3FFF     and written : A0 is 0 for VRAM, 1 for the control port
//      $4000-$BFFF     The cartridge
//      $C000-$F7FF     Nothing : reads 0, but for the printer's status at $E801, which is never busy
//      $F800-$FFFF     The BIOS
//
//      What nothing gives when it is read is MAME's : the real machine's isn't known.
//

#include "crv_local.h"
#include "cpu6502.h"
#include "tms9918_module.h"

uint8_t crvRAM[CRV_RAM_SIZE];
#ifndef RUNTIME
#include "esp_attr.h"
DRAM_ATTR
#endif
uint8_t crvMemory[0x10000];
static uint32_t sliceDone = 0;                                                      // Cycles, since CRVExecute() began

uint64_t CRVTime(void) { return m6502.totalCycles + sliceDone; }

static uint8_t KEEPINRAM(_ReadIO)(uint32_t address) {
    if (address < 0x2000) return CRVPortsRead(address & 3);
    if (address >= 0x3000) return 0xFF;                                             // Only written
    const uint8_t v = TMSRead(address & 1);                                         // (The status : its interrupt goes.)
    M6502SetIRQ(TMSInterrupt());
    return v;
}

static void KEEPINRAM(_WriteIO)(uint32_t address,uint8_t data) {
    if (address < 0x2000) { CRVPortsWrite(address & 3,data);return; }
    if (address < 0x3000) return;                                                   // Only read
    TMSWrite(address & 1,data);
    M6502SetIRQ(TMSInterrupt());                                                    // (A register can let it through.)
}

//
//      The CPU's accesses. After the hardware's, the interrupt lines are looked at again. The cartridge and the BIOS
//      are read inline, and the rest by a call : inline too, the 6502 is 119K, and the board hasn't the room for it.
//
static uint8_t __attribute__((noinline)) KEEPINRAM(_ReadLow)(uint32_t address) {
    return address < 0x1000 ? crvRAM[address & 0x3FF] : _ReadIO(address);
}

static void __attribute__((noinline)) KEEPINRAM(_WriteLow)(uint32_t address,uint8_t data) {
    if (address < 0x1000) crvRAM[address & 0x3FF] = data;
    else if (address < 0x4000) _WriteIO(address,data);
}

#define BUS_READ(a)         ({ uint32_t _a = (a);uint8_t _v;                                \
                               if (_a >= 0x4000) _v = crvMemory[_a];                        \
                               else { _v = _ReadLow(_a);M6502_RELOAD_LINES(); }             \
                               _v; })
#define BUS_WRITE(a,d)      { _WriteLow((a),(d));M6502_RELOAD_LINES(); }
#define M6502_READ_ZP(a)    (crvRAM[a])
#define M6502_WRITE_ZP(a,d) { crvRAM[a] = (d); }
#define M6502_READ_STACK(a) (crvRAM[a])
#define M6502_WRITE_STACK(a,d) { crvRAM[a] = (d); }
#ifdef RUNTIME                                                                      // -check looks at each of them
#define M6502_READ(a)       ({ uint32_t _c = (a);if (crvChecking) CRVTestAccess(_c,false);BUS_READ(_c); })
#define M6502_WRITE(a,d)    { uint32_t _c = (a);uint8_t _w = (d);BUS_WRITE(_c,_w);if (crvChecking) CRVTestAccess(_c,true); }
#else
#define M6502_READ(a)       BUS_READ(a)
#define M6502_WRITE(a,d)    BUS_WRITE(a,d)
#endif
#define M6502_INSTRUCTION_START(done)  { sliceDone = (done); }
#define M6502_LOCAL_LINES
#define M6502_THREADED
#include "m6502_execute.h"

void CRVExecute(int cycles) {
    M6502Execute(cycles);
    sliceDone = 0;                                                                  // (They are in totalCycles now.)
}
