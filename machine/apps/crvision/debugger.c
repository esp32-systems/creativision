// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      debugger.c
//      Purpose :   The 65C02 debugger : F10. In every build, on the board and the PC.
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      From eloise's 6309 debugger (as c65-emulator's and enterprise-plus's : the Neo6502
//      emulator's keys). F10 stops the machine and shows it, over the whole picture (the
//      VDP's overlay, so the board draws it on core 1 as it draws the picture) :
//
//          the code disassembled from the code address (the PC highlighted, the
//          breakpoint marked), the 65C02's registers and flags, the cycle count, and
//          memory from the data address (I/O, $1000-$3FFF, shows as $FF : reading it
//          would change it).
//
//      Stopped :   F5 (or F10, or Esc) run           F7 step            F8 step over a JSR
//                  F9 the breakpoint at the code address (again : none)
//                  F2 the code address back to the PC
//                  0-9 A-F the code address ; with SHIFT or CTRL the data address
//                  F1 reset                          TAB (held) the CreatiVision's screen
//      Running :   F10 stops.
//
//      Running, the CPU goes at full speed : the breakpoint and the step over address have
//      STP ($DB, which no CreatiVision program uses) written over them, and the bytes are
//      put back when it stops. A STP at one of them stops the machine here (DBGBreak()).
//      -debug starts it stopped.
//
// *******************************************************************************************

#include <string.h>
#include <stdio.h>
#include <stdarg.h>

#include "crvision.h"
#include "machine.h"
#include "usb_keycodes.h"

#define COLS        (40)                                                            // 16 x 16 characters : the
#define ROWS        (30)                                                            // whole 640 x 480.
#define CODE_LINES  (17)
#define MEMORY_TOP  (19)
#define MEMORY_LINES (8)
#define BREAK_OPCODE (0xDB)                                                         // STP

#define C_BACK      (VID_BLACK)                                                     // V9938 colours : black,
#define C_ADDRESS   (3)                                                             // light green,
#define C_DATA      (7)                                                             // cyan,
#define C_HIGHLIGHT (11)                                                            // light yellow,
#define C_BREAK     (8)                                                             // red,
#define C_HELP      (15)                                                            // white.

static bool stopped = false,showing = false;
static uint16_t codeAddress = 0,dataAddress = 0;
static int breakpoint = -1,stepBreakpoint = -1;                                     // -1 : none.

typedef struct { char text[COLS];uint8_t ink[COLS];uint8_t paper[COLS]; } ROW;
typedef struct { ROW row[ROWS]; } SCREEN;
static SCREEN screens[2];                                                           // The one shown, and the one made.
static volatile int shown = 0;
static SCREEN *build = &screens[1];

// *******************************************************************************************
//
//                                          Drawing
//
// *******************************************************************************************

/**
 * @brief      The overlay : line y of the debugger's screen, unless TAB is held.
 */
static void Overlay(int y,uint8_t *pixels) {
    if (!showing) return;
    const ROW *r = &screens[shown].row[y / 16];
    const uint8_t *font = DSPGetSystemFont() + ((y % 16) / 2);
    for (int c = 0;c < COLS;c++) {
        uint8_t bits = font[(uint8_t)r->text[c] * 8],ink = r->ink[c],paper = r->paper[c];
        for (int b = 0;b < 8;b++) {
            pixels[0] = pixels[1] = (bits & 0x80) ? ink : paper;
            pixels += 2;bits <<= 1;
        }
    }
}

static void Text(int col,int row,int ink,int paper,const char *format,...) __attribute__((format(printf,5,6)));
static void Text(int col,int row,int ink,int paper,const char *format,...) {
    char buffer[COLS+1];
    va_list args;
    va_start(args,format);
    vsnprintf(buffer,sizeof(buffer),format,args);
    va_end(args);
    for (char *p = buffer;*p != '\0' && col < COLS;p++,col++) {
        build->row[row].text[col] = *p;build->row[row].ink[col] = ink;build->row[row].paper[col] = paper;
    }
}

/**
 * @brief      Make the screen, and show it.
 */
static void Redraw(void) {
    for (int r = 0;r < ROWS;r++) {
        memset(build->row[r].text,' ',COLS);
        memset(build->row[r].ink,C_DATA,COLS);
        memset(build->row[r].paper,C_BACK,COLS);
    }
    char buffer[24];
    uint16_t a = codeAddress;                                                       // The code.
    for (int row = 0;row < CODE_LINES;row++) {
        bool isPC = (a == c02.pc);
        Text(0,row,isPC ? C_HIGHLIGHT : C_ADDRESS,(a == breakpoint) ? C_BREAK : C_BACK,"%04X",a);
        int size = C02Disassemble(a,MEMPeek,buffer);
        Text(5,row,isPC ? C_HIGHLIGHT : C_DATA,C_BACK,"%s",buffer);
        a += size;
    }
    struct { const char *name;unsigned value;int digits; } regs[] = {               // The registers.
        { "A",c02.a,2 },{ "X",c02.x,2 },{ "Y",c02.y,2 },{ "S",c02.s,2 },{ "PC",c02.pc,4 },{ "P",c02.p,2 } };
    for (int i = 0;i < 6;i++) {
        Text(26,i,C_ADDRESS,C_BACK,"%s",regs[i].name);
        Text(29,i,C_DATA,C_BACK,"%0*X",regs[i].digits,regs[i].value);
    }
    Text(26,7,C_ADDRESS,C_BACK,"NV-BDIZC");                                         // The flags.
    for (int i = 0;i < 8;i++) Text(26+i,8,C_DATA,C_BACK,"%c",(c02.p & (0x80 >> i)) ? '1' : '0');
    Text(26,10,C_ADDRESS,C_BACK,"CY");
    Text(29,10,C_DATA,C_BACK,"%010llu",(unsigned long long)c02.totalCycles);
    Text(26,11,C_ADDRESS,C_BACK,"FR");
    Text(29,11,C_DATA,C_BACK,"%llu",(unsigned long long)VDPFrameCount());
    Text(26,12,C_ADDRESS,C_BACK,"BP");
    if (breakpoint >= 0) Text(29,12,C_DATA,C_BACK,"%04X",breakpoint); else Text(29,12,C_DATA,C_BACK,"----");
    if (c02.waiting) Text(26,14,C_HIGHLIGHT,C_BACK,"WAI");
    if (c02.stopped) Text(26,14,C_HIGHLIGHT,C_BACK,"STP");

    a = dataAddress;                                                                // Memory.
    for (int row = MEMORY_TOP;row < MEMORY_TOP + MEMORY_LINES;row++) {
        Text(0,row,C_ADDRESS,C_BACK,"%04X",a);
        for (int i = 0;i < 8;i++,a++) {
            uint8_t b = MEMPeek(a);
            Text(5+i*3,row,C_DATA,C_BACK,"%02X",b);
            Text(30+i,row,C_DATA,C_BACK,"%c",(b >= 0x20 && b < 0x7F) ? b : '.');
        }
    }
    Text(0,28,C_HELP,C_BACK,"F5 Run F7 Step F8 Over F9 Break F1 Reset");
    Text(0,29,C_HELP,C_BACK,"F2 PC  0-F Code  Shift 0-F Data  Tab");
    int made = (shown == 0) ? 1 : 0;                                                // Show the one made,
    shown = made;                                                                   // make the next in the other.
    build = &screens[1 - made];
}

// *******************************************************************************************
//
//                                  Breakpoints in memory
//
// *******************************************************************************************

static struct { uint8_t *where;uint8_t original;uint16_t address; } patches[2];
static int patchCount = 0;

static void Patch(int address) {
    if (address < 0) return;
    uint8_t *p = MEMPointer(address);
    if (p == NULL) return;                                                          // (I/O : not there.)
    for (int i = 0;i < patchCount;i++) if (patches[i].where == p) return;           // Already (both at the same place).
    patches[patchCount].where = p;
    patches[patchCount].original = *p;
    patches[patchCount].address = address;
    patchCount++;
    *p = BREAK_OPCODE;
}

static void Unpatch(void) {
    while (patchCount > 0) {
        patchCount--;
        *patches[patchCount].where = patches[patchCount].original;
    }
}

// *******************************************************************************************
//
//                                  Stopping and running
//
// *******************************************************************************************

/**
 * @brief      Stop : the breakpoints out of memory, the sound off, the screen at the PC.
 */
void DBGStop(void) {
    Unpatch();
    stopped = showing = true;
    stepBreakpoint = -1;
    codeAddress = c02.pc;
    SNDMute(true);
    Redraw();
    VIDSetOverlay(Overlay);
}

static void Run(void) {
    if (c02.pc == breakpoint || c02.pc == stepBreakpoint) MACStep();               // Off the breakpoint first.
    Patch(breakpoint);
    Patch(stepBreakpoint);
    stopped = showing = false;
    VIDSetOverlay(NULL);
    SNDMute(false);
}

/**
 * @brief      The CPU has run a STP : at a breakpoint, put the PC back on it and stop.
 *
 * @return     true if it was a breakpoint.
 */
bool DBGBreak(void) {
    uint16_t at = (c02.pc - 1) & 0xFFFF;
    for (int i = 0;i < patchCount;i++) {
        if (patches[i].address == at) {
            c02.stopped = false;c02.pc = at;
            DBGStop();
            return true;
        }
    }
    return false;
}

/**
 * @brief      -debug : start stopped.
 */
void DBGStartStopped(void) {
    DBGStop();
}

/**
 * @return     true if the machine is stopped in the debugger.
 */
bool DBGIsStopped(void) {
    return stopped;
}

// *******************************************************************************************
//
//                                          Keys
//
// *******************************************************************************************

static const uint8_t hexKeys[16] = {
    KEY_0,KEY_1,KEY_2,KEY_3,KEY_4,KEY_5,KEY_6,KEY_7,KEY_8,KEY_9,KEY_A,KEY_B,KEY_C,KEY_D,KEY_E,KEY_F
};

/**
 * @brief      The keys, each time round the main loop : F10 stops ; stopped, the keys work it.
 */
void DBGUpdate(void) {
    static bool wasDown[256];
    static uint32_t lastDraw = 0;
    bool keys[256];
    for (int i = 0;i < 256;i++) keys[i] = KBDIsUSBKeyDown(i);
    #define PRESSED(k)  (keys[k] && !wasDown[k])
    if (!stopped) {
        if (PRESSED(KEY_F10) && !MENUIsOpen()) DBGStop();
        memcpy(wasDown,keys,sizeof(wasDown));
        return;
    }
    bool changed = false;
    bool shift = keys[KEY_LEFTSHIFT] || keys[KEY_RIGHTSHIFT] || keys[KEY_LEFTCTRL] || keys[KEY_RIGHTCTRL];
    for (int i = 0;i < 16;i++) {                                                    // Hex digits into the code address,
        if (PRESSED(hexKeys[i])) {                                                  // with SHIFT or CTRL the data address.
            uint16_t *a = shift ? &dataAddress : &codeAddress;
            *a = (uint16_t)((*a << 4) | i);
            changed = true;
        }
    }
    if (PRESSED(KEY_F1)) { MACReset();codeAddress = c02.pc;changed = true; }        // F1 : reset
    if (PRESSED(KEY_F2)) { codeAddress = c02.pc;changed = true; }                   // F2 : back to the PC
    if (PRESSED(KEY_F7)) { MACStep();codeAddress = c02.pc;changed = true; }         // F7 : step
    if (PRESSED(KEY_F8)) {                                                          // F8 : step over a JSR
        if (MEMPeek(c02.pc) == 0x20) {
            stepBreakpoint = (c02.pc + 3) & 0xFFFF;
            Run();
        } else {
            MACStep();codeAddress = c02.pc;changed = true;
        }
    }
    if (PRESSED(KEY_F9)) {                                                          // F9 : the breakpoint here, or
        breakpoint = (breakpoint == codeAddress) ? -1 : codeAddress;                // none if it was here.
        changed = true;
    }
    if (stopped && (PRESSED(KEY_F5) || PRESSED(KEY_F10) || PRESSED(KEY_ESC))) Run();// F5 : run
    if (stopped) {
        bool show = !keys[KEY_TAB];                                                 // TAB held : the picture.
        if (show != showing) { showing = show;VIDMarkAllChanged(); }
        if (changed || COMClock() - lastDraw >= 250) { Redraw();lastDraw = COMClock(); }
    }
    memcpy(wasDown,keys,sizeof(wasDown));
}
