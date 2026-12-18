; Lista somente entradas com extensao ROM.

read_roms:
        xor a
        ld (PANEL+P_CNT),a
        ld (PANEL+P_CUR),a
        ld (PANEL+P_TOP),a

        ld hl,FCB1
        ld de,FCB1+1
        ld bc,FCB_LEN-1
        ld (hl),0
        ldir
        ld a,(PANEL+P_DRV)
        ld (FCB1),a

        ld hl,FCB1+1
        ld b,8
rr_name:ld (hl),'?'
        inc hl
        djnz rr_name
        ld (hl),'R'
        inc hl
        ld (hl),'O'
        inc hl
        ld (hl),'M'

        ld de,DMA
        ld c,F_SETDMA
        call BDOSV
        ld de,FCB1
        ld c,F_SFIRST
rr_loop:
        call BDOSV
        inc a
        jr z,rr_done
        call add_rom
        jr c,rr_done
        ld de,FCB1
        ld c,F_SNEXT
        jr rr_loop
rr_done:
        call sort_roms
        ret

add_rom:
        ld a,(PANEL+P_CNT)
        cp MAXENT
        ccf
        jr nc,ar_store
        ret
ar_store:
        call rom_addr
        ex de,hl
        ld hl,DMA
        inc hl
        ld bc,11
        ldir
        ld a,(PANEL+P_CNT)
        inc a
        ld (PANEL+P_CNT),a
        or a
        ret

rom_addr:
        ld l,a
        ld h,0
        add hl,hl
        add hl,hl
        add hl,hl
        add hl,hl
        ld de,ENTRIES
        add hl,de
        ret

sort_roms:
        ld a,(PANEL+P_CNT)
        cp 2
        ret c
        ld a,1
        ld (SO_I),a
sr_outer:
        ld a,(SO_I)
        call rom_addr
        ld de,TMPENT
        ld bc,ENT_SZ
        ldir
        ld a,(SO_I)
        ld (SO_J),a
sr_inner:
        ld a,(SO_J)
        or a
        jr z,sr_place
        dec a
        call rom_addr
        ld de,TMPENT
        call cmp11
        jr c,sr_place
        jr z,sr_place
        ld a,(SO_J)
        dec a
        call rom_addr
        push hl
        ld a,(SO_J)
        call rom_addr
        ex de,hl
        pop hl
        ld bc,ENT_SZ
        ldir
        ld hl,SO_J
        dec (hl)
        jr sr_inner
sr_place:
        ld a,(SO_J)
        call rom_addr
        ex de,hl
        ld hl,TMPENT
        ld bc,ENT_SZ
        ldir
        ld hl,SO_I
        inc (hl)
        ld a,(hl)
        ld hl,PANEL+P_CNT
        ld c,(hl)
        cp c
        jr c,sr_outer
        ret

cmp11:
        ld b,11
cm1:    ld a,(de)
        ld c,a
        ld a,(hl)
        cp c
        ret nz
        inc hl
        inc de
        djnz cm1
        ret

scroll_fix:
        ld a,(PANEL+P_CUR)
        ld hl,PANEL+P_TOP
        ld b,(hl)
        cp b
        jr nc,sf1
        ld (PANEL+P_TOP),a
        ret
sf1:    sub PAN_ROWS-1
        ret c
        ld hl,PANEL+P_TOP
        ld b,(hl)
        cp b
        ret c
        ld (PANEL+P_TOP),a
        ret
