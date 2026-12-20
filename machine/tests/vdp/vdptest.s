; *******************************************************************************************
;
;       vdptest.s : an 8K test cartridge for the V9938's screen modes. Started through $BFFC
;       (before the BIOS sets anything up), interrupts off, it shows each mode for 100
;       frames (the VDP's F flag, polled), then the next, for ever :
;
;           0 TEXT1  1 TEXT2  2 MULTICOLOUR  3 G1  4 G2  5 G3  6 G4  7 G5  8 G6  9 G7
;
;       Each mode's tables are filled with their own byte numbers (so stripes and blocks of
;       every colour), and each mode but the text ones has all 32 sprites, 16 x 16 : a
;       creature, two frames, each its own colour, that start in four rows of eight and
;       bounce about the screen. Sprite mode 1 (G1, G2, MULTICOLOUR) shows only four on a
;       line (the fifth sprite flag), mode 2 (G3-G7) eight. In mode 2 the sprites are
;       multicoloured : each of a sprite's 16 lines has its own colour (the colour table),
;       rainbow stripes that move down every other frame, each sprite a step on from the
;       last. $00 in RAM is the mode being shown (tests read it). VRAM is set up with R#14
;       for A14-A16.
;
;       The VDP : $3000 data, $3001 control (write) ; $2001 status (read).
;
; *******************************************************************************************

VDPDATA  = $3000
VDPCTRL  = $3001
VDPSTAT  = $2001

MODE     = $00                          ; the mode shown
PTR      = $02                          ; the mode's table
ADDR     = $04                          ; 3 bytes : a VRAM address (A0-A16)
COUNT    = $07                          ; 2 bytes
SPR      = $09                          ; a sprite number
WAIT     = $0A
SMODE    = $0B                          ; 1 or 2 : the sprite mode
ATAD     = $0C                          ; 3 bytes : the sprite attribute table's address
TICK     = $0F                          ; counts frames (the animation)
BASE     = $10                          ; the colour stripes' start
LINE     = $11                          ; a stripe's colour number
SCRATCH  = $12                          ; SetAddr's
SX       = $0200                        ; the sprites' positions and speeds, 32 each
SY       = $0220
SDX      = $0240
SDY      = $0260

        .org    $A000
Start:  sei
        cld
        ldx     #$FF
        txs
        lda     #0
        sta     MODE
        ldx     #31                     ; the sprites : start in 4 rows of 8, each with its
Init:   txa                             ; own speed (1-3 across, 1-2 down, either way)
        lsr     a
        lsr     a
        lsr     a
        tay
        lda     RowY,y
        sta     SY,x
        txa
        and     #7
        tay
        lda     ColX,y
        sta     SX,x
        txa
        and     #3
        clc
        adc     #1
        cmp     #4
        bne     I1
        lda     #2
I1:     sta     SDX,x
        txa
        and     #1
        clc
        adc     #1
        sta     SDY,x
        txa
        and     #2
        beq     I2
        lda     #0
        sec
        sbc     SDX,x
        sta     SDX,x
I2:     txa
        and     #4
        beq     I3
        lda     #0
        sec
        sbc     SDY,x
        sta     SDY,x
I3:     dex
        bpl     Init
NextMode:
        lda     #<Modes                 ; PTR = Modes + MODE * 40
        sta     PTR
        lda     #>Modes
        sta     PTR+1
        ldx     MODE
        beq     HavePtr
AddMode:
        clc
        lda     PTR
        adc     #40
        sta     PTR
        bcc     NoCarry
        inc     PTR+1
NoCarry:
        dex
        bne     AddMode
HavePtr:
        lda     #$00                    ; R#1 first : the display off while the tables change
        ldx     #1
        jsr     SetReg
        lda     #0                      ; R#11 0 (sprite attributes A15-A16), R#14 0
        ldx     #11
        jsr     SetReg
        ldy     #0                      ; R#0, R#2-R#10 from the table (bytes 0-10 : R#1 last)
RegLoop:
        cpy     #1
        beq     RegNext
        tya
        tax
        lda     (PTR),y
        jsr     SetReg
RegNext:
        iny
        cpy     #11
        bne     RegLoop
        ldy     #12                     ; the fills : 4 of (address 3 bytes, count 2 bytes)
FillLoop:
        lda     (PTR),y
        sta     ADDR
        iny
        lda     (PTR),y
        sta     ADDR+1
        iny
        lda     (PTR),y
        sta     ADDR+2
        iny
        lda     (PTR),y
        sta     COUNT
        iny
        lda     (PTR),y
        sta     COUNT+1
        iny
        tya
        pha
        lda     COUNT
        ora     COUNT+1
        beq     NoFill
        jsr     Fill
NoFill: pla
        tay
        cpy     #32
        bcc     FillLoop
        ldy     #11                     ; byte 11 : the sprite mode (0 none)
        lda     (PTR),y
        sta     SMODE
        beq     NoSprites
        jsr     Sprites
NoSprites:
        ldy     #1                      ; R#1 : on
        lda     (PTR),y
        ldx     #1
        jsr     SetReg
        lda     #100                    ; 100 frames
        sta     WAIT
Frame:  lda     VDPSTAT                 ; S#0 (R#15 is 0) : wait for F
        bpl     Frame
        inc     TICK
        lda     SMODE                   ; the sprites move
        beq     NoMove
        jsr     Move
        jsr     Attributes
        lda     SMODE                   ; mode 2 : the colour stripes move
        cmp     #2
        bne     NoMove
        jsr     Colours
NoMove: dec     WAIT
        bne     Frame
        inc     MODE
        lda     MODE
        cmp     #10
        bne     GoNext
        lda     #0
        sta     MODE
GoNext: jmp     NextMode

;
;       A to register X.
;
SetReg: sta     VDPCTRL
        txa
        ora     #$80
        sta     VDPCTRL
        rts

;
;       The VDP's address to ADDR, for writing : R#14 (A14-A16) then A0-A13.
;
SetAddr:
        lda     ADDR+1
        lsr     a
        lsr     a
        lsr     a
        lsr     a
        lsr     a
        lsr     a
        sta     SCRATCH
        lda     ADDR+2
        asl     a
        asl     a
        ora     SCRATCH
        and     #7
        ldx     #14
        jsr     SetReg
        lda     ADDR
        sta     VDPCTRL
        lda     ADDR+1
        and     #$3F
        ora     #$40
        sta     VDPCTRL
        rts

;
;       COUNT bytes from ADDR, each the low byte of its number.
;
Fill:   jsr     SetAddr
        ldx     #0
F1:     stx     VDPDATA
        inx
        lda     COUNT
        bne     F2
        dec     COUNT+1
F2:     dec     COUNT
        lda     COUNT
        ora     COUNT+1
        bne     F1
        rts

;
;       The 32 sprites. The attribute table's address is bytes 32-34 (R#11 is its A15-A16),
;       the pattern table's 35-37 : patterns 0 and 4 are the creature's two frames. Mode 2 :
;       the colour table is $200 below the attributes, 16 lines of each sprite's colour.
;
Sprites:
        ldy     #35                     ; the creature
        jsr     TableAddr
        jsr     SetAddr
        ldx     #0
P1:     lda     Creature,x
        sta     VDPDATA
        inx
        cpx     #64
        bne     P1
        ldy     #32                     ; the attributes
        jsr     TableAddr
        lda     ADDR
        sta     ATAD
        lda     ADDR+1
        sta     ATAD+1
        lda     ADDR+2
        sta     ATAD+2
        lda     ADDR+1                  ; R#11 = A15-A16
        asl     a
        lda     ADDR+2
        rol     a
        ldx     #11
        jsr     SetReg
        jsr     Attributes
        lda     SMODE
        cmp     #2
        bne     S9
        jsr     Colours
S9:     rts

;
;       Mode 2 : the colour table, $200 below the attributes : 16 bytes a sprite, one a line,
;       the colour Rainbow[(sprite + line + TICK / 2) & 15].
;
Colours:
        lda     ATAD
        sta     ADDR
        lda     ATAD+2
        sta     ADDR+2
        lda     ATAD+1
        sec
        sbc     #2
        sta     ADDR+1
        jsr     SetAddr
        lda     TICK
        lsr     a
        sta     BASE
        lda     #0
        sta     SPR
C1:     lda     SPR
        clc
        adc     BASE
        sta     LINE
        ldy     #16
C2:     lda     LINE
        and     #15
        tax
        lda     Rainbow,x
        sta     VDPDATA
        inc     LINE
        dey
        bne     C2
        inc     SPR
        lda     SPR
        cmp     #32
        bne     C1
        rts

Rainbow:                                ; red to magenta, then white and grey
        .byte   $06,$08,$09,$0A,$0B,$03,$02,$0C,$07,$05,$04,$0D,$0D,$0F,$0E,$0F

;
;       ADDR = the 3 byte address at byte Y of the mode's table.
;
TableAddr:
        lda     (PTR),y
        sta     ADDR
        iny
        lda     (PTR),y
        sta     ADDR+1
        iny
        lda     (PTR),y
        sta     ADDR+2
        rts

;
;       The attribute table from the positions : Y, X, the pattern (0 or 4, each sprite in
;       turn every 8 frames), the colour (1-15).
;
Attributes:
        lda     ATAD
        sta     ADDR
        lda     ATAD+1
        sta     ADDR+1
        lda     ATAD+2
        sta     ADDR+2
        jsr     SetAddr
        ldx     #0
A1:     lda     SY,x
        sta     VDPDATA
        lda     SX,x
        sta     VDPDATA
        txa                             ; pattern
        clc
        adc     TICK
        and     #8
        lsr     a
        sta     VDPDATA
        txa                             ; colour
        and     #15
        bne     A2
        lda     #15
A2:     sta     VDPDATA
        inx
        cpx     #32
        bne     A1
        rts

;
;       Move each sprite ; it bounces off the edges (X 0-239, Y 0-175).
;
Move:   ldx     #31
M1:     lda     SX,x
        clc
        adc     SDX,x
        cmp     #240
        bcc     M2
        lda     #0                      ; off the edge : turn round
        sec
        sbc     SDX,x
        sta     SDX,x
        jmp     M3
M2:     sta     SX,x
M3:     lda     SY,x
        clc
        adc     SDY,x
        cmp     #176
        bcc     M4
        lda     #0
        sec
        sbc     SDY,x
        sta     SDY,x
        jmp     M5
M4:     sta     SY,x
M5:     dex
        bpl     M1
        rts

;
;       The creature, 16 x 16 : two frames (its legs, eyes and mouth), each as the VDP keeps
;       them, the left 8 columns (lines 0-15) then the right.
;
Creature:
        .byte   $10,$08,$07,$1F,$3F,$73,$73,$FF
        .byte   $FF,$F7,$78,$3F,$1F,$24,$44,$84
        .byte   $08,$10,$E0,$F8,$FC,$CE,$CE,$FF
        .byte   $FF,$EF,$1E,$FC,$F8,$24,$22,$21
        .byte   $20,$10,$07,$1F,$3F,$79,$79,$FF
        .byte   $FF,$F8,$7F,$3F,$1F,$14,$12,$22
        .byte   $04,$08,$E0,$F8,$FC,$9E,$9E,$FF
        .byte   $FF,$1F,$FE,$FC,$F8,$28,$48,$44

RowY:   .byte   30,70,110,150
ColX:   .byte   20,48,76,104,132,160,188,216

;
;       The modes, 40 bytes each :
;           0-10    R#0 R#1 R#2 R#3 R#4 R#5 R#6 R#7 R#8 R#9 R#10
;           11      sprite mode (0 none, 1, 2)
;           12-31   4 fills : address (3 bytes, A0-A16), count (2 bytes)
;           32-34   the sprite attribute table's address
;           35-37   the sprite pattern table's address
;           38-39   (not used)
;
        .macro  FILL addr,count
        .byte   <(addr),>(addr),^(addr)
        .word   count
        .endmacro
        .macro  NOFILL
        .byte   0,0,0
        .word   0
        .endmacro
        .macro  ATTR addr,patterns
        .byte   <(addr),>(addr),^(addr)
        .byte   <(patterns),>(patterns),^(patterns)
        .res    2,0
        .endmacro

Modes:
        ; 0 TEXT1 : names $0000, patterns $0800
        .byte   $00,$50,$00,$00,$01,$00,$00,$F4,$08,$00,$00, 0
        FILL    $0000,960
        FILL    $0800,2048
        NOFILL
        NOFILL
        ATTR    0,0
        ; 1 TEXT2 : names $0000, patterns $1000, blink table $0800 (not blinking)
        .byte   $04,$50,$03,$27,$02,$00,$00,$F4,$08,$00,$00, 0
        FILL    $0000,2160
        FILL    $0800,270
        FILL    $1000,2048
        NOFILL
        ATTR    0,0
        ; 2 MULTICOLOUR : names $0800, patterns $0000 ; sprites (mode 1) $1B00, patterns $3800
        .byte   $00,$4A,$02,$00,$00,$36,$07,$F4,$08,$00,$00, 1
        FILL    $0800,768
        FILL    $0000,2048
        FILL    $3800,2048
        NOFILL
        ATTR    $1B00,$3800
        ; 3 G1 : names $1800, colours $2000, patterns $0000
        .byte   $00,$42,$06,$80,$00,$36,$07,$F4,$08,$00,$00, 1
        FILL    $1800,768
        FILL    $0000,2048
        FILL    $2000,32
        FILL    $3800,2048
        ATTR    $1B00,$3800
        ; 4 G2 : names $1800, colours $2000, patterns $0000 (6K each)
        .byte   $02,$42,$06,$FF,$03,$36,$07,$F4,$08,$00,$00, 1
        FILL    $0000,$1800
        FILL    $1800,768
        FILL    $2000,$1800
        FILL    $3800,2048
        ATTR    $1B00,$3800
        ; 5 G3 : as G2, sprite mode 2 : colours $1C00, attributes $1E00
        .byte   $04,$42,$06,$FF,$03,$3F,$07,$F4,$08,$00,$00, 2
        FILL    $0000,$1800
        FILL    $1800,768
        FILL    $2000,$1800
        FILL    $3800,2048
        ATTR    $1E00,$3800
        ; 6 G4 : bitmap $0000 (128 bytes a line) ; sprites : colours $7400, attributes $7600,
        ;        patterns $7800
        .byte   $06,$42,$1F,$00,$00,$EF,$0F,$04,$08,$00,$00, 2
        FILL    $0000,$6000
        FILL    $7800,2048
        NOFILL
        NOFILL
        ATTR    $7600,$7800
        ; 7 G5 : as G4 (512 dots, 4 colours)
        .byte   $08,$42,$1F,$00,$00,$EF,$0F,$04,$08,$00,$00, 2
        FILL    $0000,$6000
        FILL    $7800,2048
        NOFILL
        NOFILL
        ATTR    $7600,$7800
        ; 8 G6 : bitmap $0000 (256 bytes a line) ; sprites : colours $F800, attributes $FA00,
        ;        patterns $F000
        .byte   $0A,$42,$1F,$00,$00,$F7,$1E,$04,$08,$00,$00, 2
        FILL    $0000,$C000
        FILL    $F000,2048
        NOFILL
        NOFILL
        ATTR    $FA00,$F000
        ; 9 G7 : as G6 (256 colours)
        .byte   $0E,$42,$1F,$00,$00,$F7,$1E,$04,$08,$00,$00, 2
        FILL    $0000,$C000
        FILL    $F000,2048
        NOFILL
        NOFILL
        ATTR    $FA00,$F000

        .res    $BFE8-*,$FF
        .word   Start                   ; $BFE8 : start
        .word   Start                   ; $BFEA : frame routine
        .res    4,$FF                   ; $BFEC-$BFEF
        .byte   $00,$C0,$0E,$FF,$03,$76,$03,$01     ; $BFF0 : VDP registers (not used)
        .word   $0000,$0000             ; $BFF8
        .word   Start                   ; $BFFC : reset continuation
        .word   $FF3F                   ; $BFFE : IRQ
