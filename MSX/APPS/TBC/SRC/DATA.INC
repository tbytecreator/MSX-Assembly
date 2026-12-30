; ===========================================================================
; DATA.INC - Textos da interface
; ===========================================================================

s_nomem:    defb "Not enough memory.",13,10,"$"
s_header:   defb "[TByteCreator Commander]",0
s_ram:      defb "RAM: ",0
s_ram_short: defb "R:",0
s_files:    defb " files ",0
s_yn:       defb " (Y/N)",0
s_press:    defb "Press any key",0
s_edit:     defb "ENTER: OK   ESC: cancel",0
s_del:      defb "Delete selected file?",0
s_copy:     defb "Copy to other panel drive?",0
s_move:     defb "Move to other panel drive?",0
s_over:     defb "File exists. Overwrite?",0
s_overdir:  defb "Folder exists. Overwrite files?",0
s_overlap:  defb "Source and destination overlap.",0
s_ren:      defb "New name: ",0
s_same:     defb "Both panels use the same drive.",0
s_nodrive:  defb "No other drive available.",0
s_edel:     defb "Delete failed.",0
s_eren:     defb "Rename failed.",0
s_eopen:    defb "Cannot open file.",0
s_emake:    defb "Cannot create file.",0
s_eclose:   defb "Cannot close file.",0
s_full:     defb "Disk full. Copy aborted.",0
s_noshell:  defb "Cannot find MSX-DOS shell.",0
s_execbig:  defb "Program too big to fit in memory.",0
s_execempty:defb "Cannot execute empty file.",0
s_vwbar:    defb "SPACE/BS: page   ESC: close",0
s_sort:     defb "Sort: N=Name D=Date S=Size",0
s_cancel:   defb "ESC: cancel",0
s_mkdir:    defb "Dir name: ",0
s_isdir:    defb "Not available for folders.",0
s_badname:  defb "Invalid name.",0
s_rmask:    defb "Remove folder ",0
s_rmwarn:   defb "ALL its contents will be erased!",0
s_delmany:  defb "Delete marked items?",0
s_rmfull:   defb "Entire folders will be removed!",0
s_delpar:   defb "Cannot delete the parent folder.",0
s_samedir:  defb "Both panels show the same folder.",0
s_dirtag:   defb "<DIR>",0
s_copying:  defb "Copying...",0
s_deleting: defb "Deleting...",0
s_moving:   defb "Moving...",0
s_counting: defb "Counting files...",0
s_allfiles: defb "*.*"
s_empty:    defb 0
s_parent:   defb "..         "          ; 11 bytes, como um nome de entrada
; Um nome por sistema, na sequencia de OS_DOS1, OS_DOS2 e OS_NEXTOR
s_osnames:  defb "DOS1",0,"DOS2",0,"Nextor",0
; Indicador de ordem: 8 caracteres cada, na sequencia criterio * 2 + invertido
s_order:    defb "Name A-Z",0,"Name Z-A",0
            defb "Date New",0,"Date Old",0
            defb "Size Max",0,"Size Min",0
s_cmdsig:   defb "COMMAND"
ext_com:    defb "COM"
ext_exe:    defb "EXE"
ext_bat:    defb "BAT"
view_bin_ext:
            defb "COM","EXE","SYS","BIN","DAT","OBJ","LIB","ROM","OVL"
            defb "REL","PRL","DSK","IMG","Z80","ZIP","BMP","WAV","SCR"
            defb "FNT","CHR","GFX","PAL",0
hex_digits: defb "0123456789ABCDEF"

; Barra de teclas: pares (numero, rotulo), terminada por 0FFh
keybar:     defb "1",0,"Drv",0
            defb "2",0,"View",0
            defb "3",0,"Copy",0
            defb "4",0,"Move",0
            defb "5",0,"Ren",0
            defb "6",0,"Del",0
            defb "7",0,"Sort",0
keybar_mkdir:
            defb "8",0,"MkDir",0
keybar_quit:
            defb "10",0,"Quit",0
            defb 0FFh
; DOS 2/Nextor em 40 colunas
keybar40:   defb "1",0,"Drv",0
            defb "2",0,"View",0
            defb "3",0,"Cpy",0
            defb "4",0,"Move",0
            defb "5",0,"Ren",0
            defb "6",0,"Del",0
            defb "7",0,"Srt",0
            defb "8",0,"MkD",0
            defb "10",0,"Quit",0
            defb 0FFh
