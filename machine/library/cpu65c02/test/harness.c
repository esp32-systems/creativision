// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      harness.c
//      Purpose :   Runs Klaus Dormann's tests on the 65C02 core : each runs from $0400 until
//                  it traps (a JMP * or a branch to itself) ; it passed if that is its
//                  success address.
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "cpu65c02.h"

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
    if ((op & 0x1F) == 0x10 || op == 0x80) return flatMemory[(uint16_t)(pc + 1)] == 0xFE;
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
    C02Reset();
    c02.pc = 0x0400;                                                                // The tests start here.
    double t0 = Now();
    while (c02.totalCycles < 2000000000ull) {                                       // (Not for ever.)
        C02Execute(10000);
        if (IsTrap(c02.pc)) {                                                       // A trap if it stays there.
            uint16_t pc = c02.pc;
            C02Execute(1);
            if (c02.pc == pc) break;
        }
    }
    double s = Now() - t0;
    bool ok = c02.pc == t->success;
    printf("%-34s %s at $%04X : %10llu cycles, %.3fs, %.1f MHz\n",t->file,ok ? "passed" : "FAILED",
           c02.pc,(unsigned long long)c02.totalCycles,s,c02.totalCycles / s / 1e6);
    return ok;
}

int main(int argc,char *argv[]) {
    if (argc != 3) { printf("harness <directory of the test binaries> <interrupt test binary>\n");return 1; }
    static const TEST tests[] = {
        { "6502_functional_test.bin",0x3469,false },
        { "65C02_extended_opcodes_test.bin",0x24F1,false },
        { "6502_interrupt_test.bin",0x0719,true },
    };
    bool ok = true;
    char path[512];
    for (int i = 0;i < 3;i++) {
        if (tests[i].interrupts) snprintf(path,sizeof(path),"%s",argv[2]);
        else snprintf(path,sizeof(path),"%s/%s",argv[1],tests[i].file);
        ok &= Run(path,&tests[i]);
    }
    printf(ok ? "All passed.\n" : "FAILED.\n");
    return ok ? 0 : 1;
}
