; *******************************************************************************************
; *******************************************************************************************
;
;       Name :      vdptest.s
;       Purpose :   A test of the video chip : a 4K cartridge ($B000). A register is written
;                   between an address and its data, which moves the address ($0701, from
;                   $1234) ; what is then at each is kept at $0300. Then Graphics II with
;                   register 3's mask at its least, so characters 8 and 9 are 0 and 1 : ink,
;                   and paper (runcarts.py).
;       Date :      28th December 2026
;       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
;
; *******************************************************************************************
; *******************************************************************************************

        .setcpu "6502"
        .org    $B000

Start:  sei
        cld
        ldx     #$FF
        txs
        ldx     #0                      ; the registers, with the picture off
Set:    lda     Values,x
        sta     $3001
        txa
        ora     #$80
        sta     $3001
        inx
        cpx     #8
        bne     Set

        lda     #$34                    ; $1234, then register 7 = 1
        ldy     #$52
        jsr     Address
        lda     #$01
        ldy     #$87
        jsr     Address
        lda     #$99
        sta     $3000
        lda     #$01
        ldy     #$07
        jsr     Address
        jsr     Settle
        lda     $2000
        sta     $0300
        lda     #$34
        ldy     #$12
        jsr     Address
        jsr     Settle
        lda     $2000
        sta     $0301

        ldx     #0                      ; the picture : address, how many, and the byte
Next:   lda     Fills,x
        ldy     Fills+1,x
        beq     Show
        jsr     Address
        ldy     Fills+2,x
        lda     Fills+3,x
Fill:   sta     $3000
        jsr     Settle
        dey
        bne     Fill
        inx
        inx
        inx
        inx
        bne     Next

Show:   lda     #$C0
        ldy     #$81
        jsr     Address
Stop:   jmp     Stop

Address:
        sta     $3001
        jsr     Settle
        sty     $3001
Settle: rts

Values: .byte   $02,$80,$06,$80,$00,$36,$07,$01
Fills:  .byte   $00,$58,1,8             ; the names, 8 and 9
        .byte   $01,$58,1,9
        .byte   $00,$5B,1,$D0           ; no sprites
        .byte   $00,$40,8,$FF           ; the patterns, of 0, 1, 8 and 9
        .byte   $08,$40,8,$00
        .byte   $40,$40,8,$00
        .byte   $48,$40,8,$FF
        .byte   $00,$60,16,$64          ; the colours
        .byte   0,0

        .res    $BFE8-*,$FF
        .word   Start                   ; $BFE8 : start
        .word   Stop                    ; $BFEA : frame routine
        .res    4,$FF                   ; $BFEC-$BFEF
        .byte   $00,$C0,$0E,$FF,$03,$76,$03,$01     ; $BFF0 : VDP registers (not used)
        .word   $0000,$0000             ; $BFF8
        .word   Start                   ; $BFFC : reset continuation
        .word   $FF3F                   ; $BFFE : IRQ
