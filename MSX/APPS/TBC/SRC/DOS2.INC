; ===========================================================================
; DOS2.INC - Deteccao do sistema e subdiretorios (MSX-DOS 2 e Nextor)
;
; As operacoes com FCB atuam no diretorio atual de cada unidade. Cada painel
; guarda o seu caminho, que e restaurado com panel_chdir antes de usa-las.
; ===========================================================================

; _DOSVER com os "numeros magicos" do Nextor: B<2 = DOS 1; IXh=1 = Nextor.
; O Nextor em modo DOS 1 e tratado como DOS 1 (sem subdiretorios).
detect_os:
        ld b,5Ah
        ld hl,1234h
        ld de,0ABCDh
        ld ix,0
        ld c,F_DOSVER
        call BDOSV
        ld c,OS_DOS1
        or a
        jr nz,do_set
        ld a,b
        cp 2
        jr c,do_set
        ld c,OS_DOS2
        push ix
        pop hl
        ld a,h
        dec a
        jr nz,do_set
        ld c,OS_NEXTOR
do_set: ld a,c
        ld (OSTYPE),a
        ret

; IX = painel. Escreve "X:" em PATHBUF e retorna HL apos o ':'.
drive_prefix:
        ld hl,PATHBUF
        ld a,(ix+P_DRV)
        add a,'A'-1
        ld (hl),a
        inc hl
        ld (hl),':'
        inc hl
        ret

; Copia a string terminada em 0 de HL para DE.
copy_str:
        ld a,(hl)
        ld (de),a
        inc hl
        inc de
        or a
        jr nz,copy_str
        ret

; IX = painel. Le em P_PATH o diretorio atual da unidade (vazio no DOS 1).
panel_getcd:
        ld e,(ix+P_PATH)
        ld d,(ix+P_PATH+1)
        xor a
        ld (de),a
        ld a,(OSTYPE)
        cp OS_DOS2
        ret c
        ld b,(ix+P_DRV)
        ld c,F_GETCD
        push de
        call bdos
        pop hl
        or a
        ret z
        ld (hl),0
        ret

; IX = painel. Torna o caminho do painel o diretorio atual da unidade.
; Z se deu certo; senao A = codigo de erro. Sem efeito no DOS 1.
panel_chdir:
        ld a,(OSTYPE)
        sub OS_DOS1
        ret z
        call drive_prefix
        ld (hl),K_BSLASH
        inc hl
        ex de,hl
        ld l,(ix+P_PATH)
        ld h,(ix+P_PATH+1)
        call copy_str
chdir_buf:                              ; muda para o caminho em PATHBUF
        ld de,PATHBUF
        ld c,F_CHDIR
        call bdos
        or a
        ret

; Retorna em IX o painel que NAO esta ativo.
other_panel:
        ld hl,(ACTIVE)
        ld de,PAN0
        or a
        sbc hl,de
        ld ix,PAN1
        ret z
        ld ix,PAN0
        ret

; Ao sair, cada unidade fica na pasta do seu painel (o ativo prevalece).
leave_dirs:
        call other_panel
        call panel_chdir
        ld ix,(ACTIVE)
        jp panel_chdir

; Z se os dois paineis mostram o mesmo caminho.
same_path:
        ld hl,(PAN0+P_PATH)
        ld de,(PAN1+P_PATH)
; Z se as strings em HL e DE sao iguais.
str_eq:
        ld a,(de)
        cp (hl)
        ret nz
        inc hl
        inc de
        or a
        jr nz,str_eq
        ret

; IX = painel. NZ se a entrada sob o cursor e um diretorio.
cur_is_dir:
        ld a,(ix+P_CNT)
        or a
        ret z
        call cur_entry
        ld de,ENT_MARK
        add hl,de
        ld a,(hl)
        and ENT_DIR
        ret

; Leitura do diretorio atual com FFIRST/FNEXT, incluindo subdiretorios.
read_fib:
        call panel_chdir
        jr z,rf_first
        ld l,(ix+P_PATH)                ; pasta nao existe mais: volta a raiz
        ld h,(ix+P_PATH+1)
        ld (hl),0
        call panel_chdir
rf_first:
        call drive_prefix
        ex de,hl
        ld hl,s_allfiles
        call copy_str
        ld de,PATHBUF
        ld b,ATTR_DIR
        ld c,F_FFIRST
rf_loop:
        push ix
        ld ix,FIB
        call BDOSV
        pop ix
        or a
        ret nz
        call add_fib
        ret c
        ld c,F_FNEXT
        jr rf_loop

; Acrescenta o FIB a tabela do painel IX, exceto a entrada ".".
; Retorna C=1 se a tabela esta cheia.
add_fib:
        ld hl,(FIB+FIB_NAME)
        ld a,l
        cp '.'
        jr nz,af_add
        ld a,h
        or a
        ret z
af_add: ld a,(ix+P_CNT)
        cp MAXENT
        ccf
        ret c
        call entry_addr
        push hl
        ex de,hl
        ld a,(FIB+FIB_NAME)
        cp '.'
        jr z,af_parent
        ld hl,FIB+FIB_NAME
        call parse_name
        jr af_fields
af_parent:
        ld hl,s_parent
        ld bc,11
        ldir
af_fields:
        pop hl
        ld de,ENT_SIZE
        add hl,de
        ex de,hl
        ld hl,FIB+FIB_SIZE
        ld bc,4
        ldir
        ld a,(FIB+FIB_ATTR)             ; ENT_MARK
        and ATTR_DIR
        jr z,af_mark
        ld a,ENT_DIR
af_mark:
        ld (de),a
        inc de
        ld hl,FIB+FIB_DATE
        ld c,2
        ldir
        inc (ix+P_CNT)
        or a
        ret

; HL = nome de 11 bytes -> DE = "NOME.EXT",0
name_to_str:
        push hl
        ld b,8
        call nts_part
        pop hl
        ld bc,8
        add hl,bc
        ld a,(hl)
        cp ' '
        jr z,nts_end
        ld a,'.'
        ld (de),a
        inc de
        ld b,3
        call nts_part
nts_end:
        xor a
        ld (de),a
        ret
nts_part:
        ld a,(hl)
        cp ' '
        ret z
        ld (de),a
        inc hl
        inc de
        djnz nts_part
        ret

; IX = painel, HL = nome de 11 bytes. Poe o cursor nessa entrada, se existir.
find_entry:
        ld c,0
fe_l:   ld a,c
        cp (ix+P_CNT)
        ret nc
        push hl
        call entry_addr
        ex de,hl
        pop hl
        push hl
        push bc
        call cmp11
        pop bc
        pop hl
        jr z,fe_found
        inc c
        jr fe_l
fe_found:
        ld (ix+P_CUR),c
        jp scroll_fix

; IX = painel. HL = ultimo componente do caminho.
last_component:
        ld l,(ix+P_PATH)
        ld h,(ix+P_PATH+1)
        ld d,h
        ld e,l
lc_l:   ld a,(hl)
        inc hl
        or a
        jr z,lc_end
        cp K_BSLASH
        jr nz,lc_l
        ld d,h
        ld e,l
        jr lc_l
lc_end: ex de,hl
        ret

; ENTER sobre um diretorio do painel ativo (IX), inclusive "..".
enter_dir:
        call panel_chdir
        jp nz,show_dos_error
        call cur_entry
        push hl
        ld a,(hl)
        cp '.'
        ld hl,s_empty
        jr nz,ed_name
        call last_component             ; ao subir, o cursor fica na pasta de origem
ed_name:
        ld de,NEWNAME
        call parse_name
        call drive_prefix
        ex de,hl
        pop hl
        call name_to_str
        call chdir_buf
        jp nz,show_dos_error
        call panel_getcd
        call read_dir
        ld hl,NEWNAME
        call find_entry
        jp draw_all

; A = codigo de erro do DOS 2. Mostra o texto do proprio sistema.
show_dos_error:
        ld b,a
        ld de,PATHBUF
        ld c,F_EXPLAIN
        call bdos
        ld hl,PATHBUF
        jp show_msg

; --- 7: criar diretorio no painel ativo (DOS 2 e Nextor) -------------------
op_mkdir:
        ld a,(OSTYPE)
        cp OS_DOS2
        ret c
        ld hl,s_mkdir
        call input_line
        ret c
        ld a,(INBUF)
        or a
        ret z
        ld hl,INBUF                     ; so um nome: sem unidade nem caminho
mk_check:
        ld a,(hl)
        inc hl
        cp K_BSLASH
        jr z,mk_invalid
        cp '/'
        jr z,mk_invalid
        cp ':'
        jr z,mk_invalid
        or a
        jr nz,mk_check
        ld ix,(ACTIVE)
        call panel_chdir
        jr nz,show_dos_error
        call drive_prefix
        ex de,hl
        ld hl,INBUF
        call copy_str
        ld de,PATHBUF
        xor a
        ld b,ATTR_DIR                   ; nunca apaga um arquivo existente
        ld c,F_CREATE
        call bdos
        or a
        jr nz,show_dos_error
        ld hl,INBUF
        ld de,NEWNAME
        call parse_name
        ld ix,PAN0
        call reload_panel
        ld ix,PAN1
        call reload_panel
        ld ix,(ACTIVE)
        ld hl,NEWNAME
        call find_entry
        jp draw_all
mk_invalid:
        ld hl,s_badname
        jp show_msg

; --- 8: remover a pasta sob o cursor e todo o seu conteudo -----------------
; Sem recursao: PATHBUF tem o caminho relativo "X:PASTA\SUB" do nivel atual.
; Cada nivel e esvaziado descendo nas subpastas; ao ficar vazio e apagado e a
; busca recomeca no nivel de cima.
op_rmdir:
        ld a,(OSTYPE)
        cp OS_DOS2
        ret c
        ld ix,(ACTIVE)
        ld a,(ix+P_CNT)
        or a
        ret z
        call cur_is_dir
        jp z,rm_nofolder
        call cur_entry
        ld a,(hl)
        cp '.'                          ; ".."
        jp z,rm_nofolder
        ld de,INBUF
        call name_to_str
        ld hl,s_rmask
        call modal_box
        call vputs
        ld hl,INBUF
        call vputs
        ld a,'?'
        call vputc
        ld d,11
        ld a,(PANWIDTH)
        sub 16
        ld e,a
        call gotoxy
        ld hl,s_rmwarn
        call vputs
        call yn_wait
        ret nz
        ld ix,(ACTIVE)
        call panel_chdir
        jp nz,show_dos_error
        call drive_prefix
        ex de,hl
        ld hl,INBUF
        call copy_str
        ld hl,s_deleting
        call prog_begin
        call prog_counting
        call count_tree
rm_scan:
        call search_all
rm_entry:
        or a
        jr nz,rm_empty
        ld a,(FIB+FIB_NAME)
        cp '.'                          ; "." e ".."
        jr z,rm_next
        call rm_writable
        jr nz,rm_fail
        ld a,(FIB+FIB_ATTR)
        and ATTR_DIR
        jr nz,rm_descend
        ld hl,FIB+FIB_NAME
        call prog_item
        ld de,FIB
        ld c,F_ERASE
        call bdos
        or a
        jr nz,rm_fail
        call prog_done
rm_next:
        ld c,F_FNEXT
        call rm_find
        jr rm_entry
rm_descend:
        call rm_end
        ld de,PATHBUF+RM_MAXPATH
        or a
        sbc hl,de
        add hl,de                       ; preserva o carry da comparacao
        ld a,E_PLONG
        jr nc,rm_fail
        ld (hl),K_BSLASH
        inc hl
        ex de,hl
        ld hl,FIB+FIB_NAME
        call copy_str
        jr rm_scan
rm_empty:
        cp E_NOFIL
        jr nz,rm_fail
        call rm_end
rm_name:                                ; nome da pasta a apagar
        dec hl
        ld a,(hl)
        cp ':'
        jr z,rm_named
        cp K_BSLASH
        jr nz,rm_name
rm_named:
        inc hl
        call prog_item
        ld de,PATHBUF
        ld c,F_ERASE
        call bdos
        or a
        jr nz,rm_fail
        call prog_done
        call rm_end                     ; sobe um nivel, se houver
rm_up:  dec hl
        ld a,(hl)
        cp ':'
        jp z,reload_all                 ; a pasta escolhida foi apagada
        cp K_BSLASH
        jr nz,rm_up
        ld (hl),0
        jp rm_scan
rm_fail:
        call show_dos_error
        jp reload_all                   ; parte do conteudo pode ter sido apagada
rm_nofolder:
        ld hl,s_rmsel
        jp show_msg

; C = F_FFIRST (DE = caminho, B = atributos) ou F_FNEXT. A = erro.
rm_find:
        push ix
        ld ix,FIB
        call BDOSV
        pop ix
        ret

; HL = terminador de PATHBUF
rm_end:
        ld hl,PATHBUF
; HL = string -> HL = seu terminador
str_end:
        xor a
se_l:   cp (hl)
        ret z
        inc hl
        jr se_l

; Busca a primeira entrada da pasta em PATHBUF. A = erro.
search_all:
        call rm_end
        push hl
        ld (hl),K_BSLASH
        inc hl
        ex de,hl
        ld hl,s_allfiles
        call copy_str
        ld de,PATHBUF
        ld b,ATTR_ALL
        ld c,F_FFIRST
        call rm_find
        pop hl
        ld (hl),0
        ret

; Retira o atributo somente leitura do arquivo do FIB. Z se deu certo.
; Em pastas o DOS so permite alterar o atributo oculto.
rm_writable:
        ld a,(FIB+FIB_ATTR)
        and ATTR_DIR+ATTR_RO
        cp ATTR_RO
        jr nz,rw_ok
        ld a,(FIB+FIB_ATTR)
        and 0FFh-ATTR_RO
        ld l,a
        ld a,1                          ; 1 = gravar os atributos
        ld de,FIB
        ld c,F_ATTR
        call bdos
        or a
        ret
rw_ok:  xor a
        ret

; --- 3: copiar pastas -------------------------------------------------------
; C=1 (ja avisado) se alguma pasta a copiar contem o destino, esta dentro dele
; ou se o caminho e longo demais.
check_overlap:
        call item_first
co_l:   jr c,co_ok
        call item_is_dir
        jr z,co_next
        call build_paths
        ret c
        ld hl,PATHBUF
        ld de,CPDST
        call path_inside
        jr z,co_bad
        ld hl,CPDST
        ld de,PATHBUF
        call path_inside
        jr z,co_bad
co_next:
        call item_next
        jr co_l
co_ok:  or a
        ret
co_bad: ld hl,s_overlap
        call show_msg
        scf
        ret

; Pergunta uma unica vez se alguma pasta ja existe no destino. NZ = cancelar.
check_existing:
        call item_first
ce_l:   jr c,ce_ok
        call item_is_dir
        jr z,ce_next
        call build_paths                ; o tamanho ja foi conferido
        ld de,CPDST
        ld b,ATTR_ALL
        ld c,F_FFIRST
        call rm_find
        or a
        jr nz,ce_next
        ld a,(FIB+FIB_ATTR)
        and ATTR_DIR
        jr z,ce_next
        ld hl,s_overdir
        jp ask_yn
ce_next:
        call item_next
        jr ce_l
ce_ok:  xor a
        ret

; Z se o caminho em DE e o de HL ou esta dentro dele.
path_inside:
        ld a,(hl)
        or a
        jr z,pi_end
        ld a,(de)
        cp (hl)
        ret nz
        inc hl
        inc de
        jr path_inside
pi_end: ld a,(de)
        or a
        ret z
        cp K_BSLASH
        ret

; Monta em PATHBUF (origem) e CPDST (destino) o caminho completo da pasta do
; item atual. C=1 se for longo demais (ja avisado).
build_paths:
        call item_is_dir                ; HL = entrada, IX = painel ativo
        ld de,INBUF
        call name_to_str
        ld de,PATHBUF
        call full_path
        call other_panel
        ld de,CPDST
        call full_path
        ld hl,PATHBUF
        call check_len
        ret c
        ld hl,CPDST
        jp check_len

; IX = painel, DE = buffer. Escreve "X:\pasta\" seguido do nome em INBUF.
full_path:
        ld a,(ix+P_DRV)
        add a,'A'-1
        ld (de),a
        inc de
        ld a,':'
        ld (de),a
        inc de
        ld a,K_BSLASH
        ld (de),a
        inc de
        ld l,(ix+P_PATH)
        ld h,(ix+P_PATH+1)
        ld a,(hl)
        or a
        jr z,fp_name
        call copy_str
        dec de
        ld a,K_BSLASH
        ld (de),a
        inc de
fp_name:
        ld hl,INBUF
        jp copy_str

; Acrescenta "\" e o nome do FIB ao caminho em HL. C=1 se ficar longo demais.
append_name:
        push hl
        call add_name
        pop hl
; C=1 (ja avisado) se o caminho em HL passa de CP_MAXPATH.
check_len:
        call path_fits
        ret nc
        ld a,E_PLONG
        call show_dos_error
        scf
        ret

; Acrescenta "\" e o nome do FIB ao caminho em HL.
add_name:
        call str_end
        ld (hl),K_BSLASH
        inc hl
        ex de,hl
        ld hl,FIB+FIB_NAME
        jp copy_str

; C=1 se o caminho em HL passa de CP_MAXPATH.
path_fits:
        push hl
        call str_end
        pop de
        or a
        sbc hl,de
        ld a,CP_MAXPATH
        cp l
        ret

; Retira o ultimo nome do caminho em HL; retorna HL apontando para ele.
cut_name:
        call str_end
cn_l:   dec hl
        ld a,(hl)
        cp K_BSLASH
        jr nz,cn_l
        ld (hl),0
        inc hl
        ret

; Copia a pasta do item atual com todo o conteudo. C=1 se foi abortada.
; Sem recursao: PATHBUF e CPDST guardam o nivel atual na origem e no destino.
; Ao voltar de uma subpasta, a busca no nivel de cima e refeita ate ela.
copy_tree:
        call build_paths
        ret c
        call rm_end
        ld a,l
        ld (CPTOP),a
        ld hl,INBUF
        call prog_item
        ld a,ATTR_DIR
        call make_dir
        ret c
        call prog_done
ct_scan:
        call search_all
ct_entry:
        or a
        jr nz,ct_level
        ld a,(FIB+FIB_NAME)
        cp '.'                          ; "." e ".."
        jr z,ct_next
        ld a,(FIB+FIB_ATTR)
        and ATTR_DIR
        jr nz,ct_down
        call copy_handle
        ret c
ct_next:
        ld c,F_FNEXT
        call rm_find
        jr ct_entry
ct_down:
        ld hl,PATHBUF
        call append_name
        ret c
        ld hl,CPDST
        call append_name
        ret c
        ld hl,FIB+FIB_NAME
        call prog_item
        ld a,(FIB+FIB_ATTR)
        and ATTR_DIR+ATTR_HIDDEN
        call make_dir
        ret c
        call prog_done
        jr ct_scan
ct_level:
        cp E_NOFIL
        jr nz,ct_error
        call rm_end
        ld a,(CPTOP)
        cp l
        ret z                           ; acabou a pasta escolhida (C=0)
        ld hl,CPDST
        call cut_name
        call tree_up                    ; volta a subpasta ja copiada
        or a
        jr z,ct_next
ct_error:
        call show_dos_error
        scf
        ret

; Sobe um nivel em PATHBUF e refaz a busca ate a subpasta de onde saiu.
; A = 0 se a encontrou, senao o erro.
tree_up:
        ld hl,PATHBUF
        call cut_name
        ld de,INBUF
        call copy_str
        call search_all
tu_l:   or a
        ret nz
        ld hl,FIB+FIB_NAME
        ld de,INBUF
        call str_eq
        ret z
        ld c,F_FNEXT
        call rm_find
        jr tu_l

; Soma ao total do progresso a pasta de PATHBUF e tudo o que ha nela, sem
; alterar nada. Um erro so encerra a contagem: a propria operacao o mostra.
count_tree:
        call prog_add
        call rm_end
        ld a,l
        ld (CPTOP),a
tc_scan:
        call search_all
tc_entry:
        or a
        jr nz,tc_level
        ld a,(FIB+FIB_NAME)
        cp '.'                          ; "." e ".."
        jr z,tc_next
        call prog_add
        ld a,(FIB+FIB_ATTR)
        and ATTR_DIR
        jr z,tc_next
        ld hl,PATHBUF
        call add_name
        ld hl,PATHBUF
        call path_fits
        jr c,tc_stop
        jr tc_scan
tc_next:
        ld c,F_FNEXT
        call rm_find
        jr tc_entry
tc_level:
        cp E_NOFIL
        jr nz,tc_stop
        call rm_end
        ld a,(CPTOP)
        cp l
        ret z
        call tree_up
        or a
        jr z,tc_next
tc_stop:                                ; devolve PATHBUF a pasta inicial
        ld a,(CPTOP)
        ld l,a
        ld h,PATHBUF/256
        ld (hl),0
        ret

; A = atributos. Cria a pasta CPDST ou aproveita a existente. C=1 se falhou.
make_dir:
        ld b,a
        ld de,CPDST
        xor a
        ld c,F_CREATE
        call bdos
        or a
        ret z
        cp E_DIRX
        ret z
        jp ct_error

; Copia o arquivo do FIB para a pasta CPDST. C=1 se falhou (ja avisado).
copy_handle:
        ld hl,CPDST
        call append_name
        ret c
        ld hl,FIB+FIB_NAME
        call prog_item
        ld de,FIB
        ld a,1                          ; sem escrita
        ld c,F_HOPEN
        call bdos
        or a
        jp nz,ct_error
        ld a,b
        ld (CPHIN),a
        call create_dst
        cp E_SYSX                       ; nao se sobrescreve um arquivo de
        jr nz,ch_created                ; sistema: apaga antes
        ld de,CPDST
        ld c,F_ERASE
        call bdos
        call create_dst
ch_created:
        or a
        jr nz,ch_no_create
        ld a,b
        ld (CPHOUT),a
ch_loop:
        call xb_reset
ch_read:
        ld a,(CPHIN)
        ld b,a
        ld de,COPYBUF
        ld hl,COPYSZ
        ld c,F_HREAD
        call bdos
        cp E_EOF
        jr nz,ch_got
        ld hl,0
        jr ch_put
ch_got: or a
        jr nz,ch_fail
ch_put: call xb_put
        jr z,ch_read
ch_write:
        call xb_get                     ; HL = bytes do lote
        jr c,ch_more
        ld a,(CPHOUT)
        ld b,a
        ld de,COPYBUF
        ld c,F_HWRITE
        call bdos
        or a
        jr z,ch_write
        jr ch_fail
ch_more:
        ld a,(XB_EOF)
        or a
        jr z,ch_loop
        jr ch_eof
ch_fail:                                ; apaga o arquivo incompleto
        push af
        call close_out
        ld de,CPDST
        ld c,F_ERASE
        call bdos
        call close_in
        pop af
        jr ch_error
ch_eof:
        call close_out
        or a
        jr nz,ch_fail
        call close_in
        ld hl,CPDST
        call cut_name
        call prog_done
        or a
        ret
ch_no_create:
        push af
        call close_in
        pop af
ch_error:
        cp E_DKFUL
        jp nz,ct_error
        ld hl,s_full
        call show_msg
        scf
        ret

; Cria o arquivo CPDST com os atributos do FIB (somente leitura nao e
; repassado). A = erro, B = "handle".
create_dst:
        ld a,(FIB+FIB_ATTR)
        and ATTR_HIDDEN+ATTR_SYS
        ld b,a
        ld de,CPDST
        xor a
        ld c,F_CREATE
        jp bdos

close_in:
        ld a,(CPHIN)
        jr close_handle
close_out:
        ld a,(CPHOUT)
close_handle:
        ld b,a
        ld c,F_HCLOSE
        jp bdos
