// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      main.c
//      Purpose :   The VTech CreatiVision emulator
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Runs a cartridge (.rom) in real time, 50.16 frames a second (or NTSC, 59.92). Scroll Lock stops it, in the
//      debugger (the runtime's -debug starts it stopped), and Print Screen opens the menu. Its BIOS is read from
//      /systems/roms/creativision on the storage first. With no cartridge, it starts with the list of them.
//
//      In the runtime, these options can be given too (help.txt) :
//
//          -cart <file>        The cartridge. -load is the same
//          -bios <file>        Another BIOS
//          -ntsc, -pal         262 lines a frame, or 313
//          -nostartreset       Don't press Reset once the cartridge has started
//          -speed <n>          Run at n times the speed, 1-16 ; 0 (or max) is flat out
//          -frames <n>         Run for n frames, then close
//          -screenshot <file>  Save the display (a PPM file on the PC) when it closes
//          -dump <file>        Save the memory, registers and VRAM when it closes
//          -type <text>        Type it, once the cartridge has started. \n is RETURN
//          -press <list>       Press keys at given frames ; -random <seed>, at random
//          -trace, -sound, -check : crv_testing.c
//

#include "crvision.h"
#include "input.h"
#include "menu.h"
#include <string.h>
#include <strings.h>
#include <stdlib.h>

static const char *cartOption = NULL,*biosOption = NULL,*typeOption = NULL;
static const char *screenshot = NULL,*dumpFile = NULL;
static int speedOption = -1,framesOption = 0,ntscOption = -1;
static bool noStartOption = false;

static ROMFILE romFiles[] = { { "bios.rom",CRV_BIOS_SIZE,NULL },{ NULL,0,NULL } };

/**
 * @brief      Read the command line (the runtime's ; the board has none).
 */
static void _Options(void) {
    for (int i = 0;i < COMArgumentCount();i++) {
        char *option = COMArgument(i),*value = COMArgument(i + 1);
        if (strcmp(option,"-ntsc") == 0) ntscOption = 1;
        if (strcmp(option,"-pal") == 0) ntscOption = 0;
        if (strcmp(option,"-nostartreset") == 0) noStartOption = true;
        if (value == NULL) continue;
        if (strcmp(option,"-cart") == 0 || strcmp(option,"-load") == 0) cartOption = value;
        if (strcmp(option,"-speed") == 0) speedOption = (strcasecmp(value,"max") == 0) ? 0 : atoi(value);
        if (strcmp(option,"-screenshot") == 0) screenshot = value;
        if (strcmp(option,"-dump") == 0) dumpFile = value;
        if (strcmp(option,"-frames") == 0) framesOption = atoi(value);
        if (strcmp(option,"-bios") == 0) biosOption = value;
        if (strcmp(option,"-type") == 0) typeOption = value;
        if (strcmp(option,"-random") == 0) CRVSetRandom(strtoul(value,NULL,10));
        if (strcmp(option,"-press") == 0 && !CRVPressList(value)) LOG("-press : a key, or the list, is wrong");
        #ifdef RUNTIME
        CRVTestOption(option,value);
        #endif
    }
}

/**
 * @brief      Save the display, for -screenshot : a PPM file, red, green and blue bytes (the
 *             frame buffer is blue, green, red).
 *
 * @return     false if it can't be.
 */
static bool _SavePicture(void) {
    FILE *f = fopen(screenshot,"wb");
    if (f == NULL) { LOG("Can't write %s",screenshot);return false; }
    fprintf(f,"P6\n%d %d\n255\n",DSP_WIDTH,DSP_HEIGHT);
    const uint8_t *p = DSPGetFrameBuffer();
    for (int i = 0;i < DSP_WIDTH * DSP_HEIGHT;i++,p += 3) { fputc(p[2],f);fputc(p[1],f);fputc(p[0],f); }
    return fclose(f) == 0;
}

/**
 * @brief      Load the BIOS, waiting for it if it isn't there.
 *
 * @return     false if there is no hope of it.
 */
static bool _LoadROMs(void) {
    static uint8_t other[CRV_BIOS_SIZE + 1];
    if (biosOption != NULL) {
        if (CRVReadFile(biosOption,other,sizeof(other)) == CRV_BIOS_SIZE) { CRVSetBIOS(other);return true; }
        LOG("%s isn't a BIOS : it must be %d bytes",biosOption,CRV_BIOS_SIZE);
        return false;
    }
    CTLSetWaiting(true);
    if (!ROMLoad("creativision",romFiles,CTLUpdate)) return false;
    CTLSetWaiting(false);
    CRVSetBIOS(romFiles[0].data);
    ROMFree(&romFiles[0]);
    return true;
}

/**
 * @brief      Run the CreatiVision.
 *
 * @return     Never returns on the board.
 */
int MAINPROGRAM(void) {
    DSPInitialise();
    HIDInitialise();
    SNDInitialise();
    STGInitialise();
    if (!CRVInitialise()) { LOG("There isn't enough memory");return 1; }
    static const CTLMENU menu = { MEN_ROWS,MEN_COLUMNS,MENIsOpen,MENGetSelected,MENGetText };
    CTLSetMenu(&menu);INPInitialise();
    _Options();
    if (!_LoadROMs()) return 1;
    CRVReset();
    SETLoad(cartOption == NULL);
    if (ntscOption >= 0) CRVSetNTSC(ntscOption);
    if (noStartOption) CRVSetStart(0);
    if (speedOption >= 0) CRVSetSpeed(speedOption);
    if (cartOption != NULL) CRVInsertCartridge(cartOption);
    if (typeOption != NULL) CRVType(typeOption);
    #ifdef CPU_DEBUGGER
    DBGSetIdle(CTLUpdate);                                                          // Commands work in the debugger too.
    #endif
    LOG("CreatiVision running : Print Screen the menu, Scroll Lock the debugger");
    if (CRVGetCartridge() == NULL && framesOption != 0) { LOG("There is no cartridge, so there are no frames to run");return 1; }
    if (CRVGetCartridge() == NULL) MENOpenCartridges();
    while (COMAppRunning()) {
        PROFILE_START();
        CTLUpdate();                                                                // Commands from control.py
        PROFILE_NEXT(PROF_CONTROL);
        if (MENUpdate()) { COMUpdate();continue; }                                  // It is open : the game is stopped
        INPUpdate();
        if (framesOption > 0 && (int)CRVGetFrameCount() + 1 >= framesOption) CRVDrawNextFrame();    // (The last one's is the picture.)
        PROFILE_NEXT(PROF_MENU);
        const bool frame = CRVUpdate();
        _profileTime = CRVCycleCount();                                             // (CRVRunFrame() counts its own.)
        if (frame && framesOption > 0 && (int)CRVGetFrameCount() >= framesOption) break;
        COMUpdate();
        PROFILE_NEXT(PROF_UPDATE);
    }
    #ifdef RUNTIME
    CRVTestClose();
    #endif
    if (screenshot != NULL && !_SavePicture()) return 1;
    if (dumpFile != NULL && !CRVSaveState(dumpFile)) return 1;
    return 0;
}
