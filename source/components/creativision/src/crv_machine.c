// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      crv_machine.c
//      Purpose :   The CreatiVision : setting it up, and running a frame.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Time is the 6502's cycles, at 2MHz. The video chip has its own crystal : a line is 342 of its pixels at
//      5.369318MHz, which is 127.39 cycles, and there are 313 (PAL, 50.16 frames a second) or 262 (NTSC, 59.92). The
//      CPU runs up to the start of each line, and then the video chip does it. The display's 240 lines are first, so
//      its interrupt is at the start of line 216, just after the picture.
//

#include <string.h>
#include "crv_local.h"
#include "cpu6502.h"
#include "tms9918_module.h"
#include "pia_module.h"
#include "psg_module.h"
#include "sound_module.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif

#define PIXEL_CLOCK     (5369318)
#define LINE_PIXELS     (342)
#define PAL_LINES       (313)
#define NTSC_LINES      (262)
#define BIOS_ADDRESS    (0xF800)
#define PRINTER_STATUS  (0xE801)

static uint8_t biosROM[CRV_BIOS_SIZE];
static int ntsc = 0;
static uint32_t frameCount = 0;
static uint64_t lines = 0;                                                          // Since the reset
static int line = 0;                                                                // Of this frame
uint64_t crvBusyMicroseconds = 0;
uint64_t crvProfile[PROF_COUNT];

uint32_t CRVGetFrameCount(void) { return frameCount; }

bool CRVInitialise(void) {
    TMSInitialise();
    PSGSetSampleRate(SNDGetSampleFrequency());
    #ifdef CPU_DEBUGGER
    static const DBGMACHINE machine = { CRVPeek,CRVRunCPU,CRVStepCPU,CRVReset,CRVGetDebugInfo };
    DBGSetMachine(&machine);
    #endif
    CRVClearDisplay();
    return true;
}

void CRVSetBIOS(const uint8_t *bios) { memcpy(biosROM,bios,CRV_BIOS_SIZE); }

/**
 * @brief      Power off and on.
 */
void CRVReset(void) {
    SNDSetSource(NULL);                                                             // (It uses the chip.)
    memset(crvRAM,0,sizeof(crvRAM));
    memset(crvMemory,0,sizeof(crvMemory));
    crvMemory[PRINTER_STATUS] = 0x7F;                                               // Not busy
    memcpy(crvMemory + BIOS_ADDRESS,biosROM,CRV_BIOS_SIZE);
    CRVMapCartridge();
    TMSReset();
    for (int i = 0;i < TMS_VRAM_SIZE;i++) TMSWrite(0,0);
    TMSReset();
    PSGReset();
    M6502Reset();
    CRVPortsReset();
    CRVControlsReset();
    lines = 0;line = 0;
    if (CRVGetCartridge() == NULL) return;                                          // Nothing runs, or sounds, without one.
    #ifdef RUNTIME
    if (CRVTestIsRecording()) return;                                               // (A file has the samples, not the output.)
    #endif
    SNDSetSource(PSGRender);
}

void CRVSetNTSC(int on) { ntsc = on;CRVReset(); }
int CRVGetNTSC(void) { return ntsc; }

/**
 * @brief      Read a byte for the debugger, or control.py : the hardware ($1000-$3FFF) isn't read, and gives $FF.
 */
uint8_t CRVPeek(uint16_t address) {
    if (address < 0x1000) return crvRAM[address & (CRV_RAM_SIZE - 1)];
    return (address < 0x4000) ? 0xFF : crvMemory[address];
}

void CRVPoke(uint16_t address,uint8_t data) {
    if (address < 0x1000) crvRAM[address & (CRV_RAM_SIZE - 1)] = data;
    else if (address >= 0x4000) crvMemory[address] = data;
}

// *******************************************************************************************
//
//                                          Running
//
// *******************************************************************************************

/**
 * @brief      One instruction.
 */
void CRVStepCPU(void) {
    #ifdef RUNTIME
    if (crvTesting) CRVTestInstruction();
    #endif
    CRVExecute(1);
}

/**
 * @brief      Run the CPU until a time.
 */
void KEEPINRAM(CRVRunCPU)(uint64_t until) {
    #ifdef RUNTIME
    while (crvTesting && m6502.totalCycles < until) CRVStepCPU();
    #endif
    while (m6502.totalCycles < until) CRVExecute((int)(until - m6502.totalCycles));
}

static inline uint64_t _LineStart(uint64_t n) { return n * LINE_PIXELS * CRV_CLOCK_HZ / PIXEL_CLOCK; }

/**
 * @brief      Run the CPU until a line starts, and do the line. (In the debugger, it may not get that far.)
 *
 * @return     true if it was the last of a frame.
 */
static bool _RunLine(bool draw) {
    const uint64_t start = _LineStart(lines);
    #ifdef CPU_DEBUGGER
    DBGExecute(start);
    #else
    CRVRunCPU(start);
    #endif
    if (m6502.totalCycles < start) return false;
    if (line < TMS_DISPLAY_LINES) CRVDisplayLine(line,draw);
    if (line == TMS_TOP_BORDER + TMS_ACTIVE_LINES) {
        TMSEndOfPicture();
        M6502SetIRQ(TMSInterrupt());
    }
    PSGRun(m6502.totalCycles);
    lines++;line++;
    if (line < (ntsc ? NTSC_LINES : PAL_LINES)) return false;
    line = 0;
    return true;
}

/**
 * @brief      Run a frame.
 *
 * @param[in]  draw  Draw the picture it made
 *
 * @return     false if there is no cartridge, so nothing ran.
 */
bool CRVRunFrame(bool draw) {
    #ifdef CPU_DEBUGGER
    DBGNewFrame();
    #endif
    if (CRVGetCartridge() == NULL) return false;
    const uint64_t start = COMClockMicroseconds();
    PROFILE_START();
    while (!_RunLine(draw) && COMAppRunning()) {}
    frameCount++;
    CRVControlsFrame();
    PROFILE_NEXT(PROF_MACHINE);
    #ifdef CPU_DEBUGGER
    if (DBGIsShowing()) draw = false;                                               // (It has just stopped.)
    #endif
    if (draw) CRVDrawPicture();
    PROFILE_NEXT(PROF_VIDEO);
    crvBusyMicroseconds += COMClockMicroseconds() - start;
    return true;
}

// *******************************************************************************************
//
//                              For the debugger, and for tests
//
// *******************************************************************************************

/**
 * @brief      The debugger's lines that are the machine's.
 *
 * @param[in]  item   0-5
 * @param      name   Its name
 * @param      value  What it is, 8 characters at most
 */
void CRVGetDebugInfo(int item,const char **name,char *value) {
    switch (item) {
        case 0: *name = "FRM";sprintf(value,"%u",(unsigned)(frameCount % 100000000));break;
        case 1: *name = "LIN";sprintf(value,"%d",line);break;
        case 2: *name = "VID";sprintf(value,"%02X%02X %02X",TMSGetRegister(0),TMSGetRegister(1),TMSGetStatus());break;// R0, R1, the status
        case 3: *name = "VAD";sprintf(value,"%04X",TMSGetAddress());break;
        case 4: *name = "PIA";sprintf(value,"%02X %02X",PIAGetOutput(PIA_A),PIAGetOutput(PIA_B));break;
        case 5: *name = "TV";strcpy(value,ntsc ? "NTSC" : "PAL");break;
    }
}

/**
 * @brief      Save the 64K the CPU sees (the hardware as $FF), the video chip's registers and VRAM, the sound chip's
 *             registers, and the CPU's.
 *
 * @return     false if they can't be.
 */
bool CRVSaveState(const char *fileName) {
    FILE *f = fopen(fileName,"wb");
    if (f == NULL) return false;
    for (int a = 0;a < 0x10000;a++) fputc(CRVPeek(a),f);
    for (int i = 0;i < 8;i++) fputc(TMSGetRegister(i),f);
    for (int a = 0;a < TMS_VRAM_SIZE;a++) fputc(TMSPeekVRAM(a),f);
    for (int i = 0;i < 8;i++) { fputc(PSGGetRegister(i) & 0xFF,f);fputc(PSGGetRegister(i) >> 8,f); }
    fputc(m6502.a,f);fputc(m6502.x,f);fputc(m6502.y,f);fputc(m6502.s,f);fputc(m6502.p,f);
    fwrite(&m6502.pc,2,1,f);fwrite(&m6502.totalCycles,8,1,f);
    return fclose(f) == 0;
}
