// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      control_module.h
//      Purpose :   Control of the emulator from the PC (scripts/control.py), over the serial
//                  link, interface.
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include "common_module.h"

APIX void CTLUpdate(void);                                                          // Do any commands that have come.
APIX bool CTLIsPaused(void);                                                        // Paused (PAUSE).

//
//      The application provides these.
//
bool CTLLoad(int argc,char *argv[]);                                                // LOAD : its command line options
                                                                                    // (argv[0] is the name), then reset.
void CTLReset(void);                                                                // RESET : the same files again.
uint8_t CTLRead(uint16_t address);                                                  // PEEK : memory as the CPU sees it
void CTLWrite(uint16_t address,uint8_t data);                                       // (I/O without its side effects) ; POKE.
