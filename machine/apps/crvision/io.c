// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      io.c
//      Purpose :   The PIA's wiring (documents/spec.md section 5) : the controllers on its
//                  ports, the PSG on port B with CB2 (write) and CB1 (READY).
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      PA0-PA3     out : the controller row, active low : PA0 player 1's joystick, PA1 its
//                  keys, PA2 player 2's joystick, PA3 its keys.
//      PA6, PA7    the cassette (motor, data) : not yet ; PA7 reads 1.
//      PB0-PB7     in : the rows selected, ANDed, active low (pressed is 0).
//                  out : the PSG's byte.
//      CB2         out : the PSG's write strobe : it takes the byte when CB2 goes low.
//      CB1         in : the PSG's READY : low for 32 cycles (of its 2MHz) after a write.
//
// *******************************************************************************************

#include "crvision.h"
#include "machine.h"

#define PSG_WRITE_CYCLES    (32)                                                    // READY low after a write.

static uint8_t rows[4];                                                             // Lines pressed, 1 = pressed.
static uint64_t ioNow = 0;                                                          // The time of this access.
static uint64_t psgReady = 0;                                                       // When READY goes high again.

/**
 * @brief      The pins the PIA reads.
 */
static uint8_t _Input(int port,uint8_t outputs,uint8_t ddr) {
    if (port == PIA_A) return 0xFF;                                                 // (PA7 : the cassette, later.)
    uint8_t select = PIAGetOutput(PIA_A);                                           // Port B : the selected rows.
    uint8_t pins = 0xFF;
    for (int r = 0;r < 4;r++)
        if ((select & (1 << r)) == 0) pins &= ~rows[r];
    return pins;
}

/**
 * @brief      CA2 or CB2 changed : CB2 going low writes port B to the PSG, and READY goes low.
 */
static void _Output(int port,bool level) {
    if (port != PIA_B || level) return;
    SoundUpdate(ioNow);                                                             // (-sound : up to now first.)
    PSGWrite(PIAGetOutput(PIA_B));
    psgReady = ioNow + PSG_WRITE_CYCLES;
    PIASetC1(PIA_B,false);
}

/**
 * @brief      Power on.
 */
void IOReset(void) {
    PIAReset();
    PIASetHandlers(_Input,_Output);
    for (int r = 0;r < 4;r++) rows[r] = 0;
    psgReady = 0;
    PIASetC1(PIA_B,true);                                                           // READY : high.
}

/**
 * @brief      Time has passed : READY goes high when the PSG has taken its byte.
 */
void IOUpdate(uint64_t now) {
    ioNow = now;
    if (now >= psgReady) PIASetC1(PIA_B,true);
}

uint8_t IORead(uint16_t address,uint64_t now) {
    IOUpdate(now);
    return PIARead(address & 3);
}

void IOWrite(uint16_t address,uint8_t data,uint64_t now) {
    IOUpdate(now);
    PIAWrite(address & 3,data);
}

/**
 * @brief      The lines pressed on a row (1 = pressed) : input.c sets them.
 */
void IOSetRow(int row,uint8_t pressed) {
    rows[row & 3] = pressed;
}
