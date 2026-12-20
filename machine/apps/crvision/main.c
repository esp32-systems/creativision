// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      main.c
//      Purpose :   The CreatiVision : a 65C02, the V9938, the SN76489A, a 6821 PIA, 1K RAM,
//                  the BIOS and a cartridge (documents/spec.md).
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Time passes in CPU cycles at 2MHz (or flat out with -fast), up to the VDP's next
//      event (the end of a frame) at a time. The CPU and memory are in bus.c.
//
// *******************************************************************************************

#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

#include "crvision.h"
#include "machine.h"

#define CPU_CLOCK_KHZ   ((CPU_CLOCK_HZ + 500) / 1000)                               // For the main loop's budget.

static uint64_t cycles = 0;                                                         // CPU cycles since the reset.
static FILE *traceFile = NULL;                                                      // -trace : every instruction.
static bool fast = false;                                                           // -fast : flat out.
static int speedKHz = CPU_CLOCK_KHZ;                                                // The main menu's speed.
static FILE *soundFile = NULL;                                                      // -sound : the PSG, as a WAV file
static uint32_t soundSamples = 0;                                                   // in emulated time.
#define SOUND_FILE_RATE     (44100)

/**
 * @brief      -canvas <file> : the VDP's picture at the end (with -frames), 240 lines of
 *             320 (or 640) pixels, as a PPM in the palette's colours. It works headless.
 */
static void CanvasDump(const char *fileName) {
    #ifdef RUNTIME
    FILE *f = fopen(fileName,"wb");
    if (f == NULL) { LOG("Can't write %s",fileName);return; }
    int width = 320;
    for (int y = 0;y < VDP_DISPLAY_LINES;y++) { int w;VIDGetCanvas(y,&w);if (w > width) width = w; }
    fprintf(f,"P6\n%d %d\n255\n",width,VDP_DISPLAY_LINES);
    for (int y = 0;y < VDP_DISPLAY_LINES;y++) {
        int w;
        const uint8_t *p = VIDGetCanvas(y,&w);
        for (int x = 0;x < width;x++) {
            uint16_t c = VIDGetPalette(p[(w == width) ? x : x * w / width] & 15);
            fputc(((c >> 8) & 15) * 17,f);fputc(((c >> 4) & 15) * 17,f);fputc((c & 15) * 17,f);
        }
    }
    fclose(f);
    #endif
}

/**
 * @brief      -sound : the WAV header (16 bit mono), at the start and again at the end.
 */
static void SoundHeader(void) {
    uint32_t h[11] = { 0x46464952,36 + soundSamples * 2,0x45564157,0x20746D66,16,
                       0x00010001,SOUND_FILE_RATE,SOUND_FILE_RATE * 2,0x00100002,
                       0x61746164,soundSamples * 2 };                               // RIFF WAVE fmt PCM mono, data.
    fseek(soundFile,0,SEEK_SET);
    for (int i = 0;i < 11;i++)
        for (int b = 0;b < 4;b++) fputc((h[i] >> (b * 8)) & 0xFF,soundFile);
    fseek(soundFile,0,SEEK_END);
}

/**
 * @brief      -sound : the samples up to a time, so the file follows the emulated time
 *             whatever speed the emulator runs at. io.c calls it before each PSG write.
 */
void SoundUpdate(uint64_t now) {
    if (soundFile == NULL) return;
    uint64_t due = now * SOUND_FILE_RATE / CPU_CLOCK_HZ;
    while (soundSamples < due) {
        int16_t l,r;
        PSGGetSample(&l,&r);
        fputc(l & 0xFF,soundFile);fputc((l >> 8) & 0xFF,soundFile);
        soundSamples++;
    }
}

/**
 * @brief      -memdump <file> : the CPU's 64K at the end, with -frames (tests).
 */
static void MemoryDump(const char *fileName) {
    #ifdef RUNTIME
    FILE *f = fopen(fileName,"wb");
    if (f == NULL) { LOG("Can't write %s",fileName);return; }
    fwrite(MEMGetImage(),1,0x10000,f);
    fclose(f);
    #endif
}

/**
 * @brief      Run up to the VDP's next event (the end of the frame), and do it.
 *
 * @return     The cycles that passed.
 */
#define MAX_SLICE   (2000)                                                          // Cycles : 1ms.

static int RunSlice(int limit) {
    uint64_t start = cycles;
    uint64_t frame = VDPFrameCount();
    uint64_t next = VDPNextEvent(cycles);                                           // The next line that can interrupt,
    if (next > cycles + limit) next = cycles + limit;                               // or 1ms (the sound's writes).
    while (cycles < next) {
        if (traceFile != NULL) {                                                    // -trace : one at a time, logged.
            fprintf(traceFile,"%04X A=%02X X=%02X Y=%02X S=%02X P=%02X\n",c02.pc,c02.a,c02.x,c02.y,c02.s,c02.p);
            cycles += BUSExecute(cycles,1);
        } else {
            cycles += BUSExecute(cycles,(int)(next - cycles));
        }
        if (c02.stopped && DBGBreak()) break;                                       // A STP : the debugger's breakpoint ?
        uint64_t n = VDPNextEvent(cycles);                                          // (A register write ends a run :
        if (n < next) next = n;                                                     // the next line may be sooner.)
    }
    IOUpdate(cycles);                                                               // The PSG's READY.
    SoundUpdate(cycles);
    VDPUpdate(cycles);                                                              // The lines up to now : the VDP's
    C02SetIRQ(VDPInterrupt());                                                      // interrupt is the CPU's IRQ.
    if (VDPFrameCount() != frame) INPUpdate();                                      // The controllers, once a frame.
    return (int)(cycles - start);
}

/**
 * @return     The value of an option with a value (-x value), NULL if not given.
 */
static const char *Option(int argc,char *argv[],const char *name) {
    for (int i = 1;i < argc - 1;i++)
        if (strcmp(argv[i],name) == 0) return argv[i+1];
    return NULL;
}

/**
 * @return     true if a flag option is given.
 */
static bool Flag(int argc,char *argv[],const char *name) {
    for (int i = 1;i < argc;i++)
        if (strcmp(argv[i],name) == 0) return true;
    return false;
}

//
//      The machine's options, kept for RESET : from the command line, or control.py's LOAD.
//
#define MAX_OPTIONS (32)
static char optionText[MAX_OPTIONS][FS_MAXFILENAMESIZE+1];
static char *optionList[MAX_OPTIONS+1];
static int optionCount = 0;
static bool loaded = false;                                                         // The BIOS (and cartridge) are in.

/**
 * @brief      Load the BIOS and cartridge the options name, and reset the machine.
 *
 * @return     false if they could not be loaded.
 */
static bool StartMachine(int argc,char *argv[]) {
    if (argv != optionList) {                                                       // Keep them (for RESET).
        optionCount = 0;
        for (int i = 0;i < argc && i < MAX_OPTIONS;i++) {
            snprintf(optionText[i],sizeof(optionText[i]),"%s",argv[i]);
            optionList[optionCount++] = optionText[i];
        }
        optionList[optionCount] = NULL;
    }
    MEMClear();                                                                     // -bios, -cart : the BIOS and the
    loaded = LDRLoad(optionCount,optionList);                                       // cartridge.
    fast = Flag(optionCount,optionList,"-fast");                                    // -fast : flat out.
    VDPPowerOn(cycles,Flag(optionCount,optionList,"-ntsc"));                        // -ntsc : NTSC timing, else PAL.
    IOReset();
    PSGReset();
    INPStart(!Flag(optionCount,optionList,"-nostartreset"));                        // Reset once : past the demo.
    INPUpdate();
    C02Reset();
    return loaded;
}

//
//      The last LOAD's options are kept on the storage, so the board (which has no command
//      line) starts with them again : each ended by a zero.
//
#define LOAD_FILE "crvision.load"

//
//      The machine options : the ones kept. The same as control.py's MACHINE_OPTIONS (and
//      help.txt).
//
static const char *valueOptions[] = { "-bios","-cart",NULL };
static const char *flagOptions[] = { "-fast","-ntsc","-nostartreset",NULL };

/**
 * @return     1 if an option is a flag, 2 if it takes a value, 0 if it is not a machine option.
 */
static int MachineOption(const char *option) {
    for (int i = 0;flagOptions[i] != NULL;i++) if (strcmp(option,flagOptions[i]) == 0) return 1;
    for (int i = 0;valueOptions[i] != NULL;i++) if (strcmp(option,valueOptions[i]) == 0) return 2;
    return 0;
}

/**
 * @brief      Keep the machine options in LOAD_FILE.
 */
static void SaveOptions(int argc,char *argv[]) {
    if (FSCreate(LOAD_FILE) < 0) return;
    int32_t h = FSOpen(LOAD_FILE);
    if (h < 0) return;
    for (int i = 1;i < argc;i++) {
        int n = MachineOption(argv[i]);
        if (n == 0 || i + n - 1 >= argc) continue;
        for (int j = 0;j < n;j++) FSWrite(h,argv[i+j],strlen(argv[i+j]) + 1);
        i += n - 1;
    }
    FSClose(h);
}

/**
 * @brief      The options kept in LOAD_FILE, as a command line.
 *
 * @return     argc : 0 if there are none.
 */
static int LoadOptions(char *argv[]) {
    static char text[MAX_OPTIONS * (FS_MAXFILENAMESIZE+1)];
    int32_t h = FSOpen(LOAD_FILE);
    if (h < 0) return 0;
    int32_t size = FSRead(h,text,sizeof(text) - 1);
    FSClose(h);
    if (size <= 0) return 0;
    text[size] = '\0';
    int argc = 0;
    argv[argc++] = "crvision";
    for (int i = 0;i < size && argc < MAX_OPTIONS;i += strlen(text + i) + 1) argv[argc++] = text + i;
    argv[argc] = NULL;
    return argc;
}

/**
 * @brief      control.py's LOAD : the options, as a command line ; kept, if they load.
 */
bool CTLLoad(int argc,char *argv[]) {
    if (!StartMachine(argc,argv)) return false;
    SaveOptions(argc,argv);
    return true;
}

/**
 * @brief      control.py's RESET : the same options again.
 */
void CTLReset(void) {
    StartMachine(optionCount,optionList);
}

/**
 * @brief      The cartridge menu's choice : the options now, with this -cart ; kept, as
 *             control.py's LOAD is.
 *
 * @return     false if it could not be loaded.
 */
bool MACLoadCartridge(const char *fileName) {
    static char text[MAX_OPTIONS][FS_MAXFILENAMESIZE+1];
    static char *argv[MAX_OPTIONS+1];
    int argc = 0;
    argv[argc++] = "crvision";
    for (int i = 1;i < optionCount && argc < MAX_OPTIONS - 4;i++) {                 // The machine options now, but
        int n = MachineOption(optionList[i]);                                       // not -cart.
        if (n == 0 || i + n - 1 >= optionCount) continue;
        bool drop = strcmp(optionList[i],"-cart") == 0;
        for (int j = 0;j < n;j++,i++) {
            if (drop) continue;
            snprintf(text[argc],sizeof(text[argc]),"%s",optionList[i]);            // (StartMachine copies them.)
            argv[argc] = text[argc];argc++;
        }
        i--;
    }
    argv[argc++] = "-cart";
    snprintf(text[argc],sizeof(text[argc]),"%s",fileName);
    argv[argc] = text[argc];argc++;
    argv[argc] = NULL;
    return CTLLoad(argc,argv);
}

/**
 * @brief      The main menu and the debugger.
 */
void MACReset(void) {
    StartMachine(optionCount,optionList);
}

int MACStep(void) {
    return RunSlice(1);                                                             // (At least one instruction.)
}

void MACSetFast(bool on) { fast = on; }
bool MACGetFast(void) { return fast; }
void MACSetSpeed(int kHz) { speedKHz = kHz; }
int MACGetSpeed(void) { return speedKHz; }

/**
 * @brief      control.py's PEEK and POKE.
 */
uint8_t CTLRead(uint16_t address) {
    return MEMPeek(address);
}

void CTLWrite(uint16_t address,uint8_t data) {
    MEMPoke(address,data);
}

int MAINPROGRAM(int argc,char *argv[]) {
    SNDInitialise();                                                                // The PSG, reset.
    KBDInitialise();                                                                // The keyboard
    HIDInitialise();                                                                // Gamepads

    static char *saved[MAX_OPTIONS+1];
    if (argc == 0) {                                                                // The board : the last LOAD's options.
        argc = LoadOptions(saved);
        if (argc > 0) argv = saved;
    }
    const char *dump = Option(argc,argv,"-memdump");                                // -memdump <file> : the 64K at the end (tests).
    const char *frames = Option(argc,argv,"-frames");                               // -frames <n> : stop after n frames.
    uint64_t frameLimit = (frames != NULL) ? strtoull(frames,NULL,10) : 0;

    const char *trace = Option(argc,argv,"-trace");                                 // -trace <file> : the instructions.
    if (trace != NULL) traceFile = fopen(trace,"w");
    const char *sound = Option(argc,argv,"-sound");                                 // -sound <file> : the PSG to a WAV,
    if (sound != NULL && (soundFile = fopen(sound,"wb")) != NULL) {                 // in emulated time (use -headless).
        PSGSetSampleRate(SOUND_FILE_RATE);
        SoundHeader();
    }
    if (!INPHoldKey(Option(argc,argv,"-key"))) LOG("-key : no such key");          // -key : a key held (tests).
    if (!INPPress(Option(argc,argv,"-press"))) LOG("-press : a key or the list is wrong");   // -press : keys at frames (tests).
    const char *seed = Option(argc,argv,"-random");                                 // -random <seed> : random keys (tests).
    if (seed != NULL) INPRandom((uint32_t)strtoul(seed,NULL,10));
    const char *check = Option(argc,argv,"-check");                                 // -check <file> : documents/mirrors.md

    cycles = 0;
    if (!StartMachine(argc,argv)) {                                                 // Nothing to run : on the PC, stop
        #ifdef RUNTIME                                                              // (unless control.py can LOAD).
        if (!Flag(argc,argv,"-control")) return 1;
        #endif
        LOG("Waiting for control.py to LOAD a BIOS and cartridge.");
    }
    if (check != NULL) CHKStart();                                                  // (the PC only).
    DSPInitialise();                                                                // Start drawing the video.
    if (!loaded) MENUOpen();                                                        // Nothing to run : choose one.
    if (Flag(argc,argv,"-debug")) DBGStartStopped();                                // -debug : start in the debugger.

    uint32_t lastClock = COMClock();
    int32_t budget = 0;
    uint32_t reportTime = COMClock();                                               // Every 10s, the speed (the log).
    uint64_t reportCycles = cycles,reportFrames = VDPFrameCount();
    while (COMAppRunning()) {
        CTLUpdate();                                                                // control.py's commands.
        DBGUpdate();                                                                // F10 : the debugger.
        if (!DBGIsStopped()) MENUUpdate();                                          // F7, F12 : the menus.
        if (!loaded || CTLIsPaused() || MENUIsOpen() || DBGIsStopped()) {           // Nothing to run, paused, a menu.
            lastClock = COMClock();budget = 0;
        } else if (fast) {                                                                 // Flat out : run for about 10ms.
            uint32_t start = COMClock();
            do {
                RunSlice(MAX_SLICE);
            } while (COMClock() - start < 10 && COMAppRunning() &&
                     (frameLimit == 0 || VDPFrameCount() < frameLimit));            // (-frames : exactly.)
        } else {                                                                    // At CPU_CLOCK_KHZ : cycles for the
            uint32_t now = COMClock();                                              // time passed.
            budget += (now - lastClock) * speedKHz;
            lastClock = now;
            if (budget > 20 * speedKHz) budget = 20 * speedKHz;                     // No catching up after a stall.
            while (budget > 0 && COMAppRunning() && (frameLimit == 0 || VDPFrameCount() < frameLimit))
                budget -= RunSlice(MAX_SLICE);
        }
        if (frameLimit != 0 && VDPFrameCount() >= frameLimit) {
            LOG("%llu frames, %llu cycles",(unsigned long long)VDPFrameCount(),(unsigned long long)cycles);
            if (traceFile != NULL) { fclose(traceFile);traceFile = NULL; }
            if (soundFile != NULL) { SoundHeader();fclose(soundFile);soundFile = NULL; }
            if (dump != NULL) MemoryDump(dump);
            if (Option(argc,argv,"-canvas") != NULL) CanvasDump(Option(argc,argv,"-canvas"));
            if (check != NULL) CHKReport(check);
            #ifdef RUNTIME
            SYSExit(0);
            #endif
            break;
        }
        COMUpdate();                                                                // Update stuff.
        if (VDPFrameCount() < reportFrames) reportFrames = 0;                       // (Reset : the frames count again.)
        if (COMClock() - reportTime >= 10000) {
            uint32_t ms = COMClock() - reportTime;
            LOG("65C02 at %u kHz, %u frames a second",(unsigned)((cycles - reportCycles) / ms),
                (unsigned)((VDPFrameCount() - reportFrames) * 1000 / ms));
            reportTime += ms;reportCycles = cycles;reportFrames = VDPFrameCount();
        }
    }
    if (traceFile != NULL) fclose(traceFile);
    return 0;                                                                       // Only reached when the emulator is closed.
}
