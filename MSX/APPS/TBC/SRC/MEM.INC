; ===========================================================================
; MEM.INC - Memory Mapper e MegaRAM como memoria auxiliar
;
; A memoria e uma sequencia de blocos de 16 KB (EXT_TAB: slot e numero),
; acessada pela pagina 1 (4000h-7FFFh), onde o TBC nao tem codigo, dados nem
; pilha. Nenhuma chamada ao BDOS e feita com a pagina 1 trocada.
; ===========================================================================

; Detecta e reserva a memoria auxiliar. Chamar depois de detect_os.
mem_init:
        ld hl,EXT_VARS
        ld de,EXT_VARS+1
        ld bc,RAM_END-EXT_VARS-1
        ld (hl),0
        ldir
        call map_system
        xor a
mi_prim:
        ld (PRB_SLOT),a
        ld e,a
        ld d,0
        ld hl,EXPTBL
        add hl,de
        bit 7,(hl)
        jr z,mi_one
        set 7,a
        ld (PRB_SLOT),a
mi_sub: call probe_slot
        ld a,(PRB_SLOT)
        add a,4                         ; proximo subslot
        ld (PRB_SLOT),a
        bit 4,a
        jr z,mi_sub
        jr mi_next
mi_one: call probe_slot
mi_next:
        ld a,(PRB_SLOT)
        and 3
        inc a
        cp 4
        jr c,mi_prim
        ld a,(RAMAD1)
        ld hl,4000h
        call ENASLT
        ei
        in a,(MEGA_PORT+1)              ; MegaRAM Disk: volta a mostrar a ROM
        ld hl,(EXT_BLOCKS)
        add hl,hl
        add hl,hl
        ld (EXT_CHUNKS),hl
        ret

; Se o sistema tem rotinas de mapper (DOS 2, Nextor e tambem o turbo R em modo
; DOS 1), so elas sabem quais segmentos estao livres em cada mapper. Sao alocados
; como segmentos de usuario, que o DOS 2 libera quando o programa termina.
map_system:
        ld a,(HOKVLD)
        rrca
        ret nc
        ld hl,0
        xor a
        ld de,0402h                     ; tabela de rotinas da mapper
        call EXTBIO
        ld a,h
        or l
        ret z
        ld (MAP_JUMP),hl
        ld hl,0
        xor a
        ld de,0401h                     ; tabela das mappers: 8 bytes por slot
        call EXTBIO
md_slot:
        ld a,(hl)
        or a
        jr z,md_end
        ld (PRB_SLOT),a
        push hl
md_alloc:
        ld a,(PRB_SLOT)
        ld b,a                          ; somente deste slot
        xor a                           ; segmento de usuario
        ld hl,MAP_ALL_SEG
        call map_call
        jr c,md_full
        ld e,a
        ld a,(PRB_SLOT)
        call add_block
        jr md_alloc
md_full:
        pop hl
        ld de,8
        add hl,de
        jr md_slot
md_end:
        ; O DOS 1 nao libera segmentos ao sair: sao devolvidos ja, pois ninguem
        ; mais aloca enquanto o TBC esta em execucao.
        ld a,(OSTYPE)
        cp OS_DOS2
        ret nc
        ld bc,(EXT_BLOCKS)
        ld hl,EXT_TAB
md_free:
        ld a,b
        or c
        ret z
        push bc
        ld b,(hl)
        inc hl
        ld a,(hl)
        inc hl
        push hl
        ld hl,MAP_FRE_SEG
        call map_call
        pop hl
        pop bc
        dec bc
        jr md_free

; HL = deslocamento na tabela de rotinas da mapper
map_call:
        push de
        ld de,(MAP_JUMP)
        add hl,de
        pop de
        jp (hl)

; Examina o slot PRB_SLOT. Deixa as interrupcoes desligadas.
probe_slot:
        ld a,(PRB_SLOT)
        ld hl,4000h
        call ENASLT
        ld a,(RAMAD1)
        ld hl,PRB_SLOT
        cp (hl)
        jr z,ps_probe
        ld hl,(4000h)
        ld de,4241h                     ; "AB": ROM de cartucho ou interface
        or a
        sbc hl,de
        ret z
ps_probe:
        call probe_mega
        ret c
        ld hl,(MAP_JUMP)
        ld a,h
        or l
        ret nz                          ; as mappers ja vieram do sistema
        jp probe_mapper

; A MegaRAM so grava no modo de escrita (IN 8Eh); no modo de troca de paginas
; (OUT 8Eh) uma gravacao apenas escolhe a pagina. C=1 se e uma MegaRAM.
probe_mega:
        out (MEGA_PORT),a
        ld hl,4000h
        ld d,(hl)
        ld (hl),0                       ; MegaRAM: escolhe a pagina 0
        in a,(MEGA_PORT)
        ld e,(hl)
        ld a,e
        cpl
        or a
        jr nz,pg_test
        ld a,55h
pg_test:
        ld b,a
        ld (hl),b
        out (MEGA_PORT),a
        ld (hl),0                       ; MegaRAM: o dado fica; RAM: vira 0
        ld a,(hl)
        cp b
        jr z,pg_found
        ld (hl),d                       ; nao e MegaRAM
        or a
        ret
pg_found:
        in a,(MEGA_PORT)
        ld (hl),e
        ld hl,sel_mega
        call count_blocks               ; DE = paginas de 8 KB
        out (MEGA_PORT),a
        srl d
        rr e                            ; duas paginas por bloco
        ex de,hl
        ld de,0
        ld a,(PRB_SLOT)
        or EXT_MEGA
        call add_range
        scf
        ret

; Sem rotinas de mapper no sistema: mapper interna ou externa. RAM comum repete
; o mesmo segmento.
probe_mapper:
        ld hl,sel_map
        call count_blocks               ; DE = segmentos
        ld a,2
        out (MAP_P1),a                  ; segmento da pagina 1 no DOS 1
        ld a,d
        or a
        jr nz,pb_add
        ld a,e
        cp 2
        ret c
pb_add: push de
        ld a,(PRB_SLOT)
        ld hl,RAMAD0
        ld bc,4
        cpir
        ld de,0
        jr nz,pb_range
        ld e,4                          ; 0 a 3 sao a memoria do DOS
pb_range:
        pop hl
        ld a,(PRB_SLOT)
        jp add_range

; Conta os blocos distintos que o seletor poe em 4000h, preservando o conteudo.
; HL = seletor (C = bloco). Retorna DE = quantidade. Usa COPYBUF.
count_blocks:
        ld (cb_sel+1),hl
        ld c,255
cb_save:
        call cb_sel
        ld a,(4000h)
        ld hl,COPYBUF
        ld b,0
        add hl,bc
        ld (hl),a
        ld a,c
        dec c
        or a
        jr nz,cb_save
        ld c,255
cb_mark:                                ; de cima para baixo: vale o menor
        call cb_sel
        ld a,c
        ld (4000h),a
        dec c
        or a
        jr nz,cb_mark
        ld c,0
        ld de,0
cb_count:
        call cb_sel
        ld a,(4000h)
        cp c
        jr nz,cb_restore
        inc de
        inc c
        jr nz,cb_count
cb_restore:
        ld c,0
cb_back:
        call cb_sel
        ld hl,COPYBUF
        ld b,0
        add hl,bc
        ld a,(hl)
        ld (4000h),a
        inc c
        jr nz,cb_back
        ret
cb_sel: jp 0

; C = pagina de 8 KB em 4000h; deixa a MegaRAM no modo de escrita.
sel_mega:
        out (MEGA_PORT),a
        ld a,c
        ld (4000h),a
        in a,(MEGA_PORT)
        ret

sel_map:
        ld a,c
        out (MAP_P1),a
        ret

; A = slot, DE = primeiro numero, HL = fim (exclusivo)
add_range:
        ld b,a
ar_l:   push hl
        or a
        sbc hl,de
        pop hl
        ret z
        ret c
        ld a,b
        call add_block
        inc de
        jr ar_l

; A = slot, E = numero do bloco. Preserva BC, DE e HL.
add_block:
        push hl
        push bc
        ld b,a
        ld hl,(EXT_BLOCKS)
        ld a,h
        cp EXT_MAX/256
        jr nc,ab_end
        inc hl
        ld (EXT_BLOCKS),hl
        dec hl
        add hl,hl
        push de
        ld de,EXT_TAB
        add hl,de
        pop de
        ld (hl),b
        inc hl
        ld (hl),e
ab_end: pop bc
        pop hl
        ret

; --- Transferencias --------------------------------------------------------
; HL = RAM (fora da pagina 1), BC = bytes, EXTPOS = posicao de 24 bits, que
; avanca. Sem memoria auxiliar nada e feito: os dados ficam onde estao.
ext_store:
        ld a,1
        jr ext_xfer
ext_load:
        xor a
ext_xfer:
        ld (XF_STORE),a
        ld (XF_ADDR),hl
        ld (XF_LEN),bc
        ld hl,(EXT_BLOCKS)
        ld a,h
        or l
        ret z
        push ix
xf_loop:
        ld hl,(XF_LEN)
        ld a,h
        or l
        jr z,xf_done
        ; n = o que falta, sem passar do fim de uma pagina de 8 KB
        ld bc,(EXTPOS)
        ld a,b
        and 1Fh
        ld b,a
        ld hl,2000h
        or a
        sbc hl,bc
        ld bc,(XF_LEN)
        or a
        sbc hl,bc
        add hl,bc                       ; preserva o carry da comparacao
        jr c,xf_n
        ld h,b
        ld l,c
xf_n:   ld (XF_N),hl
        ; bloco = posicao / 16 KB
        ld a,(EXTPOS+2)
        ld l,a
        ld h,0
        add hl,hl
        add hl,hl
        ld a,(EXTPOS+1)
        rlca
        rlca
        and 3
        or l
        ld l,a
        add hl,hl
        ld bc,EXT_TAB
        add hl,bc
        ld a,(hl)
        ld (XF_SLOT),a
        inc hl
        ld a,(hl)
        ld (XF_NUM),a
        call xf_map                     ; HL = endereco na janela
        ld de,(XF_ADDR)
        ld bc,(XF_N)
        ld a,(XF_STORE)
        or a
        jr z,xf_copy
        ex de,hl
xf_copy:
        ldir
        call xf_unmap
        ld de,(XF_N)
        ld hl,(XF_ADDR)
        add hl,de
        ld (XF_ADDR),hl
        ld hl,(XF_LEN)
        or a
        sbc hl,de
        ld (XF_LEN),hl
        ld hl,(EXTPOS)
        add hl,de
        ld (EXTPOS),hl
        jr nc,xf_loop
        ld hl,EXTPOS+2
        inc (hl)
        jr xf_loop
xf_done:
        pop ix
        ret

; Poe o bloco XF_SLOT/XF_NUM na pagina 1. HL = endereco de EXTPOS na janela.
xf_map:
        ld a,(XF_SLOT)
        and 0FFh-EXT_MEGA
        ld hl,RAMAD1
        cp (hl)
        jr z,xm_sel
        ld hl,4000h
        call ENASLT
        ei
xm_sel: ld a,(XF_SLOT)
        and EXT_MEGA
        jr z,xm_mapper
        ld a,(EXTPOS+1)
        rlca
        rlca
        rlca
        and 1                           ; qual das duas paginas do bloco
        ld c,a
        ld a,(XF_NUM)
        add a,a
        add a,c
        ld c,a
        call sel_mega
        ld hl,(EXTPOS)
        ld a,h
        and 1Fh
        or 40h
        ld h,a
        ret
xm_mapper:
        ld hl,(MAP_JUMP)
        ld a,h
        or l
        jr z,xm_direct
        ld hl,MAP_GET_P1
        call map_call
        ld (XF_SEG),a
        ld a,(XF_NUM)
        ld hl,MAP_PUT_P1
        call map_call
        jr xm_addr
xm_direct:
        ld a,(XF_NUM)
        out (MAP_P1),a
xm_addr:
        ld hl,(EXTPOS)
        ld a,h
        and 3Fh
        or 40h
        ld h,a
        ret

; Devolve a pagina 1 a memoria do DOS.
xf_unmap:
        ld a,(XF_SLOT)
        and EXT_MEGA
        jr z,xu_mapper
        out (MEGA_PORT),a               ; protege a MegaRAM contra escrita
        jr xu_slot
xu_mapper:
        ld hl,(MAP_JUMP)
        ld a,h
        or l
        jr z,xu_direct
        ld a,(XF_SEG)
        ld hl,MAP_PUT_P1
        call map_call
        jr xu_slot
xu_direct:
        ld a,2
        out (MAP_P1),a
xu_slot:
        ld a,(XF_SLOT)
        and 0FFh-EXT_MEGA
        ld hl,RAMAD1
        cp (hl)
        ret z
        ld a,(hl)
        ld hl,4000h
        call ENASLT
        ei
        ret

; HL = indice de um lote de 4 KB -> EXTPOS. Preserva HL.
chunk_pos:
        push hl
        xor a
        ld (EXTPOS),a
        add hl,hl
        add hl,hl
        add hl,hl
        add hl,hl
        ld (EXTPOS+1),hl
        pop hl
        ret

; --- Copia em lotes ----------------------------------------------------------
; A origem enche a memoria auxiliar antes de o destino ser gravado. Sem ela,
; cabe um unico lote, o proprio COPYBUF.
xb_reset:
        ld hl,0
        ld (XB_N),hl
        ld (XB_I),hl
        xor a
        ld (XB_EOF),a
        ret

; HL = bytes lidos em COPYBUF (menos de COPYSZ: fim do arquivo).
; Z se cabe mais um lote.
xb_put:
        ld a,h
        or l
        jr z,xp_eof
        ld (XB_LAST),hl
        ld b,h
        ld c,l
        ld hl,(XB_N)
        call chunk_pos
        inc hl
        ld (XB_N),hl
        ld hl,COPYBUF
        call ext_store
        ld a,(XB_LAST+1)
        cp COPYSZ/256
        jr nz,xp_eof
        ld hl,(XB_N)
        ld de,(EXT_CHUNKS)
        or a
        sbc hl,de
        jr nc,xp_full
        xor a
        ret
xp_eof: ld a,1
        ld (XB_EOF),a
xp_full:
        or 1
        ret

; Traz o proximo lote para COPYBUF. HL = bytes; C=1 se nao ha mais.
xb_get:
        ld hl,(XB_I)
        ld de,(XB_N)
        or a
        sbc hl,de
        ccf
        ret c
        add hl,de
        call chunk_pos
        inc hl
        ld (XB_I),hl
        or a
        sbc hl,de
        ld hl,COPYSZ
        jr nz,xg_load
        ld hl,(XB_LAST)
xg_load:
        push hl
        ld b,h
        ld c,l
        ld hl,COPYBUF
        call ext_load
        pop hl
        or a
        ret
