// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      pia6821.c
//      Purpose :   The 6821 PIA, written from the data sheet's description of its registers.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Control register (CRA / CRB) :
//
//      bit 7       C1 flag : an active edge on C1. Read only ; cleared by reading the port.
//      bit 6       C2 flag : an active edge on C2 when it is an input. Likewise.
//      bits 5-3    C2 : 0xx input (bit 4 : the active edge, 1 rising ; bit 3 : IRQ enable)
//                       100 handshake : low after the port is written (B) or read (A), high
//                           again when the C1 flag is set
//                       101 pulse : low for a cycle after the port is written (B) or read (A)
//                       11x output : the level of bit 3
//      bit 2       0 : register 0 / 2 is the direction register ; 1 : the port.
//      bit 1       C1's active edge : 0 falling, 1 rising.
//      bit 0       C1 IRQ enable.
//
//      Here a pulse is a write of 0 then 1 to the output handler, at once.
//
// *******************************************************************************************

#include "pia_module.h"

typedef struct {
    uint8_t out;                                                                    // Output register
    uint8_t ddr;                                                                    // Direction : 1 output
    uint8_t cr;                                                                     // Control register
    bool c1;                                                                        // C1's level
    bool c2;                                                                        // C2's level, as an output
} PIAPORT;

static PIAPORT ports[2];
static PIAINPUT inputHandler = NULL;
static PIAOUTPUT outputHandler = NULL;

/**
 * @brief      C2, as an output, to a level : tell the machine if it changed.
 */
static void _SetC2(int port,bool level) {
    if (ports[port].c2 == level) return;
    ports[port].c2 = level;
    if (outputHandler != NULL) outputHandler(port,level);
}

/**
 * @brief      The port was written (B) or read (A) : C2 handshake or pulse.
 */
static void _Strobe(int port) {
    int mode = (ports[port].cr >> 3) & 7;
    if (mode == 4) _SetC2(port,false);                                              // Handshake : low until C1.
    if (mode == 5) { _SetC2(port,false);_SetC2(port,true); }                         // Pulse : a cycle low.
}

void PIAReset(void) {
    for (int p = 0;p < 2;p++) {
        ports[p].out = ports[p].ddr = ports[p].cr = 0;
        ports[p].c1 = false;
        ports[p].c2 = true;                                                         // (An input : high, pulled up.)
    }
}

void PIASetHandlers(PIAINPUT input,PIAOUTPUT output) {
    inputHandler = input;outputHandler = output;
}

/**
 * @return     What is read from the port : the output bits from the output register,
 *             the input bits from the pins.
 */
static uint8_t _ReadPort(int port) {
    PIAPORT *p = &ports[port];
    uint8_t pins = (inputHandler != NULL) ? inputHandler(port,p->out,p->ddr) : 0xFF;
    return (p->out & p->ddr) | (pins & ~p->ddr);
}

uint8_t PIARead(int reg) {
    int port = (reg >> 1) & 1;
    PIAPORT *p = &ports[port];
    if (reg & 1) return p->cr;                                                      // CRA / CRB.
    if ((p->cr & 0x04) == 0) return p->ddr;                                         // DDR.
    uint8_t v = _ReadPort(port);                                                    // The port : the flags are cleared,
    p->cr &= 0x3F;
    if (port == PIA_A) _Strobe(PIA_A);                                              // and A's C2 strobed by reading.
    return v;
}

void PIAWrite(int reg,uint8_t data) {
    int port = (reg >> 1) & 1;
    PIAPORT *p = &ports[port];
    if (reg & 1) {                                                                  // CRA / CRB : bits 7-6 read only.
        p->cr = (p->cr & 0xC0) | (data & 0x3F);
        if ((data & 0x30) == 0x30) _SetC2(port,(data & 0x08) != 0);                 // C2 output, set by bit 3.
        else if ((data & 0x30) == 0x20) _SetC2(port,true);                          // Handshake / pulse : high to start.
        return;
    }
    if ((p->cr & 0x04) == 0) { p->ddr = data;return; }                              // DDR.
    p->out = data;                                                                  // The port : B's C2 strobed by writing.
    if (port == PIA_B) _Strobe(PIA_B);
}

/**
 * @brief      C1's level : an active edge sets the flag (bit 7) ; in handshake mode C2
 *             goes high again.
 */
void PIASetC1(int port,bool level) {
    PIAPORT *p = &ports[port];
    if (p->c1 == level) return;
    bool rising = level;
    p->c1 = level;
    if (rising != ((p->cr & 0x02) != 0)) return;                                    // Not the active edge.
    p->cr |= 0x80;
    if (((p->cr >> 3) & 7) == 4) _SetC2(port,true);                                 // Handshake done.
}

uint8_t PIAGetOutput(int port) {
    return (ports[port].out & ports[port].ddr) | (uint8_t)~ports[port].ddr;
}

uint8_t PIAGetControl(int port) {
    return ports[port].cr;
}

uint8_t PIAGetDirection(int port) {
    return ports[port].ddr;
}

uint8_t PIAGetRegister(int port) {
    return ports[port].out;
}
