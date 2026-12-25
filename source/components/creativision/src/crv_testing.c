// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      crv_testing.c
//      Purpose :   Tests, on the PC : traces, the sound as a file, and what a program does that is odd.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Each is a runtime option, with a value (help.txt) :
//
//          -trace <file>       Every instruction, with the registers before it
//          -sound <file>       The sound as a WAV, in the machine's time whatever the speed. It isn't heard
//          -check <file>       What depends on how the machine decodes addresses : uses of addresses that aren't the
//                              main ones, code run from anywhere but RAM, the cartridge and the BIOS, and changes to the
//                              PIA's PA4 and PA5, which have no known use. Each with the PC, and how many
//

#include "crv_local.h"

#ifdef RUNTIME

#include <string.h>
#include "cpu6502.h"
#include "pia_module.h"
#include "psg_module.h"

#define SOUND_RATE      (44100)
#define MAX_ITEMS       (256)

typedef enum { ODD_READ,ODD_WRITE,ODD_RUN,ODD_PA45 } ODDKIND;
typedef struct { ODDKIND kind;uint16_t address,pc;uint32_t count; } ODD;

bool crvTesting = false,crvChecking = false;
static FILE *traceFile = NULL,*soundFile = NULL;
static uint32_t soundSamples = 0;
static const char *checkName = NULL;
static ODD odd[MAX_ITEMS];
static int oddCount = 0,oddLost = 0;
static uint16_t pc = 0;                                                             // Of the instruction running
static uint8_t pa45 = 0;                                                            // Their directions << 2, and outputs
static uint64_t ranInRAM = 0;

/**
 * @brief      A 16 bit mono WAV header, at the start of a file (again at the end, with the size).
 */
static void _WavHeader(FILE *f,uint32_t rate,uint32_t samples) {
    const uint32_t h[11] = { 0x46464952,36 + samples * 2,0x45564157,0x20746D66,16,
                             0x00010001,rate,rate * 2,0x00100002,0x61746164,samples * 2 };// RIFF WAVE fmt PCM mono, data
    fseek(f,0,SEEK_SET);
    for (int i = 0;i < 44;i++) fputc((h[i / 4] >> (i % 4 * 8)) & 0xFF,f);
    fseek(f,0,SEEK_END);
}

static void _Tap(int16_t sample) {
    fputc(sample & 0xFF,soundFile);fputc((sample >> 8) & 0xFF,soundFile);
    soundSamples++;
}

bool CRVTestIsRecording(void) { return soundFile != NULL; }

bool CRVTestOption(const char *option,const char *value) {
    if (strcmp(option,"-trace") == 0) crvTesting = (traceFile = fopen(value,"w")) != NULL;
    else if (strcmp(option,"-check") == 0) { checkName = value;crvTesting = crvChecking = true; }
    else if (strcmp(option,"-sound") == 0) {
        soundFile = fopen(value,"wb");
        if (soundFile != NULL) { PSGSetSampleRate(SOUND_RATE);_WavHeader(soundFile,SOUND_RATE,0);PSGSetTap(_Tap); }
    } else return false;
    return true;
}

static void _Odd(ODDKIND kind,uint16_t address) {
    for (int i = 0;i < oddCount;i++) if (odd[i].kind == kind && odd[i].address == address && odd[i].pc == pc) { odd[i].count++;return; }
    if (oddCount == MAX_ITEMS) { oddLost++;return; }
    odd[oddCount++] = (ODD){ kind,address,pc,1 };
}

void CRVTestInstruction(void) {
    if (traceFile != NULL) fprintf(traceFile,"%04X A=%02X X=%02X Y=%02X S=%02X P=%02X\n",m6502.pc,m6502.a,m6502.x,m6502.y,m6502.s,m6502.p);
    if (!crvChecking) return;
    pc = m6502.pc;
    if (pc < CRV_RAM_SIZE) ranInRAM++;
    else if (pc < 0x4000 || (pc >= 0xC000 && pc < 0xF800)) _Odd(ODD_RUN,pc);
}

void CRVTestAccess(uint16_t address,bool write) {
    const bool pia = address >= 0x1000 && address <= 0x1003;
    const bool good = address < CRV_RAM_SIZE || pia || (write ? (address == 0x3000 || address == 0x3001) :
                      (address == 0x2000 || address == 0x2001 || (address >= 0x4000 && address < 0xC000) || address >= 0xF800));
    if (!good) _Odd(write ? ODD_WRITE : ODD_READ,address);
    if (!write || !pia) return;
    const uint8_t now = ((PIAGetDirection(PIA_A) & 0x30) >> 2) | ((PIAGetRegister(PIA_A) & 0x30) >> 4);
    if (now != pa45) _Odd(ODD_PA45,(pa45 << 8) | now);
    pa45 = now;
}

static void _WriteCheck(void) {
    static const char *names[] = { "read","write","run","PA4/5" };
    FILE *f = fopen(checkName,"w");
    if (f == NULL) { LOG("Can't write %s",checkName);return; }
    fprintf(f,"instructions run in RAM : %llu\n",(unsigned long long)ranInRAM);
    for (int i = 0;i < oddCount;i++) {
        const ODD *o = &odd[i];
        fprintf(f,"%-5s pc %04X : ",names[o->kind],o->pc);
        if (o->kind != ODD_PA45) { fprintf(f,"%04X (%u)\n",o->address,(unsigned)o->count);continue; }
        for (int half = 8;half >= 0;half -= 8) {
            const int v = o->address >> half;
            fprintf(f,"direction %d%d output %d%d%s",(v >> 3) & 1,(v >> 2) & 1,(v >> 1) & 1,v & 1,half != 0 ? " -> " : "");
        }
        fprintf(f," (PA5 PA4) (%u)\n",(unsigned)o->count);
    }
    if (oddLost != 0) fprintf(f,"(%d more not kept)\n",oddLost);
    fclose(f);
}

void CRVTestClose(void) {
    if (checkName != NULL) _WriteCheck();
    if (soundFile != NULL) { _WavHeader(soundFile,SOUND_RATE,soundSamples);fclose(soundFile); }
    if (traceFile != NULL) fclose(traceFile);
}

#endif
