// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      machine.h
//      Purpose :   The CreatiVision : shared definitions.
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include <stdint.h>
#include <stdbool.h>

#define CPU_CLOCK_HZ    (2000000)                                                   // documents/spec.md section 1

//
//      Memory (bus.c) : RAM, I/O, the cartridge and the BIOS, and the 65C02.
//
void MEMClear(void);                                                                // All $00, RAM 0 ; the printer's status.
void MEMStore(uint16_t address,uint8_t data);                                       // Put a byte in (the loader).
const uint8_t *MEMGetImage(void);                                                   // The 64K as the CPU sees it (-memdump).
uint8_t MEMPeek(uint16_t address);                                                  // control.py : no I/O ($FF).
void MEMPoke(uint16_t address,uint8_t data);                                        // RAM or ROM, not I/O.
uint8_t *MEMPointer(uint16_t address);                                              // Where a byte is : NULL for I/O.

//
//      The machine (main.c), for the menus and the debugger.
//
int MACStep(void);                                                                  // One instruction (the debugger).
void MACReset(void);                                                                // Reset, with the same files.
bool MACLoadCartridge(const char *fileName);                                        // The options now, with this -cart.
void MACSetFast(bool on);
bool MACGetFast(void);
void MACSetSpeed(int kHz);                                                          // 2000 is the real speed.
int MACGetSpeed(void);

//
//      The menus (menu.c) : F7 the cartridges, F12 the main menu.
//
void MENUUpdate(void);
void MENUOpen(void);
void MENUOpenMain(void);
bool MENUIsOpen(void);

//
//      The debugger (debugger.c) : F10.
//
void DBGUpdate(void);
void DBGStop(void);
void DBGStartStopped(void);
bool DBGIsStopped(void);
bool DBGBreak(void);                                                                // A STP was run : a breakpoint ?

int BUSExecute(uint64_t start,int cycles);                                          // Run the CPU : the cycles run.
void SoundUpdate(uint64_t now);                                                     // -sound : the WAV up to now.

//
//      The PIA's wiring (io.c) : the controllers and the PSG.
//
void IOReset(void);
void IOUpdate(uint64_t now);                                                        // Time has passed.
uint8_t IORead(uint16_t address,uint64_t now);
void IOWrite(uint16_t address,uint8_t data,uint64_t now);
void IOSetRow(int row,uint8_t pressed);                                             // Lines pressed (1) on row 0-3.

//
//      The PC's keyboard and gamepads (input.c).
//
void INPUpdate(void);                                                               // Once a frame.
bool INPPress(const char *list);                                                    // -press (tests).
bool INPHoldKey(const char *name);                                                  // -key (tests).
void INPStart(bool on);                                                             // Reset once the BIOS has run (-nostartreset).
void INPRandom(uint32_t seed);                                                      // -random : random keys (tests).

//
//      -check (check.c, the PC only) : what the program does that the real machine may not
//      do the same : see documents/mirrors.md.
//
extern bool checking;
void CHKStart(void);                                                                // After the reset.
void CHKInstruction(uint16_t pc);                                                   // An instruction starts at pc.
void CHKAccess(uint16_t address,bool write);                                        // A read or write.
void CHKReport(const char *file);

//
//      Loading (loader.c) : the BIOS and the cartridge.
//
bool LDRLoad(int argc,char *argv[]);
int LDRCartridgeSize(void);                                                         // Its type in bytes, 0 none.
