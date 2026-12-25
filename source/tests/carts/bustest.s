; *******************************************************************************************
; *******************************************************************************************
;
;       Name :      bustest.s
;       Purpose :   A test of the bus : a 4K cartridge ($B000) that reads the RAM mirrors,
;                   the cartridge's mirrors and what is not there, and keeps what it read at
;                   $0300 on. Run in MAME and in build/crvision, RAM is compared (runcarts.py).
;       Date :      20th December 2026
;       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
;
; *******************************************************************************************
; *******************************************************************************************

        .setcpu "6502"
        .org    $B000

Start:  sei
        ldx     #0
        lda     #$5A                    ; RAM : a write through a mirror
        sta     $0D23
        lda     $0123
        sta     $0300,x
        inx
        lda     $0523
        sta     $0300,x
        inx
        lda     #$A5                    ; and the other way
        sta     $0145
        lda     $0945
        sta     $0300,x
        inx
        ldy     #0                      ; the addresses in the table
Next:   lda     Table,y
        sta     $F0
        lda     Table+1,y
        sta     $F1
        ora     $F0
        beq     Done
        sty     $F2
        ldy     #0
        lda     ($F0),y
        ldy     $F2
        sta     $0300,x
        inx
        iny
        iny
        bne     Next
Done:   lda     #$EE                    ; the end marker
        sta     $0300,x
Stop:   jmp     Stop

Table:  .word   $B000,$9000,$8000,$A000,$4000,$7FFF,$BFFF,$9FFF
        .word   $C000,$D000,$E7FF,$E800,$E801,$E802,$F7FF
        .word   $F800,$FFFC,$FFFD,$FFFE,$FFFF
        .word   0

        .res    $BFE8-*,$FF
        .word   Start                   ; $BFE8 : start
        .word   Stop                    ; $BFEA : frame routine
        .res    4,$FF                   ; $BFEC-$BFEF
        .byte   $00,$C0,$0E,$FF,$03,$76,$03,$01     ; $BFF0 : VDP registers (not used)
        .word   $0000,$0000             ; $BFF8
        .word   Start                   ; $BFFC : reset continuation
        .word   $FF3F                   ; $BFFE : IRQ
