;
;       checktest.s : a 4K cartridge that does each thing -check reports (documents/mirrors.md),
;       to show the check finds them : a RAM mirror write and read, a PIA mirror write, a
;       write to the VDP's read port, a read of the VDP's write port, a write to the
;       cartridge, PA4/PA5 made outputs, and code run in a RAM mirror.
;
        .org    $B000
Start:  sei
        ldx     #$FF
        txs
        lda     #$55
        sta     $0400                   ; RAM mirror : write
        lda     $0C00                   ; and read
        sta     $1004                   ; PIA mirror
        sta     $2000                   ; VDP read port : write
        lda     $3001                   ; VDP write port : read
        sta     $8000                   ; the cartridge : write
        lda     #$00
        sta     $1001                   ; DDRA : PA4, PA5 outputs
        lda     #$3F
        sta     $1000
        lda     #$60                    ; RTS at $0200, run at its mirror $0600
        sta     $0200
        jsr     $0600
Stop:   jmp     Stop
        .res    $BFE8-*,$FF
        .word   Stop,Stop
        .res    $BFFC-*,$FF
        .word   Start,Stop
