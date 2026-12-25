// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      pia_module.h
//      Purpose :   The 6821 PIA : two 8 bit ports, each with a direction register, and the
//                  control lines CA1, CA2, CB1, CB2.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Registers (RS1 RS0) : 0 port A or DDRA (CRA bit 2), 1 CRA, 2 port B or DDRB (CRB bit 2),
//      3 CRB. CRx bits 7 and 6 are the Cx1 and Cx2 flags, set by an active edge, cleared by
//      reading the port. The IRQ outputs are not used (not connected on the CreatiVision).
//
//      The machine gives the PIA what is on the pins it reads (PIAINPUT) and is told when
//      CA2 or CB2, as outputs, change (PIAOUTPUT).
//
// *******************************************************************************************

#pragma once
#include <stdint.h>
#include <stdbool.h>

#include "common_module.h"

#define PIA_A               (0)
#define PIA_B               (1)

typedef uint8_t (*PIAINPUT)(int port,uint8_t outputs,uint8_t ddr);                  // The pins' levels (input bits).
typedef void (*PIAOUTPUT)(int port,bool level);                                     // CA2 (port 0) or CB2 (1) changed.

void PIAReset(void);                                                           // All registers 0.
void PIASetHandlers(PIAINPUT input,PIAOUTPUT output);
uint8_t PIARead(int reg);                                                      // Register 0-3.
void PIAWrite(int reg,uint8_t data);
void PIASetC1(int port,bool level);                                            // CA1 or CB1's level.
uint8_t PIAGetOutput(int port);                                                // What the port drives : the output
                                                                                    // register's output bits, 1 elsewhere.
uint8_t PIAGetControl(int port);                                               // CRA or CRB.
uint8_t PIAGetDirection(int port);                                             // DDRA or DDRB (1 output).
uint8_t PIAGetRegister(int port);                                              // The output register, all bits.
