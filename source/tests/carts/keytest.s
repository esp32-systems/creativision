; *******************************************************************************************
;
;       keytest.s : an 8K test cartridge for the controllers and keyboard. Started through
;       $BFFC, interrupts off, it reads the PIA as the BIOS does (port A selects a row,
;       PA0-PA3 one low at a time ; port B reads its lines, 0 = pressed) every frame, and
;       shows (Graphics 1, its own font) :
;
;           the four rows' lines as bits and hex (0 P1 stick, 1 P1 keys, 2 P2 stick, 3 P2 keys)
;           each joystick's direction and buttons, decoded
;           how many times the console's Reset key (an NMI : the BIOS starts again, through
;           $BFFC) has been pressed : a marker in RAM survives it
;           a frame count (it is running)
;
;       RAM $10-$13 are the rows (1 = pressed), $3F2 the Reset count (tests read them).
;
; *******************************************************************************************

VDPDATA  = $3000
VDPCTRL  = $3001
VDPSTAT  = $2001
PIADA    = $1000                        ; port A (or its direction register)
PIACA    = $1001
PIADB    = $1002                        ; port B (or its direction register)
PIACB    = $1003

PTR      = $02
ADDR     = $04                          ; 2 bytes : a VRAM address (16K)
COUNT    = $06                          ; 2 bytes
TMP      = $08
TICK     = $09                          ; frames
ROWS     = $10                          ; 4 bytes : the rows, 1 = pressed
MAGIC    = $03F0                        ; $C5 $5A : not power on, so a Reset
RESETS   = $03F2

        .macro  AT row,col              ; a place on the screen (the name table, $1800)
        .word   $1800+(row)*32+(col)
        .endmacro

        .org    $A000
Start:  sei
        cld
        ldx     #$FF
        txs
        lda     MAGIC                   ; power on, or the Reset key ?
        cmp     #$C5
        bne     Cold
        lda     MAGIC+1
        cmp     #$5A
        bne     Cold
        inc     RESETS
        jmp     Warm
Cold:   lda     #$C5
        sta     MAGIC
        lda     #$5A
        sta     MAGIC+1
        lda     #0
        sta     RESETS
Warm:   lda     #0                      ; the PIA, as the BIOS sets it : PA0-PA3 out, port B in
        sta     PIACA
        sta     PIACB
        sta     PIADB
        lda     #$0F
        sta     PIADA
        lda     #$04
        sta     PIACA
        sta     PIACB
        ldx     #0                      ; the VDP's registers
Regs:   lda     RegTab,x
        jsr     SetReg
        inx
        cpx     #10
        bne     Regs
        lda     #0                      ; R#14 0 : VRAM $0000-$3FFF
        ldx     #14
        jsr     SetReg
        lda     #$00                    ; clear VRAM $0000-$3FFF
        sta     ADDR
        sta     ADDR+1
        sta     COUNT
        lda     #$40
        sta     COUNT+1
        lda     #0
        jsr     Fill
        lda     #$00                    ; the font : characters $20-$5F, at $0100
        sta     ADDR
        lda     #$01
        sta     ADDR+1
        jsr     SetAddr
        ldx     #0
Font1:  lda     Font,x
        sta     VDPDATA
        inx
        bne     Font1
Font2:  lda     Font+256,x
        sta     VDPDATA
        inx
        bne     Font2
        lda     #$00                    ; the colours : white on black
        sta     ADDR
        sta     COUNT+1
        lda     #$20
        sta     ADDR+1
        lda     #32
        sta     COUNT
        lda     #$F1
        jsr     Fill
        lda     #$00                    ; the names : all spaces
        sta     ADDR
        lda     #$18
        sta     ADDR+1
        lda     #<768
        sta     COUNT
        lda     #>768
        sta     COUNT+1
        lda     #' '
        jsr     Fill
        lda     #$00                    ; the sprites : none (Y $D0 ends the table)
        sta     ADDR
        lda     #$1B
        sta     ADDR+1
        jsr     SetAddr
        lda     #$D0
        sta     VDPDATA
        lda     #<Text                  ; the labels
        sta     PTR
        lda     #>Text
        sta     PTR+1
        jsr     Texts
        lda     #$C0                    ; R#1 : the display on
        ldx     #1
        jsr     SetReg

Frame:  lda     VDPSTAT                 ; S#0 : wait for F
        bpl     Frame
        inc     TICK
        jsr     ReadRows
        jsr     Show
        jmp     Frame

;
;       The four rows : PA3 low first (row 3) down to PA0 low (row 0), as the BIOS's scan.
;
ReadRows:
        lda     #$F7
        ldx     #3
RR1:    sta     PIADA
        pha
        nop
        nop
        lda     PIADB
        eor     #$FF
        sta     ROWS,x
        pla
        sec
        ror     a
        dex
        bpl     RR1
        sta     PIADA                   ; $FF : none selected
        rts

;
;       The rows (bits, hex), the sticks and buttons, the Reset count and the frame count.
;
Show:   ldx     #0
SR1:    txa                             ; row X on screen row 5+X : bits at column 14
        pha
        clc
        adc     #5
        jsr     RowAddr
        lda     ADDR
        clc
        adc     #14
        sta     ADDR
        jsr     SetAddr
        pla
        tax
        lda     ROWS,x
        jsr     Bits
        lda     #' '
        sta     VDPDATA
        sta     VDPDATA
        lda     ROWS,x
        jsr     Hex
        inx
        cpx     #4
        bne     SR1
        ldx     #0                      ; the sticks : P1 (row 0) on screen row 10, P2 (row 2)
        lda     #10                     ; on 12
        jsr     Stick
        ldx     #2
        lda     #12
        jsr     Stick
        lda     #15                     ; the Reset count : row 15 column 17
        jsr     RowAddr
        lda     ADDR
        clc
        adc     #17
        sta     ADDR
        jsr     SetAddr
        lda     RESETS
        jsr     Hex
        lda     #17                     ; the frame count : row 17 column 17
        jsr     RowAddr
        lda     ADDR
        clc
        adc     #17
        sta     ADDR
        jsr     SetAddr
        lda     TICK
        jsr     Hex
        rts

;
;       Stick X (0 or 2) on screen row A : its direction at column 14, then the next row's
;       buttons at 14 (button 1 is bit 7 of the keys row, X+1 ; button 2 bit 7 of X).
;
Stick:  pha
        jsr     RowAddr
        lda     ADDR
        clc
        adc     #14
        sta     ADDR
        jsr     SetAddr
        lda     ROWS,x
        and     #$7F
        ldy     #0
ST1:    cmp     DirVal,y
        beq     ST2
        iny
        cpy     #9
        bne     ST1
ST2:    lda     DirOff,y                ; (not found : 9, '?')
        tay
        lda     #10
        sta     TMP
ST3:    lda     DirName,y
        sta     VDPDATA
        iny
        dec     TMP
        bne     ST3
        pla
        clc
        adc     #1
        jsr     RowAddr
        lda     ADDR
        clc
        adc     #14
        sta     ADDR
        jsr     SetAddr
        lda     ROWS+1,x
        and     #$80
        beq     ST4
        lda     #'1'
        bne     ST5
ST4:    lda     #'.'
ST5:    sta     VDPDATA
        lda     #' '
        sta     VDPDATA
        lda     ROWS,x
        and     #$80
        beq     ST6
        lda     #'2'
        bne     ST7
ST6:    lda     #'.'
ST7:    sta     VDPDATA
        rts

;
;       ADDR = the name table's screen row A.
;
RowAddr:
        sta     ADDR
        lda     #0
        sta     ADDR+1
        ldy     #5
RA1:    asl     ADDR
        rol     ADDR+1
        dey
        bne     RA1
        lda     ADDR+1
        clc
        adc     #$18
        sta     ADDR+1
        rts

;
;       A as 8 bits, bit 7 first : '1' pressed, '.' not.
;
Bits:   sta     TMP
        ldy     #8
B1:     asl     TMP
        lda     #'.'
        bcc     B2
        lda     #'1'
B2:     sta     VDPDATA
        dey
        bne     B1
        rts

;
;       A as two hex digits.
;
Hex:    pha
        lsr     a
        lsr     a
        lsr     a
        lsr     a
        jsr     Nibble
        pla
        and     #$0F
Nibble: cmp     #10
        bcc     N1
        adc     #6                      ; (carry set : +7)
N1:     adc     #'0'
        sta     VDPDATA
        rts

;
;       The labels : records of a screen address then characters to a 0 ; a 0 address ends.
;
Texts:  ldy     #0
        lda     (PTR),y
        sta     ADDR
        iny
        lda     (PTR),y
        beq     TX3
        sta     ADDR+1
        jsr     SetAddr
        ldy     #2
TX1:    lda     (PTR),y
        beq     TX2
        sta     VDPDATA
        iny
        bne     TX1
TX2:    iny
        tya
        clc
        adc     PTR
        sta     PTR
        bcc     Texts
        inc     PTR+1
        bne     Texts
TX3:    rts

SetReg: sta     VDPCTRL
        txa
        ora     #$80
        sta     VDPCTRL
        rts

SetAddr:                                ; ADDR, for writing
        lda     ADDR
        sta     VDPCTRL
        lda     ADDR+1
        and     #$3F
        ora     #$40
        sta     VDPCTRL
        rts

Fill:   pha                             ; COUNT bytes of A from ADDR
        jsr     SetAddr
        pla
F1:     sta     VDPDATA
        ldy     COUNT
        bne     F2
        dec     COUNT+1
F2:     dec     COUNT
        ldy     COUNT
        bne     F1
        ldy     COUNT+1
        bne     F1
        rts

RegTab: ; R#0-R#9 : Graphics 1, names $1800, colours $2000, patterns $0000, sprites off
        .byte   $00,$80,$06,$80,$00,$36,$07,$01,$0A,$00

;       The joystick's lines for each direction (as input.c's table, MAME's), then none.
DirVal: .byte   $08,$44,$04,$03,$02,$60,$20,$18,$00
DirOff: .byte   0,10,20,30,40,50,60,70,80,90
DirName:
        .byte   "UP        "
        .byte   "UP RIGHT  "
        .byte   "RIGHT     "
        .byte   "DOWN RIGHT"
        .byte   "DOWN      "
        .byte   "DOWN LEFT "
        .byte   "LEFT      "
        .byte   "UP LEFT   "
        .byte   "-         "
        .byte   "?         "

Text:   AT      1,5
        .byte   "CREATIVISION KEY TEST",0
        AT      3,2
        .byte   "ROW         76543210  HEX",0
        AT      5,2
        .byte   "0 P1 STICK",0
        AT      6,2
        .byte   "1 P1 KEYS",0
        AT      7,2
        .byte   "2 P2 STICK",0
        AT      8,2
        .byte   "3 P2 KEYS",0
        AT      10,2
        .byte   "P1 STICK",0
        AT      11,2
        .byte   "P1 BUTTONS",0
        AT      12,2
        .byte   "P2 STICK",0
        AT      13,2
        .byte   "P2 BUTTONS",0
        AT      15,2
        .byte   "RESET PRESSED",0
        AT      17,2
        .byte   "FRAME",0
        AT      19,2
        .byte   "RESET : F1",0
        AT      20,2
        .byte   "STICK : ARROWS OR PAD",0
        AT      21,2
        .byte   "1 : SHIFT OR PAD A, X",0
        AT      22,2
        .byte   "2 : CTRL OR PAD B, Y",0
        .word   0

Font:
        .include "keyfont.inc"

        .res    $BFE8-*,$FF
        .word   Start                   ; $BFE8 : start
        .word   Start                   ; $BFEA : frame routine
        .res    4,$FF                   ; $BFEC-$BFEF
        .byte   $00,$C0,$0E,$FF,$03,$76,$03,$01     ; $BFF0 : VDP registers (not used)
        .word   $0000,$0000             ; $BFF8
        .word   Start                   ; $BFFC : reset continuation
        .word   $FF3F                   ; $BFFE : IRQ
