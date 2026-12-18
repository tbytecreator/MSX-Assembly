; TBC Spider Flasher
; Lista ROMs do disco atual e inicia WRTSST.COM

        org 0100h

        include "DEFS.INC"

start:
        ld hl,(0006h)
        ld de,RAM_END
        or a
        sbc hl,de
        jr nc,mem_ok
        ld de,s_nomem
        ld c,F_PRSTR
        call BDOSV
        jp 0

mem_ok:
        ld hl,ENTRIES
        ld de,ENTRIES+1
        ld bc,ENTRIES_SIZE-1
        ld (hl),0
        ldir

        ld a,(EXPTBL)
        ld hl,MSXVER
        call RDSLT
        ei
        or a
        ld a,40
        jr z,width40
        ld a,80
width40:
        ld (SCRWIDTH),a
        ld (PANWIDTH),a
        ld (LINL40),a

        ld c,F_CURDRV
        call BDOSV
        inc a
        ld (PANEL+P_DRV),a

        ld a,(CNSDFG)
        ld (CNSDSAVE),a
        ld a,15
        ld (FORCLR),a
        ld a,4
        ld (BAKCLR),a
        ld (BDRCLR),a
        ld ix,INITXT
        call bios

        ld a,(RG4SAV)
        and 7
        ld h,a
        ld l,0
        add hl,hl
        add hl,hl
        add hl,hl
        ld (FONTBASE),hl
        xor a
        ld (CNSDFG),a
        call cls

        ld hl,FNKSTR
        ld de,FNKSAVE
        ld bc,160
        ldir
        ld hl,FNKSTR
        ld (hl),'1'
        inc hl
        ld (hl),0
        ld hl,FNKSTR+9*16
        ld (hl),'0'
        inc hl
        ld (hl),0

        call read_roms
        call draw_all

main_loop:
        call wait_key
        cp K_UP
        jr z,key_up
        cp K_DOWN
        jr z,key_down
        cp K_HOME
        jr z,key_home
        cp K_CLS
        jr z,key_end
        cp K_ENTER
        jp z,flash_selected
        cp K_F1
        jp z,flash_selected
        cp K_EXIT
        jp z,quit
        cp K_ESC
        jp z,quit
        jr main_loop

key_up:
        ld a,(PANEL+P_CUR)
        or a
        jr z,main_loop
        dec a
        ld (PANEL+P_CUR),a
        call scroll_fix
        call draw_rows
        jr main_loop

key_down:
        ld a,(PANEL+P_CUR)
        inc a
        ld hl,PANEL+P_CNT
        ld b,(hl)
        cp b
        jr nc,main_loop
        ld (PANEL+P_CUR),a
        call scroll_fix
        call draw_rows
        jr main_loop

key_home:
        xor a
        ld (PANEL+P_CUR),a
        ld (PANEL+P_TOP),a
        call draw_rows
        jr main_loop

key_end:
        ld a,(PANEL+P_CNT)
        or a
        jr z,main_loop
        dec a
        ld (PANEL+P_CUR),a
        call scroll_fix
        call draw_rows
        jr main_loop

flash_selected:
        ld a,(PANEL+P_CNT)
        or a
        jr z,main_loop
        ld a,(PANEL+P_CUR)
        call rom_addr
        ld de,SELNAME
        ld bc,11
        ldir
        call build_batch
        call create_batch
        or a
        jr z,fb_go
        ld hl,s_batcherr
        call show_message
        jp main_loop

fb_go:

        ld hl,SELNAME
        ld de,EXECNAME
        ld bc,11
        ldir
        ld hl,EXECCMD
        ld (hl),0
        ld hl,0081h
        ld (hl),' '
        inc hl
        ld de,SELNAME
fb_name:
        ld a,(de)
        cp ' '
        jr z,fb_dot
        ld (hl),a
        inc hl
        inc de
        jr fb_name
fb_dot:
        ld a,(SELNAME+8)
        cp ' '
        jr z,fb_tail
        ld (hl),'.'
        inc hl
        ld de,SELNAME+8
fb_ext:
        ld a,(de)
        cp ' '
        jr z,fb_tail
        ld (hl),a
        inc hl
        inc de
        jr fb_ext
fb_tail:
        ld (hl),0Dh
        ld a,l
        sub 081h
        ld (0080h),a

        ld c,F_VERSION
        ld e,0
        call BDOSV
        or a
        jr nz,dos2_exec
        ld a,b
        cp 2
        jr nc,dos2_exec

        call exec_dos1_wrtsst
        ld hl,s_execerr
        call show_message
        jp main_loop

dos2_exec:
        ld hl,exec_name
        ld (EXEC_PB),hl
        ld hl,0080h
        ld (EXEC_PB+2),hl
        xor a
        ld hl,0
        ld (EXEC_PB+4),hl
        ld (EXEC_PB+6),hl
        ld (EXEC_PB+8),hl
        ld de,EXEC_PB
        ld c,F_EXEC
        call BDOSV
        or a
        jr z,dos2_ok
        ld hl,s_execerr
        call show_message
        jp main_loop
dos2_ok:
        call read_roms
        call draw_all
        jp main_loop

build_batch:
        ld hl,BATBUF
        ld de,BATBUF+1
        ld bc,127
        ld (hl),0
        ldir
        ld hl,BATBUF
        ld de,s_wrtsst
        ld bc,7
        ldir
        ld hl,BATBUF+7
        ld de,SELNAME
        ld b,8
bb_name:
        ld a,(de)
        cp ' '
        jr z,bb_dot
        ld (hl),a
        inc hl
        inc de
        djnz bb_name
        jr bb_dot
bb_dot:
        ld (hl),'.'
        inc hl
        ld de,SELNAME+8
        ld b,3
bb_ext:
        ld a,(de)
        cp ' '
        jr z,bb_lf
        ld (hl),a
        inc hl
        inc de
        djnz bb_ext
bb_lf:
        ld (hl),0Dh
        inc hl
        ld (hl),0Ah
        inc hl
        ld de,s_relaunch
        ld bc,12
        ldir
        ld (hl),0Dh
        inc hl
        ld (hl),0Ah
        inc hl
        ld (hl),1Ah
        ret

create_batch:
        ld hl,FCB1
        ld de,FCB1+1
        ld bc,FCB_LEN-1
        ld (hl),0
        ldir
        ld a,(PANEL+P_DRV)
        ld (FCB1),a
        ld hl,FCB1+1
        ld de,flash_name
        ld bc,11
        ldir
        ld de,FCB1
        ld c,F_DELETE
        call BDOSV
        ld de,FCB1
        ld c,F_MAKE
        call BDOSV
        inc a
        jr z,cb_fail
        ld de,BATBUF
        ld c,F_SETDMA
        call BDOSV
        ld de,FCB1
        ld c,F_WRITE
        call BDOSV
        or a
        jr nz,cb_fail_close
        ld de,FCB1
        ld c,F_CLOSE
        call BDOSV
        or a
        ret

cb_fail_close:
        ld de,FCB1
        ld c,F_CLOSE
        call BDOSV
cb_fail:
        ld a,1
        or a
        ret

exec_dos1_wrtsst:
        ld hl,FCB1
        ld de,FCB1+1
        ld bc,FCB_LEN-1
        ld (hl),0
        ldir
        ld a,(PANEL+P_DRV)
        ld (FCB1),a
        ld hl,FCB1+1
        ld de,exec_fcb
        ld bc,11
        ldir
        ld de,FCB1
        ld c,F_OPEN
        call BDOSV
        inc a
        ret z

        ld hl,0100h
dos1_load_loop:
        ld d,h
        ld e,l
        ld c,F_SETDMA
        call BDOSV
        ld de,FCB1
        ld c,F_READ
        call BDOSV
        or a
        jr z,dos1_read_ok
        cp 1
        jr z,dos1_exec
        jr dos1_fail_close
dos1_read_ok:
        ld de,128
        add hl,de
        jr dos1_load_loop

dos1_exec:
        ld de,FCB1
        ld c,F_CLOSE
        call BDOSV
        jp 0100h

dos1_fail_close:
        ld de,FCB1
        ld c,F_CLOSE
        call BDOSV
        ld a,1
        or a
        ret

show_dos1_diag:
        call cls
        xor a
        ld (INV),a
        ld d,6
        ld e,2
        call gotoxy
        ld hl,s_handoff
        call vputs

        ld d,8
        ld e,2
        call gotoxy
        ld hl,s_diag1
        call vputs

        ld d,9
        ld e,4
        call gotoxy
        ld hl,BATBUF
        call print_batch_line

        ld d,11
        ld e,2
        call gotoxy
        ld hl,s_diag2
        call vputs

        ld d,12
        ld e,4
        call gotoxy
        call print_batch_next_line

        ld d,14
        ld e,2
        call gotoxy
        ld hl,s_press
        call vputs
        call wait_key
        ret

print_batch_line:
pb_line_loop:
        ld a,(hl)
        cp 0Dh
        ret z
        cp 1Ah
        ret z
        or a
        ret z
        call vputc
        inc hl
        jr pb_line_loop

print_batch_next_line:
pb_seek_lf:
        ld a,(hl)
        cp 0Ah
        jr z,pb_next_start
        cp 1Ah
        ret z
        or a
        ret z
        inc hl
        jr pb_seek_lf
pb_next_start:
        inc hl
        jp print_batch_line

show_message:
        ld d,10
        ld e,2
        call gotoxy
        xor a
        ld (INV),a
        call vputs
        ld d,12
        ld e,2
        call gotoxy
        ld hl,s_press
        call vputs
        call wait_key
        call cls
        call draw_all
        ret

quit:
        ld hl,FNKSAVE
        ld de,FNKSTR
        ld bc,160
        ldir
        ld a,(CNSDSAVE)
        ld (CNSDFG),a
        ld ix,DSPFNK
        call bios
        ld e,0Ch
        ld c,02h
        call BDOSV
        ld c,F_TERM
        call BDOSV
        jp 0

        include "DIR.INC"
        include "VIDEO.INC"
        include "UI.INC"
        include "DATA.INC"

ENTRIES_SIZE    equ MAXENT*ENT_SZ

        end start
