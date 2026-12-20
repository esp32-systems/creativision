; *******************************************************************************************
;
;       psgtest.s : a 4K test cartridge for the PSG. Started through $BFFC (before the BIOS
;       sets anything up), it sets up the PIA as the BIOS does and plays a known sequence,
;       about 0.5s a step : tone 1 $0FE (246 Hz), tone 2 $040 at attenuation 4 (977 Hz),
;       tone 3 $3FF (61 Hz), white noise /512, periodic noise /1024, periodic noise at
;       tone 3's rate (tone 3 $010, silent), the volume steps 0-15 on tone 1 $080, silence.
;       runpsg.sh compares MAME's sound and ours.
;
; *******************************************************************************************

        .org    $B000
Start:  sei
        ldx     #$FF
        txs
        lda     #$00                    ; CRB : the DDR
        sta     $1003
        lda     #$FF                    ; port B all outputs
        sta     $1002
        lda     #$26                    ; CRB : handshake on CB2, CB1 rising, the port
        sta     $1003
        ldx     #0
Next:   lda     Steps,x                 ; a step : bytes to write, then $00 : wait ; $00 $00 : end
        beq     Wait
        jsr     Write
        inx
        bne     Next
Wait:   jsr     Delay
        inx
        lda     Steps,x
        bne     Next
Stop:   jmp     Stop

Write:  sta     $1002                   ; as the BIOS ($FE77)
W1:     lda     $1003
        bpl     W1
        lda     $1002
        rts

Delay:  ldy     #3                      ; about 0.5s
D0:     lda     #0
        sta     $00
D1:     lda     #0
        sta     $01
D2:     dec     $01
        bne     D2
        dec     $00
        bne     D1
        dey
        bne     D0
        rts

Steps:  .byte   $9F,$BF,$DF,$FF                         ; all off
        .byte   $8E,$0F,$90,0                           ; tone 1 $0FE, loud
        .byte   $9F,$A0,$04,$B4,0                       ; tone 2 $040, attenuation 4
        .byte   $BF,$CF,$3F,$D0,0                       ; tone 3 $3FF
        .byte   $DF,$E4,$F0,0                           ; white noise /512
        .byte   $E1,0                                   ; periodic /1024
        .byte   $C0,$01,$E3,0                           ; periodic at tone 3's rate ($010)
        .byte   $FF,$80,$08
        .byte   $90,0,$92,0,$94,0,$96,0,$98,0,$9A,0,$9C,0,$9E,0   ; the volume steps
        .byte   $9F,0,0

        .res    $BFE8-*,$FF
        .word   Start                   ; $BFE8 : start
        .word   Stop                    ; $BFEA : frame routine
        .res    4,$FF                   ; $BFEC-$BFEF
        .byte   $00,$C0,$0E,$FF,$03,$76,$03,$01     ; $BFF0 : VDP registers (not used)
        .word   $0000,$0000             ; $BFF8
        .word   Start                   ; $BFFC : reset continuation
        .word   $FF3F                   ; $BFFE : IRQ
