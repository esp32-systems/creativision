// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      input.c
//      Purpose :   The PC keyboard and gamepads, as the CreatiVision's two controllers and
//                  keyboard (documents/spec.md section 6, documents/controls.md).
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Each key closes one or two lines of a row (row 0 P1 joystick, 1 P1 keys, 2 P2
//      joystick, 3 P2 keys). Gamepads 0 and 1 are the joysticks and side buttons. The
//      console's Reset key (the NMI : the games start with it) is F1.
//      The arrow keys are player 1's joystick too. The
//      library's keyboard stand in for pad 0 (WASD, IJKM) is not used : those are
//      CreatiVision keys.
//
// *******************************************************************************************

#include "crvision.h"
#include "machine.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "usb_keycodes.h"

#define L(a,b)  ((1 << (a)) | (1 << (b)))                                           // A key on two lines.
#define B7      (0x80)                                                              // Bit 7 : a line of its own.

typedef struct { uint8_t usb;uint8_t row;uint8_t lines; } KEYMAP;

static const KEYMAP keys[] = {
    { KEY_A,1,L(0,4) },{ KEY_S,1,L(0,5) },{ KEY_D,1,L(0,6) },{ KEY_F,1,L(0,1) },{ KEY_G,1,L(0,2) },
    { KEY_Z,1,L(1,3) },{ KEY_X,1,L(1,4) },{ KEY_C,1,L(1,5) },{ KEY_V,1,L(1,6) },{ KEY_B,1,L(1,2) },
    { KEY_Q,1,L(3,4) },{ KEY_W,1,L(2,3) },{ KEY_E,1,L(2,4) },{ KEY_R,1,L(2,5) },{ KEY_T,1,L(2,6) },
    { KEY_2,1,L(4,5) },{ KEY_3,1,L(5,6) },{ KEY_4,1,L(3,5) },{ KEY_5,1,L(3,6) },{ KEY_6,1,L(4,6) },
    { KEY_BACKSPACE,1,L(0,3) },                                                     // <-
    { KEY_LEFTSHIFT,1,B7 },{ KEY_RIGHTSHIFT,1,B7 },                                 // SHIFT : P1 button 1
    { KEY_LEFTCTRL,0,B7 },{ KEY_RIGHTCTRL,0,B7 },                                   // CTRL : P1 button 2
    { KEY_1,0,L(2,3) },                                                             // 1 : on the P1 joystick row
    { KEY_H,3,L(2,6) },{ KEY_J,3,L(2,5) },{ KEY_K,3,L(2,4) },{ KEY_L,3,L(2,3) },
    { KEY_Y,3,L(0,2) },{ KEY_U,3,L(0,1) },{ KEY_I,3,L(0,6) },{ KEY_O,3,L(0,5) },{ KEY_P,3,L(0,4) },
    { KEY_N,3,L(4,6) },{ KEY_M,3,L(3,6) },{ KEY_COMMA,3,L(3,5) },{ KEY_DOT,3,L(5,6) },{ KEY_SLASH,3,L(4,5) },
    { KEY_7,3,L(1,2) },{ KEY_8,3,L(1,6) },{ KEY_9,3,L(1,5) },{ KEY_0,3,L(1,4) },
    { KEY_APOSTROPHE,3,L(1,3) },{ KEY_SEMICOLON,3,L(3,4) },                         // : and ;
    { KEY_ENTER,3,L(0,3) },                                                         // RETURN
    { KEY_MINUS,3,B7 },{ KEY_EQUAL,3,B7 },                                          // - = : P2 button 1
    { KEY_TAB,2,B7 },                                                               // -> : P2 button 2
    { KEY_SPACE,2,L(2,3) },                                                         // SPACE : on the P2 joystick row
};

//
//      The joystick's 8 directions, as MAME has them (spec.md section 6 : its diagonals are
//      the positions next to a cardinal on the BIOS's 16 position disc). [dy+1][dx+1].
//
static const uint8_t direction[3][3] = {
    { L(3,4),0x08,L(2,6) },                                                         // up-left, up, up-right
    { 0x20,0x00,0x04 },                                                             // left, -, right
    { L(5,6),0x02,L(0,1) },                                                         // down-left, down, down-right
};

static uint8_t heldRow = 0,heldLines = 0;                                           // -key : held down (tests).
static bool heldReset = false;                                                      // -key reset.
static bool resetWasDown = false;                                                   // The Reset key, last frame.
static bool startPending = false;                                                   // The start Reset, not yet pressed ;
static int startWait = 0;                                                           // frames since the BIOS's copy.
#define START_DELAY (50)                                                            // 1s : the cartridge's own set up done.

#define MAX_PRESSES (32)
typedef struct { uint8_t row,lines;bool reset;unsigned start,end; } PRESS;
static PRESS presses[MAX_PRESSES];                                                  // -press (tests).
static int pressCount = 0;
static unsigned updates = 0;                                                        // INPUpdate's calls : frames.
static bool randomOn = false;                                                       // -random : the state, a row and lines
static uint32_t randomSeed;                                                         // pressed, for so many frames.
static uint8_t randomRow,randomLines;
static int randomFrames = 0;

/**
 * @brief      The start Reset (unless -nostartreset) : press the Reset key once, 1s after the BIOS has kept its copy of the
 *             cartridge's vectors ($BFFC-$BFFF at $0200-$0203). The BIOS then finds them the
 *             same, skips its title, and starts the cartridge with X = 0 : the games go to
 *             their start screen, not their demo (spec.md section 4).
 */
void INPStart(bool on) {
    startPending = on;startWait = 0;
}

static void _INPCheckStart(void) {
    if (!startPending) return;
    for (int i = 0;i < 4;i++) if (MEMPeek(0x0200 + i) != MEMPeek(0xBFFC + i)) return;
    if (++startWait < START_DELAY) return;                                          // (Locomotive's screen stays off if
    startPending = false;                                                           // Reset comes as it sets up.)
    C02NMI();
}

/**
 * @brief      -random <seed> : press random keys, directions and buttons (tests).
 */
void INPRandom(uint32_t seed) {
    randomOn = true;randomSeed = seed | 1;
}

static uint32_t _Random(void) {                                                     // xorshift32.
    randomSeed ^= randomSeed << 13;randomSeed ^= randomSeed >> 17;randomSeed ^= randomSeed << 5;
    return randomSeed;
}

/**
 * @brief      The next random press : 1 to 30 frames of a direction, a button or a key (two
 *             of lines 0-6), or of nothing.
 */
static void _RandomNext(void) {
    randomFrames = 1 + _Random() % 30;
    randomRow = _Random() % 4;
    switch(_Random() % 4) {
        case 0: randomLines = 0;                                                    // (Now and then, the Reset key :
            if (_Random() % 8 == 0) C02NMI();                                       // the games start with it.)
            break;
        case 1: randomLines = direction[_Random() % 3][_Random() % 3];break;
        case 2: randomLines = B7;break;
        default: {
            int a = _Random() % 7,b = (a + 1 + _Random() % 6) % 7;
            randomLines = L(a,b);
            break;
        }
    }
}

/**
 * @brief      Once a frame : the lines pressed on each row, given to io.c.
 */
void INPUpdate(void) {
    uint8_t rows[4] = { 0,0,0,0 };
    bool reset = KBDIsUSBKeyDown(KEY_F1) || heldReset;
    for (unsigned i = 0;i < sizeof(keys)/sizeof(keys[0]);i++)
        if (KBDIsUSBKeyDown(keys[i].usb)) rows[keys[i].row] |= keys[i].lines;
    int kx = KBDIsUSBKeyDown(KEY_RIGHT) - KBDIsUSBKeyDown(KEY_LEFT);                // The arrow keys : P1's joystick.
    int ky = KBDIsUSBKeyDown(KEY_DOWN) - KBDIsUSBKeyDown(KEY_UP);
    rows[0] |= direction[ky + 1][kx + 1];
    for (int p = 0;p < 2;p++) {                                                     // Gamepads : A / X button 1, on the
        HIDGAMEPAD *pad = HIDReadGamepad(p);                                        // keys row ; B / Y button 2, on the
        if (pad == NULL || !pad->connected) continue;                               // joystick row.
        rows[p * 2] |= direction[pad->dy + 1][pad->dx + 1];
        if (pad->b || pad->y) rows[p * 2] |= B7;
        if (pad->a || pad->x) rows[p * 2 + 1] |= B7;
    }
    if (heldLines != 0) rows[heldRow] |= heldLines;
    updates++;
    for (int i = 0;i < pressCount;i++) {
        PRESS *p = &presses[i];
        if (updates < p->start || updates >= p->end) continue;
        rows[p->row] |= p->lines;
        if (p->reset) reset = true;
    }
    if (reset && !resetWasDown) C02NMI();                                           // Reset : pressed, an NMI.
    _INPCheckStart();
    resetWasDown = reset;
    if (randomOn) {
        if (--randomFrames <= 0) _RandomNext();
        rows[randomRow] |= randomLines;
    }
    for (int r = 0;r < 4;r++) IOSetRow(r,rows[r]);
}

/**
 * @brief      A key's name (tests) : a-z, 0-9, , . / ; : or space, return, left (<-), right (->),
 *             shift, ctrl, minus, reset (the console's Reset key), up, down, west, east (P1's
 *             joystick).
 *
 * @return     false if there is no such key.
 */
static bool _INPLookup(const char *name,uint8_t *row,uint8_t *lines,bool *reset) {
    static const struct { const char *name;uint8_t usb; } names[] = {
        { "space",KEY_SPACE },{ "return",KEY_ENTER },{ "left",KEY_BACKSPACE },{ "right",KEY_TAB },
        { "shift",KEY_LEFTSHIFT },{ "ctrl",KEY_LEFTCTRL },{ "minus",KEY_MINUS },{ ",",KEY_COMMA },
        { ".",KEY_DOT },{ "/",KEY_SLASH },{ ";",KEY_SEMICOLON },{ ":",KEY_APOSTROPHE },{ NULL,0 } };
    static const struct { const char *name;uint8_t lines; } sticks[] = {
        { "up",0x08 },{ "down",0x02 },{ "west",0x20 },{ "east",0x04 },{ NULL,0 } };
    *row = 0;*lines = 0;*reset = false;
    if (strcmp(name,"reset") == 0) { *reset = true;return true; }                   // The console's Reset key.
    for (int i = 0;sticks[i].name != NULL;i++)
        if (strcmp(name,sticks[i].name) == 0) { *lines = sticks[i].lines;return true; }
    uint8_t usb = 0;
    char c = (char)tolower((unsigned char)name[0]);
    if (name[1] == '\0' && c >= 'a' && c <= 'z') usb = KEY_A + (c - 'a');
    if (name[1] == '\0' && c >= '1' && c <= '9') usb = KEY_1 + (c - '1');
    if (name[1] == '\0' && c == '0') usb = KEY_0;
    for (int i = 0;names[i].name != NULL;i++)
        if (strcmp(name,names[i].name) == 0) usb = names[i].usb;
    for (unsigned i = 0;i < sizeof(keys)/sizeof(keys[0]);i++)
        if (keys[i].usb == usb) { *row = keys[i].row;*lines = keys[i].lines;return true; }
    return false;
}

/**
 * @brief      -key <name> : hold a key down all the time (tests). The names : _INPLookup.
 *
 * @return     false if there is no such key.
 */
bool INPHoldKey(const char *name) {
    heldLines = 0;heldReset = false;
    if (name == NULL) return true;
    return _INPLookup(name,&heldRow,&heldLines,&heldReset);
}

/**
 * @brief      -press <name>@<frame>+<frames>,... : press keys at given frames, for a number
 *             of frames (tests). The names : _INPLookup.
 *
 * @return     false if a key or the list is wrong.
 */
bool INPPress(const char *list) {
    pressCount = 0;
    if (list == NULL) return true;
    char copy[512];
    snprintf(copy,sizeof(copy),"%s",list);
    for (char *item = strtok(copy,",");item != NULL;item = strtok(NULL,",")) {
        char name[32];unsigned start,length;
        if (sscanf(item,"%31[^@]@%u+%u",name,&start,&length) != 3) return false;
        if (pressCount >= MAX_PRESSES) return false;
        PRESS *p = &presses[pressCount];
        if (!_INPLookup(name,&p->row,&p->lines,&p->reset)) return false;
        p->start = start;p->end = start + length;
        pressCount++;
    }
    return true;
}
