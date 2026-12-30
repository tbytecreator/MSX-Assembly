; ===========================================================================
; TBC - Tbyte Commander para MSX 1 e posteriores (MSX-DOS 1, 2 e Nextor)
; Clone de gerenciador de arquivos em dois paineis (estilo Norton Commander)
;
; Compilar:  pasmo -I SRC SRC/TBC.ASM .dist/TBC.COM
; Executar:  no MSX-DOS 1, digite TBC
; ===========================================================================

        org 0100h

        include "DEFS.INC"

start:
        ld hl,(0006h)                   ; topo da TPA
        ld de,RAM_END
        or a
        sbc hl,de
        jr nc,mem_ok
        ld de,s_nomem
        ld c,F_PRSTR
        call BDOSV
        jp 0
mem_ok:
        ; zera a area de variaveis e tabelas
        ld hl,PAN0
        ld de,PAN0+1
        ld bc,ENT0-PAN0-1
        ld (hl),0
        ldir
        call drive_config
        call detect_os
        call mem_init

        ; Detecta a versao na ROM principal, que nao esta mapeada no DOS.
        ld a,(EXPTBL)
        ld hl,MSXVER
        call RDSLT
        ei
        or a
        ld a,40
        jr z,video_width
        ld a,80
video_width:
        ld (SCRWIDTH),a
        ld (LINL40),a
        srl a
        ld (PANWIDTH),a
        ld hl,920
        cp 20
        jr z,video_pagesize
        ld hl,1840
video_pagesize:
        ld (VWPAGESZ),hl

        ; modo texto, branco sobre azul escuro
        ld a,(CNSDFG)
        ld (CNSDSAVE),a
        ld hl,FORCLR
        ld de,COLSAVE
        ld bc,3
        ldir
        ld a,15
        ld (FORCLR),a
        ld a,4
        ld (BAKCLR),a
        ld (BDRCLR),a
        ld ix,INITXT
        call bios
        ; Em 80 colunas a BIOS seleciona outra tabela de padroes no VDP.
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
        call load_font
        call cls

        ; F1-F7 passam a gerar '1'..'7'
        ld hl,FNKSTR
        ld de,FNKSAVE
        ld bc,160
        ldir
        ld hl,FNKSTR+9*16       ; Shift+F5 = Quit
        ld (hl),K_QUIT
        inc hl
        ld (hl),0
        xor a                   ; F8 sem funcao: o texto original daria ENTER
        ld (FNKSTR+7*16),a
        ld b,7
        ld a,(OSTYPE)
        cp OS_DOS2
        jr c,fk_start
        ld b,8                  ; F8 = MkDir
fk_start:
        ld hl,FNKSTR
        ld a,'1'
fk_l:   ld (hl),a
        inc hl
        ld (hl),0
        ld de,15
        add hl,de
        inc a
        djnz fk_l

        ; paineis
        ld c,F_CURDRV
        call bdos
        inc a
        ld (PAN0+P_DRV),a
        ld (PAN1+P_DRV),a
        ld a,(PANWIDTH)
        ld (PAN1+P_X),a
        ld hl,ENT0
        ld (PAN0+P_ENT),hl
        ld hl,ENT1
        ld (PAN1+P_ENT),hl
        ld hl,PATH0
        ld (PAN0+P_PATH),hl
        ld hl,PATH1
        ld (PAN1+P_PATH),hl
        ld ix,PAN0
        call panel_getcd
        ld ix,PAN1
        call panel_getcd
        ld hl,PAN0
        ld (ACTIVE),hl

        ld ix,PAN0
        call read_dir
        ld ix,PAN1
        call read_dir
        call draw_all

; --- Laco principal --------------------------------------------------------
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
        cp K_TAB
        jr z,key_tab
        cp K_LEFT
        jr z,key_tab
        cp K_RIGHT
        jr z,key_tab
        cp '1'
        jp z,key_f1
        cp '2'
        jp z,key_f3
        cp '3'
        jp z,key_f5
        cp '4'
        jp z,key_move
        cp '5'
        jp z,key_f4
        cp '6'
        jp z,key_del
        cp '7'
        jp z,key_f6_sort
        cp K_MKDIR
        jp z,key_f7
        cp K_SPACE
        jp z,key_space
        cp K_ENTER
        jp z,key_enter
        cp K_QUIT
        jp z,quit
        jp main_loop

key_up:
        ld ix,(ACTIVE)
        ld a,(ix+P_CUR)
        or a
        jr z,main_loop
        dec a
        jr set_cur
key_down:
        ld ix,(ACTIVE)
        ld a,(ix+P_CUR)
        inc a
        cp (ix+P_CNT)
        jr nc,main_loop
        jr set_cur
key_home:
        ld ix,(ACTIVE)
        xor a
        jr set_cur
key_end:
        ld ix,(ACTIVE)
        ld a,(ix+P_CNT)
        or a
        jp z,main_loop
        dec a
set_cur:
        ld (ix+P_CUR),a
        call scroll_fix
        call draw_rows
        jp main_loop

key_tab:
        ld hl,(ACTIVE)
        ld de,PAN0
        or a
        sbc hl,de
        ld hl,PAN1
        jr z,kt1
        ld hl,PAN0
kt1:    ld (ACTIVE),hl
        call draw_all
        jp main_loop

key_f1: call op_drive
        jp main_loop
key_f3: call op_view
        jp main_loop
key_f5: call op_copy
        jp main_loop
key_move:
        call op_move
        jp main_loop
key_f4:
        call op_rename
        jp main_loop
key_f6_sort:
        call op_sort
        jp main_loop
key_f7: call op_mkdir
        jp main_loop
key_space:
        call op_select
        jp main_loop
key_enter:
        call op_execute
        jp main_loop
key_del:
        call op_delete
        jp main_loop

; --- Saida: restaura a linha de teclas de funcao e limpa a tela --------------
quit:
        call leave_dirs
        call restore_keys
        ld e,0Ch                        ; CLS
        ld c,02h
        call BDOSV
        jp 0

restore_keys:
        ld hl,FNKSAVE
        ld de,FNKSTR
        ld bc,160
        ldir
        ld a,(CNSDSAVE)
        ld (CNSDFG),a
        or a
        jr z,q1
        ld ix,DSPFNK
        call bios
q1:     ret

restore_console:
        ld hl,COLSAVE
        ld de,FORCLR
        ld bc,3
        ldir
        ld ix,INITXT
        call bios
        jp restore_keys

        include "VIDEO.INC"
        include "UI.INC"
        include "DIR.INC"
        include "OPS.INC"
        include "DOS2.INC"
        include "MEM.INC"
        include "DATA.INC"

        if $ > 4000h
        .error codigo nao pode ocupar a pagina 1
        endif

        end start
