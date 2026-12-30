; ===========================================================================
; OPS.INC - Operacoes de arquivo: copiar, renomear, apagar, visualizar, executar
; ===========================================================================

; Monta um FCB. DE = FCB, A = unidade (1=A:), HL = nome (11 bytes)
fcb_set:
        push hl
        push de
        push af
        ld h,d
        ld l,e
        ld (hl),0
        inc de
        ld bc,FCB_LEN-1
        ldir
        pop af
        pop de
        pop hl
        ld (de),a
        inc de
        ld bc,11
        ldir
        ret

; Converte texto "NOME.EXT" (HL, terminado em 0) em 11 bytes (DE) preenchidos com espacos
parse_name:
        ld (PN_DST),de
        ld b,11
        ld a,' '
pn0:    ld (de),a
        inc de
        djnz pn0
        ld de,(PN_DST)
        ld b,8
pn1:    ld a,(hl)
        or a
        ret z
        inc hl
        cp '.'
        jr z,pn2
        ld (de),a
        inc de
        djnz pn1
pn1s:   ld a,(hl)
        or a
        ret z
        inc hl
        cp '.'
        jr nz,pn1s
pn2:    ld de,(PN_DST)
        ex de,hl
        ld bc,8
        add hl,bc
        ex de,hl
        ld b,3
pn3:    ld a,(hl)
        or a
        ret z
        ld (de),a
        inc hl
        inc de
        djnz pn3
        ret

; A = unidade do painel que NAO esta ativo
other_drive:
        ld hl,(ACTIVE)
        ld de,PAN0
        or a
        sbc hl,de
        ld a,(PAN1+P_DRV)
        ret z
        ld a,(PAN0+P_DRV)
        ret

; Barra de espaco: alterna a selecao da entrada sob o cursor
op_select:
        ld ix,(ACTIVE)
        ld a,(ix+P_CNT)
        or a
        ret z
        call cur_entry
        ld a,(hl)
        cp '.'                          ; ".."
        ret z
        ld bc,15
        add hl,bc
        ld a,(hl)
        xor 1
        ld (hl),a
        ld ix,(ACTIVE)
        jp draw_rows

; --- ENTER: entra no diretorio ou executa COM, EXE (codigo Z80) ou BAT -----
op_execute:
        ld ix,(ACTIVE)
        ld a,(ix+P_CNT)
        or a
        ret z
        call cur_is_dir
        jp nz,enter_dir
        call cur_entry
        ld de,CPNAME
        ld bc,11
        ldir
        call exec_type
        ret c
        ld (EXBAT),a
        call find_shell
        jr nc,ex_open
        ld hl,s_noshell
        jp show_msg
ex_open:
        ld ix,(ACTIVE)
        ld a,(ix+P_DRV)
        ld hl,CPNAME
        ld de,FCB1
        call fcb_set
        ld de,FCB1
        ld c,F_OPEN
        call bdos
        inc a
        jr nz,ex_opened
        ld hl,s_eopen
        jp show_msg
ex_opened:
        ld hl,1
        ld (FCB1+FCB_REC),hl
        ld a,(EXBAT)
        or a
        jr nz,ex_fcb
        ld hl,(FCB1+18)
        ld a,h
        or l
        jr nz,ex_big
        ld hl,(FCB1+16)
        ld a,h
        or l
        jr z,ex_empty
        push hl
        ld hl,(SHELLBASE)
        ld de,CMD_MAX
        add hl,de
        ld de,0100h
        or a
        sbc hl,de
        ex de,hl
        pop hl
        or a
        sbc hl,de
        jr c,ex_fcb
        jr nz,ex_big
ex_fcb:
        ld hl,(SHELLBASE)
        ld de,CMD_FCB
        add hl,de
        ex de,hl
        ld hl,FCB1
        ld bc,FCB_LEN
        ldir
        call clear_command
        ld a,(EXBAT)
        or a
        jr z,ex_program
        ld hl,(SHELLBASE)
        ld de,CMD_LINE_N
        add hl,de
        ld (hl),0
        inc hl
        ld (hl),K_ENTER
        call restore_console
        ld hl,(SHELLBASE)
        ld de,CMD_BAT
        add hl,de
        call exec_hl
        jp 0
ex_program:
        call restore_console
        ld hl,(SHELLBASE)
        ld de,CMD_COM
        add hl,de
        jp (hl)
ex_big:
        ld hl,s_execbig
        jp show_msg
ex_empty:
        ld hl,s_execempty
        jp show_msg

exec_hl:
        jp (hl)

; Nao repassa a linha de comando do proprio TBC ao programa selecionado.
clear_command:
        ld hl,005Ch
        ld de,005Dh
        ld bc,32
        ld (hl),0
        ldir
        xor a
        ld (0080h),a
        ld a,K_ENTER
        ld (0081h),a
        ret

; A=0 COM/EXE, A=1 BAT, C=1 para outras extensoes.
exec_type:
        ld hl,CPNAME+8
        ld de,ext_com
        call match_ext
        jr z,ex_type_com
        ld hl,CPNAME+8
        ld de,ext_exe
        call match_ext
        jr z,ex_type_com
        ld hl,CPNAME+8
        ld de,ext_bat
        call match_ext
        jr z,ex_type_bat
        scf
        ret
ex_type_com:
        xor a
        ret
ex_type_bat:
        ld a,1
        or a
        ret

match_ext:
        ld b,3
me_l:   ld a,(de)
        cp (hl)
        ret nz
        inc hl
        inc de
        djnz me_l
        ret

; Localiza o shell residente e confere sua assinatura e pontos de entrada.
; C=1 se nao for compativel com o COMMAND.COM 1.11 do DOS 1.
find_shell:
        ld a,(0007h)
        sub 14h
        jr c,fs_fail
        ld h,a
        ld l,0
        ld (SHELLBASE),hl
        ld de,CMD_SIG
        add hl,de
        ld de,s_cmdsig
        ld b,7
fs_sig: ld a,(de)
        cp (hl)
        jr nz,fs_fail
        inc hl
        inc de
        djnz fs_sig
        ld hl,(SHELLBASE)
        ld de,CMD_BAT
        add hl,de
        ld a,(hl)
        cp 21h
        jr nz,fs_fail
        inc hl
        ld a,(hl)
        cp 1Bh
        jr nz,fs_fail
        ld hl,(SHELLBASE)
        ld de,CMD_COM
        add hl,de
        ld a,(hl)
        cp 11h
        jr nz,fs_fail
        inc hl
        ld a,(hl)
        cp 42h
        jr nz,fs_fail
        or a
        ret
fs_fail:
        scf
        ret

; --- 6: apagar arquivos e pastas -------------------------------------------
op_delete:
        ld ix,(ACTIVE)
        ld a,(ix+P_CNT)
        or a
        ret z
        call count_selected
        or a
        jr nz,od_confirm
        call cur_entry
        ld a,(hl)
        cp '.'                          ; ".."
        ld hl,s_delpar
        jp z,show_msg
od_confirm:
        call confirm_delete
        ret nz
        ld ix,(ACTIVE)
        call panel_chdir
        jp nz,show_dos_error
        ld hl,s_deleting
        call prog_begin
        call count_items
        call item_first
od_loop:
        jp c,reload_all
        call item_is_dir                ; HL = entrada, IX = painel ativo
        jr z,od_file
        call remove_tree
        jp c,reload_all
        jr od_advance
od_file:
        call item_fcb
        ld hl,FCB1+1
        call prog_fcb_item
        call delete_fcb1
        call prog_done
od_advance:
        call item_next
        jr od_loop

; HL = nome de 11 bytes no painel IX. Monta o FCB1 dessa entrada.
item_fcb:
        ld a,(ix+P_DRV)
        ld de,FCB1
        jp fcb_set

; Apaga o arquivo do FCB1 e avisa se falhar.
delete_fcb1:
        ld de,FCB1
        ld c,F_DELETE
        call bdos
        inc a
        ret nz
        ld hl,s_edel
        jp show_msg

; Pede a confirmacao; se ha pasta, avisa que ela sera removida por inteiro.
; NZ = cancelar. As pastas vem antes dos arquivos: basta olhar o primeiro item.
confirm_delete:
        call item_first
        call item_is_dir
        jr nz,cd_folder
        ld hl,s_del
        jp ask_yn
cd_folder:
        ld de,INBUF
        call name_to_str
        call item_next
        jr c,cd_single
        ld hl,s_delmany
        call modal_box
        call vputs
        ld hl,s_rmfull
        jr cd_warn
cd_single:                              ; pasta unica: mostra o nome
        ld hl,s_rmask
        call modal_box
        call vputs
        ld hl,INBUF
        call vputs
        ld a,'?'
        call vputc
        ld hl,s_rmwarn
cd_warn:
        push hl
        ld d,11
        ld a,(PANWIDTH)
        sub 16
        ld e,a
        call gotoxy
        pop hl
        call vputs
        jp yn_wait

; --- 5: renomear -----------------------------------------------------------
op_rename:
        ld ix,(ACTIVE)
        ld a,(ix+P_CNT)
        or a
        ret z
        call cur_is_dir
        ld hl,s_isdir
        jp nz,show_msg
        ld hl,s_ren
        call input_line
        ret c
        ld a,(INBUF)
        or a
        ret z
        ld hl,INBUF
        ld de,NEWNAME
        call parse_name
        ld ix,(ACTIVE)
        call panel_chdir
        jp nz,show_dos_error
        call cur_entry
        ld a,(ix+P_DRV)
        ld de,FCB1
        call fcb_set
        ld hl,NEWNAME
        ld de,FCB1+17
        ld bc,11
        ldir
        ld de,FCB1
        ld c,F_RENAME
        call bdos
        inc a
        jr nz,or_ok
        ld hl,s_eren
        call show_msg
or_ok:  jp reload_all

; Retorna A=1 se houver entradas selecionadas no painel ativo.
count_selected:
        ld ix,(ACTIVE)
        ld b,(ix+P_CNT)
        ld c,0
cs_l:
        ld a,c
        cp b
        jr nc,cs_done
        ld a,c
        call entry_addr
        ld de,15                        ; BC guarda o contador do laco
        add hl,de
        ld a,(hl)
        and 1
        jr z,cs_next
        ld a,1
        ret
cs_next:
        inc c
        jr cs_l
cs_done:
        xor a
        ret

; Itens a copiar: os marcados ou, sem marcas, o que esta sob o cursor.
; SO_J = 1 se ha marcas; SO_I = indice do item. C=1 quando acabam.
item_first:
        call count_selected
        ld (SO_J),a
        or a
        jr nz,if_marks
        ld a,(ix+P_CUR)
        ld (SO_I),a
        ret
if_marks:
        ld a,0FFh
        ld (SO_I),a
item_next:
        ld a,(SO_J)
        or a
        scf
        ret z
        ld ix,(ACTIVE)
in_l:   ld a,(SO_I)
        inc a
        ld (SO_I),a
        cp (ix+P_CNT)
        ccf
        ret c
        call entry_addr
        ld de,ENT_MARK
        add hl,de
        bit 0,(hl)
        jr z,in_l
        or a
        ret

; Soma ao total do progresso os itens marcados (ou o do cursor); de cada
; pasta, ela e todo o seu conteudo.
count_items:
        call item_first
ci_l:   ret c
        call item_is_dir
        jr z,ci_file
        call prog_counting
        call item_path
        call count_tree
        jr ci_next
ci_file:
        call prog_add
ci_next:
        call item_next
        jr ci_l

; HL = entrada do item atual, IX = painel ativo. NZ se e uma pasta.
item_is_dir:
        ld ix,(ACTIVE)
        ld a,(SO_I)
        call entry_addr
        push hl
        ld de,ENT_MARK
        add hl,de
        bit 1,(hl)                      ; ENT_DIR
        pop hl
        ret

; --- 3: copiar e 4: mover para o outro painel ------------------------------
; Mover copia cada item e so apaga a origem dele se a copia deu certo.
op_move:
        ld a,1
        jr op_transfer
op_copy:
        xor a
op_transfer:
        ld (MOVING),a
        ld ix,(ACTIVE)
        ld a,(ix+P_CNT)
        or a
        ret z
        ld a,(ix+P_DRV)
        ld (CP_SRC),a
        call other_drive
        ld (CP_DST),a
        ld b,a
        ld a,(CP_SRC)
        cp b
        jr nz,cp_go
        call same_path                  ; mesma unidade: exige pastas diferentes
        jr nz,cp_go
        ld a,(OSTYPE)
        cp OS_DOS2
        ld hl,s_same
        jp c,show_msg
        ld hl,s_samedir
        jp show_msg
cp_go:  call count_selected
        or a
        jr nz,cp_ask
        call cur_entry
        ld a,(hl)
        cp '.'                          ; ".."
        ld hl,s_isdir
        jp z,show_msg
cp_ask: call check_overlap
        ret c
        ld hl,s_copy
        ld de,s_move
        call pick_move
        call ask_yn
        ret nz
        call check_existing
        ret nz
        ld hl,s_copying
        ld de,s_moving
        call pick_move
        call prog_begin
        call count_items
        call item_first
cp_item:
        jr c,cp_done
        call item_is_dir
        jr nz,cp_dir
        call copy_file
        jr cp_after
cp_dir: call copy_tree
cp_after:
        jr c,cp_done
        ld a,(MOVING)
        or a                            ; C=0
        call nz,remove_source
        jr c,cp_done
        call item_next
        jr cp_item
cp_done:
        jp reload_all

; HL = texto do Copy, DE = texto do Move -> HL = o da operacao em andamento.
pick_move:
        ld a,(MOVING)
        or a
        ret z
        ex de,hl
        ret

; Apaga a origem do item atual, que ja foi copiado. C=1 se deve parar.
remove_source:
        call chdir_src
        jp nz,cp_dos_error
        call item_is_dir                ; HL = entrada, IX = painel ativo
        jr nz,rs_folder
        call item_fcb
        call delete_fcb1
        or a
        ret
rs_folder:
        ld a,1                          ; a janela ja contou a copia
        ld (PROG_HOLD),a
        call remove_tree
        push af
        xor a
        ld (PROG_HOLD),a
        pop af
        ret

; Copia o arquivo do item atual (FCB). C=1 se a copia deve parar.
copy_file:
        call item_is_dir                ; HL = entrada
        ld de,CPNAME
        ld bc,11
        ldir
        ld hl,CPNAME
        call prog_fcb_item
        call chdir_dst
        jp nz,cp_dos_error
        ld a,(CP_DST)
        ld hl,CPNAME
        ld de,FCB2
        call fcb_set
        ld de,FCB2
        ld c,F_OPEN
        call bdos
        inc a
        jr z,cp_new
        ld de,FCB2
        ld c,F_CLOSE
        call bdos
        ld hl,s_over
        call ask_yn
        scf
        ret nz
        call prog_draw
        ld a,(CP_DST)
        ld hl,CPNAME
        ld de,FCB2
        call fcb_set
        ld de,FCB2
        ld c,F_DELETE
        call bdos
cp_new: ld a,(CP_DST)
        ld hl,CPNAME
        ld de,FCB2
        call fcb_set
        ld a,(CP_SRC)
        ld hl,CPNAME
        ld de,FCB1
        call fcb_set
        call chdir_src
        jp nz,cp_dos_error
        ld de,FCB1
        ld c,F_OPEN
        call bdos
        inc a
        jr nz,cp_o1
        ld hl,s_eopen
        jp cp_fail
cp_o1:  call chdir_dst
        jp nz,cp_dos_error
        ld de,FCB2
        ld c,F_MAKE
        call bdos
        inc a
        jr nz,cp_o2
        ld de,FCB1
        ld c,F_CLOSE
        call bdos
        ld hl,s_emake
        jp cp_fail
cp_o2:  ld hl,1
        ld (FCB1+FCB_REC),hl
        ld (FCB2+FCB_REC),hl
        ld de,COPYBUF
        ld c,F_SETDMA
        call bdos
        ; as operacoes em bloco avancam sozinhas o registro aleatorio dos FCBs
cp_lp:  call xb_reset
cp_rd:  ld de,FCB1
        ld hl,COPYSZ
        ld c,F_RDBLK
        call bdos
        call xb_put
        jr z,cp_rd
cp_wr:  call xb_get
        jr c,cp_more
        ld de,FCB2
        ld c,F_WRBLK
        call bdos
        or a
        jr nz,cp_full
        jr cp_wr
cp_more:
        ld a,(XB_EOF)
        or a
        jr z,cp_lp
        call cp_close
        inc a
        ld hl,s_eclose
        jr z,cp_fail
        call prog_done
        or a
        ret
cp_full:
        call cp_close
        ld de,FCB2
        ld c,F_DELETE
        call bdos
        ld hl,s_full
cp_fail:
        call show_msg
        scf
        ret
cp_dos_error:
        call show_dos_error
        scf
        ret

; A = resultado do fechamento do destino.
cp_close:
        ld de,FCB1
        ld c,F_CLOSE
        call bdos
        ld de,FCB2
        ld c,F_CLOSE
        jp bdos

; Torna atual a pasta de origem (painel ativo) ou de destino (o outro).
chdir_src:
        ld ix,(ACTIVE)
        jp panel_chdir
chdir_dst:
        call other_panel
        jp panel_chdir

; --- 2: visualizar (texto ou hexadecimal, 23 linhas por pagina) ------------
op_view:
        ld ix,(ACTIVE)
        ld a,(ix+P_CNT)
        or a
        ret z
        call view_entry
        push hl
        ld de,ENT_MARK
        add hl,de
        ld a,(hl)
        and ENT_DIR
        ld hl,s_isdir
        jr z,vw_file
        pop de
        jp show_msg
vw_file:
        call panel_chdir
        pop hl
        jp nz,show_dos_error
        ld a,(ix+P_DRV)
        ld de,FCB1
        call fcb_set
        ld de,FCB1
        ld c,F_OPEN
        call bdos
        inc a
        jr nz,vw_ok
        ld hl,s_eopen
        jp show_msg
vw_ok:  ld hl,0
        ld (VWC),hl
        ld hl,1
        ld (FCB1+FCB_REC),hl
        ld hl,(FCB1+16)
        ld (VWSIZE),hl
        ld hl,(FCB1+18)
        ld (VWSIZE+2),hl
        ld hl,0
        ld (VWPOS),hl
        ld (VWPOS+2),hl
        call vw_detect
        ld a,(SCRWIDTH)
        cp 40
        ld hl,920
        jr z,vw_size
        ld hl,1840
vw_size:
        ld a,(VWMODE)
        or a
        jr z,vw_store_size
        ld a,(SCRWIDTH)
        cp 40
        ld hl,23*8
        jr z,vw_store_size
        ld hl,23*16
vw_store_size:
        ld (VWPAGESZ),hl
        ld hl,0
        ld (VWPOS),hl
        ld (VWPOS+2),hl
vw_page:
        call vw_read
        xor a
        ld (INV),a
        ld a,(VWMODE)
        or a
        jp nz,vw_hex_page
        ld d,0
        ld e,0
        call gotoxy
        ld bc,(VWN)
        ld hl,COPYBUF
        ld de,(VWPAGESZ)
vw_pr:  ld a,d
        or e
        jr z,vw_pd
        ld a,b
        or c
        jr z,vw_blank
        ld a,(hl)
        inc hl
        dec bc
        cp 32
        jr c,vw_dot
        cp 127
        jr c,vw_ch
vw_dot: ld a,'.'
vw_ch:  call vputc
        dec de
        jr vw_pr
vw_blank:
        ld a,' '
        call vputc
        dec de
        jr vw_pr
vw_pd:  call msg_line
        ld hl,s_vwbar
        call vputs
        xor a
        ld (INV),a
vw_key: call wait_key
        cp K_ESC
        jp z,vw_exit
        cp '2'
        jp z,vw_exit
        cp ' '
        jr z,vw_next
        and 0DFh
        cp 'Q'
        jp z,vw_exit
        cp K_DOWN
        jr z,vw_next
        cp K_BS
        jr z,vw_prev
        cp K_UP
        jr z,vw_prev
        jr vw_key
vw_next:
        ld hl,(VWN)
        ld de,(VWPAGESZ)
        or a
        sbc hl,de
        jr nz,vw_key
        ld hl,(VWPOS)
        add hl,de
        ld (VWNEXT),hl
        ld hl,(VWPOS+2)
        jr nc,vwn_high
        inc hl
vwn_high:
        ld (VWNEXT+2),hl
        ld de,(VWSIZE+2)
        or a
        sbc hl,de
        jr c,vwn_set
        jr nz,vw_key
        ld hl,(VWSIZE)
        ld de,(VWNEXT)
        or a
        sbc hl,de
        jr c,vw_key
        jr z,vw_key
vwn_set:
        ld hl,(VWNEXT)
        ld (VWPOS),hl
        ld hl,(VWNEXT+2)
        ld (VWPOS+2),hl
        jp vw_page
vw_prev:
        ld hl,(VWPOS+2)
        ld a,h
        or l
        jr nz,vp_sub
        ld hl,(VWPOS)
        ld de,(VWPAGESZ)
        or a
        sbc hl,de
        jr nc,vp_set
        jr vw_key
vp_set: ld (VWPOS),hl
        jp vw_page
vp_sub: ld hl,(VWPOS)
        ld de,(VWPAGESZ)
        or a
        sbc hl,de
        ld (VWPOS),hl
        jp nc,vw_page
        ld hl,(VWPOS+2)
        dec hl
        ld (VWPOS+2),hl
        jp vw_page
vw_exit:
        ld de,FCB1
        ld c,F_CLOSE
        call bdos
        jp draw_all

; Prefere o cursor se estiver marcado; caso contrario usa o primeiro arquivo
; marcado.
view_entry:
        call cur_entry
        ld de,15
        add hl,de
        ld a,(hl)
        and 1
        jp nz,cur_entry
        ld b,0
ve_loop:
        ld a,b
        cp (ix+P_CNT)
        jp nc,cur_entry
        call entry_addr
        ld de,15
        add hl,de
        ld a,(hl)
        cp 1                            ; marcado e nao e pasta
        jr z,ve_found
        inc b
        jr ve_loop
ve_found:
        ld a,b
        jp entry_addr

; Le VWPAGESZ bytes a partir de VWPOS para COPYBUF, retornando VWN.
; O trecho do arquivo que cabe na memoria auxiliar e lido do disco uma so vez.
vw_read:
        ld hl,(EXT_CHUNKS)
        ld a,h
        or l
        jp z,vw_disk
        ; VWEND = menor entre VWPOS+VWPAGESZ e o tamanho do arquivo
        ld hl,(VWPOS)
        ld de,(VWPAGESZ)
        add hl,de
        ld (VWEND),hl
        ld hl,(VWPOS+2)
        jr nc,vr_high
        inc hl
vr_high:
        ld (VWEND+2),hl
        ld hl,(VWSIZE)
        ld de,(VWEND)
        or a
        sbc hl,de
        ld hl,(VWSIZE+2)
        ld de,(VWEND+2)
        sbc hl,de
        jr nc,vr_length
        ld hl,(VWSIZE)
        ld (VWEND),hl
        ld hl,(VWSIZE+2)
        ld (VWEND+2),hl
vr_length:
        ld hl,(VWEND)
        ld de,(VWPOS)
        or a
        sbc hl,de
        ld (VWN),hl
        ld hl,(VWEND+2)
        ld de,(VWPOS+2)
        sbc hl,de
        jr c,vr_none
        ld hl,(VWN)
        ld a,h
        or l
        ret z
        ; lotes necessarios: (VWEND-1) / 4096 + 1
        ld hl,(VWEND)
        ld de,(VWEND+2)
        ld a,h
        or l
        dec hl
        jr nz,vr_minus
        dec de
vr_minus:
        ld a,d
        or a
        jr nz,vw_disk
        ld l,h
        ld h,e
        ld b,4
vr_shift:
        srl h
        rr l
        djnz vr_shift
        inc hl
        ex de,hl
        ld hl,(EXT_CHUNKS)
        or a
        sbc hl,de
        jr c,vw_disk                    ; alem da memoria auxiliar
vr_load:
        ld hl,(VWC)
        or a
        sbc hl,de
        jr nc,vr_copy
        push de
        ld hl,(VWC)
        call chunk_pos
        ld hl,(EXTPOS)
        ld (FCB1+FCB_RND),hl
        ld a,(EXTPOS+2)
        ld l,a
        ld h,0
        ld (FCB1+FCB_RND+2),hl
        ld hl,COPYSZ
        call vw_block
        ld b,h
        ld c,l
        ld hl,COPYBUF
        call ext_store
        ld hl,(VWC)
        inc hl
        ld (VWC),hl
        pop de
        jr vr_load
vr_copy:
        ld hl,(VWPOS)
        ld (EXTPOS),hl
        ld a,(VWPOS+2)
        ld (EXTPOS+2),a
        ld bc,(VWN)
        ld hl,COPYBUF
        jp ext_load
vr_none:
        ld hl,0
        ld (VWN),hl
        ret
vw_disk:
        ld hl,(VWPOS)
        ld (FCB1+FCB_RND),hl
        ld hl,(VWPOS+2)
        ld (FCB1+FCB_RND+2),hl
        ld hl,(VWPAGESZ)
        call vw_block
        ld (VWN),hl
        ret

; Le HL bytes do FCB1 para COPYBUF. Retorna HL = bytes lidos.
vw_block:
        push hl
        ld de,COPYBUF
        ld c,F_SETDMA
        call bdos
        pop hl
        ld de,FCB1
        ld c,F_RDBLK
        jp bdos

; Extensoes conhecidas ou qualquer byte nao textual (ASCII + controles comuns).
vw_detect:
        xor a
        ld (VWMODE),a
        ld de,view_bin_ext
vd_ext: ld a,(de)
        or a
        jr z,vd_scan
        push de
        ld hl,FCB1+9
        call match_ext
        pop de
        jr z,vd_binary
        inc de
        inc de
        inc de
        jr vd_ext
vd_scan:
        ld hl,COPYSZ
        ld (VWPAGESZ),hl
vd_block:
        call vw_read
        ld bc,(VWN)
        ld hl,COPYBUF
vd_bytes:
        ld a,b
        or c
        jr z,vd_next
        ld a,(hl)
        inc hl
        dec bc
        call vw_text_byte
        jr z,vd_bytes
vd_binary:
        ld a,1
        ld (VWMODE),a
        ret
vd_next:
        ld hl,(VWN)
        ld de,COPYSZ
        or a
        sbc hl,de
        ret nz
        ld hl,(VWPOS)
        add hl,de
        ld (VWPOS),hl
        jr nc,vd_block
        ld hl,(VWPOS+2)
        inc hl
        ld (VWPOS+2),hl
        jr vd_block

; Z=1 se A e um byte textual; preserva BC, DE e HL.
vw_text_byte:
        cp 32
        jr nc,vt_print
        cp 09h
        ret z
        cp 0Ah
        ret z
        cp 0Ch
        ret z
        cp 0Dh
        ret z
        cp 1Ah
        ret
vt_print:
        cp 127
        jr nc,vt_no
        xor a
        ret
vt_no:  or 1
        ret

; 40: 8 bytes por linha; 80: 16 bytes por linha. Preserva BC, DE e HL.
vw_hex_width:
        ld a,(SCRWIDTH)
        cp 40
        ld a,8
        ret z
        ld a,16
        ret

vw_hex_page:
        ld hl,(VWPOS)
        ld (VWHEXADDR),hl
        ld hl,(VWPOS+2)
        ld (VWHEXADDR+2),hl
        ld hl,(VWN)
        ld (VWHEXLEFT),hl
        ld hl,COPYBUF
        ld (VWHEXPTR),hl
        xor a
        ld (VWHEXROW),a
vh_row: ld a,(VWHEXROW)
        ld d,a
        ld e,0
        call gotoxy
        ld a,(SCRWIDTH)
        ld b,a
        ld a,' '
        call vfill
        ld a,(VWHEXROW)
        ld d,a
        ld e,0
        call gotoxy
        ld hl,(VWHEXLEFT)
        ld a,h
        or l
        jr nz,vh_count
        ld a,(VWHEXROW)
        or a
        jp nz,vh_row_next
vh_count:
        call vw_hex_width
        ld c,a
        ld hl,(VWHEXLEFT)
        ld a,h
        or a
        jr nz,vh_full
        ld a,l
        cp c
        jr nc,vh_full
        ld c,a
vh_full:
        ld a,c
        ld (VWHEXCOUNT),a
        ld d,0
        ld e,c
        ld hl,(VWHEXLEFT)
        or a
        sbc hl,de
        ld (VWHEXLEFT),hl
        ld a,(VWHEXADDR+3)
        call vw_hex_byte
        ld a,(VWHEXADDR+2)
        call vw_hex_byte
        ld a,(VWHEXADDR+1)
        call vw_hex_byte
        ld a,(VWHEXADDR)
        call vw_hex_byte
        ld a,' '
        call vputc
        call vw_hex_values
        ld a,' '
        call vputc
        ld a,'|'
        call vputc
        call vw_hex_ascii
        ld a,'|'
        call vputc
        call vw_hex_width
        ld e,a
        ld d,0
        ld hl,(VWHEXPTR)
        add hl,de
        ld (VWHEXPTR),hl
        ld hl,(VWHEXADDR)
        add hl,de
        ld (VWHEXADDR),hl
        jr nc,vh_row_next
        ld hl,(VWHEXADDR+2)
        inc hl
        ld (VWHEXADDR+2),hl
vh_row_next:
        ld a,(VWHEXROW)
        inc a
        ld (VWHEXROW),a
        cp 23
        jp c,vh_row
        jp vw_pd

; Imprime A em hexadecimal maiusculo, preservando BC, DE e HL.
vw_hex_byte:
        push bc
        ld c,a
        rrca
        rrca
        rrca
        rrca
        and 0Fh
        call vw_hex_digit
        ld a,c
        and 0Fh
        call vw_hex_digit
        pop bc
        ret

vw_hex_digit:
        push hl
        push de
        ld e,a
        ld d,0
        ld hl,hex_digits
        add hl,de
        ld a,(hl)
        call vputc
        pop de
        pop hl
        ret

; C = indice; B = bytes restantes; HL = ponteiro do dado.
vw_hex_values:
        call vw_hex_width
        ld b,a
        ld c,0
        ld hl,(VWHEXPTR)
vv_loop:
        ld a,(SCRWIDTH)
        cp 40
        jr z,vv_compact
        ld a,c
        or a
        jr z,vv_byte
        ld a,' '
        call vputc
        ld a,c
        cp 8
        jr nz,vv_byte
        ld a,' '
        call vputc
        jr vv_byte
vv_compact:
        ld a,c
        cp 4
        jr nz,vv_byte
        ld a,' '
        call vputc
vv_byte:
        ld a,c
        ld d,a
        ld a,(VWHEXCOUNT)
        cp d
        jr z,vv_blank
        jr c,vv_blank
        ld a,(hl)
        call vw_hex_byte
        jr vv_next
vv_blank:
        ld a,' '
        call vputc
        call vputc
vv_next:
        inc hl
        inc c
        djnz vv_loop
        ret

vw_hex_ascii:
        call vw_hex_width
        ld b,a
        ld c,0
        ld hl,(VWHEXPTR)
va_loop:
        ld a,c
        ld d,a
        ld a,(VWHEXCOUNT)
        cp d
        jr z,va_blank
        jr c,va_blank
        ld a,(hl)
        cp 32
        jr c,va_dot
        cp 127
        jr c,va_char
va_dot: ld a,'.'
        jr va_char
va_blank:
        ld a,' '
va_char:
        call vputc
        inc hl
        inc c
        djnz va_loop
        ret
