; ===========================================================================
; UI.INC - Desenho dos paineis, barra de teclas, mensagens e entrada de texto
; ===========================================================================

; --- Teclado ---------------------------------------------------------------
; Bloqueia ate uma tecla ser pressionada. Retorna A = codigo.
wait_key:
        ld c,F_DIRIO
        ld e,0FFh
        call bdos
        or a
        jr z,wait_key
        ret

; Chamada ao BDOS preservando IX (o BDOS do DOS 1 pode altera-lo).
bdos:
        push ix
        call BDOSV
        pop ix
        ret

; Chamada a BIOS (IX = endereco) via CALSLT
bios:
        ld iy,(EXPTBL-1)
        call CALSLT
        ei
        ret

; --- Painel ativo ----------------------------------------------------------
; Se IX e o painel ativo, INV = 80h; caso contrario INV = 0
active_inv:
        push ix
        pop hl
        ld de,(ACTIVE)
        or a
        sbc hl,de
        ld a,0
        jr nz,ai1
        ld a,80h
ai1:    ld (INV),a
        ret

; --- Desenho completo ------------------------------------------------------
draw_all:
        call draw_header
        ld ix,PAN0
        call draw_panel
        ld ix,PAN1
        call draw_panel
        jp draw_keybar

draw_header:
        xor a
        ld (INV),a
        ld d,a
        ld e,a
        call gotoxy
        ld a,(SCRWIDTH)
        add a,a                         ; linhas 0 e 1
        ld b,a
        ld a,' '
        call vfill
        ld d,0
        ld e,0
        call gotoxy
        ld hl,s_header
        call vputs
        ld a,' '
        call vputc
        ld a,(OSTYPE)
        ld b,a
        ld hl,s_osnames
        jr hd_next
hd_skip:
        ld a,(hl)
        inc hl
        or a
        jr nz,hd_skip
hd_next:
        djnz hd_skip
        call vputs
        ; KB livres entre a area reservada e o topo da TPA, mais a memoria
        ; auxiliar (mapper e MegaRAM).
        ld hl,(0006h)
        ld de,RAM_END
        or a
        sbc hl,de
        ld a,h
        srl a
        srl a
        ld e,a
        ld d,0
        ld hl,(EXT_BLOCKS)
        add hl,hl
        add hl,hl
        add hl,hl
        add hl,hl                       ; 16 KB por bloco
        add hl,de
        ld b,7                          ; "RAM: " + 1 digito + "K"
        ld de,10
        call ram_digit
        ld de,100
        call ram_digit
        ld de,1000
        call ram_digit
        ld de,10000
        call ram_digit
        ; "Nextor" em 40 colunas so deixa espaco para 9 caracteres
        ld de,s_ram
        ld a,(SCRWIDTH)
        cp 40
        jr nz,hd_ram
        ld a,(OSTYPE)
        cp OS_NEXTOR
        jr nz,hd_ram
        ld a,b
        cp 10
        jr c,hd_ram
        ld de,s_ram_short
        sub 3
        ld b,a
hd_ram: push de
        ld a,(SCRWIDTH)
        sub b
        ld e,a
        ld d,0
        push hl
        call gotoxy
        pop de
        pop hl
        push de
        call vputs
        pop hl
        call print_dec
        ld a,'K'
        jp vputc

; HL = valor, DE = limite decimal; aumenta B se o valor tem mais um digito.
ram_digit:
        push hl
        or a
        sbc hl,de
        pop hl
        ret c
        inc b
        ret

; IX = painel
draw_panel:
        xor a
        ld (INV),a
        ld d,PAN_TOP
        ld a,CH_TL
        ld c,CH_TR
        call draw_hline
        ld d,20
        ld a,CH_LT
        ld c,CH_RT
        call draw_hline
        ld d,22
        ld a,CH_BL
        ld c,CH_BR
        call draw_hline
        call draw_title
        ld d,PAN_ROW0-1
        call draw_gap
        call draw_path
        call draw_rows
        jp draw_info

; Caminho da pasta na linha em branco (vazia na raiz). Se nao couber, mostra o
; final precedido de '<'.
draw_path:
        ld l,(ix+P_PATH)
        ld h,(ix+P_PATH+1)
        ld a,(hl)
        or a
        ret z
        push hl
        ld b,0
pt_len: ld a,(hl)
        or a
        jr z,pt_end
        inc hl
        inc b
        jr pt_len
pt_end: ld d,PAN_ROW0-1
        ld e,(ix+P_X)
        inc e
        call gotoxy                     ; altera HL
        pop hl
        ld a,(PANWIDTH)
        sub 3                           ; bordas e o caractere inicial
        ld c,a
        ld a,b
        sub c                           ; excesso
        ld e,K_BSLASH
        jr c,pt_out
        jr z,pt_out
        ld c,a
        ld b,0
        add hl,bc
        ld e,'<'
pt_out: ld a,e
        call vputc
        jp vputs

; D = linha: somente as bordas laterais
draw_gap:
        ld a,CH_V
        ld c,a
        ld b,' '
        jr dh_line

; D = linha, A = canto esquerdo, C = canto direito
draw_hline:
        ld b,CH_H
dh_line:
        push af
        ld e,(ix+P_X)
        call gotoxy
        pop af
        call vputc
        ld h,b                          ; caractere de preenchimento
        ld a,(PANWIDTH)
        sub 2
        ld b,a
        ld a,h
        call vfill
        ld a,c
        jp vputc

; Borda superior: ordem do painel junto ao canto esquerdo e unidade junto ao
; canto direito (invertida se o painel esta ativo)
draw_title:
        ld d,PAN_TOP
        ld e,(ix+P_X)
        inc e
        call gotoxy
        ld a,' '
        call vputc
        ld a,(ix+P_SORT)
        rlca                            ; criterio * 2 + SORT_REV
        ld l,a
        ld h,0
        ld e,l
        ld d,h
        add hl,hl
        add hl,hl
        add hl,hl
        add hl,de                       ; * 9 (tamanho de cada rotulo)
        ld de,s_order
        add hl,de
        call vputs
        ld a,' '
        call vputc
        ld d,PAN_TOP
        ld a,(PANWIDTH)
        add a,(ix+P_X)
        sub 5
        ld e,a
        call gotoxy
        call active_inv
        ld a,' '
        call vputc
        ld a,(ix+P_DRV)
        add a,'A'-1
        call vputc
        ld a,':'
        call vputc
        ld a,' '
        call vputc
        xor a
        ld (INV),a
        ret

; Redesenha as linhas de arquivos
draw_rows:
        ld b,0
dp_l:   push bc
        ld a,b
        call draw_row
        pop bc
        inc b
        ld a,b
        cp PAN_ROWS
        jr c,dp_l
        ret

; A = indice da linha (0..PAN_ROWS-1)
draw_row:
        ld (CURROW),a
        add a,PAN_ROW0
        ld d,a
        ld e,(ix+P_X)
        call gotoxy
        xor a
        ld (INV),a
        ld a,CH_V
        call vputc
        ld a,(CURROW)
        add a,(ix+P_TOP)
        ld c,a
        cp (ix+P_CNT)
        jr nc,dr_blank
        cp (ix+P_CUR)
        jr nz,dr_norm
        call active_inv
dr_norm:
        ld a,c
        call entry_addr
        call print_entry
        jr dr_end
dr_blank:
        ld a,(PANWIDTH)
        sub 2
        ld b,a
        ld a,' '
        call vfill
dr_end: xor a
        ld (INV),a
        ld a,CH_V
        jp vputc

; HL = entrada -> imprime nome, data e tamanho, preenchendo a largura do painel
print_entry:
        push hl
        ld b,8
pe1:    ld a,(hl)
        call vputc
        inc hl
        djnz pe1
        ld a,(hl)
        cp ' '
        ld a,'.'
        jr nz,pe2
        ld a,' '
pe2:    call vputc
        ld b,3
pe3:    ld a,(hl)
        call vputc
        inc hl
        djnz pe3
        pop de                          ; DE = entrada
        ld hl,ENT_MARK
        add hl,de
        ld a,(hl)
        and 1
        ld a,'*'
        jr nz,pe_mark
        ld a,' '
pe_mark:
        call vputc
        ld a,(PANWIDTH)
        cp 20
        jr z,pe_size
        ; 80 colunas: 6 espacos + data (8) + 6 espacos
        ld a,' '
        ld b,6
        call vfill
        push de
        ld hl,ENT_DATE
        add hl,de
        ld e,(hl)
        inc hl
        ld d,(hl)
        call print_date
        pop de
        ld a,' '
        ld b,6
        call vfill
pe_size:
        ld hl,ENT_MARK
        add hl,de
        bit 1,(hl)                      ; ENT_DIR
        ld hl,s_dirtag
        jp nz,vputs
        ld hl,ENT_SIZE
        add hl,de
        ; tamanho em KB = (tam + 1023) >> 10
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld c,(hl)
        inc hl
        ld b,(hl)
        ld hl,03FFh
        add hl,de
        jr nc,pe4
        inc bc
pe4:    ld a,h
        srl a
        srl a
        ld h,b
        ld l,c
        add hl,hl
        add hl,hl
        add hl,hl
        add hl,hl
        add hl,hl
        add hl,hl
        or l
        ld l,a
        ld de,10000
        push hl
        or a
        sbc hl,de
        pop hl
        jr c,pe5
        ld hl,9999
pe5:    call num4
        ld a,'K'
        jp vputc

; DE = data DOS -> DD/MM/AA. Preserva DE.
; bits 0-4 = dia, 5-8 = mes, 9-15 = ano - 1980
print_date:
        ld a,e
        and 1Fh
        call print_2dig
        ld a,'/'
        call vputc
        ld a,d
        rra                             ; bit alto do mes -> carry
        ld a,e
        rra
        rrca
        rrca
        rrca
        rrca
        and 0Fh
        call print_2dig
        ld a,'/'
        call vputc
        ld a,d
        srl a
        add a,80                        ; dois ultimos digitos de 1980+ano
pd_year:
        cp 100
        jr c,print_2dig
        sub 100
        jr pd_year

; A = 0..99 -> dois digitos. Altera BC.
print_2dig:
        ld b,'0'-1
p2d_l:  inc b
        sub 10
        jr nc,p2d_l
        add a,'0'+10
        ld c,a
        ld a,b
        call vputc
        ld a,c
        jp vputc

; Linha de informacao do painel: "N files FFFFK"
draw_info:
        xor a
        ld (INV),a
        ld d,21
        ld e,(ix+P_X)
        call gotoxy
        ld a,CH_V
        call vputc
        ld a,(PANWIDTH)
        sub 2
        ld b,a
        ld a,' '
        call vfill
        ld a,CH_V
        call vputc
        ld d,21
        ld a,(ix+P_X)
        inc a
        ld e,a
        call gotoxy
        call count_files
        call print_dec
        ld hl,s_files
        call vputs
        ld l,(ix+P_FREE)
        ld h,(ix+P_FREE+1)
        call print_dec
        ld a,'K'
        jp vputc

; IX = painel. HL = quantidade de entradas que nao sao diretorios.
count_files:
        ld l,(ix+P_ENT)
        ld h,(ix+P_ENT+1)
        ld de,ENT_MARK
        add hl,de
        ld de,ENT_SZ
        ld c,0
        ld a,(ix+P_CNT)
        or a
        jr z,cf_done
        ld b,a
cf_l:   bit 1,(hl)                      ; ENT_DIR
        jr nz,cf_skip
        inc c
cf_skip:
        add hl,de
        djnz cf_l
cf_done:
        ld l,c
        ld h,0
        ret

; A = indice -> HL = endereco da entrada no painel IX
entry_addr:
        ld l,a
        ld h,0
        ld e,l
        ld d,h
        add hl,hl
        add hl,hl
        add hl,hl
        add hl,de                       ; indice * 9
        add hl,hl                       ; indice * ENT_SZ (18)
        ld e,(ix+P_ENT)
        ld d,(ix+P_ENT+1)
        add hl,de
        ret

; HL = entrada sob o cursor do painel IX
cur_entry:
        ld a,(ix+P_CUR)
        jp entry_addr

; Ajusta P_TOP para manter o cursor visivel
scroll_fix:
        ld a,(ix+P_CUR)
        cp (ix+P_TOP)
        jr nc,sf1
        ld (ix+P_TOP),a
        ret
sf1:    sub PAN_ROWS-1
        ret c
        cp (ix+P_TOP)
        ret c
        ret z
        ld (ix+P_TOP),a
        ret

; --- Barra de teclas (linha 23) --------------------------------------------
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
        ld e,0
        call gotoxy
        ld hl,keybar
        ld a,(SCRWIDTH)
        cp 40
        jr nz,kb_l
        ld a,(OSTYPE)
        cp OS_DOS2
        jr c,kb_l
        ld hl,keybar40                  ; com MkDir so cabem rotulos curtos
kb_l:   ld a,(OSTYPE)
        cp OS_DOS2
        jr nc,kb_item
        push hl                         ; DOS 1: salta o item MkDir
        ld de,keybar_mkdir
        or a
        sbc hl,de
        pop hl
        jr nz,kb_item
        ld hl,keybar_quit
kb_item:
        ld a,(hl)
        inc a
        ret z
        xor a
        ld (INV),a
        call vputs
        ld a,80h
        ld (INV),a
        call vputs
        xor a
        ld (INV),a
        ; em 40 colunas nao ha espaco para separar os itens
        ld a,(SCRWIDTH)
        cp 40
        jr z,kb_l
        ld a,' '
        call vputc
        jr kb_l

; --- Barra do visualizador -------------------------------------------------
msg_line:
        ld a,80h
        ld (INV),a
        ld d,23
        ld e,0
        call gotoxy
        ld a,(SCRWIDTH)
        ld b,a
        ld a,' '
        call vfill
        ld d,23
        ld e,0
        jp gotoxy

; --- Dialogos modais -------------------------------------------------------
; Moldura de 36 colunas, linhas 9..13. Preserva HL (texto do dialogo).
modal_box:
        push hl
        xor a
        ld (INV),a
        ld (PROG_SHOWN),a               ; outra caixa cobre a de progresso
        ld d,9
        ld a,(PANWIDTH)
        sub 18
        ld e,a
        call gotoxy
        ld a,CH_TL
        call vputc
        ld a,CH_H
        ld b,34
        call vfill
        ld a,CH_TR
        call vputc
        ld d,10
modal_rows:
        ld a,(PANWIDTH)
        sub 18
        ld e,a
        call gotoxy
        ld a,CH_V
        call vputc
        ld a,' '
        ld b,34
        call vfill
        ld a,CH_V
        call vputc
        inc d
        ld a,d
        cp 13
        jr nz,modal_rows
        ld a,(PANWIDTH)
        sub 18
        ld e,a
        call gotoxy
        ld a,CH_BL
        call vputc
        ld a,CH_H
        ld b,34
        call vfill
        ld a,CH_BR
        call vputc
        ld d,10
        ld a,(PANWIDTH)
        sub 16
        ld e,a
        call gotoxy
        pop hl
        ret

; HL = texto. Mostra uma mensagem e espera uma tecla.
show_msg:
        call modal_box
        call vputs
        ld d,12
        ld a,(PANWIDTH)
        sub 16
        ld e,a
        call gotoxy
        ld hl,s_press
        call vputs
        call wait_key
        jp draw_all

; HL = pergunta. Retorna Z se o usuario respondeu Y.
ask_yn:
        call modal_box
        call vputs
yn_wait:                                ; entrada com a caixa ja preenchida
        ld d,12
        ld a,(PANWIDTH)
        sub 16
        ld e,a
        call gotoxy
        ld hl,s_yn
        call vputs
ay_l:   call wait_key
        cp K_ESC
        jr z,ay_n
        and 0DFh
        cp 'Y'
        jr z,ay_y
        cp 'N'
        jr nz,ay_l
ay_n:   call draw_all
        or 1
        ret
ay_y:   call draw_all
        xor a
        ret

; --- Janela de progresso (copiar e apagar varios itens) --------------------
; Caixa modal com titulo e "feitos/total", o nome do item atual e a barra.
; So aparece quando ha 2 itens ou mais.

; HL = titulo. Zera os contadores.
prog_begin:
        ld (PROG_TITLE),hl
        ld hl,0
        ld (PROG_TOTAL),hl
        ld (PROG_DONE),hl
        xor a
        ld (PROG_SHOWN),a
        ret

prog_add:
        ld hl,(PROG_TOTAL)
        inc hl
        ld (PROG_TOTAL),hl
        ret

; Aviso enquanto o conteudo das pastas e contado.
prog_counting:
        ld hl,(PROG_TITLE)
        call modal_box
        call vputs
        ld d,11
        ld a,(PANWIDTH)
        sub 16
        ld e,a
        call gotoxy
        ld hl,s_counting
        jp vputs

; HL = nome de 11 bytes do proximo item.
prog_fcb_item:
        ld de,INBUF
        call name_to_str
        ld hl,INBUF
; HL = "NOME.EXT",0 do proximo item.
prog_item:
        ld (PROG_NAME),hl
prog_draw:
        ld hl,(PROG_TOTAL)
        ld de,2
        or a
        sbc hl,de
        ret c
        ld a,(PROG_SHOWN)
        or a
        jr nz,pg_count
        ld hl,(PROG_TITLE)
        call modal_box
        call vputs
        ld a,1
        ld (PROG_SHOWN),a
pg_count:
        xor a
        ld (INV),a
        ld d,10
        ld a,(PANWIDTH)
        add a,4
        ld e,a
        call prog_field
        ld hl,(PROG_DONE)
        call print_dec
        ld a,'/'
        call vputc
        ld hl,(PROG_TOTAL)
        call print_dec
        ld d,11
        ld a,(PANWIDTH)
        sub 16
        ld e,a
        call prog_field
        ld hl,(PROG_NAME)
        call vputs
        ld b,PROG_CELLS
        call prog_scale
        ld c,a                          ; celulas preenchidas
        ld d,12
        ld a,(PANWIDTH)
        sub 16
        ld e,a
        call gotoxy
        ld a,c
        or a
        jr z,pg_rest                    ; vfill com B=0 escreveria 256
        ld b,a
        ld a,80h                        ; espaco invertido = bloco cheio
        ld (INV),a
        ld a,' '
        call vfill
        xor a
        ld (INV),a
pg_rest:
        ld a,PROG_CELLS
        sub c
        jr z,pg_percent
        ld b,a
        ld a,'.'
        call vfill
pg_percent:
        ld a,' '
        call vputc
        ld b,100
        call prog_scale
        ld l,a
        ld h,0
        call print_dec
        ld a,'%'
        jp vputc

; D = linha, E = coluna: limpa 12 colunas e volta ao inicio delas.
prog_field:
        call gotoxy
        ld b,12
        ld a,' '
        call vfill
        jp gotoxy

; Conclui o item atual e atualiza a janela.
prog_done:
        ld a,(PROG_HOLD)
        or a
        jp nz,prog_draw
        ld hl,(PROG_DONE)
        ld de,(PROG_TOTAL)
        or a
        sbc hl,de
        add hl,de
        jp nc,prog_draw                 ; nunca passa do total
        inc hl
        ld (PROG_DONE),hl
        jp prog_draw

; B = escala (1..255) -> A = PROG_DONE * B / PROG_TOTAL, sem estourar 16 bits
prog_scale:
        ld hl,0                         ; resto
        ld c,0                          ; quociente
pg_scale:
        ld de,(PROG_DONE)
        add hl,de
        ld de,(PROG_TOTAL)
        jr c,pg_over
        sbc hl,de
        jr nc,pg_one
        add hl,de
        jr pg_step
pg_over:
        or a
        sbc hl,de
pg_one: inc c
pg_step:
        djnz pg_scale
        ld a,c
        ret

; HL = prompt. Edita INBUF (ate 12 caracteres, maiusculas).
; Retorna C=1 se cancelado (ESC).
input_line:
        ld (ILPROMPT),hl
        xor a
        ld (INLEN),a
        ld (INBUF),a
il_draw:
        call modal_box
        ld hl,(ILPROMPT)
        call vputs
        ld hl,INBUF
        call vputs
        ld a,'_'
        call vputc
        ld d,12
        ld a,(PANWIDTH)
        sub 16
        ld e,a
        call gotoxy
        ld hl,s_edit
        call vputs
        call wait_key
        cp K_ENTER
        jr z,il_ok
        cp K_ESC
        jr z,il_esc
        cp K_BS
        jr z,il_bs
        cp 7Fh
        jr z,il_bs
        cp 32
        jr c,il_draw
        cp 127
        jr nc,il_draw
        ld b,a
        ld a,(INLEN)
        cp 12
        jr nc,il_draw
        ld a,b
        cp 'a'
        jr c,il_st
        cp 'z'+1
        jr nc,il_st
        sub 20h
il_st:  ld c,a
        ld a,(INLEN)
        ld e,a
        ld d,0
        ld hl,INBUF
        add hl,de
        ld (hl),c
        inc hl
        ld (hl),0
        inc a
        ld (INLEN),a
        jr il_draw
il_bs:  ld a,(INLEN)
        or a
        jr z,il_draw
        dec a
        ld (INLEN),a
        ld e,a
        ld d,0
        ld hl,INBUF
        add hl,de
        ld (hl),0
        jr il_draw
il_ok:  call draw_all
        or a
        ret
il_esc: call draw_all
        scf
        ret
