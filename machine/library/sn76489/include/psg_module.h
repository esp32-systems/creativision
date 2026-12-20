// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      psg_module.h
//      Purpose :   The SN76489A PSG : three tone channels and a noise channel.
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Written a byte at a time : %1rrrdddd latches register r (0 tone 1 period, 1 tone 1
//      volume, 2/3 tone 2, 4/5 tone 3, 6 noise control, 7 noise volume) and writes its low
//      4 bits ; %0xdddddd writes a tone period's upper 6 bits (or a 4 bit register's 4 bits).
//
// *******************************************************************************************

#pragma once
#include <stdint.h>
#include <stdbool.h>

#include "common_module.h"

#define PSG_CLOCK           (2000000)                                               // 2 MHz (documents/spec.md 9)

APIX void PSGReset(void);                                                           // Silent (all volumes off).
APIX uint16_t PSGGetRegister(int reg);                                              // Register 0-7 (tests, the debugger).
APIX void PSGWrite(uint8_t data);                                                   // A byte from the PIA's port B.
void PSGSetSampleRate(int rate);                                                    // The output's samples a second.
void PSGGetSample(int16_t *left,int16_t *right);                                    // The next sample (mono : both the same).
