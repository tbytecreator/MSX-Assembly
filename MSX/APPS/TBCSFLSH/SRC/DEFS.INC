BDOSV       equ 0005h
F_DIRIO     equ 06h
F_PRSTR     equ 09h
F_SFIRST    equ 11h
F_SNEXT     equ 12h
F_CURDRV    equ 19h
F_SETDMA    equ 1Ah
F_LOGIN     equ 18h
F_MAKE      equ 16h
F_CLOSE     equ 10h
F_OPEN      equ 0Fh
F_WRBLK     equ 26h
F_RDBLK     equ 27h
F_TERM      equ 00h
F_VERSION   equ 0Ch
F_EXEC      equ 4Bh

CALSLT      equ 001Ch
RDSLT       equ 000Ch
MSXVER      equ 002Dh
INITXT      equ 006Ch
DSPFNK      equ 00CFh
FNKSTR      equ 0F87Fh
EXPTBL      equ 0FCC1h
LINL40      equ 0F3AEh
CNSDFG      equ 0F3DEh
FORCLR      equ 0F3E9h
BAKCLR      equ 0F3EAh
BDRCLR      equ 0F3EBh
RG4SAV      equ 0F3E3h
TXTNAM      equ 0F3B3h

VDP_DATA    equ 98h
VDP_CMD     equ 99h

K_TAB       equ 09h
K_ENTER     equ 0Dh
K_ESC       equ 1Bh
K_BS        equ 08h
K_UP        equ 1Eh
K_DOWN      equ 1Fh
K_HOME      equ 0Bh
K_CLS       equ 0Ch
K_F1        equ '1'
K_EXIT      equ '0'

CH_H        equ 1
CH_TL       equ 2
CH_TR       equ 3
CH_BL       equ 4
CH_BR       equ 5
CH_LT       equ 6
CH_RT       equ 7
CH_V        equ 8

PAN_ROWS    equ 18
MAXENT      equ 128
ENT_SZ      equ 16

P_CNT       equ 0
P_CUR       equ 1
P_TOP       equ 2
P_DRV       equ 3
P_ENT       equ 4

FCB_LEN     equ 37

ENTRIES     equ 8200h
FCB1        equ 8040h
FCB2        equ 8070h
DMA         equ 80A0h
TMPENT      equ 8120h
SCRWIDTH    equ 8130h
PANWIDTH    equ 8131h
FONTBASE    equ 8132h
INV         equ 8134h
CURROW      equ 8136h
SO_I        equ 8139h
SO_J        equ 813Ah
FNKSAVE     equ 8140h
COMMAND     equ 0A200h
SELNAME     equ 8140h
BATBUF      equ 8150h
EXEC_PB     equ 81D0h
EXECCMD     equ 81E0h
EXECNAME    equ 81F0h
PANEL       equ 813Ch
RAM_END     equ 0A300h
