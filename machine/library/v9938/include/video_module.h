// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      video_module.h
//      Purpose :   Video : the V9938 VDP (vdp_module.h), its timing in CPU cycles, and the
//                  picture it makes for the 640 x 480 display.
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once
#include <stdint.h>
#include <stdbool.h>

#include "common_module.h"
#include "vdp_module.h"

//
//      The display is the 640 x 480 video mode : each of the VDP's 240 lines twice, each of
//      a 320 pixel line's pixels twice.
//
#define VID_WIDTH           (640)
#define VID_HEIGHT          (480)
#define VID_BLACK           (16)                                                    // A pixel outside the picture.

//
//      Timing, in CPU cycles (2 MHz) : lines of 342 dots at 10.738635 / 2 MHz (5369318 Hz).
//      PAL (the default) is 313 lines, 50.16 frames a second (39873.2 cycles) ; NTSC 262
//      lines, 59.92 (33376.3). Lines 0-239 are the VDP's display lines (the picture is in
//      the middle), the rest are not shown. The times are worked out exactly, so the
//      fractions do not add up.
//
#define VDP_CPU_CLOCK       (2000000)
#define VDP_DOT_CLOCK       (5369318)
#define VDP_LINE_DOTS       (342)
#define VDP_PAL_LINES       (313)
#define VDP_NTSC_LINES      (262)

//
//      The VDP in time : 'now' is the time in CPU cycles, and never goes backwards.
//
APIX void VDPPowerOn(uint64_t now,bool ntsc);                                       // Reset, and a frame starts now.
APIX uint64_t VDPNextEvent(uint64_t now);                                           // When the next line starts.
APIX void VDPUpdate(uint64_t now);                                                  // Do the lines up to now.
APIX uint64_t VDPFrameCount(void);                                                  // Frames since the reset.

//
//      Drawing, by the display : each line, as colours 0-15, or VID_BLACK.
//
APIX void VIDRenderLine(int y,uint8_t *pixels);                                     // Line 0-479, VID_WIDTH pixels.
typedef void (*VIDOVERLAY)(int y,uint8_t *pixels);                                  // Draws over a line (a menu) : set
APIX void VIDSetOverlay(VIDOVERLAY overlay);                                        // NULL for none.
APIX uint16_t VIDGetPalette(int index);                                             // Colour 0-15 as $0RGB, VID_BLACK is 0.
APIX uint32_t VIDPaletteVersion(void);                                              // Changes when the palette does.
APIX const uint8_t *VIDGetCanvas(int line,int *width);                              // The last frame's line 0-239.
APIX bool VIDTakeChangedLine(int y);                                                // Has display line 0-479 changed since
                                                                                    // it was last taken ? (Then it is not.)
APIX void VIDMarkAllChanged(void);                                                  // Every line (the palette, a menu).
