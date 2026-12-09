;
; Start-up code for 65FC02
;
; based on code by Groepaz/Hitmen and Ullrich von Bassewitz
;

        .include        "zeropage.inc"
        .include        "nes.inc"

        .export         _exit
        .export         __STARTUP__ : absolute = 1      ; Mark as startup

        .export         _guest_rom

        .import         initlib, donelib, callmain
        .import         push0, _main, zerobss, copydata
        .import         ppubuf_flush, paletteinit
        .import         clrscr_skipvsync

        ; Linker-generated symbols
        .import         __RAM_START__, __RAM_SIZE__
        .import         __SRAM_START__, __SRAM_SIZE__
        .import         __ROM0_START__, __ROM0_SIZE__
        .import         __STARTUP_LOAD__,__STARTUP_RUN__, __STARTUP_SIZE__
        .import         __CODE_LOAD__,__CODE_RUN__, __CODE_SIZE__
        .import         __RODATA_LOAD__,__RODATA_RUN__, __RODATA_SIZE__

; ------------------------------------------------------------------------
; Character data

.segment "CHARS"

        .incbin         "tileset.chr"

; ------------------------------------------------------------------------
; 16-byte NES 2.0 header

.segment        "HEADER"

;    +--------+------+------------------------------------------+
;    | Offset | Size | Content(s)                               |
;    |   0    |  3   | 'NES'                                    |
;    |   3    |  1   | $1A                                      |
;    |   4    |  1   | 16K PRG-ROM page count                   |
;    |   5    |  1   | 8K CHR-ROM page count                    |
;    |   6    |  1   | Mapper, mirroring, battery saving        |
;    |   7    |  1   | Mapper, NES 2.0                          |
;    |   8    |  1   | Mapper, Submapper                        |
;    |   9    |  1   | PRG-ROM/CHR-ROM page count high nibbles  |
;    |   10   |  1   | PRG-RAM/PRG-NVRAM size                   |
;    |   11   |  1   | CHR-RAM/CHR-NVRAM size                   |
;    |   12   |  1   | CPU/PPU Timing                           |
;    |   13   |  1   | VS. System/Console type                  |
;    |   14   |  1   | Misc ROMs (for non-standard hardware)    |
;    |   15   |  1   | Input Device                             |
;    +--------+------+------------------------------------------+

        .byte   $4e,$45,$53,$1a ; "NES\x1a"
        .byte   2               ; 32 KiB PRG-ROM
        .byte   1               ; 8 KiB CHR-ROM
        .byte   1               ; NROM, Vertical mirroring
        .byte   8               ; NROM, NES 2.0
        .byte   0, 0            ; NROM, Submapper 0
        .byte   7               ; 8 KiB PRG-RAM, 0 KiB PRG-NVRAM
        .byte   0               ; 0 KiB CHR-RAM, 0 KiB CHR-NVRAM
        .byte   0               ; NTSC
        .byte   0, 0            ; Standard hardware
        .byte   1               ; Standard controllers

; ------------------------------------------------------------------------
; Place the startup code in a special segment.

.segment        "STARTUP"

start:

; Set up the CPU and PPU.

        sei
        cld
        ldx     #0
        stx     ppuctrl2_buf
        stx     PPU_CTRL2
        stx     PPU_CTRL1

        lda     PPU_STATUS       ; Clear the vblank flag if set
@wait1: lda     PPU_STATUS
        bpl     @wait1           ; Wait for VBLANK

; Reset regs

        stx     ppust_count
        stx     sprdma_en
        txs

; Reset OAM buffer

        lda #$ff
@spr:   sta oambuff, X
        inx
        bne @spr

; Clear the BSS data.

        jsr     zerobss

; Initialize the data.
        jsr     copydata

; Set up the stack.

        lda     #<(__SRAM_START__ + __SRAM_SIZE__)
        ldx     #>(__SRAM_START__ + __SRAM_SIZE__)
        sta     c_sp
        stx     c_sp+1            ; Set argument stack ptr

; Wait for VBLANK again, PPU will be stable after this

@wait2: lda     PPU_STATUS
        bpl     @wait2          ; Wait for VBLANK again

; Update the palette while we're still in VBLANK

        jsr     paletteinit     ; Init palette while we're still in VBLANK

        lda     #$a0
        sta     PPU_CTRL1       ; Enable NMIs
        jsr     clrscr_skipvsync

; Call the module constructors.

        jsr     initlib

; Push the command-line arguments; and, call main().

        jsr     callmain

; Call the module destructors. This is also the exit() entry.

_exit:  jsr     donelib         ; Run module destructors

; Reset the NES.

        jmp start

; ------------------------------------------------------------------------
; System V-Blank Interrupt
; Updates PPU Memory (buffered).
; Updates VBLANK_FLAG and tickcount.

nmi:    pha
        tya
        pha
        txa
        pha

; Do either a sprite DMA or flush the ppu buffer

        ldx     #0
        ldy     ppust_count
        lda     sprdma_en
        bpl     @st
        stx     PPU_SPR_ADDR
        lda     #2
        sta     APU_SPR_DMA
        sta     sprdma_en
        bne     @s0

@l:     lda     ppust_buff+$a0,y
        sta     PPU_VRAM_ADDR2
        lda     ppust_buff+$50,y
        sta     PPU_VRAM_ADDR2
        lda     ppust_buff+$00,y
        sta     PPU_VRAM_IO
@st:    dey
        bpl     @l
@s0:

        ; Reset scrolling.
        stx     PPU_VRAM_ADDR1
        stx     PPU_VRAM_ADDR1

; Reset nametable bits
        ldy     #$a0
        sty     PPU_CTRL1

; Apply rendering buffer
        lda     ppuctrl2_buf
        sta     PPU_CTRL2

        stx     ppust_count
        sty     VBLANK_FLAG     ; Y != 0

        inc     tickcount
        bne     @s3
        inc     tickcount+1

@s3:    pla
        tax
        pla
        tay
        pla

; Interrupt exit

irq:
        rti

; ------------------------------------------------------------------------
; Emulated program binary

.segment "RODATA"

_guest_rom:
        .incbin "guest_rom.bin"

; ------------------------------------------------------------------------
; Hardware vectors

.segment "VECTORS"

        .word   nmi         ; $fffa vblank nmi
        .word   start       ; $fffc reset
        .word   irq         ; $fffe irq / brk
