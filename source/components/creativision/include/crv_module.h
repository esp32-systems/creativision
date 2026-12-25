// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      crv_module.h
//      Purpose :   The CreatiVision, running on the display, interface.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include <stdio.h>
#include "common_module.h"

#define CRV_CLOCK_HZ        (2000000)                                               // The 6502, and the SN76489A
#define CRV_MAX_SPEED       (16)                                                    // Times real speed ; 0 is flat out
#define CRV_BIOS_SIZE       (2048)

//
//      The machine (crv_machine.c). CRVSetBIOS first : it is copied.
//
bool CRVInitialise(void);                                                           // The display, sound and storage must be started
void CRVSetBIOS(const uint8_t *bios);
void CRVReset(void);                                                                // Power off and on ; the cartridge stays in
bool CRVRunFrame(bool draw);                                                        // false if there is nothing to run
uint32_t CRVGetFrameCount(void);                                                    // Frames run since it started
uint8_t CRVPeek(uint16_t address);                                                  // Read it with no effect on the hardware
void CRVPoke(uint16_t address,uint8_t data);                                        // RAM or ROM, not the hardware
void CRVRunCPU(uint64_t until);                                                     // To this cycle
void CRVStepCPU(void);                                                              // One instruction
void CRVSetNTSC(int on);                                                            // 262 lines, not 313. Resets
int CRVGetNTSC(void);
void CRVSetStart(int on);                                                           // Press Reset for a game, once it has started. Resets
int CRVGetStart(void);
void CRVGetDebugInfo(int item,const char **name,char *value);                       // The debugger's lines, 0-5
bool CRVSaveState(const char *fileName);                                            // Memory, registers and VRAM (-dump)
//
//      Cartridges (crv_cartridge.c). File names are on the storage (the SD card) ; in the runtime, a file on
//      the PC is used if there is one of that name.
//
bool CRVInsertCartridge(const char *name);                                          // NULL : none. Resets
const char *CRVGetCartridge(void);                                                  // Its file, or NULL
int CRVReadFile(const char *name,uint8_t *data,int size);                           // -1 if it isn't there
//
//      The display (crv_display.c)
//
void CRVClearDisplay(void);                                                         // And draw it all next time
void CRVDrawPicture(void);                                                          // The lines that have changed
//
//      The controllers and keyboard (crv_controls.c)
//
#define CRV_ROWS            (4)                                                     // Left joystick, left keys, right joystick, right keys
void CRVWaitControls(void);                                                         // Ignore what is down now, until it is let go
void CRVPressReset(void);                                                           // The console's Reset key
void CRVHoldRows(const uint8_t *rows,int frames);                                   // control.py : lines pressed ; 0 frames : until changed
void CRVType(const char *text);                                                     // Type text : \n or \r is RETURN
int CRVTypingLeft(void);                                                            // Characters
bool CRVPressList(const char *list);                                                // <name>@<frame>+<frames>,... (tests)
void CRVSetRandom(uint32_t seed);                                                   // Press them at random (tests)
//
//      Running it at the right speed (crv_run.c)
//
bool CRVUpdate(void);                                                               // Run a frame if it is time : true if it did
void CRVSetSpeed(int times);                                                        // 1-16 ; 0 flat out
int CRVGetSpeed(void);
uint32_t CRVFrameMicroseconds(void);                                                // How long a frame takes, at the speed
void CRVPause(bool on);
bool CRVIsPaused(void);
void CRVRunFrames(uint32_t frames);                                                 // Run them, then pause
uint32_t CRVFramesLeft(void);
uint32_t CRVGetFramesDrawn(void);                                                   // Ever
void CRVDrawNextFrame(void);                                                        // Whatever the speed (a screenshot)
const char *CRVBuildCommit(void);
//
//      Tests, on the PC only (crv_testing.c). Each writes a file, finished by CRVTestClose.
//
#ifdef RUNTIME
bool CRVTestOption(const char *option,const char *value);                           // -trace, -sound ... : false if it isn't one
void CRVTestClose(void);
#endif
//
//      Where the main loop's time goes, in CRVCycleCount() units (totals, for PROFILE).
//
uint32_t CRVCycleCount(void);                                                       // (crv_profile.c)
uint32_t CRVCycleRate(void);                                                        // A second
//
enum { PROF_MACHINE,PROF_VIDEO,PROF_CONTROL,PROF_MENU,PROF_UPDATE,PROF_COUNT };
extern uint64_t crvProfile[PROF_COUNT];
#define PROFILE_START()     uint32_t _profileTime = CRVCycleCount()
#define PROFILE_NEXT(n)     { uint32_t _t = CRVCycleCount();crvProfile[n] += _t - _profileTime;_profileTime = _t; }
extern uint64_t crvBusyMicroseconds;                                                // Time in CRVRunFrame
