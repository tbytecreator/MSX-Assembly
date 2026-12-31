; Indices e setores sao inteiros de 32 bits, byte menos significativo primeiro.
i_zero:
        xor a
        ld (hl),a
        inc hl
        ld (hl),a
        inc hl
        ld (hl),a
        inc hl
        ld (hl),a
        ret
i_copy:
        push hl
        push de
        push bc
        ld bc,4
        ldir
        pop bc
        pop de
        pop hl
        ret
i_inc:
        push hl
        inc (hl)
        jr nz,ii_end
        inc hl
        inc (hl)
        jr nz,ii_end
        inc hl
        inc (hl)
        jr nz,ii_end
        inc hl
        inc (hl)
ii_end:
        pop hl
        ret
i_dec:
        push hl
        ld a,(hl)
        dec a
        ld (hl),a
        cp 0FFh
        jr nz,id_end
        inc hl
        ld a,(hl)
        dec a
        ld (hl),a
        cp 0FFh
        jr nz,id_end
        inc hl
        ld a,(hl)
        dec a
        ld (hl),a
        cp 0FFh
        jr nz,id_end
        inc hl
        dec (hl)
id_end:
        pop hl
        ret
i_addbyte:
        push hl
        add a,(hl)
        ld (hl),a
        jr nc,ib_end
        inc hl
        inc (hl)
        jr nz,ib_end
        inc hl
        inc (hl)
        jr nz,ib_end
        inc hl
        inc (hl)
ib_end:
        pop hl
        ret
i_add16:
        push hl
        push de
        ld a,e
        add a,(hl)
        ld (hl),a
        inc hl
        ld a,d
        adc a,(hl)
        ld (hl),a
        jr nc,i16_end
        inc hl
        inc (hl)
        jr nz,i16_end
        inc hl
        inc (hl)
i16_end:
        pop de
        pop hl
        ret
i_add:
        push hl
        push de
        push bc
        ld b,4
        or a
ia_loop:
        ld a,(de)
        adc a,(hl)
        ld (hl),a
        inc hl
        inc de
        djnz ia_loop
        pop bc
        pop de
        pop hl
        ret
i_sub:
        push hl
        push de
        push bc
        ld b,4
        scf
is_loop:
        ld a,(de)
        cpl
        adc a,(hl)
        ld (hl),a
        inc hl
        inc de
        djnz is_loop
        pop bc
        pop de
        pop hl
        ret
i_cmp:
        push hl
        push de
        push bc
        ld bc,3
        add hl,bc
        ex de,hl
        add hl,bc
        ex de,hl
        ld b,4
ic_loop:
        ld a,(de)
        ld c,a
        ld a,(hl)
        cp c
        jr nz,ic_ret
        dec hl
        dec de
        djnz ic_loop
ic_ret:
        pop bc
        pop de
        pop hl
        ret
i_shift:
        push hl
        push bc
        ld a,b
        or a
        jr z,ish_end
ish_loop:
        push hl
        inc hl
        inc hl
        inc hl
        srl (hl)
        dec hl
        rr (hl)
        dec hl
        rr (hl)
        dec hl
        rr (hl)
        pop hl
        djnz ish_loop
ish_end:
        pop bc
        pop hl
        ret
i_shiftleft:
        push hl
        push bc
        ld b,4
        or a
isl_loop:
        rl (hl)
        inc hl
        djnz isl_loop
        pop bc
        pop hl
        ret
