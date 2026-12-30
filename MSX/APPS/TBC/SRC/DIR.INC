; ===========================================================================
; DIR.INC - Leitura e ordenacao de diretorios
; ===========================================================================

; IX = painel. Le o diretorio da unidade do painel e zera o cursor.
read_dir:
        xor a
        ld (ix+P_CNT),a
        ld (ix+P_CUR),a
        ld (ix+P_TOP),a
        ld (ix+P_FREE),a
        ld (ix+P_FREE+1),a
        ld a,(OSTYPE)
        cp OS_DOS2
        jr c,rd_fcb
        call read_fib
        jr rd_done
rd_fcb:
        ld hl,FCB1
        ld (hl),0
        ld de,FCB1+1
        ld bc,FCB_LEN-1
        ldir
        ld a,(ix+P_DRV)
        ld (FCB1),a
        ld hl,FCB1+1
        ld de,FCB1+2
        ld (hl),'?'
        ld bc,10
        ldir
        ld de,DMA
        ld c,F_SETDMA
        call bdos
        ld de,FCB1
        ld c,F_SFIRST
rd_l:   call bdos
        inc a
        jr z,rd_done
        call add_entry
        jr c,rd_done
        ld de,FCB1
        ld c,F_SNEXT
        jr rd_l
rd_done:
        call sort_entries
        ; espaco livre: clusters livres * setores por cluster / 2 (setor de 512 bytes)
        ld a,(ix+P_DRV)
        ld e,a
        ld c,F_ALLOC
        call bdos
        ld b,a
        srl b
        jr z,fr_half
        ld d,h
        ld e,l
        ld hl,0
fr_m:   add hl,de
        djnz fr_m
        jr fr_st
fr_half:
        srl h
        rr l
fr_st:  ld (ix+P_FREE),l
        ld (ix+P_FREE+1),h
        ret

; Copia a entrada encontrada (em DMA) para a tabela do painel IX.
; Retorna C=1 se a tabela esta cheia.
; MSX-DOS 1: DMA = byte 0 extra + entrada de diretorio
; (nome em +1, data em +25..26, tamanho em +29..32)
add_entry:
        ld a,(ix+P_CNT)
        cp MAXENT
        ccf
        ret c
        call entry_addr
        ex de,hl
        ld hl,DMA+1
        ld bc,11
        ldir
        ld hl,DMA+29
        ld c,4
        ldir
        xor a                           ; ENT_MARK
        ld (de),a
        inc de
        ld hl,DMA+25                    ; ENT_DATE
        ld c,2
        ldir
        inc (ix+P_CNT)
        or a
        ret

; Ordena as entradas do painel IX conforme P_SORT (insercao)
sort_entries:
        ld a,(ix+P_CNT)
        cp 2
        ret c
        ld a,1
        ld (SO_I),a
so_loop:
        ld a,(SO_I)
        call entry_addr
        ld de,TMPENT
        ld bc,ENT_SZ
        ldir
        ld a,(SO_I)
        ld (SO_J),a
so_inner:
        ld a,(SO_J)
        or a
        jr z,so_place
        dec a
        call entry_addr
        ld de,TMPENT
        call sort_after
        jr nc,so_place
        ld a,(SO_J)
        dec a
        call entry_addr
        push hl
        ld a,(SO_J)
        call entry_addr
        ex de,hl
        pop hl
        ld bc,ENT_SZ
        ldir
        ld hl,SO_J
        dec (hl)
        jr so_inner
so_place:
        ld a,(SO_J)
        call entry_addr
        ex de,hl
        ld hl,TMPENT
        ld bc,ENT_SZ
        ldir
        ld hl,SO_I
        inc (hl)
        ld a,(hl)
        cp (ix+P_CNT)
        jr c,so_loop
        ret

; 7: escolhe a ordem do painel ativo; repetir o criterio inverte o sentido
op_sort:
        ld hl,s_sort
        call modal_box
        call vputs
        ld d,12
        ld a,(PANWIDTH)
        sub 16
        ld e,a
        call gotoxy
        ld hl,s_cancel
        call vputs
os_key: call wait_key
        cp K_ESC
        jp z,draw_all
        and 0DFh                        ; maiuscula
        ld b,SORT_NAME
        cp 'N'
        jr z,os_set
        ld b,SORT_DATE
        cp 'D'
        jr z,os_set
        ld b,SORT_SIZE
        cp 'S'
        jr nz,os_key
os_set: ld ix,(ACTIVE)
        ld a,(ix+P_SORT)
        and SORT_REV-1
        cp b
        ld a,b
        jr nz,os_store
        ld a,(ix+P_SORT)
        xor SORT_REV
os_store:
        ld (ix+P_SORT),a
        call sort_entries
        xor a
        ld (ix+P_CUR),a
        ld (ix+P_TOP),a
        jp draw_all

; HL = entrada anterior, DE = entrada a inserir, IX = painel.
; C=1 se a anterior deve ficar depois. Preserva HL e DE.
; Empates de data ou tamanho sao decididos pelo nome.
; ".." vem sempre primeiro e os diretorios antes dos arquivos.
sort_after:
        ld a,(de)
        cp '.'
        scf
        ret z
        ld a,(hl)
        cp '.'
        ret z
        push hl
        push de
        ld bc,ENT_MARK
        add hl,bc
        ex de,hl
        add hl,bc
        ld a,(de)
        xor (hl)
        and ENT_DIR
        jr z,sa_same_kind
        ld a,(hl)                       ; so um deles e diretorio
        and ENT_DIR
        pop de
        pop hl
        ret z                           ; C=0: o diretorio ja esta antes
        scf
        ret
sa_same_kind:
        pop de
        pop hl
        push hl
        push de
        ld a,(ix+P_SORT)
        and SORT_REV-1
        jr z,sa_name
        dec a                           ; Z se o criterio e data
        ld bc,ENT_DATE+1                ; byte mais significativo do campo
        ld a,2
        jr z,sa_field
        ld bc,ENT_SIZE+3
        ld a,4
sa_field:
        add hl,bc
        ex de,hl
        add hl,bc
        ex de,hl
        ld b,a
sa_byte:
        ld a,(de)
        ld c,a
        ld a,(hl)
        cp c
        jr nz,sa_done                   ; C: anterior e menor (decrescente)
        dec hl
        dec de
        djnz sa_byte
        pop de
        pop hl
        push hl
        push de
sa_name:
        call cmp11
        ccf                             ; nomes sao unicos: C se anterior > nova
sa_done:
        pop de
        pop hl
        bit 7,(ix+P_SORT)               ; SORT_REV; BIT preserva o carry
        ret z
        ccf
        ret

; Compara 11 bytes (HL) com (DE). C se (HL)<(DE), Z se iguais.
cmp11:
        ld b,11
cm1:    ld a,(de)
        ld c,a
        ld a,(hl)
        cp c
        ret nz
        inc hl
        inc de
        djnz cm1
        ret

; IX = painel. Rele o diretorio mantendo (se possivel) cursor e rolagem.
reload_panel:
        ld b,(ix+P_CUR)
        ld c,(ix+P_TOP)
        push bc
        call read_dir
        pop bc
        ld a,(ix+P_CNT)
        or a
        ret z
        dec a
        cp b
        jr nc,rl1
        ld b,a
rl1:    ld (ix+P_CUR),b
        ld (ix+P_TOP),c
        jp scroll_fix

; Rele os dois paineis e redesenha a tela
reload_all:
        ld ix,PAN0
        call reload_panel
        ld ix,PAN1
        call reload_panel
        jp draw_all

; Reconhece /1 na linha de comando para sistemas com um unico drive fisico.
drive_config:
        ld a,(0080h)
        or a
        ret z
        ld b,a
        ld hl,0081h
dc_space:
        ld a,(hl)
        cp ' '
        jr nz,dc_option
        inc hl
        djnz dc_space
        ret
dc_option:
        cp '/'
        ret nz
        inc hl
        djnz dc_number
        ret
dc_number:
        ld a,(hl)
        cp '1'
        ret nz
        inc hl
        djnz dc_trailing
        jr dc_single
dc_trailing:
        ld a,(hl)
        cp ' '
        ret nz
        inc hl
        djnz dc_trailing
dc_single:
        ld a,1
        ld (ONE_DRIVE),a
        ret

; 1: avanca o painel ativo para a proxima unidade disponivel
op_drive:
        ld a,(ONE_DRIVE)
        or a
        jr nz,od_unavailable
        ld ix,(ACTIVE)
        ld c,F_LOGIN
        call bdos
        ld e,l
        ld d,(ix+P_DRV)
        ld b,8
od_l:   inc d
        ld a,d
        cp 9
        jr c,od1
        ld d,1
od1:    ld c,d
        ld a,e
od_s:   rrca
        dec c
        jr nz,od_s
        jr c,od_found
        djnz od_l
        jr od_unavailable
od_found:
        ld a,d
        cp (ix+P_DRV)
        jr z,od_unavailable
        ld (ix+P_DRV),d
        call panel_getcd
        call read_dir
        jp draw_panel
od_unavailable:
        ld hl,s_nodrive
        jp show_msg
