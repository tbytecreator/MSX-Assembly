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
sp_l:   ld a,(de)
        cp (hl)
        ret nz
        inc hl
        inc de
        or a
        jr nz,sp_l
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
