; Ordenacao por insercao de grupos (LFN + entrada curta). Os grupos ocupam
; posicoes contiguas; entradas apagadas e rótulos sao preservados no fim.
sort_dir:
        ld a,(DEPTH)
        cp 64
        jr c,sd_depth
        ld a,E_DEPTH
        ret
sd_depth:
        inc a
        ld (DEPTH),a
        ld hl,(DIRCL)
        ld a,h
        or l
        jr z,sd_start
        call mark_seen
        or a
        jp nz,sd_error
sd_start:
        call find_first
        or a
        jp nz,sd_error
        call compact
        or a
        jp nz,sd_error
        call insertion
        or a
        jp nz,sd_error
        call flush_caches
        or a
        jp nz,sd_error
        ld hl,FIRST
        ld de,SCAN
        call i_copy
sd_scan:
        ld hl,SCAN
        ld de,LIVEEND
        call i_cmp
        jr nc,sd_end
        ld hl,SCAN
        ld de,ENTRY
        call load_entry
        or a
        jr nz,sd_error
        ld a,(ENTRY+11)
        cp 0Fh
        jr z,sd_next
        and 10h
        jr z,sd_next
        ld a,(ENTRY)
        cp '.'
        jr z,sd_next
        ld hl,(ENTRY+26)
        ld a,h
        or l
        jr z,sd_bad
        ld de,(DIRCL)
        push de
        ld hl,(FIRST)
        push hl
        ld hl,(FIRST+2)
        push hl
        ld hl,(LIVEEND)
        push hl
        ld hl,(LIVEEND+2)
        push hl
        ld hl,(SCAN)
        push hl
        ld hl,(SCAN+2)
        push hl
        ld hl,(ENTRY+26)
        ld (DIRCL),hl
        call sort_dir
        pop hl
        ld (SCAN+2),hl
        pop hl
        ld (SCAN),hl
        pop hl
        ld (LIVEEND+2),hl
        pop hl
        ld (LIVEEND),hl
        pop hl
        ld (FIRST+2),hl
        pop hl
        ld (FIRST),hl
        pop hl
        ld (DIRCL),hl
        or a
        jr nz,sd_error
sd_next:
        ld hl,SCAN
        call i_inc
        jr sd_scan
sd_end:
        xor a
sd_error:
        push af
        ld hl,DEPTH
        dec (hl)
        pop af
        ret
sd_bad:
        ld a,E_BADFAT
        jr sd_error

; Marca o inicio de cada diretorio para detectar referencias repetidas.
mark_seen:
        ld a,l
        and 7
        ld b,a
        ld a,1
        jr z,ms_shifted
ms_shift:
        rla
        djnz ms_shift
ms_shifted:
        ld c,a
        ld b,3
ms_div:
        srl h
        rr l
        djnz ms_div
        ld de,SEEN
        add hl,de
        ld a,(hl)
        and c
        jr nz,ms_bad
        ld a,(hl)
        or c
        ld (hl),a
        xor a
        ret
ms_bad:
        ld a,E_CYCLE
        ret

find_first:
        ld hl,FIRST
        call i_zero
        ld hl,(DIRCL)
        ld a,h
        or l
        jr z,ff_root
        ld hl,FIRST
        ld de,ENTRY
        call load_entry
        or a
        ret nz
        ld a,(ENTRY)
        cp '.'
        jr nz,ff_root
        ld a,(ENTRY+1)
        cp ' '
        jr nz,ff_root
        ld hl,FIRST
        call i_inc
        ld hl,FIRST
        ld de,ENTRY
        call load_entry
        or a
        ret nz
        ld a,(ENTRY)
        cp '.'
        jr nz,ff_ok
        ld a,(ENTRY+1)
        cp '.'
        jr nz,ff_ok
        ld hl,FIRST
        call i_inc
        jr ff_ok
ff_root:
        ld hl,FIRST
        ld de,ENTRY
        call load_entry
        cp 1
        jr z,ff_ok
        or a
        ret nz
        ld a,(ENTRY+11)
        cp 08h
        jr nz,ff_ok
        ld hl,FIRST
        call i_inc
ff_ok:
        xor a
        ret

; A=0: entrada especial; A=1: fim; A=2: grupo normal; GROUP=tamanho.
group_at:
        ld de,ENTRY
        call load_entry
        or a
        ret nz
        ld a,(ENTRY)
        or a
        jr z,ga_end
        cp 0E5h
        jr z,ga_special
        ld a,(ENTRY+11)
        cp 0Fh
        jr z,ga_lfn
        and 08h
        jr nz,ga_special
        ld a,1
        ld (GROUP),a
        ld a,2
        ret
ga_lfn:
        ld hl,SCAN
        ld de,TEMPIDX
        call i_copy
        ld b,1
ga_loop:
        ld a,b
        cp 21
        jr nc,ga_special
        ld hl,TEMPIDX
        call i_inc
        push bc
        ld hl,TEMPIDX
        ld de,ENTRY
        call load_entry
        pop bc
        cp 1
        jr z,ga_special
        or a
        ret nz
        ld a,(ENTRY)
        or a
        jr z,ga_special
        cp 0E5h
        jr z,ga_special
        ld a,(ENTRY+11)
        cp 0Fh
        jr nz,ga_short
        inc b
        jr ga_loop
ga_short:
        and 08h
        jr nz,ga_special
        inc b
        ld a,b
        ld (GROUP),a
        ld a,2
        ret
ga_special:
        ld a,1
        ld (GROUP),a
        xor a
        ret
ga_end:
        ld a,1
        ret

compact:
        ld hl,FIRST
        ld de,SCAN
        call i_copy
        ld hl,FIRST
        ld de,OUTIDX
        call i_copy
co_loop:
        ld hl,SCAN
        call group_at
        cp 1
        jr z,co_end
        or a
        jr z,co_special
        cp 2
        jr nz,co_error
        ld hl,SCAN
        ld de,OUTIDX
        call i_cmp
        jr z,co_advance
        ld hl,OUTIDX
        ld de,LEFT
        call i_copy
        ld hl,SCAN
        ld de,RIGHT
        call i_copy
        ld hl,RIGHT
        ld a,(GROUP)
        call i_addbyte
        call rotate
        or a
        ret nz
co_advance:
        ld hl,OUTIDX
        ld a,(GROUP)
        call i_addbyte
        ld hl,SCAN
        ld a,(GROUP)
        call i_addbyte
        jr co_loop
co_special:
        ld hl,SCAN
        call i_inc
        jr co_loop
co_end:
        ld hl,SCAN
        ld de,ENDIDX
        call i_copy
        ld hl,OUTIDX
        ld de,LIVEEND
        call i_copy
        xor a
co_error:
        ret

; Rotaciona [LEFT,SCAN) e [SCAN,RIGHT); reverte os dois e depois o total.
rotate:
        ld hl,LEFT
        ld de,SCAN
        call reverse
        ret nz
        ld hl,SCAN
        ld de,RIGHT
        call reverse
        ret nz
        ld hl,LEFT
        ld de,RIGHT
        jp reverse

; HL=left, DE=right exclusivo. Usa TEMPIDX/PIDX, preserva limites.
reverse:
        push de
        ld de,TEMPIDX
        call i_copy
        pop de
        ex de,hl
        ld de,PIDX
        call i_copy
        ld hl,PIDX
        call i_dec
rv_loop:
        ld hl,TEMPIDX
        ld de,PIDX
        call i_cmp
        jr nc,rv_end
        ld hl,TEMPIDX
        ld de,ENTRY
        call load_entry
        or a
        ret nz
        ld hl,PIDX
        ld de,TMPENTRY
        call load_entry
        or a
        ret nz
        call clear_pair
        or a
        ret nz
        ld hl,TEMPIDX
        ld de,TMPENTRY
        call put_entry
        or a
        ret nz
        ld hl,PIDX
        ld de,ENTRY
        call put_entry
        or a
        ret nz
        ld hl,TEMPIDX
        call i_inc
        ld hl,PIDX
        call i_dec
        jr rv_loop
rv_end:
        xor a
        ret

; Retira os nomes antigos antes de publicar a troca. Evita que um dispositivo
; que sincroniza entradas por nome veja o mesmo nome em dois lugares.
clear_pair:
        ld hl,(TEMPIDX)
        ld de,(PIDX)
        ld a,h
        cp d
        jr nz,cp_cross
        ld a,l
        xor e
        and 0F0h
        jr z,cp_same_sector
        ld a,(TEMPIDX+2)
        ld hl,PIDX+2
        cp (hl)
        jr nz,cp_cross
        ld a,(TEMPIDX+3)
        ld hl,PIDX+3
        cp (hl)
        jr nz,cp_cross
cp_same_sector:
        ld a,(TEMPIDX+2)
        ld hl,PIDX+2
        cp (hl)
        jr nz,cp_cross
        ld a,(TEMPIDX+3)
        ld hl,PIDX+3
        cp (hl)
        jr nz,cp_cross
        xor a
        ret
cp_cross:
        ld hl,ENTRY
        ld de,TMPENTRY
        ld b,11
cp_names:
        ld a,(de)
        cp (hl)
        jr nz,cp_changed
        inc hl
        inc de
        djnz cp_names
        xor a
        ret
cp_changed:
        ld hl,TEMPIDX
        ld de,ENTRY
        call clear_slot
        or a
        ret nz
        ld hl,PIDX
        ld de,TMPENTRY
        call clear_slot
        or a
        ret nz
        jp flush_caches

; HL=indice, DE=entrada original; deixa o primeiro byte E5 no disco.
clear_slot:
        push hl
        push de
        ld a,(de)
        or a
        jr z,cs_done
        cp 0E5h
        jr z,cs_done
        ld hl,11
        add hl,de
        ld a,(hl)
        cp 0Fh
        jr z,cs_done
        and 08h
        jr nz,cs_done
        pop de
        pop hl
        push hl
        push de
        ld hl,CLRENTRY
        ex de,hl
        ld bc,32
        ldir
        ld a,0E5h
        ld (CLRENTRY),a
        pop de
        pop hl
        ld de,CLRENTRY
        jp put_entry
cs_done:
        pop de
        pop hl
        xor a
        ret

insertion:
        ld hl,FIRST
        ld de,SCAN
        call i_copy
in_loop:
        ld hl,SCAN
        ld de,LIVEEND
        call i_cmp
        jp nc,in_end
        ld hl,SCAN
        call group_at
        or a
        jp z,in_bad
        cp 1
        jp z,in_end
        ld hl,SCAN
        ld de,NEXTIDX
        call i_copy
        ld hl,NEXTIDX
        ld a,(GROUP)
        call i_addbyte
        ld hl,SCAN
        ld de,JIDX
        call i_copy
in_prev:
        ld hl,JIDX
        ld de,FIRST
        call i_cmp
        jp z,in_advance
        jp c,in_advance
        ld hl,JIDX
        ld de,PIDX
        call i_copy
        ld hl,PIDX
        call i_dec
        ld hl,PIDX
        ld de,ENTRY
        call load_entry
        or a
        ret nz
        ld a,(ENTRY+11)
        cp 0Fh
        jp z,in_bad
        ld de,KEYA
        call make_key
        ld a,1
        ld (PGROUP),a
in_prev_lfn:
        ld hl,PIDX
        ld de,FIRST
        call i_cmp
        jr z,in_compare
        jr c,in_compare
        ld hl,PIDX
        call i_dec
        ld hl,PIDX
        ld de,ENTRY
        call load_entry
        or a
        ret nz
        ld a,(ENTRY+11)
        cp 0Fh
        jr nz,in_prev_notlfn
        ld hl,PGROUP
        inc (hl)
        ld a,(hl)
        cp 22
        jp nc,in_bad
        jr in_prev_lfn
in_prev_notlfn:
        ld hl,PIDX
        call i_inc
in_compare:
        ld hl,JIDX
        ld de,TEMPIDX
        call i_copy
        ld hl,TEMPIDX
        ld a,(GROUP)
        dec a
        call i_addbyte
        ld hl,TEMPIDX
        ld de,ENTRY
        call load_entry
        or a
        ret nz
        ld de,KEYB
        call make_key
        call compare
        jr c,in_advance
        jr z,in_advance
        ld hl,PIDX
        ld de,LEFT
        call i_copy
        ld hl,PIDX
        ld de,TEMPIDX
        call i_copy
        ld hl,TEMPIDX
        ld a,(PGROUP)
        call i_addbyte
        ld hl,TEMPIDX
        ld de,SCAN
        call i_copy
        ld hl,SCAN
        ld de,RIGHT
        call i_copy
        ld hl,RIGHT
        ld a,(GROUP)
        call i_addbyte
        call rotate
        or a
        ret nz
        ld hl,LEFT
        ld de,JIDX
        call i_copy
        jp in_prev
in_advance:
        ld hl,NEXTIDX
        ld de,SCAN
        call i_copy
        jp in_loop
in_end:
        xor a
        ret
in_bad:
        ld a,E_BADFAT
        ret

; DE=chave: grupo (diretorio=0, arquivo=10h) e nome 8+3 de ENTRY.
make_key:
        ld a,(ENTRY+11)
        and 10h
        xor 10h
        ld (de),a
        inc de
        ld hl,ENTRY
        ld bc,11
        ldir
        ret

; Retorna C se KEYA < KEYB; Z se iguais.
compare:
        ld hl,KEYA
        ld de,KEYB
        ld b,12
cmp_loop:
        ld a,(de)
        call fold
        ld c,a
        ld a,(hl)
        call fold
        cp c
        jr nz,cmp_ret
        inc hl
        inc de
        djnz cmp_loop
        xor a
        ret
cmp_ret:
        ret
fold:
        cp 'a'
        ret c
        cp 'z'+1
        ret nc
        sub 32
        ret
