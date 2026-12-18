vdp_setw:
        di
        ld a,l
        out (VDP_CMD),a
        ld a,h
        and 3Fh
        or 40h
        out (VDP_CMD),a
        ei
        ret

gotoxy:
        push bc
        push de
        ld h,0
        ld l,d
        add hl,hl
        add hl,hl
        add hl,hl
        ld b,h
        ld c,l
        add hl,hl
        add hl,hl
        add hl,bc
        ld a,(SCRWIDTH)
        cp 40
        jr z,xy40
        add hl,hl
xy40:
        ld d,0
        add hl,de
        ld de,(TXTNAM)
        add hl,de
        call vdp_setw
        pop de
        pop bc
        ret

vputc:
        push bc
        ld b,a
        ld a,(INV)
        or b
        out (VDP_DATA),a
        ld a,b
        pop bc
        ret

vputs:
        ld a,(hl)
        inc hl
        or a
        ret z
        call vputc
        jr vputs

vfill:
        call vputc
        djnz vfill
        ret

cls:
        xor a
        ld (INV),a
        ld hl,(TXTNAM)
        call vdp_setw
        ld bc,960
        ld a,(SCRWIDTH)
        cp 40
        jr z,cls1
        ld bc,1920
cls1:
        ld a,' '
        out (VDP_DATA),a
        dec bc
        ld a,b
        or c
        jr nz,cls1
        ret

box_pat:
        defb 000h,000h,000h,0FCh,000h,000h,000h,000h
        defb 000h,000h,000h,01Ch,010h,010h,010h,010h
        defb 000h,000h,000h,0F0h,010h,010h,010h,010h
        defb 010h,010h,010h,01Ch,000h,000h,000h,000h
        defb 010h,010h,010h,0F0h,000h,000h,000h,000h
        defb 010h,010h,010h,01Ch,010h,010h,010h,010h
        defb 010h,010h,010h,0F0h,010h,010h,010h,010h
        defb 010h,010h,010h,010h,010h,010h,010h,010h
