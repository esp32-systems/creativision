// *******************************************************************************************
// *******************************************************************************************
//
//      Name :       render.c
//      Purpose :    The display task : draws the video (6845) on the HDMI frame buffer.
//      Date :       17th December 2026
//      Author :     Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A task on core 1 draws the video lines (640 pixels, of 480 lines) that have changed
//      into the frame buffer (640 x 480, or 1.5 times the size in the middle of 1280 x 720 :
//      see DSP_HDMI_VGA), which the DSI's DMA shows continually. The video says which lines
//      have changed (VIDTakeChangedLine) as the emulator draws them : the task takes them
//      every tick (1ms), and sleeps in between. A palette change redraws every line.
//
//      The debugger (a line override) is drawn as before : every line, 60 times a second,
//      only written if its hash has changed.
//
// *******************************************************************************************
// *******************************************************************************************

#ifndef RUNTIME                                                                     // The runtime draws the video itself.

#include "display_module.h"
#include "display_module_local.h"
#include "video_module.h"
#include "esp_timer.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static volatile DSPLINEOVERRIDE override = NULL;                                    // Draws lines instead of the video (debugger)
static volatile uint32_t lateLines = 0;                                             // Lines drawn after their time.
static uint32_t colours[VID_BLACK+1];                                               // Pixel value -> $RRGGBB
static uint32_t coloursVersion = 0xFFFFFFFF;                                        // VIDPaletteVersion() they were made for.
static uint32_t lineHash[VID_HEIGHT];                                               // What each line on the display is.
static bool lineValid[VID_HEIGHT];
static int flushTop = -1,flushBottom;                                               // Lines written, not yet flushed.

/**
 * @brief      Draw lines with a function, rather than the video, whenever it returns true
 *             (the 6309 debugger). It is called by the display task, on core 1.
 *
 * @param[in]  newOverride  The function, NULL for none.
 */
void DSPSetLineOverride(DSPLINEOVERRIDE newOverride) {
    override = newOverride;
}

/**
 * @return     The number of lines that were drawn after their time.
 */
uint32_t DSPGetLateLines(void) {
    return lateLines;
}

/**
 * @brief      Remake the colour table if the palette has changed.
 */
static void _DSPUpdateColours(void) {
    uint32_t version = VIDPaletteVersion();
    if (version == coloursVersion) return;
    coloursVersion = version;
    VIDMarkAllChanged();                                                            // Every line, in the new colours.
    for (int i = 0;i <= VID_BLACK;i++) {
        uint16_t c = VIDGetPalette(i);                                              // $0RGB
        uint32_t r = ((c >> 8) & 15) * 17,g = ((c >> 4) & 15) * 17,b = (c & 15) * 17;
        colours[i] = (r << 16) | (g << 8) | b;
    }
}

/**
 * @return     A 5 bit level as 8 bits.
 */
static inline uint32_t _DSPLevel5(uint32_t v) {
    return (v << 3) | (v >> 2);
}

/**
 * @brief      Put one pixel, $RRGGBB, in the line.
 */
static inline uint8_t *_DSPPut(uint8_t *p,uint32_t c) {
    p[0] = c;p[1] = c >> 8;p[2] = c >> 16;
    return p + 3;
}

/**
 * @brief      Pack 4 pixels ($RRGGBB) as 12 bytes, blue green red each : 3 words.
 */
static inline uint32_t *_DSPPack4(uint32_t *w,uint32_t q0,uint32_t q1,uint32_t q2,uint32_t q3) {
    w[0] = q0 | (q1 << 24);
    w[1] = (q1 >> 8) | (q2 << 16);
    w[2] = (q2 >> 16) | (q3 << 8);
    return w + 3;
}

/**
 * @brief      Make a line of the display (OUT_WIDTH pixels) from a video line. VGA : 1:1.
 *             720p : every 2 pixels are 3, so 8 make 12 (p0 p0 p1 p2 p2 p3 p4 p4 p5 p6 p6 p7).
 *
 * @param      pixels  640 palette indices
 * @param      out     The display line, 3 bytes a pixel (blue, green, red), word aligned.
 */
static void KEEPINRAM(_DSPMakeLine)(const uint8_t *pixels,uint8_t *out) {
    uint32_t *w = (uint32_t *)(void *)out;
    for (int i = 0;i < VID_WIDTH;i += 8) {
        const uint8_t *p = pixels + i;
        uint32_t c0 = colours[p[0]],c1 = colours[p[1]],c2 = colours[p[2]],c3 = colours[p[3]];
        uint32_t c4 = colours[p[4]],c5 = colours[p[5]],c6 = colours[p[6]],c7 = colours[p[7]];
        #if DSP_HDMI_VGA
        w = _DSPPack4(w,c0,c1,c2,c3);
        w = _DSPPack4(w,c4,c5,c6,c7);
        #else
        w = _DSPPack4(w,c0,c0,c1,c2);
        w = _DSPPack4(w,c2,c3,c4,c4);
        w = _DSPPack4(w,c5,c6,c6,c7);
        #endif
    }
}

/**
 * @brief      Make a line of the display from 320 RGB555 colours (the debugger), each 2
 *             (VGA) or 3 (720p) wide.
 */
static void _DSPMakeLineRGB(const uint16_t *rgb,uint8_t *out) {
    for (int i = 0;i < 320;i++) {
        uint32_t c = rgb[i];
        uint32_t colour = (_DSPLevel5((c >> 10) & 31) << 16) | (_DSPLevel5((c >> 5) & 31) << 8) | _DSPLevel5(c & 31);
        for (int n = 0;n < OUT_WIDTH / 320;n++) out = _DSPPut(out,colour);
    }
}

/**
 * @return     A hash (FNV-1a, a word at a time) of a source line : 640 bytes.
 */
static inline uint32_t _DSPHash(const uint8_t *data,uint32_t seed) {
    const uint32_t *w = (const uint32_t *)(const void *)data;
    uint32_t hash = 2166136261u ^ seed;
    for (int i = 0;i < VID_WIDTH / 4;i++) hash = (hash ^ w[i]) * 16777619u;
    return hash;
}

/**
 * @brief      Is a line already on the display ? If not, it will be.
 *
 * @param[in]  y     The video line, 0-479
 * @param[in]  hash  What it is : the hash of its source line.
 *
 * @return     true if it must be drawn.
 */
static bool _DSPLineChanged(int y,uint32_t hash) {
    if (lineValid[y] && lineHash[y] == hash) return false;
    lineValid[y] = true;lineHash[y] = hash;
    return true;
}

/**
 * @brief      Copy a display line to the frame buffer, 2 lines high (even lines) or 1
 *             (odd lines).
 *
 * @param[in]  y     The video line, 0-479
 * @param      line  The display line
 */
static void _DSPFlushLines(void);

static void _DSPOutputLine(int y,const uint8_t *line) {
    int top = y * DSP_HEIGHT / VID_HEIGHT,count = (y + 1) * DSP_HEIGHT / VID_HEIGHT - top;
    uint8_t *fb = DSPGetFrameBuffer() + top * DSP_STRIDE + OUT_X * DSP_BYTES_PER_PIXEL;
    for (int r = 0;r < count;r++) memcpy(fb + r * DSP_STRIDE,line,OUT_WIDTH * DSP_BYTES_PER_PIXEL);
    if (flushTop >= 0 && top != flushBottom) _DSPFlushLines();                      // Flushed later, in batches of
    if (flushTop < 0) flushTop = top;                                               // lines next to each other.
    flushBottom = top + count;
}

/**
 * @brief      Flush the lines written since the last flush (from the cache to PSRAM).
 */
static void _DSPFlushLines(void) {
    if (flushTop >= 0) DSPFlush(flushTop,flushBottom - flushTop);
    flushTop = -1;
}

/**
 * @brief      The debugger's lines (an override) : every line, written if its hash has
 *             changed, 60 times a second.
 *
 * @return     false if there is no override now.
 */
static bool _DSPDrawOverride(uint8_t *pixels,uint8_t *line) {
    DSPLINEOVERRIDE draw = override;
    if (draw == NULL) return false;
    for (int y = 0;y < VID_HEIGHT;y++) {
        if (draw(y / 2,(uint16_t *)(void *)pixels)) {
            if (_DSPLineChanged(y,_DSPHash(pixels,0x5A5A5A5A))) {
                _DSPMakeLineRGB((const uint16_t *)(const void *)pixels,line);
                _DSPOutputLine(y,line);
            }
        } else {
            VIDRenderLine(y,pixels);
            if (_DSPLineChanged(y,_DSPHash(pixels,coloursVersion))) {
                _DSPMakeLine(pixels,line);
                _DSPOutputLine(y,line);
            }
        }
        if ((y & 15) == 15) _DSPFlushLines();
    }
    _DSPFlushLines();
    return true;
}

/**
 * @brief      The display task : every tick, the lines that have changed.
 *
 * @param      arg   Not used
 */
static void _DSPTask(void *arg) {
    uint8_t *pixels = heap_caps_malloc(VID_WIDTH,MALLOC_CAP_INTERNAL);              // The video line (or 320 RGB555),
    uint8_t *line = heap_caps_malloc(OUT_WIDTH * DSP_BYTES_PER_PIXEL,MALLOC_CAP_INTERNAL); // and the display's.
    if (pixels == NULL || line == NULL) { ERROR("Display memory");vTaskDelete(NULL); }
    bool overridden = false;
    while (true) {
        _DSPUpdateColours();
        if (_DSPDrawOverride(pixels,line)) {                                        // The debugger.
            overridden = true;
            vTaskDelay(pdMS_TO_TICKS(16));
            continue;
        }
        if (overridden) {                                                           // The debugger closed : all the
            overridden = false;                                                     // video again.
            for (int y = 0;y < VID_HEIGHT;y++) lineValid[y] = false;
            VIDMarkAllChanged();
        }
        for (int y = 0;y < VID_HEIGHT;y++) {
            if (!VIDTakeChangedLine(y)) continue;
            VIDRenderLine(y,pixels);
            _DSPMakeLine(pixels,line);
            _DSPOutputLine(y,line);
        }
        _DSPFlushLines();
        vTaskDelay(1);                                                              // A tick : the next lines.
    }
}

/**
 * @brief      Start the display : the HDMI output, and the task that draws the video on it.
 */
void DSPInitialise(void) {
    static bool isInitialised = false;
    if (isInitialised) return;
    isInitialised = true;
    COMInitialise();
    DSPStartHardware();
    xTaskCreatePinnedToCore(_DSPTask,"display",4096,NULL,DSP_TASK_PRIORITY,NULL,DSP_TASK_CORE);
}

#endif
