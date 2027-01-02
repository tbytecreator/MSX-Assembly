; TBS - ordena as entradas de uma unidade FAT12/FAT16, inclusive subpastas.
        org 0100h

BDOS    equ 0005h
F_PRINT equ 09h
F_DTA   equ 1Ah
F_RDABS equ 2Fh
F_WRABS equ 30h
F_DPARM equ 31h
F_FLUSH equ 5Fh
F_TERM  equ 62h
F_ERROR equ 65h
F_EXPL  equ 66h
F_DOSVER equ 6Fh
F_RDDRV equ 73h
F_WRDRV equ 74h
E_BADFAT equ 0F0h
E_DEPTH  equ 0F1h
E_FORMAT equ 0F2h
E_CYCLE  equ 0F3h
E_DOS1   equ 0F4h
E_USAGE  equ 0F5h
E_RANGE  equ 0F6h

start:
        ld hl,(0006h)
        ld de,8000h
        or a
        sbc hl,de
        jr nc,mem_ok
        ld a,E_RANGE
        jp fail
mem_ok:
        ld hl,VARS
        ld bc,ENDRAM-VARS
clear_vars:
        ld (hl),0
        inc hl
        dec bc
        ld a,b
        or c
        jr nz,clear_vars
        ld sp,7F00h
        call version
        or a
        jp nz,fail
        call arguments
        or a
        jp nz,fail
        call geometry
after_geo:
        or a
        jp nz,fail
        call flush_system
        or a
        jp nz,fail
        ld hl,0
        ld (DIRCL),hl
        call sort_dir
        or a
        jr nz,failed
        call flush_system
        or a
        jr nz,failed
        ld de,s_done
        call print
        xor a
        jr exit
failed: push af
        call flush_caches
        pop af
fail:   ld b,a
        ld a,b
        cp 0F0h
        jr c,system_error
        cp 0F7h
        jr nc,system_error
custom_error:
        ld hl,errors
        ld a,b
        sub 0F0h
        add a,a
        ld e,a
        ld d,0
        add hl,de
        ld e,(hl)
        inc hl
        ld d,(hl)
        jr fail_print
system_error:
        ld de,ERRBUF
        ld c,F_EXPL
        call BDOS
        ld de,ERRBUF
fail_print:
        push bc
        push de
        ld de,s_prefix
        call print
        pop de
        pop bc
        call print
        ld de,s_crlf
        call print
        ld a,b
exit:   ld (RESULT),a
        ld b,a
exit_ready:
        ld a,(DOS1)
        or a
        jp nz,0
        ld c,F_TERM
        jp BDOS

print:  ld a,(de)
        or a
        ret z
        push bc
        push de
        ld e,a
        ld c,02h
        call BDOS
        pop de
        pop bc
        inc de
        jr print

arguments:
        ld a,(0080h)
        ld b,a
        ld hl,0081h
arg_space:
        ld a,b
        or a
        jr z,arg_bad
        ld a,(hl)
        cp ' '
        jr nz,arg_drive
        inc hl
        djnz arg_space
        jr arg_bad
arg_drive:
        cp 'a'
        jr c,arg_upper
        cp 'z'+1
        jr nc,arg_upper
        sub 32
arg_upper:
        cp 'A'
        jr c,arg_bad
        cp 'H'+1
        jr nc,arg_bad
        sub 'A'
        ld (DRIVE),a
        inc hl
        dec b
        jr z,arg_bad
        ld a,(hl)
        cp ':'
        jr nz,arg_bad
        inc hl
        dec b
arg_tail:
        ld a,b
        or a
        ret z
        ld a,(hl)
        cp ' '
        jr nz,arg_bad
        inc hl
        djnz arg_tail
        ret
arg_bad:
        ld a,E_USAGE
        ret

version:
        ld b,5Ah
        ld hl,1234h
        ld de,0ABCDh
        ld ix,0
        ld c,F_DOSVER
        call BDOS
        or a
        jr nz,ver_old
        ld a,b
        cp 2
        jr c,ver_old
        cp 5Ah
        jr z,ver_old
        push ix
        pop hl
        ld a,h
        cp 1
        jr nz,ver_ok
        ld (NEXTOR),a
ver_ok: xor a
        ret
ver_old:
        ld a,1
        ld (DOS1),a
        ld a,E_DOS1
        ret

geometry:
        ld a,(DRIVE)
        inc a
        ld l,a
        ld de,DPARM
        ld c,F_DPARM
        call BDOS
        or a
        ret nz
        ld hl,SECTOR
        call i_zero
        ld de,BOOT
        call sector_read
        or a
        ret nz
        ld hl,(BOOT+11)
        ld de,512
        or a
        sbc hl,de
        jp nz,geo_bad
        ld a,(BOOT+13)
        or a
        jp z,geo_bad
        ld b,a
        dec a
        and b
        jp nz,geo_bad
        ld a,b
        cp 129
        jp nc,geo_bad
        ld (SPC),a
        ld hl,(BOOT+14)
        ld a,h
        or l
        jp z,geo_bad
        ld (RESERVED),hl
        ld a,(BOOT+16)
        or a
        jp z,geo_bad
        cp 9
        jp nc,geo_bad
        ld (FATS),a
        ld hl,(BOOT+17)
        ld a,h
        or l
        jp z,geo_bad
        ld (ROOTENT),hl
        ld hl,(BOOT+22)
        ld a,h
        or l
        jp z,geo_bad
        ld (FATSECS),hl
        ld hl,(BOOT+19)
        ld a,h
        or l
        jr nz,geo_total16
        ld hl,BOOT+32
        ld de,TOTAL
        call i_copy
        jr geo_data
geo_total16:
        ld hl,TOTAL
        call i_zero
        ld hl,(BOOT+19)
        ld (TOTAL),hl
geo_data:
        ld hl,DATASTART
        call i_zero
        ld hl,(RESERVED)
        ld (DATASTART),hl
        ld a,(FATS)
        ld b,a
geo_fats:
        ld hl,DATASTART
        ld de,(FATSECS)
        call i_add16
        djnz geo_fats
        ld hl,(ROOTENT)
        ld de,15
        add hl,de
        ld b,4
geo_root:
        srl h
        rr l
        djnz geo_root
        ld (ROOTSECS),hl
        ex de,hl
        ld hl,DATASTART
        call i_add16
        ld hl,(RESERVED)
        ld (FATSTART),hl
        ld hl,TOTAL
        ld de,DATASTART
        call i_cmp
        jp c,geo_bad
        jp z,geo_bad
        ld hl,TOTAL
        ld de,CLUSTERS
        call i_copy
        ld hl,CLUSTERS
        ld de,DATASTART
        call i_sub
        ld a,(SPC)
        ld b,0
geo_spc:
        inc b
        srl a
        jr nz,geo_spc
        dec b
        jr z,geo_type
        ld hl,CLUSTERS
geo_shift:
        call i_shift
geo_type:
        ld hl,(CLUSTERS+2)
        ld a,h
        or l
        jr nz,geo_fat16
        ld hl,(CLUSTERS)
        ld de,4085
        or a
        sbc hl,de
        jr nc,geo_fat16
        jr geo_12_set
geo_fat16:
        ld a,(NEXTOR)
        or a
        jr z,geo_bad
        ld a,1
        ld (FAT16),a
        ld hl,(CLUSTERS+2)
        ld a,h
        or l
        jr nz,geo_max16
        ld hl,(CLUSTERS)
        ld de,0FFEEh
        or a
        sbc hl,de
        jr c,geo_16_value
geo_max16:
        ld hl,0FFEEh
        jr geo_16_set
geo_16_value:
        ld hl,(CLUSTERS)
geo_16_set:
        inc hl
        ld (MAXCL),hl
        jr geo_rootstart
geo_12_set:
        ld hl,(CLUSTERS)
        ld de,0FEEh
        or a
        sbc hl,de
        jr c,geo_12_value
        ld hl,0FEEh
        jr geo_12_store
geo_12_value:
        ld hl,(CLUSTERS)
geo_12_store:
        inc hl
        ld (MAXCL),hl
geo_rootstart:
        ld hl,ROOTSTART
        call i_zero
        ld hl,(RESERVED)
        ld (ROOTSTART),hl
        ld a,(FATS)
        ld b,a
geo_rootfat:
        ld hl,ROOTSTART
        ld de,(FATSECS)
        call i_add16
        djnz geo_rootfat
geo_ret:
        xor a
        ret
geo_bad:
        ld a,E_FORMAT
        ret

flush_system:
        call flush_caches
        ret nz
        ld a,(DRIVE)
        inc a
        ld b,a
        ld d,0FFh
        ld c,F_FLUSH
        call BDOS
        ret

        include "INDEX.INC"
        include "DISK.INC"
        include "SORT.INC"

s_prefix: db 'TBS: ',0
s_crlf: db 13,10,0
s_done: db 'TBS: ordenacao concluida.',13,10,0
s_badfat: db 'FAT invalida ou cadeia interrompida.',0
s_depth: db 'Limite de profundidade ou diretorio repetido.',0
s_format: db 'Formato nao suportado (FAT12/FAT16).',0
s_cycle: db 'Diretorio repetido ou cadeia circular.',0
s_dos1: db 'Requer MSX-DOS 2 ou Nextor.',0
s_usage: db 'Uso: TBS <unidade:>  (ex.: TBS A:)',13,10,0
s_range: db 'Memoria insuficiente ou limite excedido.',0
errors: dw s_badfat,s_depth,s_format,s_cycle,s_dos1,s_usage,s_range

VARS:
DRIVE: db 0
RESULT: db 0
DOS1: db 0
NEXTOR: db 0
FAT16: db 0
SPC: db 0
FATS: db 0
ROOTENT: dw 0
ROOTSECS: dw 0
FATSECS: dw 0
RESERVED: dw 0
FATSTART: ds 4
ROOTSTART: ds 4
DATASTART: ds 4
TOTAL: ds 4
CLUSTERS: ds 4
MAXCL: dw 0
DPARM: ds 32
ERRBUF: ds 64
DIRCL: dw 0
DEPTH: db 0
FIRST: ds 4
LIVEEND: ds 4
ENDIDX: ds 4
SCAN: ds 4
OUTIDX: ds 4
NEXTIDX: ds 4
JIDX: ds 4
PIDX: ds 4
TEMPIDX: ds 4
LEFT: ds 4
RIGHT: ds 4
GROUP: db 0
PGROUP: db 0
ENTRY: ds 32
TMPENTRY: ds 32
CLRENTRY: ds 32
KEYA: ds 12
KEYB: ds 12
SECTOR: ds 4
WANTSEC: ds 4
RELSEC: ds 4
RELCL: ds 4
FATOFF: ds 4
FATSEC: ds 4
FATVALID: db 0
FATTAG: ds 4
FATBYTE: db 0
CURCACHE: dw 0
LASTCACHE: dw 0
CACHE0: ds 1036
CACHE1: ds 1036
C_VALID equ 0
C_DIRTY equ 1
C_CL equ 2
C_REL equ 4
C_PHYS equ 8
C_DATA equ 12
C_ORIG equ 524
SEEN: ds 8192
BOOT: ds 512
FATBUF: ds 512
CLEARBUF: ds 512
ENDRAM:
