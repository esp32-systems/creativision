// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      bus.c
//      Purpose :   The CPU's memory and I/O (documents/spec.md section 2), and the 65C02
//                  core, compiled here with them.
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      $0000-$0FFF     RAM, 1K, repeated (A10 and A11 are not decoded)
//      $1000-$1FFF     PIA : A0-A1 the register (repeated), io.c
//      $2000-$2FFF     VDP read : A0 0 data, 1 status (repeated)
//      $3000-$3FFF     VDP write : A0 0 data, 1 control (repeated)
//      $4000-$BFFF     The cartridge, as loaded (loader.c) : $FF where it has no ROM ; $00
//                      if there is no cartridge
//      $C000-$F7FF     Nothing : $00. The printer : $E801 (status) reads $7F, not busy ;
//                      writes to $E800-$E801 are ignored
//      $F800-$FFFF     The BIOS
//
//      What nothing reads as follows MAME (documents/spec.md section 2), so that traces
//      can be compared : the real machine's open bus is not known.
//
// *******************************************************************************************

#include <string.h>

#include "crvision.h"
#include "machine.h"

static uint8_t memory[0x10000];                                                     // What the CPU reads, $4000 up.
static uint8_t ram[0x400];
static uint64_t sliceStart = 0;                                                     // When this C02Execute() began,
static uint32_t sliceDone = 0;                                                      // and the cycles run since then
#define NOW()   (sliceStart + sliceDone)                                            // when this instruction began.

void MEMClear(void) {
    memset(memory,0x00,sizeof(memory));
    memory[0xE801] = 0x7F;                                                          // The printer's status : not busy.
    memset(ram,0,sizeof(ram));
}

void MEMStore(uint16_t address,uint8_t data) {
    memory[address] = data;
}

/**
 * @brief      control.py's PEEK : memory as the CPU sees it, but I/O ($1000-$3FFF, which
 *             reading would change) as $FF.
 */
uint8_t MEMPeek(uint16_t address) {
    if (address < 0x1000) return ram[address & 0x3FF];
    return (address < 0x4000) ? 0xFF : memory[address];
}

/**
 * @brief      control.py's POKE : RAM, or the ROM's bytes (to patch them) ; not I/O.
 */
void MEMPoke(uint16_t address,uint8_t data) {
    if (address < 0x1000) ram[address & 0x3FF] = data;
    else if (address >= 0x4000) memory[address] = data;
}

/**
 * @brief      Where a byte is (the debugger's breakpoints) : NULL for I/O.
 */
uint8_t *MEMPointer(uint16_t address) {
    if (address < 0x1000) return &ram[address & 0x3FF];
    return (address < 0x4000) ? NULL : &memory[address];
}

const uint8_t *MEMGetImage(void) {
    for (int a = 0;a < 0x1000;a++) memory[a] = ram[a & 0x3FF];                      // (RAM, as it is now.)
    return memory;
}

/**
 * @brief      A read of $1000-$3FFF : the PIA, or the VDP (caught up to now first, as the
 *             CPU runs until the next line that can interrupt : see VDPNextEvent).
 */
static uint8_t KEEPINRAM(BusReadIO)(uint16_t address) {
    if (address < 0x2000) return IORead(address,NOW());                             // PIA.
    if (address < 0x3000) {                                                         // VDP : data or status. Reading the
        VDPUpdate(NOW());                                                           // status clears its interrupt.
        uint8_t v = VDPReadPort(address & 1);
        C02SetIRQ(VDPInterrupt());
        return v;
    }
    return 0xFF;                                                                    // $3000 is write only.
}

/**
 * @brief      A write to $1000-$3FFF. A VDP register write ends the CPU's run, as it can
 *             change when the next interrupt can happen.
 */
static void KEEPINRAM(BusWriteIO)(uint16_t address,uint8_t data) {
    if (address < 0x2000) { IOWrite(address,data,NOW());return; }                   // PIA.
    if (address >= 0x3000) {                                                        // VDP : data or control.
        VDPUpdate(NOW());
        VDPWritePort(address & 1,data);
        C02SetIRQ(VDPInterrupt());                                                  // (A register can enable it.)
        if (address & 1) C02StopExecution();
    }
}

//
//      The CPU's accesses : memory and RAM directly, I/O by a call (after which the
//      interrupt lines are read again). Page 0 and the stack are always RAM.
//
#define BUS_READ(a)         ({ uint32_t _a = (a);uint8_t _v;                                \
                               if (_a >= 0x4000) _v = memory[_a];                           \
                               else if (_a < 0x1000) _v = ram[_a & 0x3FF];                  \
                               else { _v = BusReadIO(_a);C02_RELOAD_LINES(); }              \
                               _v; })
#define BUS_WRITE(a,d)      { uint32_t _a = (a);                                            \
                              if (_a < 0x1000) ram[_a & 0x3FF] = (d);                       \
                              else if (_a < 0x4000) { BusWriteIO(_a,(d));C02_RELOAD_LINES(); } }
#define C02_READ_ZP(a)      (ram[a])
#define C02_WRITE_ZP(a,d)   { ram[a] = (d); }
#define C02_READ_STACK(a)   (ram[a])
#define C02_WRITE_STACK(a,d) { ram[a] = (d); }
#ifdef RUNTIME                                                                      // -check (the PC) : every access and
#define C02_READ(a)         ({ uint32_t _c = (a);if (checking) CHKAccess(_c,false);BUS_READ(_c); })
#define C02_WRITE(a,d)      { uint32_t _c = (a);uint8_t _d = (d);BUS_WRITE(_c,_d);if (checking) CHKAccess(_c,true); }
#define C02_INSTRUCTION_START(done)  { sliceDone = (done);if (checking) CHKInstruction(pc); }
#else                                                                               // instruction start to check.c.
#define C02_READ(a)         BUS_READ(a)
#define C02_WRITE(a,d)      BUS_WRITE(a,d)
#define C02_FETCH(a)        ({ uint32_t _f = (a);(_f >= 0x4000) ? memory[_f] : BUS_READ(_f); })
#define C02_INSTRUCTION_START(done)  { sliceDone = (done); }
#endif
#define C02_LOCAL_LINES
#define C02_THREADED
#include "c02_execute.h"

/**
 * @brief      Run the CPU from 'start' for at least 'cycles' cycles.
 *
 * @return     The cycles run.
 */
int BUSExecute(uint64_t start,int cycles) {
    sliceStart = start;sliceDone = 0;
    return C02Execute(cycles);
}
