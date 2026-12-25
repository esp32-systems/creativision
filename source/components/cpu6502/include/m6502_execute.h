// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      m6502_execute.h
//      Purpose :   NMOS 6502 : running it.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      From this project's own 65C02, which it was until 25th December 2026.
//
//      - Every opcode, with those that aren't documented. The ones that stop the real one stop this until a reset.
//      - Decimal mode's flags are the NMOS part's : Z is the binary sum's, N and V from before the last correction.
//      - An instruction that changes memory writes what it read, and then the new value (but in page 0).
//      - JMP ($xxFF) takes its high byte from the same page. An interrupt doesn't clear D.
//      - CLI, SEI and PLP change I after the 6502 has looked for an IRQ, so it is an instruction late.
//      - Not here : the reads the 6502 makes and doesn't use.
//
//      This is included by ONE C file of the application,
//      after defining how memory is read and written, so the accesses are compiled inline :
//
//          #define M6502_READ(address)       ...     (address is uint16_t, gives uint8_t)
//          #define M6502_WRITE(address,data) ...     (address is uint16_t, data is uint8_t)
//          #include "m6502_execute.h"
//
//      Optionally M6502_FETCH(address), for the instruction bytes (defaults to M6502_READ).
//      Optionally M6502_INSTRUCTION_START(done), called before each instruction with the cycles
//      this M6502Execute() has run so far, so the application knows when an access happens.
//
//      For speed, optionally :
//
//          M6502_READ_ZP(a), M6502_WRITE_ZP(a,d)   page 0 (zero page operands and pointers)
//          M6502_READ_STACK(a), M6502_WRITE_STACK(a,d)     page 1 (the stack)
//                  default to M6502_READ and M6502_WRITE ; where these are plain RAM they can
//                  skip the bus's decoding.
//          M6502_LOCAL_LINES     the interrupt lines are kept in a local, read at the start
//                  and when the application's M6502_READ / M6502_WRITE call M6502_RELOAD_LINES()
//                  (after an access that can change them) : not read from m6502 every
//                  instruction. M6502SetIRQ() etc. from outside are seen at the next call.
//          M6502_THREADED        a computed goto to each opcode (GCC), each with its own
//                  dispatch, instead of a switch.
//
//      The opcodes are in m6502_ops.h, a M6502_OP(opcode,code) each.
//
//      This defines M6502Reset() and M6502Execute(). The macros must not use m6502 : while
//      M6502Execute() runs the registers are held in locals.
//

#pragma once

#include "cpu6502.h"

#ifndef M6502_READ
#error "Define M6502_READ(address) before including m6502_execute.h"
#endif
#ifndef M6502_WRITE
#error "Define M6502_WRITE(address,data) before including m6502_execute.h"
#endif
#ifndef M6502_FETCH
#define M6502_FETCH(address)  M6502_READ(address)
#endif
#ifndef KEEPINRAM
#define KEEPINRAM(f)        f
#endif

#define M6502_RELOAD_LINES()  ((void)0)                                                // (In M6502Execute : see there.)

static inline __attribute__((always_inline)) uint32_t _M6502Read16(uint16_t addr) {
    uint32_t low = M6502_READ(addr);
    return low | (M6502_READ((uint16_t)(addr+1)) << 8);
}

static inline __attribute__((always_inline)) uint32_t _M6502Fetch16(uint16_t addr) {
    uint32_t low = M6502_FETCH(addr);
    return low | (M6502_FETCH((uint16_t)(addr+1)) << 8);
}

/**
 * @brief      Reset : interrupts masked, decimal off, the PC from the vector at $FFFC.
 */
void M6502Reset(void) {
    m6502.a = m6502.x = m6502.y = 0;
    m6502.s = 0xFD;
    m6502.p = M6502_P_U | M6502_P_I;
    m6502.lines = 0;
    m6502.jammed = m6502.hold = m6502.pollI = false;
    m6502.totalCycles = 0;
    m6502.pc = _M6502Read16(0xFFFC);
}

#define RD(ad)          ((uint32_t)M6502_READ((uint16_t)(ad)))
#define WR(ad,d)        M6502_WRITE((uint16_t)(ad),(uint8_t)(d))
#define RD16(ad)        _M6502Read16((uint16_t)(ad))
#ifdef M6502_READ_ZP
#define RDZ(ad)         ((uint32_t)M6502_READ_ZP((uint8_t)(ad)))
#define WRZ(ad,d)       M6502_WRITE_ZP((uint8_t)(ad),(uint8_t)(d))
#else
#define RDZ(ad)         RD(ad)
#define WRZ(ad,d)       WR(ad,d)
#endif
#ifdef M6502_READ_STACK
#define RDS(ad)         ((uint32_t)M6502_READ_STACK(ad))
#define WRS(ad,d)       M6502_WRITE_STACK(ad,(uint8_t)(d))
#else
#define RDS(ad)         RD(ad)
#define WRS(ad,d)       WR(ad,d)
#endif
#define FETCH(ad)       ((uint32_t)M6502_FETCH((uint16_t)(ad)))
#define FETCH16(ad)     _M6502Fetch16((uint16_t)(ad))

//
//      Flags held separately : N is bit 7 of fN, Z is set if fZ is zero, the others 0 or 1.
//
#define GETP()          ((fN & 0x80) | (fV << 6) | M6502_P_U | (fD << 3) | (fI << 2) | ((fZ == 0) << 1) | fC)
#define SETP(n)         { uint32_t _p = (n); fN = _p; fV = (_p >> 6) & 1; fD = (_p >> 3) & 1; \
                          fI = (_p >> 2) & 1; fZ = !(_p & M6502_P_Z); fC = _p & 1; }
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
#define EA_ABX          { uint32_t _b = FETCH16(pc); pc += 2; ea = (_b + x) & 0xFFFF; PAGE(_b,ea); }
#define EA_ABY          { uint32_t _b = FETCH16(pc); pc += 2; ea = (_b + y) & 0xFFFF; PAGE(_b,ea); }
#define EA_ABXW         { ea = (FETCH16(pc) + x) & 0xFFFF; pc += 2; }                // (writes : always the extra)
#define EA_ABYW         { ea = (FETCH16(pc) + y) & 0xFFFF; pc += 2; }
#define EA_IZX          { uint32_t _z = (FETCH(pc) + x) & 0xFF; pc++;                                       \
                          ea = RDZ(_z) | (RDZ((_z + 1) & 0xFF) << 8); }
#define EA_IZY          { uint32_t _z = FETCH(pc); pc++;                                                    \
                          uint32_t _b = RDZ(_z) | (RDZ((_z + 1) & 0xFF) << 8);                              \
                          ea = (_b + y) & 0xFFFF; PAGE(_b,ea); }
#define EA_IZYW         { uint32_t _z = FETCH(pc); pc++;                                                    \
                          ea = ((RDZ(_z) | (RDZ((_z + 1) & 0xFF) << 8)) + y) & 0xFFFF; }

//
//      SHA, SHX, SHY and TAS : the value is ANDed with the address's high byte plus one, and if the index
//      crosses a page, it is the address's high byte too.
//
#define BASE_ABS        { m = FETCH16(pc); pc += 2; }
#define BASE_IZY        { uint32_t _z = FETCH(pc); pc++; m = RDZ(_z) | (RDZ((_z + 1) & 0xFF) << 8); }
#define STOREHIGH(index,v) {                                                                                \
    ea = (m + (index)) & 0xFFFF;                                                                            \
    const uint32_t _d = (v) & ((m >> 8) + 1) & 0xFF;                                                        \
    if ((ea ^ m) & 0xFF00) ea = (_d << 8) | (ea & 0xFF);                                                    \
    WR(ea,_d);                                                                                              \
}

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
//      Arithmetic
//
#define ADC(n) {                                                                                            \
    uint32_t _m = (n),_t = a + _m + fC;                                                                     \
    if (__builtin_expect(fD,0)) {                                                                           \
        uint32_t _al = (a & 15) + (_m & 15) + fC;                                                           \
        if (_al > 9) _al = ((_al + 6) & 15) + 16;                                                           \
        uint32_t _r = (a & 0xF0) + (_m & 0xF0) + _al;                                                       \
        fZ = _t & 0xFF;fN = _r & 0xFF;                                                                      \
        fV = (((a ^ _r) & (_m ^ _r)) >> 7) & 1;                                                             \
        if (_r >= 0xA0) _r += 0x60;                                                                         \
        fC = _r >= 0x100;                                                                                   \
        a = _r & 0xFF;                                                                                      \
    } else {                                                                                                \
        fC = _t >> 8;                                                                                       \
        fV = (((a ^ _t) & (_m ^ _t)) >> 7) & 1;                                                             \
        a = _t & 0xFF;                                                                                      \
        NZ(a);                                                                                              \
    }                                                                                                       \
}

#define SBC(n) {                                                                                            \
    uint32_t _m = (n),_b = fC ^ 1,_t = (a - _m - _b) & 0xFFFF;                                              \
    uint32_t _r = _t & 0xFF;                                                                                \
    if (__builtin_expect(fD,0)) {                                                                           \
        int32_t _al = (int32_t)(a & 15) - (int32_t)(_m & 15) - (int32_t)_b;                                 \
        if (_al < 0) _al = ((_al - 6) & 15) - 16;                                                           \
        int32_t _d = (int32_t)(a & 0xF0) - (int32_t)(_m & 0xF0) + _al;                                      \
        if (_d < 0) _d -= 0x60;                                                                             \
        _r = _d & 0xFF;                                                                                     \
    }                                                                                                       \
    fC = (_t < 0x100);                                                                                      \
    fV = (((a ^ _t) & (a ^ _m)) >> 7) & 1;                                                                  \
    NZ(_t & 0xFF);                                                                                          \
    a = _r;                                                                                                 \
}

//
//      ARR, which is AND and ROR with some of the adder's decimal correction.
//
#define ARR(n) {                                                                                            \
    const uint32_t _t = a & (n);                                                                            \
    a = (_t >> 1) | (fC << 7);                                                                              \
    NZ(a);                                                                                                  \
    fV = ((_t ^ a) >> 6) & 1;                                                                               \
    fC = (a >> 6) & 1;                                                                                      \
    if (fD) {                                                                                               \
        if ((_t & 15) + (_t & 1) > 5) a = (a & 0xF0) | ((a + 6) & 15);                                      \
        fC = (_t >> 4) + ((_t >> 4) & 1) > 5;                                                               \
        if (fC) a = (a + 0x60) & 0xFF;                                                                      \
    } else fV = ((a >> 6) ^ (a >> 5)) & 1;                                                                  \
}
#define UNSTABLE        (0xEE)                                                      // ANE and LXA's : not the same in every 6502

#define CMP(r,n)        { uint32_t _t = ((r) - (n)) & 0xFFFF; fC = (_t < 0x100); NZ(_t & 0xFF); }
#define BIT(n)          { uint32_t _m = (n); fV = (_m >> 6) & 1; fN = _m; fZ = a & _m; }

#define OP_ASL          { fC = m >> 7; m = (m << 1) & 0xFF; NZ(m); }
#define OP_ROL          { m = (m << 1) | fC; fC = m >> 8; m &= 0xFF; NZ(m); }
#define OP_LSR          { fC = m & 1; m >>= 1; NZ(m); }
#define OP_ROR          { m |= fC << 8; fC = m & 1; m >>= 1; NZ(m); }

#define INTERRUPT(vector) {                                                                                 \
    PUSHW(pc); PUSH(GETP() & ~M6502_P_B);                                                                   \
    fI = 1;                                                                                                 \
    pc = RD16(vector);                                                                                      \
    cycles -= 7;                                                                                            \
}

//
//      CLI, SEI and PLP : I was looked at before it changed.
//
#define CHANGEI(n)      { m6502.pollI = fI;fI = (n);POLL; }
#define POLL            { pc &= 0xFFFF;cycles -= opCycles;m6502.hold = true;goto top; }

//
//      A jump table, not a tree of compares (ESP-IDF builds with
//      -fno-jump-tables).
//
#define _M6502_JUMPTABLE  __attribute__((optimize("jump-tables","tree-switch-conversion")))

/**
 * @brief      Run the CPU, until at least the given number of cycles have passed, or
 *             M6502StopExecution() is called. Interrupt lines are checked before each
 *             instruction.
 *
 * @return     The cycles actually run.
 */
_M6502_JUMPTABLE KEEPINRAM(int M6502Execute(int cycles)) {
    int requested = cycles;
    uint32_t a = m6502.a,x = m6502.x,y = m6502.y,s = m6502.s;
    uint32_t pc = m6502.pc;
    uint32_t fN,fZ,fV,fD,fI,fC;
    SETP(m6502.p);
    uint32_t op,ea,m,opCycles = 0;

    if (m6502.jammed) { m6502.totalCycles += cycles;return cycles; }                // Nothing until a reset
    m6502.lines &= ~M6502_LINE_STOP;
    #undef M6502_RELOAD_LINES
    #ifdef M6502_LOCAL_LINES
    uint32_t lines = m6502.lines;                                                     // The lines, as a local.
    #define M6502_RELOAD_LINES()  (lines = m6502.lines)
    #define LINES               lines
    #else
    #define M6502_RELOAD_LINES()  ((void)0)
    #define LINES               m6502.lines
    #endif

    #ifdef M6502_THREADED
    //
    //      Each opcode ends with its own dispatch to the next, the fast way : the slow way
    //      (top) when the cycles have run out, or an interrupt line is active.
    //
    #define M6502_OPS_TABLE(n)    [n] = &&op_##n,
    static const void *const dispatch[256] = {
        #define M6502_OP(n,...)   M6502_OPS_TABLE(n)
        #include "m6502_ops.h"
        #undef M6502_OP
    };
    #define M6502_NEXT {                                                                                      \
        pc &= 0xFFFF;cycles -= opCycles;                                                                    \
        if (__builtin_expect(cycles <= 0 || LINES != 0,0)) goto top;                                        \
        M6502_START;                                                                                          \
        op = FETCH(pc);pc = (pc + 1) & 0xFFFF;opCycles = m6502Cycles[op];                                     \
        goto *dispatch[op];                                                                                 \
    }
    #else
    #define M6502_NEXT            goto next
    #endif
    #ifdef M6502_INSTRUCTION_START
    #define M6502_START           M6502_INSTRUCTION_START(requested - cycles)
    #else
    #define M6502_START           ((void)0)
    #endif

top:
    if (cycles <= 0 && requested - cycles != 0) goto stop;                          // (At least one instruction.)
    if (__builtin_expect(LINES != 0,0)) {
        M6502_RELOAD_LINES();
        if (m6502.lines & M6502_LINE_STOP) { m6502.lines &= ~M6502_LINE_STOP;goto stop; }
        if (m6502.lines & M6502_LINE_NMI) {                                         // NMI, whatever I is.
            m6502.lines &= ~M6502_LINE_NMI;M6502_RELOAD_LINES();
            m6502.hold = false;
            INTERRUPT(0xFFFA);
            goto top;
        }
        if ((m6502.lines & M6502_LINE_IRQ) && !(m6502.hold ? m6502.pollI : fI)) {
            m6502.hold = false;
            INTERRUPT(0xFFFE);
            goto top;
        }
    }
    if (cycles <= 0) goto stop;
    m6502.hold = false;

    M6502_START;
    op = FETCH(pc);pc = (pc + 1) & 0xFFFF;
    opCycles = m6502Cycles[op];

    #ifdef M6502_THREADED
    goto *dispatch[op];
    #define M6502_OP(n,...)   op_##n: { __VA_ARGS__ } M6502_NEXT;
    #include "m6502_ops.h"
    #undef M6502_OP
    #else
    switch (op) {
        #define M6502_OP(n,...)   case n: { __VA_ARGS__ } M6502_NEXT;
        #include "m6502_ops.h"
        #undef M6502_OP
    }
next:
    pc &= 0xFFFF;
    cycles -= opCycles;
    goto top;
    #endif

stop:
    m6502.a = a;m6502.x = x;m6502.y = y;m6502.s = s;
    m6502.pc = pc & 0xFFFF;
    m6502.p = GETP();
    m6502.totalCycles += requested - cycles;
    return requested - cycles;
    #undef M6502_NEXT
    #undef M6502_START
    #undef M6502_RELOAD_LINES
    #define M6502_RELOAD_LINES()  ((void)0)
    #undef LINES
    #undef M6502_OPS_TABLE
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
#undef EA_ABX
#undef EA_ABY
#undef EA_ABXW
#undef EA_ABYW
#undef EA_IZX
#undef EA_IZY
#undef EA_IZYW
#undef BASE_ABS
#undef BASE_IZY
#undef STOREHIGH
#undef ARR
#undef UNSTABLE
#undef CHANGEI
#undef POLL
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
#undef _M6502_JUMPTABLE
