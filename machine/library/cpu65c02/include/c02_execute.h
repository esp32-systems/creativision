// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      c02_execute.h
//      Purpose :   WDC 65C02 CPU emulation core (with the Rockwell bit instructions, WAI
//                  and STP), as in the Commander X16.
//      Date :      13th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
//      Decimal mode follows MAME's m65c02 (N and Z from the result, as the 65C02).
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Like the 4510's cpu_execute.h, this is included by ONE C file of the application,
//      after defining how memory is read and written, so the accesses are compiled inline :
//
//          #define C02_READ(address)       ...     (address is uint16_t, gives uint8_t)
//          #define C02_WRITE(address,data) ...     (address is uint16_t, data is uint8_t)
//          #include "c02_execute.h"
//
//      Optionally C02_FETCH(address), for the instruction bytes (defaults to C02_READ).
//      Optionally C02_INSTRUCTION_START(done), called before each instruction with the cycles
//      this C02Execute() has run so far, so the application knows when an access happens.
//
//      For speed (added for creativision-plus), optionally :
//
//          C02_READ_ZP(a), C02_WRITE_ZP(a,d)   page 0 (zero page operands and pointers)
//          C02_READ_STACK(a), C02_WRITE_STACK(a,d)     page 1 (the stack)
//                  default to C02_READ and C02_WRITE ; where these are plain RAM they can
//                  skip the bus's decoding.
//          C02_LOCAL_LINES     the interrupt lines are kept in a local, read at the start
//                  and when the application's C02_READ / C02_WRITE call C02_RELOAD_LINES()
//                  (after an access that can change them) : not read from c02 every
//                  instruction. C02SetIRQ() etc. from outside are seen at the next call.
//          C02_THREADED        a computed goto to each opcode (GCC), each with its own
//                  dispatch, instead of a switch.
//
//      The opcodes are in c02_ops.h, a C02_OP(opcode,code) each.
//
//      This defines C02Reset() and C02Execute(). The macros must not use c02 : while
//      C02Execute() runs the registers are held in locals.
//

#pragma once

#include "cpu65c02.h"

#ifndef C02_READ
#error "Define C02_READ(address) before including c02_execute.h"
#endif
#ifndef C02_WRITE
#error "Define C02_WRITE(address,data) before including c02_execute.h"
#endif
#ifndef C02_FETCH
#define C02_FETCH(address)  C02_READ(address)
#endif
#ifndef KEEPINRAM
#define KEEPINRAM(f)        f
#endif

#define C02_RELOAD_LINES()  ((void)0)                                                // (In C02Execute : see there.)

static inline __attribute__((always_inline)) uint32_t _C02Read16(uint16_t addr) {
    uint32_t low = C02_READ(addr);
    return low | (C02_READ((uint16_t)(addr+1)) << 8);
}

static inline __attribute__((always_inline)) uint32_t _C02Fetch16(uint16_t addr) {
    uint32_t low = C02_FETCH(addr);
    return low | (C02_FETCH((uint16_t)(addr+1)) << 8);
}

/**
 * @brief      Reset : interrupts masked, decimal off, the PC from the vector at $FFFC.
 */
void C02Reset(void) {
    c02.a = c02.x = c02.y = 0;
    c02.s = 0xFD;
    c02.p = C02_P_U | C02_P_I;
    c02.lines = 0;
    c02.waiting = c02.stopped = false;
    c02.totalCycles = 0;
    c02.pc = _C02Read16(0xFFFC);
}

#define RD(ad)          ((uint32_t)C02_READ((uint16_t)(ad)))
#define WR(ad,d)        C02_WRITE((uint16_t)(ad),(uint8_t)(d))
#define RD16(ad)        _C02Read16((uint16_t)(ad))
#ifdef C02_READ_ZP
#define RDZ(ad)         ((uint32_t)C02_READ_ZP((uint8_t)(ad)))
#define WRZ(ad,d)       C02_WRITE_ZP((uint8_t)(ad),(uint8_t)(d))
#else
#define RDZ(ad)         RD(ad)
#define WRZ(ad,d)       WR(ad,d)
#endif
#ifdef C02_READ_STACK
#define RDS(ad)         ((uint32_t)C02_READ_STACK(ad))
#define WRS(ad,d)       C02_WRITE_STACK(ad,(uint8_t)(d))
#else
#define RDS(ad)         RD(ad)
#define WRS(ad,d)       WR(ad,d)
#endif
#define FETCH(ad)       ((uint32_t)C02_FETCH((uint16_t)(ad)))
#define FETCH16(ad)     _C02Fetch16((uint16_t)(ad))

//
//      Flags held separately : N is bit 7 of fN, Z is set if fZ is zero, the others 0 or 1.
//
#define GETP()          ((fN & 0x80) | (fV << 6) | C02_P_U | (fD << 3) | (fI << 2) | ((fZ == 0) << 1) | fC)
#define SETP(n)         { uint32_t _p = (n); fN = _p; fV = (_p >> 6) & 1; fD = (_p >> 3) & 1; \
                          fI = (_p >> 2) & 1; fZ = !(_p & C02_P_Z); fC = _p & 1; }
#define NZ(n)           { fN = fZ = (n); }

//
//      Addressing modes : set ea, step the PC. The indexed reads add a cycle if they cross
//      a page (PAGE).
//
#define PAGE(b,e)       opCycles += (((b) ^ (e)) >> 8) & 1
#define EA_ZP           { ea = FETCH(pc); pc++; }
#define EA_ZPX          { ea = (FETCH(pc) + x) & 0xFF; pc++; }
#define EA_ZPY          { ea = (FETCH(pc) + y) & 0xFF; pc++; }
#define EA_ABS          { ea = FETCH16(pc); pc += 2; }
#define EA_ABSX         { uint32_t _b = FETCH16(pc); pc += 2; ea = (_b + x) & 0xFFFF; PAGE(_b,ea); }
#define EA_ABSY         { uint32_t _b = FETCH16(pc); pc += 2; ea = (_b + y) & 0xFFFF; PAGE(_b,ea); }
#define EA_ABSXW        { ea = (FETCH16(pc) + x) & 0xFFFF; pc += 2; }                // (writes : no extra)
#define EA_ABSYW        { ea = (FETCH16(pc) + y) & 0xFFFF; pc += 2; }
#define EA_ZPXI         { uint32_t _z = (FETCH(pc) + x) & 0xFF; pc++;                                       \
                          ea = RDZ(_z) | (RDZ((_z + 1) & 0xFF) << 8); }
#define EA_ZPI          { uint32_t _z = FETCH(pc); pc++;                                                    \
                          ea = RDZ(_z) | (RDZ((_z + 1) & 0xFF) << 8); }
#define EA_ZPIY         { uint32_t _z = FETCH(pc); pc++;                                                    \
                          uint32_t _b = RDZ(_z) | (RDZ((_z + 1) & 0xFF) << 8);                              \
                          ea = (_b + y) & 0xFFFF; PAGE(_b,ea); }
#define EA_ZPIYW        { uint32_t _z = FETCH(pc); pc++;                                                    \
                          ea = ((RDZ(_z) | (RDZ((_z + 1) & 0xFF) << 8)) + y) & 0xFFFF; }

//
//      The stack, page 1.
//
#define PUSH(n)         { WRS(0x100 | s,(n)); s = (s - 1) & 0xFF; }
#define POP(r)          { s = (s + 1) & 0xFF; r = RDS(0x100 | s); }
#define PUSHW(n)        { uint32_t _w = (n); PUSH(_w >> 8); PUSH(_w & 0xFF); }
#define POPW(r)         { uint32_t _l,_h; POP(_l); POP(_h); r = _l | (_h << 8); }

//
//      Branches : one more cycle if taken, another if to a different page.
//
#define BRANCH(cond) {                                                                                      \
    if (cond) {                                                                                             \
        uint32_t _t = (pc + 1 + (int8_t)FETCH(pc)) & 0xFFFF;                                                \
        opCycles += 1 + ((((pc + 1) ^ _t) >> 8) & 1);                                                       \
        pc = _t;                                                                                            \
    } else {                                                                                                \
        pc++;                                                                                               \
    }                                                                                                       \
}

//
//      Arithmetic. Decimal as MAME's m65c02 : N and Z from the result, one cycle more.
//
#define ADC(n) {                                                                                            \
    uint32_t _m = (n);                                                                                      \
    if (__builtin_expect(fD,0)) {                                                                           \
        uint32_t _al = (a & 15) + (_m & 15) + fC;                                                           \
        if (_al > 9) _al += 6;                                                                              \
        uint32_t _ah = (a >> 4) + (_m >> 4) + (_al > 15);                                                   \
        fV = ((~(a ^ _m) & (a ^ (_ah << 4)) & 0x80) != 0);                                                  \
        if (_ah > 9) _ah += 6;                                                                              \
        fC = _ah > 15;                                                                                      \
        a = ((_ah << 4) | (_al & 15)) & 0xFF;                                                               \
        opCycles++;                                                                                         \
    } else {                                                                                                \
        uint32_t _t = a + _m + fC;                                                                          \
        fC = _t >> 8;                                                                                       \
        fV = (((a ^ _t) & (_m ^ _t)) >> 7) & 1;                                                             \
        a = _t & 0xFF;                                                                                      \
    }                                                                                                       \
    NZ(a);                                                                                                  \
}

#define SBC(n) {                                                                                            \
    uint32_t _m = (n);                                                                                      \
    if (__builtin_expect(fD,0)) {                                                                           \
        uint32_t _c = fC ^ 1;                                                                               \
        uint32_t _diff = (a - _m - _c) & 0xFFFF;                                                            \
        int32_t _al = (int32_t)(a & 15) - (int32_t)(_m & 15) - (int32_t)_c;                                 \
        if ((int8_t)_al < 0) _al -= 6;                                                                      \
        int32_t _ah = (int32_t)(a >> 4) - (int32_t)(_m >> 4) - ((int8_t)_al < 0);                           \
        if ((int8_t)_ah < 0) _ah -= 6;                                                                      \
        fC = (_diff & 0xFF00) == 0;                                                                         \
        fV = (((a ^ _m) & (a ^ _diff)) >> 7) & 1;                                                           \
        a = (((uint32_t)_ah << 4) | ((uint32_t)_al & 15)) & 0xFF;                                           \
        opCycles++;                                                                                         \
    } else {                                                                                                \
        uint32_t _t = (a - _m - (fC ^ 1)) & 0xFFFF;                                                         \
        fC = (_t < 0x100);                                                                                  \
        fV = (((a ^ _t) & (a ^ _m)) >> 7) & 1;                                                              \
        a = _t & 0xFF;                                                                                      \
    }                                                                                                       \
    NZ(a);                                                                                                  \
}

#define CMP(r,n)        { uint32_t _t = ((r) - (n)) & 0xFFFF; fC = (_t < 0x100); NZ(_t & 0xFF); }
#define BIT(n)          { uint32_t _m = (n); fV = (_m >> 6) & 1; fN = _m; fZ = a & _m; }

#define OP_ASL          { fC = m >> 7; m = (m << 1) & 0xFF; NZ(m); }
#define OP_ROL          { m = (m << 1) | fC; fC = m >> 8; m &= 0xFF; NZ(m); }
#define OP_LSR          { fC = m & 1; m >>= 1; NZ(m); }
#define OP_ROR          { m |= fC << 8; fC = m & 1; m >>= 1; NZ(m); }

#define INTERRUPT(vector) {                                                                                 \
    PUSHW(pc); PUSH(GETP() & ~C02_P_B);                                                                     \
    fI = 1;fD = 0;                                                                                          \
    pc = RD16(vector);                                                                                      \
    cycles -= 7;                                                                                            \
}

//
//      As the 4510's : a jump table, not a tree of compares (ESP-IDF builds with
//      -fno-jump-tables).
//
#define _C02_JUMPTABLE  __attribute__((optimize("jump-tables","tree-switch-conversion")))

/**
 * @brief      Run the CPU, until at least the given number of cycles have passed, or
 *             C02StopExecution() is called. Interrupt lines are checked before each
 *             instruction.
 *
 * @return     The cycles actually run.
 */
_C02_JUMPTABLE KEEPINRAM(int C02Execute(int cycles)) {
    int requested = cycles;
    uint32_t a = c02.a,x = c02.x,y = c02.y,s = c02.s;
    uint32_t pc = c02.pc;
    uint32_t fN,fZ,fV,fD,fI,fC;
    SETP(c02.p);
    uint32_t op,ea,m,opCycles = 0;

    if (c02.stopped) { c02.totalCycles += cycles;return cycles; }                   // STP : nothing until a reset.
    c02.lines &= ~C02_LINE_STOP;
    #undef C02_RELOAD_LINES
    #ifdef C02_LOCAL_LINES
    uint32_t lines = c02.lines;                                                     // The lines, as a local.
    #define C02_RELOAD_LINES()  (lines = c02.lines)
    #define LINES               lines
    #else
    #define C02_RELOAD_LINES()  ((void)0)
    #define LINES               c02.lines
    #endif

    #ifdef C02_THREADED
    //
    //      Each opcode ends with its own dispatch to the next, the fast way : the slow way
    //      (top) when the cycles have run out, an interrupt line is active, or after WAI.
    //
    #define C02_OPS_TABLE(n)    [n] = &&op_##n,
    static const void *const dispatch[256] = {
        #define C02_OP(n,...)   C02_OPS_TABLE(n)
        #include "c02_ops.h"
        #undef C02_OP
    };
    #define C02_NEXT {                                                                                      \
        pc &= 0xFFFF;cycles -= opCycles;                                                                    \
        if (__builtin_expect(cycles <= 0 || LINES != 0,0)) goto top;                                        \
        C02_START;                                                                                          \
        op = FETCH(pc);pc = (pc + 1) & 0xFFFF;opCycles = c02Cycles[op];                                     \
        goto *dispatch[op];                                                                                 \
    }
    #else
    #define C02_NEXT            goto next
    #endif
    #ifdef C02_INSTRUCTION_START
    #define C02_START           C02_INSTRUCTION_START(requested - cycles)
    #else
    #define C02_START           ((void)0)
    #endif

top:
    if (cycles <= 0 && requested - cycles != 0) goto stop;                          // (At least one instruction.)
    if (__builtin_expect(LINES != 0,0)) {
        C02_RELOAD_LINES();
        if (c02.lines & C02_LINE_STOP) { c02.lines &= ~C02_LINE_STOP;goto stop; }
        if (c02.lines & C02_LINE_NMI) {                                             // NMI, whatever I is.
            c02.lines &= ~C02_LINE_NMI;c02.waiting = false;C02_RELOAD_LINES();
            INTERRUPT(0xFFFA);
            goto top;
        }
        if (c02.lines & C02_LINE_IRQ) {
            c02.waiting = false;                                                    // (WAI ends, even if masked)
            if (!fI) { INTERRUPT(0xFFFE);goto top; }
        }
    }
    if (__builtin_expect(c02.waiting,0)) { cycles = 0;goto stop; }                  // WAI : the time passes.
    if (cycles <= 0) goto stop;

    C02_START;
    op = FETCH(pc);pc = (pc + 1) & 0xFFFF;
    opCycles = c02Cycles[op];

    #ifdef C02_THREADED
    goto *dispatch[op];
    #define C02_OP(n,...)   op_##n: { __VA_ARGS__ } C02_NEXT;
    #include "c02_ops.h"
    #undef C02_OP
    #else
    switch (op) {
        #define C02_OP(n,...)   case n: { __VA_ARGS__ } C02_NEXT;
        #include "c02_ops.h"
        #undef C02_OP
    }
next:
    pc &= 0xFFFF;
    cycles -= opCycles;
    goto top;
    #endif

stop:
    c02.a = a;c02.x = x;c02.y = y;c02.s = s;
    c02.pc = pc & 0xFFFF;
    c02.p = GETP();
    c02.totalCycles += requested - cycles;
    return requested - cycles;
    #undef C02_NEXT
    #undef C02_START
    #undef C02_RELOAD_LINES
    #define C02_RELOAD_LINES()  ((void)0)
    #undef LINES
    #undef C02_OPS_TABLE
}

#undef RD
#undef WR
#undef RD16
#undef FETCH
#undef FETCH16
#undef GETP
#undef SETP
#undef NZ
#undef PAGE
#undef EA_ZP
#undef EA_ZPX
#undef EA_ZPY
#undef EA_ABS
#undef EA_ABSX
#undef EA_ABSY
#undef EA_ABSXW
#undef EA_ABSYW
#undef EA_ZPXI
#undef EA_ZPI
#undef EA_ZPIY
#undef EA_ZPIYW
#undef PUSH
#undef POP
#undef PUSHW
#undef POPW
#undef BRANCH
#undef ADC
#undef SBC
#undef CMP
#undef BIT
#undef OP_ASL
#undef OP_ROL
#undef OP_LSR
#undef OP_ROR
#undef RDZ
#undef WRZ
#undef RDS
#undef WRS
#undef INTERRUPT
#undef _C02_JUMPTABLE
