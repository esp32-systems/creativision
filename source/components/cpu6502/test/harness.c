// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      harness.c
//      Purpose :   Tests the 6502. Klaus Dormann's tests run from $0400 until they trap (a JMP * or a
//                  branch to itself) ; one passed if that is its success address. SingleStepTests' are one
//                  instruction each : the registers, memory and cycles after it must be the same.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "cpu6502.h"

extern uint8_t flatMemory[0x10000];
extern bool feedbackPort;

typedef struct {
    const char *file;
    uint16_t success;                                                               // Its "jmp *" when passed
    bool interrupts;                                                                // Uses the feedback port at $BFFC
} TEST;

static double Now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return t.tv_sec + t.tv_nsec / 1e9;
}

static bool IsTrap(uint16_t pc) {
    uint8_t op = flatMemory[pc];
    if (op == 0x4C) return (flatMemory[(uint16_t)(pc + 1)] | (flatMemory[(uint16_t)(pc + 2)] << 8)) == pc;
    if ((op & 0x1F) == 0x10) return flatMemory[(uint16_t)(pc + 1)] == 0xFE;
    return false;
}

static bool Run(const char *path,const TEST *t) {
    FILE *f = fopen(path,"rb");
    if (f == NULL) { printf("Can't open %s\n",path);return false; }
    size_t n = fread(flatMemory,1,sizeof(flatMemory),f);
    fclose(f);
    if (n != sizeof(flatMemory)) { printf("%s is not 64K\n",path);return false; }
    feedbackPort = t->interrupts;
    if (t->interrupts) flatMemory[0xBFFC] = 0x00;                                   // Both lines off.
    M6502Reset();
    m6502.pc = 0x0400;                                                                // The tests start here.
    double t0 = Now();
    while (m6502.totalCycles < 2000000000ull) {                                       // (Not for ever.)
        M6502Execute(10000);
        if (IsTrap(m6502.pc)) {                                                       // A trap if it stays there.
            uint16_t pc = m6502.pc;
            M6502Execute(1);
            if (m6502.pc == pc) break;
        }
    }
    double s = Now() - t0;
    bool ok = m6502.pc == t->success;
    printf("%-34s %s at $%04X : %10llu cycles, %.3fs, %.1f MHz\n",t->file,ok ? "passed" : "FAILED",
           m6502.pc,(unsigned long long)m6502.totalCycles,s,m6502.totalCycles / s / 1e6);
    return ok;
}

//
//      SingleStepTests' : see fetch6502.py for the file. The opcodes that jam aren't compared : the tests
//      give what the bus does for a while.
//
static uint8_t *p,*last;
static uint16_t _Word(void) { p += 2;return p[-2] | (p[-1] << 8); }

typedef struct { uint16_t pc;uint8_t s,a,x,y,p; } REGISTERS;

static REGISTERS _Registers(void) {
    REGISTERS r;
    r.pc = _Word();
    r.s = *p++;r.a = *p++;r.x = *p++;r.y = *p++;r.p = *p++;
    return r;
}

static bool RunSteps(const char *path) {
    FILE *f = fopen(path,"rb");
    if (f == NULL) { printf("Can't open %s\n",path);return false; }
    fseek(f,0,SEEK_END);
    const long size = ftell(f);
    uint8_t *data = malloc(size);
    fseek(f,0,SEEK_SET);
    if (fread(data,1,size,f) != (size_t)size) return false;
    fclose(f);
    int tests = 0,bad = 0,badOf[256] = { 0 };
    feedbackPort = false;
    M6502Reset();
    for (p = data,last = data + size;p < last;tests++) {
        const uint8_t opcode = *p++;
        const REGISTERS r = _Registers();
        for (int n = *p++;n > 0;n--) { const uint16_t a = _Word();flatMemory[a] = *p++; }
        m6502.pc = r.pc;m6502.s = r.s;m6502.a = r.a;m6502.x = r.x;m6502.y = r.y;m6502.p = r.p;
        m6502.lines = 0;m6502.jammed = m6502.hold = false;
        const int cycles = M6502Execute(1);
        const REGISTERS q = _Registers();
        bool ok = m6502.pc == q.pc && m6502.s == q.s && m6502.a == q.a && m6502.x == q.x && m6502.y == q.y && ((m6502.p ^ q.p) & 0xCF) == 0;
        for (int n = *p++;n > 0;n--) { const uint16_t a = _Word();if (flatMemory[a] != *p++) ok = false; }
        if (cycles != *p++) ok = false;
        if ((opcode & 0x1F) == 0x12 || (opcode & 0x9F) == 0x02) ok = m6502.jammed;
        if (!ok) { bad++;badOf[opcode]++; }
    }
    printf("%-34s %s : %d of %d\n","SingleStepTests",bad == 0 ? "passed" : "FAILED",tests - bad,tests);
    for (int i = 0;i < 256;i++) if (badOf[i]) printf("    $%02X : %d wrong\n",i,badOf[i]);
    free(data);
    return bad == 0;
}

int main(int argc,char *argv[]) {
    if (argc != 4) { printf("harness <functional test> <interrupt test> <SingleStepTests file>\n");return 1; }
    static const TEST functional = { "6502_functional_test.bin",0x3469,false };
    static const TEST interrupt = { "6502_interrupt_test.bin",0x06F5,true };
    bool ok = Run(argv[1],&functional);
    ok &= Run(argv[2],&interrupt);
    ok &= RunSteps(argv[3]);
    printf(ok ? "All passed.\n" : "FAILED.\n");
    return ok ? 0 : 1;
}
