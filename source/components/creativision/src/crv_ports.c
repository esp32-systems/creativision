// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      crv_ports.c
//      Purpose :   The PIA's wiring : the controllers and the sound chip.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      PA0-PA3     Out : the controller row, where 0 selects it. PA0 the left joystick, PA1 its keys, PA2 the right
//                  joystick, PA3 its keys
//      PA6, PA7    The cassette's motor and data. There isn't one : PA7 reads 1
//      PB0-PB7     In : the rows selected, ANDed, where 0 is pressed. Out : the SN76489A's byte
//      CB2         Out : the SN76489A takes the byte when it goes low
//      CB1         In : its READY, low for 32 of its clocks after that
//

#include "crv_local.h"
#include "pia_module.h"
#include "psg_module.h"

#define WRITE_CYCLES        (32)                                                    // READY is low

static uint64_t ready = 0;                                                          // When it goes high again

static uint8_t _Input(int port,uint8_t outputs,uint8_t ddr) {
    if (port == PIA_A) return 0xFF;
    const uint8_t select = PIAGetOutput(PIA_A);
    uint8_t pins = 0xFF;
    for (int row = 0;row < CRV_ROWS;row++) if ((select & (1 << row)) == 0) pins &= ~CRVReadRow(row);
    return pins;
}

static void _Output(int port,bool level) {
    if (port != PIA_B || level) return;
    PSGWrite(PIAGetOutput(PIA_B),CRVTime());
    ready = CRVTime() + WRITE_CYCLES;
    PIASetC1(PIA_B,false);
}

void CRVPortsReset(void) {
    PIAReset();
    PIASetHandlers(_Input,_Output);
    ready = 0;
    PIASetC1(PIA_B,true);
}

static void _Update(void) { if (CRVTime() >= ready) PIASetC1(PIA_B,true); }

uint8_t CRVPortsRead(uint16_t address) { _Update();return PIARead(address); }
void CRVPortsWrite(uint16_t address,uint8_t data) { _Update();PIAWrite(address,data); }
