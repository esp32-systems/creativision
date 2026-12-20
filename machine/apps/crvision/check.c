// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      check.c
//      Purpose :   -check <file> (the PC only) : records what a program does that depends on
//                  how the machine decodes addresses (documents/plan.md stage 10,
//                  documents/mirrors.md) :
//                  - accesses other than RAM $0000-$03FF, the PIA $1000-$1003, VDP reads
//                    $2000-$2001, VDP writes $3000-$3001, cartridge reads $4000-$BFFF and
//                    BIOS reads $F800-$FFFF (writes : RAM, the PIA and $3000-$3001 only),
//                  - code run anywhere other than RAM $0000-$03FF, the cartridge and the
//                    BIOS at $F800-$FFFF,
//                  - changes to PA4 and PA5 (their direction or their output).
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include "crvision.h"
#include "machine.h"

bool checking = false;

#ifdef RUNTIME

#include <stdio.h>

#define MAX_ITEMS   (256)

typedef struct { uint8_t kind;uint16_t address;uint16_t pc;uint32_t count; } ITEM;

static ITEM items[MAX_ITEMS];
static int itemCount = 0,lost = 0;
static uint16_t pc = 0;                                                             // The instruction running.
static uint8_t pa45;                                                                // PA4, PA5 : DDR bits << 4 | output.
static uint64_t ramRun = 0;                                                         // Instructions run in RAM.

enum { K_READ,K_WRITE,K_RUN,K_PA45 };
static const char *kindName[] = { "read ","write","run  ","PA4/5" };

static void _Record(int kind,uint16_t address) {
    for (int i = 0;i < itemCount;i++)
        if (items[i].kind == kind && items[i].address == address && items[i].pc == pc) { items[i].count++;return; }
    if (itemCount == MAX_ITEMS) { lost++;return; }
    items[itemCount++] = (ITEM){ kind,address,pc,1 };
}

static uint8_t _PA45(void) {
    return ((PIAGetDirection(PIA_A) & 0x30) << 2) | (PIAGetRegister(PIA_A) & 0x30);
}

void CHKStart(void) {
    checking = true;
    pa45 = _PA45();
}

void CHKInstruction(uint16_t address) {
    pc = address;
    if (address < 0x0400) { ramRun++;return; }
    if (address >= 0x4000 && address < 0xC000) return;
    if (address >= 0xF800) return;
    _Record(K_RUN,address);
}

void CHKAccess(uint16_t address,bool write) {
    bool ok;
    if (write) {
        ok = address < 0x0400 || (address >= 0x1000 && address <= 0x1003) || address == 0x3000 || address == 0x3001;
    } else {
        ok = address < 0x0400 || (address >= 0x1000 && address <= 0x1003) || address == 0x2000 || address == 0x2001 ||
             (address >= 0x4000 && address < 0xC000) || address >= 0xF800;
    }
    if (!ok) _Record(write ? K_WRITE : K_READ,address);
    if (write && address >= 0x1000 && address < 0x2000) {                          // The PIA : PA4, PA5 changed ?
        uint8_t now = _PA45();
        if (now != pa45) { _Record(K_PA45,(pa45 << 8) | now);pa45 = now; }
    }
}

void CHKReport(const char *file) {
    FILE *f = fopen(file,"w");
    if (f == NULL) return;
    fprintf(f,"instructions run in RAM : %llu\n",(unsigned long long)ramRun);
    for (int i = 0;i < itemCount;i++) {
        ITEM *t = &items[i];
        if (t->kind == K_PA45) {
            fprintf(f,"%s pc %04X : direction %d%d output %d%d -> direction %d%d output %d%d (PA5 PA4) (%u)\n",
                    kindName[t->kind],t->pc,
                    (t->address >> 15) & 1,(t->address >> 14) & 1,(t->address >> 13) & 1,(t->address >> 12) & 1,
                    (t->address >> 7) & 1,(t->address >> 6) & 1,(t->address >> 5) & 1,(t->address >> 4) & 1,
                    (unsigned)t->count);
        } else {
            fprintf(f,"%s pc %04X : %04X (%u)\n",kindName[t->kind],t->pc,t->address,(unsigned)t->count);
        }
    }
    if (lost) fprintf(f,"(%d more not kept)\n",lost);
    fclose(f);
}

#else

void CHKStart(void) {}
void CHKInstruction(uint16_t pc) {}
void CHKAccess(uint16_t address,bool write) {}
void CHKReport(const char *file) {}

#endif
