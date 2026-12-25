// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      crv_local.h
//      Purpose :   The CreatiVision : what its files share.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include "crv_module.h"

#define CRV_RAM_SIZE        (0x400)                                                 // 1K

extern uint8_t crvRAM[CRV_RAM_SIZE];
extern uint8_t crvMemory[0x10000];                                                  // What is read, from $4000 up

uint64_t CRVTime(void);                                                             // Cycles since the reset, to the start of this instruction
void CRVExecute(int cycles);                                                        // crv_cpu.c : at least so many, or one instruction
void CRVMapCartridge(void);                                                         // The cartridge, into the memory
void CRVDisplayLine(int row,bool draw);                                             // The video chip's line, 0-239, kept (crv_display.c)
//
//      The PIA's wiring : the controllers and the SN76489A (crv_ports.c)
//
void CRVPortsReset(void);
uint8_t CRVPortsRead(uint16_t address);
void CRVPortsWrite(uint16_t address,uint8_t data);
//
//      The controllers (crv_controls.c)
//
void CRVControlsReset(void);
void CRVControlsFrame(void);                                                        // A frame has gone : look at them all
uint8_t CRVReadRow(int row);                                                        // Lines pressed, 1 is pressed
//
//      Tests (crv_testing.c, the PC only). crvTesting is set if there are any.
//
#ifdef RUNTIME
extern bool crvTesting;
extern bool crvChecking;                                                            // -check
bool CRVTestIsRecording(void);                                                      // -sound
void CRVTestInstruction(void);                                                      // Before each
void CRVTestAccess(uint16_t address,bool write);
#endif
