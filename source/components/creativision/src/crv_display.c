// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      crv_display.c
//      Purpose :   The CreatiVision's picture, on the display.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The video chip draws 240 lines of 320 pixels : the picture, 256 x 192, in its border. A pixel is 3 x 3 :
//      960 x 720, which is 4 : 3, in the middle of the display.
//
//      The lines are kept as they are made, and only those that aren't what is on the display already are sent to it
//      (on the board, by DMA from internal RAM).
//

#include <string.h>
#include "crv_local.h"
#include "display_module.h"
#include "tms9918_module.h"

#define PIXEL           (3)
#define PICTURE_WIDTH   (TMS_LINE_PIXELS * PIXEL)
#define PICTURE_X       ((DSP_WIDTH - PICTURE_WIDTH) / 2)

static uint8_t made[TMS_DISPLAY_LINES][TMS_LINE_PIXELS],drawn[TMS_DISPLAY_LINES][TMS_LINE_PIXELS];
static bool drawAll = true;

void CRVClearDisplay(void) {
    DSPFillRect(0,0,DSP_WIDTH,DSP_HEIGHT,0x000000);
    DSPFlush(0,DSP_HEIGHT);
    drawAll = true;
}

/**
 * @brief      The video chip's line, as the beam gets to it.
 */
void CRVDisplayLine(int row,bool draw) {
    if (!draw) { TMSSkipLine(row);return; }
    TMSDrawLine(row,made[row]);
    const uint8_t backdrop = TMSGetRegister(7) & 15;
    if (backdrop == 0) return;
    for (int i = 0;i < TMS_LINE_PIXELS;i++) if (made[row][i] == 0) made[row][i] = backdrop;// It is seen through 0
}

void CRVDrawPicture(void) {
    if (CRVGetCartridge() == NULL) return;
    for (int y = 0;y < TMS_DISPLAY_LINES;y++) {
        if (!drawAll && memcmp(drawn[y],made[y],TMS_LINE_PIXELS) == 0) continue;
        memcpy(drawn[y],made[y],TMS_LINE_PIXELS);
        uint8_t *buffer = DSPRowBuffer(),*p = buffer + PICTURE_X * DSP_BYTES_PER_PIXEL;
        for (int x = 0;x < TMS_LINE_PIXELS;x++) {
            const uint32_t rgb = TMSGetColour(made[y][x]);
            const uint8_t b = rgb,g = rgb >> 8,r = rgb >> 16;
            for (int i = 0;i < PIXEL;i++) { *p++ = b;*p++ = g;*p++ = r; }
        }
        DSPRowOutput(buffer,PICTURE_X * DSP_BYTES_PER_PIXEL,PICTURE_WIDTH * DSP_BYTES_PER_PIXEL,y * PIXEL,PIXEL);
    }
    drawAll = false;
}
