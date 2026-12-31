sector_read:
        ld a,0
        jr sector_io
sector_write:
        ld a,1
sector_io:
        push af
        push de
        ld c,F_DTA
        call BDOS
        pop de
        pop af
        push af
        ld a,(NEXTOR)
        or a
        jr z,sec_dos
        ld a,(DRIVE)
        ld b,1
        ld hl,(SECTOR+2)
        ld de,(SECTOR)
        pop af
        ld c,F_RDDRV
        or a
        jr z,sec_next_drive
        ld c,F_WRDRV
sec_next_drive:
        ld a,(DRIVE)
        jr sec_call
sec_dos:
        ld hl,(SECTOR+2)
        ld a,h
        or l
        jr nz,sec_range
        ld a,(DRIVE)
        ld l,a
        ld h,1
        ld de,(SECTOR)
        pop af
        ld c,F_RDABS
        or a
        jr z,sec_call
        ld c,F_WRABS
sec_call:
        call BDOS
        ret
sec_range:
        pop af
        ld a,E_RANGE
        ret

; HL = cache; grava se dirty.
cache_flush:
        push hl
        inc hl
        ld a,(hl)
        or a
        jr z,cf_done
        pop hl
        push hl
        call prepare_clear
        pop hl
        push hl
        ld a,(CLEARCOUNT)
        or a
        jr z,cf_final
        push hl
        ld de,C_PHYS
        add hl,de
        ld de,SECTOR
        call i_copy
        pop hl
        push hl
        ld de,CLEARBUF
        call sector_write
        pop hl
        pop hl
        ret nz
        push hl
cf_final:
        pop hl
        push hl
        ld de,C_PHYS
        add hl,de
        ld de,SECTOR
        call i_copy
        pop hl
        push hl
        ld de,C_DATA
        add hl,de
        ex de,hl
        call sector_write
        pop hl
        ret nz
        push hl
        ld de,C_DATA
        add hl,de
        push hl
        pop de
        pop hl
        push hl
        push de
        ld de,C_ORIG
        add hl,de
        ex de,hl
        pop hl
        ld bc,512
        ldir
        pop hl
        inc hl
        ld (hl),0
        ret
cf_done:
        pop hl
        xor a
        ret

; Constroi o setor de retirada dos nomes antigos, sem tocar entradas iguais.
prepare_clear:
        push hl
        xor a
        ld (CLEARCOUNT),a
        ld de,C_ORIG
        add hl,de
        ld de,CLEARBUF
        ld bc,512
        ldir
        pop hl
        push hl
        ld de,C_ORIG
        add hl,de
        ex de,hl
        pop hl
        push hl
        ld bc,C_DATA
        add hl,bc
        ld b,16
        ld c,0
pc_loop:
        push hl
        push de
        push bc
        ld a,(de)
        or a
        jr z,pc_next
        cp 0E5h
        jr z,pc_next
        push hl
        ld hl,11
        add hl,de
        ld a,(hl)
        pop hl
        cp 0Fh
        jr z,pc_next
        and 08h
        jr nz,pc_next
        push hl
        push de
        ld b,11
pc_cmp:
        ld a,(de)
        cp (hl)
        jr nz,pc_change
        inc hl
        inc de
        djnz pc_cmp
        pop de
        pop hl
        jr pc_next
pc_change:
        pop de
        pop hl
        pop bc
        push bc
        ld l,c
        ld h,0
        add hl,hl
        add hl,hl
        add hl,hl
        add hl,hl
        add hl,hl
        ld de,CLEARBUF
        add hl,de
        ld (hl),0E5h
        ld a,1
        ld (CLEARCOUNT),a
pc_next:
        pop bc
        pop de
        pop hl
        inc c
        ld a,l
        add a,32
        ld l,a
        jr nc,pc_hl
        inc h
pc_hl:
        ld a,e
        add a,32
        ld e,a
        jr nc,pc_de
        inc d
pc_de:
        djnz pc_loop
        pop hl
        ret

flush_caches:
        ld hl,CACHE0
        call cache_flush
        ret nz
        ld hl,CACHE1
        jp cache_flush

fat_byte:
        ld hl,FATOFF
        ld de,FATSEC
        call i_copy
        ld hl,FATSEC
        ld b,1
        call i_shift
        ; fat sector = FATOFF / 512 = (FATOFF >> 8) >> 1
        ld hl,FATSEC+1
        ld de,FATSEC
        ld bc,3
        ldir
        xor a
        ld (FATSEC+3),a
        ld hl,(FATSEC+2)
        ld a,h
        or l
        jr nz,fb_bad
        ld hl,(FATSECS)
        ld de,(FATSEC)
        or a
        sbc hl,de
        jr c,fb_bad
        jr z,fb_bad
        ld hl,FATSEC
        ld de,FATTAG
        call i_cmp
        jr nz,fb_load
        ld a,(FATVALID)
        or a
        jr nz,fb_data
fb_load:
        ld hl,FATSEC
        ld de,SECTOR
        call i_copy
        ld hl,SECTOR
        ld de,FATSTART
        call i_add
        ld de,FATBUF
        call sector_read
        or a
        ret nz
        ld hl,FATSEC
        ld de,FATTAG
        call i_copy
        ld a,1
        ld (FATVALID),a
fb_data:
        ld a,(FATOFF+1)
        and 1
        ld h,a
        ld a,(FATOFF)
        ld l,a
        ld de,FATBUF
        add hl,de
        ld a,(hl)
        ld (FATBYTE),a
        xor a
        ret
fb_bad:
        ld a,E_BADFAT
        ret

; HL cluster; retorna HL=proximo, A=0; A=1 fim; A=E_BADFAT erro.
fat_next:
        ld (FATCL),hl
        ld a,h
        or l
        jp z,fn_bad
        ld de,2
        or a
        sbc hl,de
        jp c,fn_bad
        add hl,de
        ld de,(MAXCL)
        or a
        sbc hl,de
        jr z,fn_valid
        jp nc,fn_bad
        add hl,de
fn_valid:
        ld hl,(FATCL)
        ld (FATOFF),hl
        xor a
        ld (FATOFF+2),a
        ld (FATOFF+3),a
        ld a,(FAT16)
        or a
        jr nz,fn_16
        ld hl,FATOFF
        ld hl,(FATCL)
        srl h
        rr l
        ex de,hl
        ld hl,FATOFF
        call i_add16
        jr fn_read
fn_16:
        ld hl,FATOFF
        call i_shiftleft
fn_read:
        call fat_byte
        or a
        ret nz
        ld a,(FATBYTE)
        ld (FATLOW),a
        ld l,a
        ld h,0
        ld a,(FAT16)
        or a
        jr z,fn_12second
        ld hl,FATOFF
        call i_inc
        call fat_byte
        or a
        ret nz
        ld a,(FATBYTE)
        ld h,a
        ld a,(FATLOW)
        ld l,a
        ld a,h
        cp 0FFh
        jr nz,fn_16val
        ld a,l
        cp 0F8h
        jr nc,fn_end
        jr fn_16val
fn_12second:
        ld hl,FATOFF
        call i_inc
        call fat_byte
        or a
        ret nz
        ld a,(FATCL)
        and 1
        jr nz,fn_odd
        ld a,(FATLOW)
        ld l,a
        ld a,(FATBYTE)
        and 0Fh
        ld h,a
        jr fn_12val
fn_odd:
        ld a,(FATBYTE)
        ld h,a
        ld a,(FATLOW)
        and 0F0h
        rrca
        rrca
        rrca
        rrca
        ld l,a
        ld a,h
        rla
        rla
        rla
        rla
        and 0F0h
        or l
        ld l,a
        ld a,h
        srl a
        srl a
        srl a
        srl a
        ld h,a
fn_12val:
        ld a,h
        cp 0Fh
        jr nz,fn_val
        ld a,l
        cp 0F8h
        jr nc,fn_end
        cp 0F0h
        jr nc,fn_bad
        jr fn_val
fn_16val:
        ld a,h
        cp 0FFh
        jr nz,fn_val
        ld a,l
        cp 0F0h
        jr nc,fn_bad
fn_val:
        ld a,h
        or l
        jr z,fn_bad
        ld de,2
        or a
        sbc hl,de
        jr c,fn_bad
        add hl,de
        ld de,(MAXCL)
        or a
        sbc hl,de
        jr c,fn_ok
        jr nz,fn_bad
fn_ok:
        add hl,de
        xor a
        ret
fn_end:
        ld a,1
        ret
fn_bad:
        ld a,E_BADFAT
        ret

; HL = indice de entrada; retorna A=0 e HL=ponteiro, ou A=1 fim.
dir_get:
        ld de,DGIDX
        call i_copy
        ld hl,(DIRCL)
        ld a,h
        or l
        jr nz,dg_start
        ld hl,(DGIDX+2)
        ld a,h
        or l
        jp nz,dg_end
        ld de,(ROOTENT)
        ld hl,(DGIDX)
        or a
        sbc hl,de
        jp nc,dg_end
dg_start:
        ld hl,DGIDX
        ld de,RELSEC
        call i_copy
        ld hl,RELSEC
        ld b,4
        call i_shift
        ld hl,(DIRCL)
        ld a,h
        or l
        jr nz,dg_sub
        ld hl,(ROOTENT)
        ld a,h
        or l
        jp z,dg_end
        ld de,(ROOTENT)
        ld hl,(RELSEC)
        ld a,(RELSEC+2)
        or a
        jp nz,dg_end
        ld a,(RELSEC+3)
        or a
        jp nz,dg_end
        ld hl,(RELSEC)
        ld de,(ROOTSECS)
        or a
        sbc hl,de
        jp nc,dg_end
        ld hl,ROOTSTART
        ld de,SECTOR
        call i_copy
        ld hl,SECTOR
        ld de,RELSEC
        call i_add
        jp dg_cache
dg_sub:
        ld hl,RELSEC
        ld de,RELCL
        call i_copy
        ld a,(SPC)
        ld b,0
dg_div:
        inc b
        srl a
        jr nz,dg_div
        dec b
        jr z,dg_cluster
        ld hl,RELCL
        call i_shift
dg_cluster:
        ld a,(SPC)
        dec a
        ld e,a
        ld a,(RELSEC)
        and e
        ld e,a
        ld d,0
        ld (CLUSTOFF),de
        ld hl,(RELCL+2)
        ld a,h
        or l
        jp nz,dg_bad
        ld hl,(RELCL)
        ld de,(MAXCL)
        or a
        sbc hl,de
        jp nc,dg_bad
        ld hl,(DIRCL)
        ld (FATCL),hl
        ld de,(RELCL)
dg_chain:
        ld a,d
        or e
        jr z,dg_clusterok
        ld hl,(FATCL)
        push de
        call fat_next
        pop de
        or a
        ret nz
        ld (FATCL),hl
        dec de
        jr dg_chain
dg_clusterok:
        ld hl,(FATCL)
        ld de,2
        or a
        sbc hl,de
        jp c,dg_bad
        ld hl,(FATCL)
        ld de,(MAXCL)
        or a
        sbc hl,de
        jp nc,dg_cluster_max
        jr dg_cluster_valid
dg_cluster_max:
        jp nz,dg_bad
dg_cluster_valid:
        ld hl,(FATCL)
        ld de,2
        or a
        sbc hl,de
        ld (SECTOR),hl
        xor a
        ld (SECTOR+2),a
        ld (SECTOR+3),a
        ld a,(SPC)
        ld b,0
dg_mul:
        inc b
        srl a
        jr nz,dg_mul
        dec b
        jr z,dg_data
        ld hl,SECTOR
dg_mul_loop:
        call i_shiftleft
        djnz dg_mul_loop
dg_data:
        ld hl,SECTOR
        ld de,(CLUSTOFF)
        call i_add16
        ld hl,SECTOR
        ld de,DATASTART
        call i_add
dg_cache:
        ld hl,CACHE0
        call cache_match
        jp z,dg_hit
        ld hl,CACHE1
        call cache_match
        jp z,dg_hit
        ld hl,(LASTCACHE)
        ld de,CACHE0
        or a
        sbc hl,de
        ld hl,CACHE1
        jr z,dg_load
        ld hl,CACHE0
dg_load:
        push hl
        ld hl,SECTOR
        ld de,WANTSEC
        call i_copy
        pop hl
        push hl
        call cache_flush
        jr z,dg_saved
        pop hl
        ret
dg_saved:
        ld hl,WANTSEC
        ld de,SECTOR
        call i_copy
        pop hl
        ld (CURCACHE),hl
        ld (hl),0
        push hl
        ld de,C_CL
        add hl,de
        ld de,(DIRCL)
        ld (hl),e
        inc hl
        ld (hl),d
        inc hl
        ex de,hl
        ld hl,RELSEC
        call i_copy
        ld hl,SECTOR
        ld de,(CURCACHE)
        ex de,hl
        ld bc,C_PHYS
        add hl,bc
        ex de,hl
        call i_copy
        ld de,(CURCACHE)
        ld hl,C_DATA
        add hl,de
        ex de,hl
        call sector_read
        or a
        jr nz,dg_err
        pop hl
        push hl
        ld de,C_DATA
        add hl,de
        push hl
        pop de
        pop hl
        push hl
        push de
        ld de,C_ORIG
        add hl,de
        ex de,hl
        pop hl
        ld bc,512
        ldir
        pop hl
        ld (hl),1
        ld (LASTCACHE),hl
        jr dg_ptr
dg_hit:
        ld (LASTCACHE),hl
        ld (CURCACHE),hl
dg_ptr:
        ld a,(DGIDX)
        and 15
        ld l,a
        ld h,0
        add hl,hl
        add hl,hl
        add hl,hl
        add hl,hl
        add hl,hl
        ex de,hl
        ld hl,(CURCACHE)
        ld bc,C_DATA
        add hl,bc
        add hl,de
        xor a
        ret
dg_err:
        pop hl
        ld (hl),0
        ret
dg_end:
        ld a,1
        ret
dg_bad:
        ld a,E_BADFAT
        ret

cache_match:
        push hl
        ld a,(hl)
        or a
        jr z,cm_no
        inc hl
        inc hl
        ld de,(DIRCL)
        ld a,(hl)
        cp e
        jr nz,cm_no
        inc hl
        ld a,(hl)
        cp d
        jr nz,cm_no
        inc hl
        ld de,RELSEC
        call i_cmp
        jr nz,cm_no
        pop hl
        xor a
        ret
cm_no:
        pop hl
        ld a,1
        or a
        ret

; HL=indice, DE=destino (32 bytes).
load_entry:
        push de
        ld de,DGIDX
        call i_copy
        ld hl,DGIDX
        call dir_get
        pop de
        ret nz
        ld bc,32
        ldir
        ret

; HL=indice, DE=origem (32 bytes).
put_entry:
        push de
        ld de,DGIDX
        call i_copy
        ld hl,DGIDX
        call dir_get
        pop de
        ret nz
        push hl
        ex de,hl
        pop de
        ld bc,32
        ldir
        ld hl,(CURCACHE)
        inc hl
        ld (hl),1
        xor a
        ret

DGIDX: ds 4
CLUSTOFF: dw 0
FATCL: dw 0
FATLOW: db 0
CLEARCOUNT: db 0
