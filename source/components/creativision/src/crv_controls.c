// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      crv_controls.c
//      Purpose :   The controllers, their keys, and the console's Reset key.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The keyboard is the two controllers' keys. Each key closes one or two of the seven lines of a row, and each
//      row has one more, for a side button. Row 0 is the left joystick, 1 its keys, 2 the right joystick, 3 its keys.
//
//      The arrow keys are the left joystick, as gamepad 1 is ; gamepad 2 is the right one. A and X are button 1, B and Y
//      button 2. The two side buttons of the left controller are SHIFT and CTRL as well, and the right one's - and TAB.
//
//      F1 is the console's Reset key, which is the CPU's NMI. A game started from power on shows its demonstration, and
//      doesn't look at the controls. So unless it is told not to, this presses Reset once, a second after the BIOS has
//      started the cartridge : the game goes to its start screen.
//

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "crv_local.h"
#include "cpu6502.h"
#include "hid_module.h"
#include "keyboard_module.h"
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
//      The joystick's 8 directions, as MAME has them (its diagonals are
//      the positions next to a cardinal on the BIOS's 16 position disc). [dy+1][dx+1].
//
static const uint8_t direction[3][3] = {
    { L(3,4),0x08,L(2,6) },                                                         // up-left, up, up-right
    { 0x20,0x00,0x04 },                                                             // left, -, right
    { L(5,6),0x02,L(0,1) },                                                         // down-left, down, down-right
};

#define START_DELAY     (50)                                                        // Frames : the cartridge has set itself up
#define TYPING_DELAY    (START_DELAY * 2)                                           // and is ready for a key
#define VECTORS_COPY    (0x0200)                                                    // The BIOS keeps the cartridge's $BFFC-$BFFF here
#define MAX_PRESSES     (32)
#define TYPING_SIZE     (1024)
#define KEY_FRAMES      (4)                                                         // One typed is down for so many, and then up

typedef struct { uint8_t row,lines;bool reset;unsigned start,end; } PRESS;

static uint8_t rows[CRV_ROWS];                                                      // Lines pressed, 1 is pressed
static bool waiting = false;                                                        // For what is down to be let go
static uint8_t held[CRV_ROWS];                                                      // From control.py
static int heldFrames = 0;                                                          // 0 : until changed
static int startWanted = 1;
static bool startPending = false,resetWasDown = false,resetWanted = false;
static int startWait = 0;                                                           // Frames since the BIOS's copy, once it is there
static PRESS presses[MAX_PRESSES];
static int pressCount = 0;
static unsigned frames = 0;                                                         // Since the reset
static uint32_t randomSeed = 0;                                                     // 0 : not on
static uint8_t randomRow,randomLines;
static int randomFrames = 0;
static char typing[TYPING_SIZE + 1];
static int typingFirst = 0,typingCount = 0,typingFrame = 0;

void CRVWaitControls(void) { waiting = true; }
void CRVPressReset(void) { resetWanted = true; }
void CRVSetStart(int on) { startWanted = on;CRVReset(); }
int CRVGetStart(void) { return startWanted; }
uint8_t CRVReadRow(int row) { return rows[row]; }

void CRVHoldRows(const uint8_t *lines,int count) {
    memcpy(held,lines,CRV_ROWS);heldFrames = count;
}

void CRVControlsReset(void) {
    memset(rows,0,sizeof(rows));
    frames = 0;startWait = 0;startPending = startWanted != 0;
    typingCount = typingFirst = typingFrame = 0;
}

// *******************************************************************************************
//
//                                  Names, lists and typing
//
// *******************************************************************************************

static bool _FromUSB(uint8_t usb,uint8_t *row,uint8_t *lines) {
    for (unsigned i = 0;i < sizeof(keys) / sizeof(keys[0]);i++)
        if (keys[i].usb == usb) { *row = keys[i].row;*lines = keys[i].lines;return true; }
    return false;
}

static uint8_t _CharacterKey(char c) {                                              // Without SHIFT. 0 : there isn't one
    static const struct { char c;uint8_t usb; } others[] = {
        { ' ',KEY_SPACE },{ '\n',KEY_ENTER },{ '\r',KEY_ENTER },{ '\b',KEY_BACKSPACE },{ '-',KEY_MINUS },{ ',',KEY_COMMA },
        { '.',KEY_DOT },{ '/',KEY_SLASH },{ ';',KEY_SEMICOLON },{ ':',KEY_APOSTROPHE } };
    c = (char)tolower((unsigned char)c);
    if (c >= 'a' && c <= 'z') return KEY_A + (c - 'a');
    if (c >= '1' && c <= '9') return KEY_1 + (c - '1');
    if (c == '0') return KEY_0;
    for (unsigned i = 0;i < sizeof(others) / sizeof(others[0]);i++) if (others[i].c == c) return others[i].usb;
    return 0;
}

/**
 * @brief      A key's name : a letter, digit or , . / ; : or space, return, left (<-), right (->), shift, ctrl, minus ; up,
 *             down, west, east (the left joystick) ; reset (the console's).
 *
 * @return     false if there is no such key.
 */
static bool _Lookup(const char *name,uint8_t *row,uint8_t *lines,bool *reset) {
    static const struct { const char *name;uint8_t usb; } names[] = {
        { "space",KEY_SPACE },{ "return",KEY_ENTER },{ "left",KEY_BACKSPACE },{ "right",KEY_TAB },
        { "shift",KEY_LEFTSHIFT },{ "ctrl",KEY_LEFTCTRL },{ "minus",KEY_MINUS } };
    static const struct { const char *name;uint8_t lines; } sticks[] = {
        { "up",0x08 },{ "down",0x02 },{ "west",0x20 },{ "east",0x04 } };
    *row = 0;*lines = 0;*reset = strcmp(name,"reset") == 0;
    if (*reset) return true;
    for (unsigned i = 0;i < sizeof(sticks) / sizeof(sticks[0]);i++) if (strcmp(name,sticks[i].name) == 0) { *lines = sticks[i].lines;return true; }
    for (unsigned i = 0;i < sizeof(names) / sizeof(names[0]);i++) if (strcmp(name,names[i].name) == 0) return _FromUSB(names[i].usb,row,lines);
    return name[0] != '\0' && name[1] == '\0' && _FromUSB(_CharacterKey(name[0]),row,lines);
}

bool CRVPressList(const char *list) {
    char copy[512];
    pressCount = 0;
    snprintf(copy,sizeof(copy),"%s",list);
    for (char *item = strtok(copy,",");item != NULL;item = strtok(NULL,",")) {
        char name[32];
        unsigned start,length;
        PRESS *p = &presses[pressCount];
        if (pressCount == MAX_PRESSES || sscanf(item,"%31[^@]@%u+%u",name,&start,&length) != 3 ||
            !_Lookup(name,&p->row,&p->lines,&p->reset)) return false;
        p->start = start;p->end = start + length;
        pressCount++;
    }
    return true;
}

/**
 * @brief      Type some text. A backslash and n or r is RETURN. What isn't on the keyboard is left out.
 */
void CRVType(const char *text) {
    if (typingFirst == typingCount) typingFirst = typingCount = typingFrame = 0;
    for (;*text != '\0' && typingCount < TYPING_SIZE;text++) {
        const bool isReturn = text[0] == '\\' && (text[1] == 'n' || text[1] == 'r');
        typing[typingCount++] = isReturn ? '\n' : *text;
        if (isReturn) text++;
    }
}

int CRVTypingLeft(void) { return typingCount - typingFirst; }

/**
 * @brief      The key being typed, on the rows.
 */
static void _Typing(void) {
    static const char shifted[] = "!\"#$%&'()@*=+<>?",plain[] = "1234567890:-;,./";
    if (typingFirst == typingCount) return;
    char c = typing[typingFirst];
    const char *s = strchr(shifted,c);
    if (s != NULL) c = plain[s - shifted];
    uint8_t row,lines;
    if (_FromUSB(_CharacterKey(c),&row,&lines) && typingFrame < KEY_FRAMES) {
        rows[row] |= lines;
        if (s != NULL) rows[1] |= B7;                                               // SHIFT
    }
    if (++typingFrame == KEY_FRAMES * 2) { typingFrame = 0;typingFirst++; }
}

// *******************************************************************************************
//
//                                          Each frame
//
// *******************************************************************************************

void CRVSetRandom(uint32_t seed) { randomSeed = seed | 1; }

static uint32_t _Random(void) {                                                     // xorshift32
    randomSeed ^= randomSeed << 13;randomSeed ^= randomSeed >> 17;randomSeed ^= randomSeed << 5;
    return randomSeed;
}

/**
 * @brief      The next random press : 1 to 30 frames of a direction, a button or a key (two of lines 0-6), or of nothing.
 */
static void _RandomNext(void) {
    randomFrames = 1 + _Random() % 30;
    randomRow = _Random() % CRV_ROWS;
    switch (_Random() % 4) {
        case 0: randomLines = 0;if (_Random() % 8 == 0) M6502NMI();break;           // (Reset, now and then)
        case 1: randomLines = direction[_Random() % 3][_Random() % 3];break;
        case 2: randomLines = B7;break;
        default: {
            const int a = _Random() % 7,b = (a + 1 + _Random() % 6) % 7;
            randomLines = L(a,b);
            break;
        }
    }
}

static void _CheckStart(void) {
    for (int i = 0;startWait == 0 && i < 4;i++) if (CRVPeek(VECTORS_COPY + i) != CRVPeek(0xBFFC + i)) return;
    startWait++;
    if (startWait == START_DELAY && startPending) M6502NMI();
}

/**
 * @brief      After the menu : is anything still down ? It isn't the game's, until it has been let go.
 */
static bool _IsWaiting(void) {
    if (!waiting) return false;
    waiting = false;
    for (int i = 0;i < 256;i++) waiting |= KBDIsUSBKeyDown(i);
    for (int i = 0;i < 2;i++) {
        const HIDGAMEPAD *pad = HIDReadGamepad(i);
        if (pad != NULL && pad->connected && (pad->a || pad->b || pad->x || pad->y || pad->dx != 0 || pad->dy != 0)) waiting = true;
    }
    return waiting;
}

static bool _ReadUSB(void) {                                                        // true if Reset is down
    if (_IsWaiting()) return false;
    for (unsigned i = 0;i < sizeof(keys) / sizeof(keys[0]);i++) if (KBDIsUSBKeyDown(keys[i].usb)) rows[keys[i].row] |= keys[i].lines;
    const int dx = KBDIsUSBKeyDown(KEY_RIGHT) - KBDIsUSBKeyDown(KEY_LEFT),dy = KBDIsUSBKeyDown(KEY_DOWN) - KBDIsUSBKeyDown(KEY_UP);
    rows[0] |= direction[dy + 1][dx + 1];
    for (int p = 0;p < 2;p++) {
        const HIDGAMEPAD *pad = HIDReadGamepad(p);
        if (pad == NULL || !pad->connected) continue;                               // (With none, it would be the keyboard again.)
        rows[p * 2] |= direction[pad->dy + 1][pad->dx + 1];
        if (pad->b || pad->y) rows[p * 2] |= B7;
        if (pad->a || pad->x) rows[p * 2 + 1] |= B7;
    }
    return KBDIsUSBKeyDown(KEY_F1);
}

void CRVControlsFrame(void) {
    memset(rows,0,sizeof(rows));
    bool reset = _ReadUSB();
    frames++;
    for (int i = 0;i < CRV_ROWS;i++) rows[i] |= held[i];
    if (heldFrames > 0 && --heldFrames == 0) memset(held,0,sizeof(held));
    for (int i = 0;i < pressCount;i++) {
        const PRESS *p = &presses[i];
        if (frames < p->start || frames >= p->end) continue;
        rows[p->row] |= p->lines;
        reset |= p->reset;
    }
    if ((reset && !resetWasDown) || resetWanted) M6502NMI();
    resetWasDown = reset;resetWanted = false;
    _CheckStart();
    if (randomSeed != 0) {
        if (--randomFrames <= 0) _RandomNext();
        rows[randomRow] |= randomLines;
    }
    if (startWait >= TYPING_DELAY) _Typing();                                       // (Not before it has started)
}
