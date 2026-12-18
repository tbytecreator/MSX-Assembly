bios:
        ld iy,(EXPTBL-1)
        call CALSLT
        ei
        ret

wait_key:
        ld c,F_DIRIO
        ld e,0FFh
        call BDOSV
        or a
        jr z,wait_key
        ret

draw_all:
        call draw_header
        call draw_rows
        call draw_empty
        call draw_keybar
        ret

draw_empty:
        ld hl,PANEL+P_CNT
        ld a,(hl)
        or a
        ret nz
        ld d,10
        ld e,2
        call gotoxy
        xor a
        ld (INV),a
        ld hl,s_empty
        jp vputs

draw_header:
        xor a
        ld (INV),a
        ld d,0
        ld e,0
        call gotoxy
        ld hl,s_header
        jp vputs

draw_rows:
        ld b,0
dr_loop:
        push bc
        ld a,b
        call draw_row
        pop bc
        inc b
        ld a,b
        cp PAN_ROWS
        jr c,dr_loop
        ret

draw_row:
        ld (CURROW),a
        inc a
        inc a
        ld d,a
        ld e,0
        call gotoxy
        xor a
        ld (INV),a
        ld a,(CURROW)
        ld hl,PANEL+P_TOP
        ld b,(hl)
        add a,b
        ld c,a
        ld hl,PANEL+P_CNT
        ld b,(hl)
        cp b
        jr nc,dr_blank
        ld hl,PANEL+P_CUR
        ld b,(hl)
        cp b
        jr nz,dr_normal
        ld a,'>'
        call vputc
        jr dr_entry
dr_normal:
        ld a,' '
        call vputc
dr_entry:
        ld a,c
        call rom_addr
        ld c,0
        ld b,8
dr_name:
        ld a,(hl)
        cp ' '
        jr nz,dr_char
        inc c
        jr dr_next
dr_char:
        call vputc
dr_next:
        inc hl
        djnz dr_name
        ld a,'.'
        call vputc
        ld b,3
dr_ext:
        ld a,(hl)
        call vputc
        inc hl
        djnz dr_ext
        ld a,(SCRWIDTH)
        sub 13
        add a,c
        ld b,a
        ld a,' '
        call vfill
        jr dr_end
dr_blank:
        ld a,(SCRWIDTH)
        ld b,a
        ld a,' '
        call vfill
dr_end:
        xor a
        ld (INV),a
        ret

draw_keybar:
        xor a
        ld (INV),a
        ld d,23
        ld e,0
        call gotoxy
        ld a,(SCRWIDTH)
        ld b,a
        ld a,' '
        call vfill
        ld d,23
        ld e,1
        call gotoxy
        ld hl,keybar
        call vputs
        ret
