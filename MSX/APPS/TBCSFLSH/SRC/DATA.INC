s_nomem:    defb "Not enough memory.",13,10,"$"
s_header:   defb "[TBC Spider Flasher]",0
s_empty:    defb "Nenhum arquivo .ROM encontrado.",0
s_flashing: defb "Flash utility: ",0
s_press:    defb "Press any key",0
s_handoff:  defb "Run FLASH.BAT in MSX-DOS to flash:",0
keybar:     defb "1/F1/ENTER Flash    0/ESC Exit",0
s_wrtsst:   defb "WRTSST "
s_relaunch: defb "TBCFLSH.COM"
exec_name:  defb "WRTSST.COM",0
flash_name: defb "FLASH   BAT"

CNSDSAVE    equ 8138h
