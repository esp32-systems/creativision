// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      screen.c
//      Purpose :   6502 debugger : the screen, as a grid of characters.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A grid of GRID_WIDTH x GRID_HEIGHT characters (a 5 x 7 font in 6 x 8 cells), which platform.c shows. The rows and columns below are from 0, after a
//      blank row at the top and a blank column on the left (and there is a blank row at
//      the bottom, and a blank column on the right) :
//
//          Rows 0-17, columns 0-41     Disassembly from the code address : the address,
//                                      then the instruction from column 8 (34 characters
//                                      at most)
//          Rows 0-6, columns 43-65     A, X, Y, the status (its flags are letters, if set), S, PC
//          Rows 5-12, columns 43-65    An interrupt wanted ; the cycles ; the breakpoint ; the vectors ; JAMMED, by an
//                                      opcode that stops the 6502
//          Rows 15-17                  The machine's own
//          Rows 19-26                  Memory from the data address : the address, 16 bytes, and as characters
//

#include <stdio.h>
#include <string.h>
#include "common_module.h"
#include "cpu6502.h"
#include "cpu_debugger.h"
#include "debugger_local.h"

#define CODE_LINES      (18)                                                        // Disassembly lines
#define CODE_WIDTH      (34)                                                        // Its text, at most
#define MEMORY_TOP      (19)                                                        // Memory rows
#define MEMORY_LINES    (8)
#define LEFT_MARGIN     (1)                                                         // A blank column each side,
#define TOP_MARGIN      (1)                                                         // and a blank row above and below.
#define REGISTERS       (43)                                                        // Where the registers start

DBGCELL dbgGrid[GRID_HEIGHT][GRID_WIDTH];                                           // What is shown,
uint8_t dbgRowShift[GRID_HEIGHT];
static DBGCELL work[GRID_HEIGHT][GRID_WIDTH];                                       // and where the screen is drawn first : only
static uint8_t workShift[GRID_HEIGHT];                                              // the changes are copied.
const uint16_t dbgColours[5] = { 0x004,0x0F0,0x0FF,0xFF0,0xF00 };

/**
 * @brief      Put text in the grid. (Not inlined : GCC's array bounds check, -O2, then
 *             wrongly thinks it runs past the end of the strings.)
 */
static __attribute__((noinline)) void _Text(int col,int row,const char *text,int colour,int background) {
    row += TOP_MARGIN;
    for (col += LEFT_MARGIN;*text != '\0' && col < GRID_WIDTH - LEFT_MARGIN;text++,col++) {
        int c = (uint8_t)*text;
        if (c < 0x20 || c > 0x7F) c = '?';
        work[row][col].character = c;
        work[row][col].colours = (colour << 4) | background;
    }
}

/**
 * @brief      Put a hex number in the grid.
 */
static void _Hex(int col,int row,uint32_t value,int digits,int colour,int background) {
    char buffer[12];
    snprintf(buffer,sizeof(buffer),"%0*X",digits,(unsigned)value);
    _Text(col,row,buffer,colour,background);
}

/**
 * @brief      A register : its name, then its value.
 */
static void _Register(int col,int row,const char *name,uint32_t value,int digits) {
    _Text(col,row,name,DBG_ADDRESS,DBG_BACKGROUND);
    _Hex(col + strlen(name) + 1,row,value,digits,DBG_DATA,DBG_BACKGROUND);
}

static uint64_t frameStart = 0;                                                     // The cycle count when this frame began

/**
 * @brief      The machine calls this when each frame begins.
 */
void DBGNewFrame(void) { frameStart = m6502.totalCycles; }

static void _Cycles(int col,int row) {                                              // Since then (a reset can put the count back)
    char buffer[12];
    const uint64_t now = m6502.totalCycles;
    snprintf(buffer,sizeof(buffer),"%u",(unsigned)(now < frameStart ? now : now - frameStart));
    _Text(col,row,buffer,DBG_DATA,DBG_BACKGROUND);
}

/**
 * @brief      Fill the grid with the debugger screen.
 */
void DBGDrawScreen(void) {
    for (int row = 0;row < GRID_HEIGHT;row++) {
        workShift[row] = 0;
        for (int col = 0;col < GRID_WIDTH;col++) {
            work[row][col].character = ' ';
            work[row][col].colours = DBG_BACKGROUND;
        }
    }

    char buffer[96];
    uint32_t a = dbg.codeAddress;                                                   // Disassembly
    for (int row = 0;row < CODE_LINES;row++) {
        bool isPC = (a == m6502.pc);
        _Hex(0,row,a,4,isPC ? DBG_HIGHLIGHT : DBG_ADDRESS,((int32_t)a == dbg.breakpoint) ? DBG_BREAKPOINT : DBG_BACKGROUND);
        int size = M6502Disassemble(a,dbgPeek,buffer);
        buffer[CODE_WIDTH] = '\0';
        _Text(8,row,buffer,isPC ? DBG_HIGHLIGHT : DBG_DATA,DBG_BACKGROUND);
        a = (a + size) & 0xFFFF;
    }

    _Register(REGISTERS,0,"A ",m6502.a,2);
    _Register(REGISTERS,1,"X ",m6502.x,2);
    _Register(REGISTERS,2,"Y ",m6502.y,2);
    _Register(REGISTERS,3,"P ",m6502.p,2);
    for (int i = 0;i < 8;i++) buffer[i] = (m6502.p & (0x80 >> i)) ? "NV-BDIZC"[i] : '-';
    buffer[8] = '\0';
    _Text(REGISTERS + 9,3,buffer,DBG_DATA,DBG_BACKGROUND);
    _Register(REGISTERS,4,"S ",0x100 | m6502.s,4);
    _Register(REGISTERS,5,"PC",m6502.pc,4);
    if (m6502.lines & M6502_LINE_NMI) _Text(REGISTERS + 9,5,"NMI",DBG_HIGHLIGHT,DBG_BACKGROUND);
    if (m6502.lines & M6502_LINE_IRQ) _Text(REGISTERS + 13,5,"IRQ",DBG_HIGHLIGHT,DBG_BACKGROUND);
    _Text(REGISTERS,7,"CY",DBG_ADDRESS,DBG_BACKGROUND);
    _Cycles(REGISTERS + 3,7);
    _Text(REGISTERS,8,"BP",DBG_ADDRESS,DBG_BACKGROUND);                              // The breakpoint, if there is one.
    if (dbg.breakpoint >= 0) _Hex(REGISTERS + 3,8,dbg.breakpoint,4,DBG_DATA,DBG_BACKGROUND);
    else _Text(REGISTERS + 3,8,"----",DBG_DATA,DBG_BACKGROUND);
    static const char *vectors[3] = { "NMI   ","RESET ","IRQ   " };
    for (int i = 0;i < 3;i++) _Register(REGISTERS,10 + i,vectors[i],dbgPeek(0xFFFA + i * 2) | (dbgPeek(0xFFFB + i * 2) << 8),4);
    if (m6502.jammed) _Text(REGISTERS + 13,10,"JAMMED",DBG_BREAKPOINT,DBG_BACKGROUND);

    for (int i = 0;i < 6 && dbgInfo != NULL;i++) {                                  // The machine's own : 2 columns of 3
        const char *name = "";
        buffer[0] = '\0';
        dbgInfo(i,&name,buffer);
        const int column = REGISTERS + (i / 3) * 12;
        _Text(column,15 + i % 3,name,DBG_ADDRESS,DBG_BACKGROUND);
        _Text(column + 4,15 + i % 3,buffer,DBG_DATA,DBG_BACKGROUND);
    }

    a = dbg.dataAddress;                                                            // Memory : 16 bytes, then as text.
    for (int row = MEMORY_TOP;row < MEMORY_TOP + MEMORY_LINES;row++) {
        _Hex(0,row,a,4,DBG_ADDRESS,DBG_BACKGROUND);
        for (int i = 0;i < 16;i++) {
            const uint8_t b = dbgPeek((uint16_t)(a + i));
            _Hex(6 + i * 2 + i / 2,row,b,2,DBG_DATA,DBG_BACKGROUND);
            const char ch[2] = { (char)((b >= 0x20 && b < 0x7F) ? b : '.'),'\0' };
            _Text(49 + i,row,ch,DBG_DATA,DBG_BACKGROUND);
        }
        a = (a + 16) & 0xFFFF;
    }

    for (int row = 0;row < GRID_HEIGHT;row++) {                                     // Copy the changes to the screen.
        dbgRowShift[row] = workShift[row];
        for (int col = 0;col < GRID_WIDTH;col++) {
            if (work[row][col].character != dbgGrid[row][col].character ||
                        work[row][col].colours != dbgGrid[row][col].colours) dbgGrid[row][col] = work[row][col];
        }
    }
}
