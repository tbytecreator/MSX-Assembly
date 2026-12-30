; ===========================================================================
; DEFS.INC - Constantes, mapa de memoria e estruturas do TBC
; ===========================================================================

; --- MSX-DOS 1 (BDOS) ------------------------------------------------------
BDOSV       equ 0005h       ; ponto de entrada do BDOS
F_DIRIO     equ 06h         ; E=0FFh: le tecla sem eco (A=0 se nao ha tecla)
F_PRSTR     equ 09h
F_SELDSK    equ 0Eh
F_OPEN      equ 0Fh
F_CLOSE     equ 10h
F_SFIRST    equ 11h
F_SNEXT     equ 12h
F_DELETE    equ 13h
F_MAKE      equ 16h
F_RENAME    equ 17h
F_LOGIN     equ 18h
F_CURDRV    equ 19h
F_SETDMA    equ 1Ah
F_ALLOC     equ 1Bh
F_WRBLK     equ 26h
F_RDBLK     equ 27h

; --- MSX-DOS 2 / Nextor (nao existem no DOS 1) -----------------------------
F_FFIRST    equ 40h         ; IX = FIB
F_FNEXT     equ 41h
F_HOPEN     equ 43h         ; funcoes por "handle" (B)
F_CREATE    equ 44h
F_HCLOSE    equ 45h
F_HREAD     equ 48h
F_HWRITE    equ 49h
F_ERASE     equ 4Dh         ; apaga arquivo ou pasta vazia (caminho ou FIB)
F_ATTR      equ 50h
F_GETCD     equ 59h
F_CHDIR     equ 5Ah
F_EXPLAIN   equ 66h
F_DOSVER    equ 6Fh
ATTR_RO     equ 01h
ATTR_HIDDEN equ 02h
ATTR_SYS    equ 04h
ATTR_DIR    equ 10h
ATTR_ALL    equ 16h         ; busca: inclui ocultos, de sistema e pastas
E_PLONG     equ 0D8h        ; erro: caminho longo demais
E_NOFIL     equ 0D7h        ; erro: nenhuma outra entrada
E_DKFUL     equ 0D4h        ; erro: disco cheio
E_SYSX      equ 0CDh        ; erro: ja existe um arquivo de sistema
E_DIRX      equ 0CCh        ; erro: a pasta ja existe
E_EOF       equ 0C7h        ; erro: fim do arquivo
RM_MAXPATH  equ 63          ; limite para descer mais um nivel ao apagar pastas
CP_MAXPATH  equ 66          ; "X:\" + 63, na copia de pastas

; Deslocamentos no File Info Block (FIB, 64 bytes)
FIB_NAME    equ 1           ; "NOME.EXT",0
FIB_ATTR    equ 14
FIB_DATE    equ 17
FIB_SIZE    equ 21

; Sistema detectado (OSTYPE)
OS_DOS1     equ 1
OS_DOS2     equ 2
OS_NEXTOR   equ 3

; Deslocamentos no COMMAND.COM 1.11 do MSX-DOS 1 (base = (0007h)-14h).
CMD_SIG     equ 0086h
CMD_BAT     equ 02EDh       ; registra o lote no FCB de comando
CMD_COM     equ 033Fh       ; carrega o programa do FCB de comando
CMD_LINE_N  equ 114Fh       ; tamanho da linha de comando
CMD_LINE    equ 1150h       ; linha de comando (terminada em CR)
CMD_FCB     equ 120Ah       ; FCB de comando (resultado da abertura)
CMD_MAX     equ 12CEh       ; limite superior do programa

; --- BIOS / variaveis de sistema -------------------------------------------
CALSLT      equ 001Ch       ; chamada inter-slot (existe na pagina 0 do DOS)
RDSLT       equ 000Ch
ENASLT      equ 0024h       ; troca o slot de uma pagina (DOS)
HOKVLD      equ 0FB20h      ; bit 0: ha BIOS estendida
EXTBIO      equ 0FFCAh
RAMAD0      equ 0F341h      ; slots da RAM do DOS, paginas 0 a 3
RAMAD1      equ 0F342h
MSXVER      equ 002Dh       ; versao na ROM principal: 0=MSX 1, 1+=MSX 2
INITXT      equ 006Ch       ; SCREEN 0 (largura definida por LINL40)
DSPFNK      equ 00CFh
FNKSTR      equ 0F87Fh      ; textos das teclas de funcao (16 bytes cada)
EXPTBL      equ 0FCC1h
LINL40      equ 0F3AEh
TXTNAM      equ 0F3B3h
RG4SAV      equ 0F3E3h
CNSDFG      equ 0F3DEh
FORCLR      equ 0F3E9h
BAKCLR      equ 0F3EAh
BDRCLR      equ 0F3EBh

; --- Memory Mapper e MegaRAM -----------------------------------------------
MAP_P1      equ 0FDh        ; segmento da mapper na pagina 1
MEGA_PORT   equ 8Eh         ; OUT: troca de paginas; IN: permite gravar
EXT_MEGA    equ 40h         ; em EXT_TAB, marca o slot de uma MegaRAM
; Deslocamentos nas rotinas de mapper do DOS 2
MAP_ALL_SEG equ 00h
MAP_FRE_SEG equ 03h
MAP_PUT_P1  equ 1Eh
MAP_GET_P1  equ 21h

; --- VDP -------------------------------------------------------------------
VDP_DATA    equ 98h
VDP_CMD     equ 99h

; --- Codigos de teclas (via BDOS 6) ----------------------------------------
K_TAB       equ 09h
K_ENTER     equ 0Dh
K_ESC       equ 1Bh
K_BS        equ 08h
K_HOME      equ 0Bh
K_CLS       equ 0Ch         ; SHIFT+HOME
K_RIGHT     equ 1Ch
K_LEFT      equ 1Dh
K_UP        equ 1Eh
K_DOWN      equ 1Fh
K_SPACE     equ 20h
K_BSLASH    equ 5Ch         ; separador de diretorios
K_QUIT      equ '%'         ; Shift+5 no teclado MSX
K_MKDIR     equ '8'         ; somente DOS 2 e Nextor

; --- Caracteres de moldura (padroes proprios nos codigos 1..8) -------------
CH_H        equ 1
CH_TL       equ 2
CH_TR       equ 3
CH_BL       equ 4
CH_BR       equ 5
CH_LT       equ 6
CH_RT       equ 7
CH_V        equ 8

; --- Layout da tela (40 ou 80 colunas x 24) -------------------------------
PAN_TOP     equ 2           ; borda superior dos paineis (a linha 1 fica em branco)
PAN_ROW0    equ PAN_TOP+2   ; primeiro arquivo (antes dele, a linha do caminho)
PAN_ROWS    equ 16          ; linhas de arquivos visiveis
MAXENT      equ 128         ; maximo de entradas por painel
ENT_SZ      equ 18          ; bytes por entrada: nome(11) tamanho(4) marca(1) data(2)

; --- Estrutura do painel ---------------------------------------------------
P_DRV       equ 0           ; unidade (1=A:)
P_CNT       equ 1           ; numero de arquivos
P_CUR       equ 2           ; indice do cursor
P_TOP       equ 3           ; indice da primeira linha visivel
P_X         equ 4           ; coluna inicial na tela
P_ENT       equ 5           ; (word) ponteiro para a tabela de entradas
P_FREE      equ 7           ; (word) espaco livre em KB
P_SORT      equ 9           ; criterio SORT_*, somado a SORT_REV se invertido
P_PATH      equ 10          ; (word) diretorio atual, sem unidade nem '\' inicial

; Sentido padrao: nome A-Z, data mais nova primeiro, maior tamanho primeiro
SORT_NAME   equ 0
SORT_DATE   equ 1
SORT_SIZE   equ 2
SORT_REV    equ 80h

; --- Deslocamentos na entrada ----------------------------------------------
ENT_SIZE    equ 11          ; tamanho (4 bytes)
ENT_MARK    equ 15          ; bit 0 = selecionado, bit 1 = diretorio
ENT_DATE    equ 16          ; data DOS da ultima modificacao (2 bytes)
ENT_DIR     equ 2           ; ".." nunca e selecionado

; --- FCB -------------------------------------------------------------------
FCB_LEN     equ 37
FCB_REC     equ 14          ; tamanho do registro (word)
FCB_RND     equ 33          ; registro aleatorio (4 bytes)

; --- Mapa de memoria (RAM de trabalho, acima do codigo) --------------------
PAN0        equ 8000h
PAN1        equ 8010h
ACTIVE      equ 8020h       ; (word) ponteiro para o painel ativo
INV         equ 8022h       ; 0 ou 80h: somado a cada caractere (video inverso)
CNSDSAVE    equ 8023h
SO_I        equ 8024h
SO_J        equ 8025h
INLEN       equ 8026h
CP_SRC      equ 8027h
CP_DST      equ 8028h
ILPROMPT    equ 8029h       ; (word)
PN_DST      equ 8031h       ; (word)
CURROW      equ 8033h
VWN         equ 8034h       ; (word)
VWPOS       equ 8036h       ; (dword)
TMP8        equ 803Ah       ; (8 bytes)
FCB1        equ 8040h
FCB2        equ 8070h
DMA         equ 80A0h       ; 128 bytes
INBUF       equ 8120h       ; 16 bytes
CPNAME      equ 8140h       ; 11 bytes
NEWNAME     equ 8150h       ; 11 bytes
SCRWIDTH    equ 8160h       ; 40 ou 80 colunas
PANWIDTH    equ 8161h       ; largura de cada painel
VWPAGESZ    equ 8162h       ; (word) 23 linhas do visualizador
FONTBASE    equ 8164h       ; (word) tabela de padroes selecionada pelo VDP
ONE_DRIVE   equ 8166h       ; 1 se iniciado com /1
COLSAVE     equ 8168h       ; cores originais: frente, fundo e borda
SHELLBASE   equ 816Bh       ; (word) base do COMMAND.COM residente
EXBAT       equ 816Dh       ; 1 se a entrada selecionada e BAT
VWMODE      equ 816Eh       ; 0=texto, 1=hexadecimal
VWHEXROW    equ 816Fh       ; linha atual do modo hexadecimal
VWHEXLEFT   equ 8170h       ; (word) bytes restantes na pagina hexadecimal
VWHEXCOUNT  equ 8172h       ; bytes validos na linha hexadecimal
VWHEXPTR    equ 8173h       ; (word) inicio da linha no buffer
VWHEXADDR   equ 8175h       ; (dword) endereco da linha hexadecimal
VWSIZE      equ 8179h       ; (dword) tamanho do arquivo
VWNEXT      equ 817Dh       ; (dword) inicio da proxima pagina
OSTYPE      equ 8181h       ; OS_DOS1, OS_DOS2 ou OS_NEXTOR
CPTOP       equ 8182h       ; fim (byte baixo) do caminho da pasta copiada
CPHIN       equ 8183h       ; "handle" do arquivo de origem
CPHOUT      equ 8184h       ; "handle" do arquivo de destino
PROG_TOTAL  equ 8185h       ; (word) itens a copiar ou apagar
PROG_DONE   equ 8187h       ; (word) itens concluidos
PROG_TITLE  equ 8189h       ; (word) titulo da janela de progresso
PROG_NAME   equ 818Bh       ; (word) nome do item atual, terminado em 0
PROG_SHOWN  equ 818Dh       ; 1 se a moldura da janela esta na tela
PROG_HOLD   equ 818Eh       ; 1 = nao contar itens (apagando a origem movida)
MOVING      equ 818Fh       ; 1 se a copia em andamento e um Move
TMPENT      equ 8190h       ; ENT_SZ bytes (usado na ordenacao)
CPDST       equ 81B0h       ; caminho de destino na copia de pastas (80 bytes)
ENT0        equ 8200h       ; MAXENT*ENT_SZ = 2304 bytes
ENT1        equ 8B00h
COPYBUF     equ 9400h       ; 4096 bytes
FNKSAVE     equ 0A400h      ; copia de F1-F10 (160 bytes)
PATH0       equ 0A500h      ; diretorio do painel esquerdo (64 bytes)
PATH1       equ 0A540h      ; diretorio do painel direito (64 bytes)
PATHBUF     equ 0A580h      ; "X:\caminho" ou mensagem de erro (80 bytes)
EXT_TAB     equ 0A600h      ; EXT_MAX x (slot, numero do bloco de 16 KB)
EXT_MAX     equ 512         ; 8 MB; multiplo de 256
EXT_VARS    equ EXT_TAB+EXT_MAX*2
EXT_BLOCKS  equ EXT_VARS    ; (word) blocos de 16 KB disponiveis
EXT_CHUNKS  equ EXT_VARS+2  ; (word) os mesmos em lotes de 4 KB
MAP_JUMP    equ EXT_VARS+4  ; (word) rotinas de mapper do sistema; 0 = nao ha
EXTPOS      equ EXT_VARS+6  ; (3 bytes) posicao na memoria auxiliar
XF_STORE    equ EXT_VARS+9
XF_SEG      equ EXT_VARS+10
XF_SLOT     equ EXT_VARS+11
XF_NUM      equ EXT_VARS+12
PRB_SLOT    equ EXT_VARS+13 ; slot examinado na deteccao
XF_ADDR     equ EXT_VARS+14 ; (word)
XF_LEN      equ EXT_VARS+16 ; (word)
XF_N        equ EXT_VARS+18 ; (word)
XB_N        equ EXT_VARS+20 ; (word) lotes guardados na copia
XB_I        equ EXT_VARS+22 ; (word) proximo lote a gravar
XB_LAST     equ EXT_VARS+24 ; (word) tamanho do ultimo lote
XB_EOF      equ EXT_VARS+26
VWC         equ EXT_VARS+28 ; (word) lotes do arquivo visualizado em cache
VWEND       equ EXT_VARS+30 ; (dword) fim da pagina pedida ao visualizador
RAM_END     equ EXT_VARS+40h
FIB         equ DMA         ; usado so durante a leitura de diretorio

COPYSZ      equ 4096        ; bytes por bloco na copia
PROG_CELLS  equ 26          ; largura da barra de progresso
