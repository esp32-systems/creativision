// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      frame.c
//      Purpose :   The V9938 in time : a PAL frame of 313 lines (or NTSC 262) in CPU cycles. Each display
//                  line (0-239) is drawn, when the beam reaches it, into the canvas, which
//                  the display shows at 640 x 480.
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A line is drawn at its start, so a change the CPU makes during a line shows on the
//      next one. The frame flag (F) is set by VDPBeamLine() on the line after the picture.
//
//      A line is drawn into a buffer in internal RAM, and only copied to the canvas (in
//      PSRAM) if it is not the same ; then its two display lines are marked as changed, and
//      the display takes them, a line at a time, with VIDTakeChangedLine(). A display line
//      is marked after the canvas line is written, and unmarked before it is read, so a
//      change during the read is drawn again.
//
//      The runtime draws each line on the CPU's thread, when the beam reaches it. The board
//      draws them on core 1 : the CPU's core (0) puts the line's number in a queue when the
//      beam reaches it (the flags, VDPBeamLine, stay on core 0, in time), and the "vdp"
//      task on core 1 draws the lines in the queue, woken every 8 lines and at the end of
//      the picture. A line is drawn a little after its time, from the VRAM and registers
//      as they are then. If the queue is full the CPU waits for it : core 1 sets the speed
//      when flat out.
//
// *******************************************************************************************

#include "video_module.h"
#include "vdp_module_local.h"
#ifndef RUNTIME
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#endif

PSRAM_DATA static uint8_t canvas[VDP_DISPLAY_LINES][VDP_LINE_MAX];                   // The lines drawn,
static uint16_t canvasWidth[VDP_DISPLAY_LINES];                                     // 320 or 640 pixels.
static uint8_t lineBuffer[VDP_LINE_MAX];                                            // The line being drawn (internal RAM).
static volatile uint8_t changed[VDP_DISPLAY_LINES * 2];                             // Display lines not yet taken.
static uint64_t powerOn = 0;                                                        // When the VDP was reset,
static uint64_t frameStart = 0;                                                     // when this frame began,
static int nextLine = 0;                                                            // the line to do next,
static uint64_t nextLineTime = 0;                                                   // and when it starts (_LineStart),
static uint64_t frameCount = 0;
static VIDOVERLAY overlay = NULL;
static int frameLines = VDP_PAL_LINES;                                              // PAL or NTSC.

/**
 * @return     When line n of this frame starts.
 */
static inline uint64_t _LineStart(int n) {
    uint64_t line = frameCount * frameLines + n;                                    // Lines since the reset.
    return powerOn + line * VDP_LINE_DOTS * VDP_CPU_CLOCK / VDP_DOT_CLOCK;
}

/**
 * @brief      Draw a display line (0-239) into the canvas, and mark it if it changed.
 */
static void KEEPINRAM(_DrawLine)(int line) {
    int w = VDPRenderLine(line,lineBuffer);
    if (w == VDP_LINE_RGB) {                                                        // (The V9938 has no YJK modes.)
        memset(lineBuffer,0,320);w = 320;
    }
    if (w != canvasWidth[line] || memcmp(lineBuffer,canvas[line],w) != 0) {         // Changed : to the canvas, and
        memcpy(canvas[line],lineBuffer,w);                                          // the display told.
        canvasWidth[line] = w;
        __atomic_thread_fence(__ATOMIC_RELEASE);
        changed[line * 2] = changed[line * 2 + 1] = 1;
    }
}

#ifndef RUNTIME
//
//      The queue of lines to draw : written by core 0, read by the vdp task on core 1.
//
#define QUEUE_SIZE      (256)                                                       // A power of 2.
#define VDP_TASK_CORE   (1)
#define VDP_TASK_PRIORITY (3)                                                       // The display's : they share core 1 a
                                                                                    // tick at a time (above, flat out it
                                                                                    // starves the display ; below, the
                                                                                    // display's bursts fill the queue).

static uint8_t queue[QUEUE_SIZE];
static volatile uint32_t queueHead = 0,queueTail = 0;                               // Written by core 0, by core 1.
static TaskHandle_t vdpTask = NULL;

/**
 * @brief      The vdp task : draws the lines in the queue, then sleeps until woken (or a tick).
 */
static void _VDPTask(void *arg) {
    while (true) {
        while (queueTail != queueHead) {
            __atomic_thread_fence(__ATOMIC_ACQUIRE);
            _DrawLine(queue[queueTail & (QUEUE_SIZE - 1)]);
            __atomic_thread_fence(__ATOMIC_RELEASE);
            queueTail = queueTail + 1;
        }
        ulTaskNotifyTake(pdTRUE,1);
    }
}

/**
 * @brief      A line for core 1 to draw : wait while the queue is full.
 */
static void _QueueLine(int line) {
    if (vdpTask == NULL)                                                            // Started the first time.
        xTaskCreatePinnedToCore(_VDPTask,"vdp",4096,NULL,VDP_TASK_PRIORITY,&vdpTask,VDP_TASK_CORE);
    while (queueHead - queueTail >= QUEUE_SIZE) xTaskNotifyGive(vdpTask);          // Full : core 1 is behind.
    queue[queueHead & (QUEUE_SIZE - 1)] = line;
    __atomic_thread_fence(__ATOMIC_RELEASE);
    queueHead = queueHead + 1;
    if ((line & 7) == 7 || line == VDP_DISPLAY_LINES - 1) xTaskNotifyGive(vdpTask);
}
#endif

/**
 * @brief      Power on : the VDP reset, a frame starting now, the canvas the border.
 *
 * @param[in]  ntsc  NTSC timing (262 lines), else PAL (313).
 */
void VDPPowerOn(uint64_t now,bool ntsc) {
    VDPReset();
    frameLines = ntsc ? VDP_NTSC_LINES : VDP_PAL_LINES;
    powerOn = frameStart = nextLineTime = now;
    nextLine = 0;frameCount = 0;
    memset(canvas,0,sizeof(canvas));
    for (int i = 0;i < VDP_DISPLAY_LINES;i++) canvasWidth[i] = 320;
    VIDMarkAllChanged();
}

/**
 * @return     When the next line starts that can set an interrupt flag : F (the line after
 *             the picture), FH (R#19's line) if its interrupt is on, or the last line of the
 *             frame (when the frame count goes up), or the next frame.
 *             The lines between are done when the CPU next touches the VDP (VDPUpdate,
 *             from the bus) or at that time, which gives the same picture and flags : only
 *             an access can change the VRAM or registers. A register write must end the
 *             CPU's run, as it can move these lines.
 */
uint64_t VDPNextEvent(uint64_t now) {
    int top = VDPTopBorder(),active = VDPActiveLines();
    int best = frameLines;                                                          // Line 0 of the next frame,
    int fLine = top + active;
    if (fLine >= nextLine && fLine < best) best = fLine;                            // F,
    if (frameLines - 1 >= nextLine && frameLines - 1 < best) best = frameLines - 1; // the last line (the frame count
    if (vdp.reg[0] & R0_IE1) {                                                      // goes up when it starts),
        int vl = (vdp.reg[19] - vdp.reg[23]) & 0xFF;                                // FH.
        int fhLine = top + vl;
        if (vl < active && fhLine >= nextLine && fhLine < best) best = fhLine;
    }
    return (best == nextLine) ? nextLineTime : _LineStart(best);
}

/**
 * @brief      Do every line that has started by now.
 */
void VDPUpdate(uint64_t now) {
    while (now >= nextLineTime) {                                                   // (Nothing to do : a compare.)
        int line = nextLine;
        if (line == 0) VDPStartFrame();
        if (line < VDP_DISPLAY_LINES) {
            VDPBeamLine(line);                                                      // The flags, in time,
            #ifdef RUNTIME
            _DrawLine(line);                                                        // and the line : here,
            #else
            _QueueLine(line);                                                       // or on core 1.
            #endif
        }
        if (++nextLine == frameLines) {                                             // The end of the frame.
            nextLine = 0;
            frameCount++;
            frameStart = _LineStart(0);
        }
        nextLineTime = _LineStart(nextLine);
    }
}

uint64_t VDPFrameCount(void) {
    return frameCount;
}

/**
 * @return     Line 0-239 of the canvas, and its width (320 or 640).
 */
const uint8_t *VIDGetCanvas(int line,int *width) {
    if (line < 0 || line >= VDP_DISPLAY_LINES) line = 0;
    *width = canvasWidth[line];
    return canvas[line];
}

/**
 * @brief      A line of the 640 x 480 display : the canvas line (y / 2), each pixel of a
 *             320 pixel line twice ; then the overlay (a menu).
 */
void VIDRenderLine(int y,uint8_t *pixels) {
    int line = y >> 1;
    const uint8_t *src = canvas[line];
    if (canvasWidth[line] == 640) {
        for (int x = 0;x < 640;x++) pixels[x] = src[x] & 15;
    } else {
        for (int x = 0;x < 320;x++) pixels[x*2] = pixels[x*2+1] = src[x] & 15;
    }
    if (overlay != NULL) overlay(y,pixels);
}

void VIDSetOverlay(VIDOVERLAY o) {
    overlay = o;
    VIDMarkAllChanged();
}

/**
 * @return     true if display line y (0-479) has changed since it was last taken : it is
 *             then taken (unmarked). With an overlay (a menu) every line is, every time.
 */
bool VIDTakeChangedLine(int y) {
    if (y < 0 || y >= VID_HEIGHT) return false;
    if (overlay != NULL) return true;
    if (changed[y] == 0) return false;
    changed[y] = 0;
    __atomic_thread_fence(__ATOMIC_ACQ_REL);
    return true;
}

/**
 * @brief      Every display line changed (the palette, a menu closed).
 */
void VIDMarkAllChanged(void) {
    __atomic_thread_fence(__ATOMIC_RELEASE);
    for (int i = 0;i < VID_HEIGHT;i++) changed[i] = 1;
}

/**
 * @return     Colour 0-15 as $0RGB (the palette's 3 bits made 4) ; VID_BLACK is black.
 */
uint16_t VIDGetPalette(int index) {
    if (index < 0 || index > 15) return 0x000;
    uint16_t c = VDPGetColour(index);                                               // RRRGGGBBB
    int r = (c >> 6) & 7,g = (c >> 3) & 7,b = c & 7;
    return ((r * 15 + 3) / 7 << 8) | ((g * 15 + 3) / 7 << 4) | ((b * 15 + 3) / 7);
}

uint32_t VIDPaletteVersion(void) {
    return VDPColourVersion();
}
