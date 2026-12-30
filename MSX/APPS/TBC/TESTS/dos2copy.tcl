# Copia de pastas. Carregado por dos2.tcl; disco criado por make_copy_files em
# dos2.sh, com um RAMDISK de 16K atribuido a B:. Raiz: DEST/ NEST/ OTHER/ TREE/
# e arquivos, sendo Z.TXT o ultimo.

# A copia de muitos arquivos demora mais que um passo
proc pause {} {}

set steps {
    {watch_progress}
    {type "\t"}
    {type "\r"}
    {check "right in DEST" [path [right]] "\\DEST"}
    {type "\t"}
    {type "3"}
    {shows "folder into itself" "Source and destination overlap."}
    {type " "}

    {type "\x1f"}
    {type "\r"}
    {type "\x1f"}
    {type "\r"}
    {type "\x1f"}
    {check "nested path" [path 0] "\\NEST\\IN"}
    {type "\t"}
    {type "\x0b"}
    {type "\r"}
    {type "\t"}
    {type "3"}
    {shows "destination contains source" "Source and destination overlap."}
    {type " "}
    {type "\x0b"}
    {type "\r"}
    {type "\x0b"}
    {type "\r"}
    {check "left back at root" [cursor 0] NEST/}
    {type "\t"}
    {type "\r"}
    {check "right in DEST again" [path [right]] "\\DEST"}
    {type "\t"}

    {type "\x1f"}
    {type "\x1f"}
    {check "cursor on TREE" [cursor 0] TREE/}
    {type "3"}
    {shows "copy asked" "Copy to other panel drive?"}
    {type "y"}
    {shows "existing folder" "Folder exists. Overwrite files?"}
    {type "n"}
    {type "\t"}
    {type "\x1f"}
    {type "\r"}
    {check "nothing copied after N" [panel [right] 4] {../ KEEP.TXT ONE.TXT {}}}
    {type "\x0b"}
    {type "\r"}
    {type "\t"}

    {type " "}
    {type "\x1e"}
    {type " "}
    {type "\x0c"}
    {type " "}
    {check "folders marked" [panel 0 4] {DEST/ NEST/ OTHER/* TREE/*}}
    {type "6"}
    {shows "delete warns about marked folders" "Entire folders will be removed!"}
    {type "n"}
    {check "delete cancelled, marks kept" [panel 0 4] {DEST/ NEST/ OTHER/* TREE/*}}
    {type "\x0b"}
    {type "2"}
    {shows "view skips marked folders" "zzz"}
    {type "\x1b"}
    {type "3"}
    {type "y"}
    {shows "existing folder, marked" "Folder exists. Overwrite files?"}
    {type "y"}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {check "marked copied" [panel [right] 4] {../ OTHER/ TREE/ Z.TXT}}
    {check "marks cleared" [panel 0 4] {DEST/ NEST/ OTHER/ TREE/}}
    {check "folders progress" $final {33/33 Z.TXT 26 100%}}

    {type "\x0b"}
    {type "\x1f"}
    {type "\x1f"}
    {type "\x1f"}
    {type "3"}
    {type "y"}
    {type "y"}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {check "copied again without errors" [string first "Press any key" [screen]] -1}

    {type "\t"}
    {type "1"}
    {shows "right panel on the RAM disk" " B: "}
    {type "\t"}
    {type "\x0b"}
    {type "\x1f"}
    {type "\x1f"}
    {type "3"}
    {type "y"}
    {pause}
    {check "copied to another drive" [panel [right] 2] {OTHER/ {}}}
    {check "one folder progress" $final {2/2 X.TXT 26 100%}}
    {type "\x1f"}
    {type "3"}
    {type "y"}
    {pause}
    {pause}
    {pause}
    {shows "disk full" "Disk full. Copy aborted."}
    {type " "}
    {check "partial copy listed" [panel [right] 2] {OTHER/ TREE/}}

    {type "\x0b"}
    {type "\x1f"}
    {type " "}
    {type "\x0c"}
    {type "6"}
    {shows "one marked folder is named" "Remove folder NEST?"}
    {type "n"}
    {type "\x0b"}
    {type "\x1f"}
    {type "\x1f"}
    {type " "}
    {type "\x0c"}
    {type " "}
    {check "folders and file marked" [panel 0 4] {DEST/ NEST/* OTHER/* TREE/}}
    {forget_progress}
    {type "6"}
    {shows "mixed: question" "Delete marked items?"}
    {shows "mixed: warning" "Entire folders will be removed!"}
    {type "y"}
    {pause}
    {pause}
    {check "folders deleted" [panel 0 3] {DEST/ TREE/ AUTOEXEC.BAT}}
    {check "file deleted" [lsearch [panel 0 10] Z.TXT] -1}
    {check "mixed delete progress" $final {7/7 Z.TXT 26 100%}}

    {type "\x0b"}
    {type "\x1f"}
    {check "cursor on TREE again" [cursor 0] TREE/}
    {type "4"}
    {shows "move asked" "Move to other panel drive?"}
    {type "y"}
    {shows "move into existing folder" "Folder exists. Overwrite files?"}
    {type "y"}
    {pause}
    {pause}
    {pause}
    {shows "move: disk full" "Disk full. Copy aborted."}
    {type " "}
    {check "failed move keeps the source" [panel 0 3] {DEST/ TREE/ AUTOEXEC.BAT}}
    {type "\t"}
    {type "1"}
    {type "1"}
    {check "right panel back on A:" [string trim [text 2 [expr {$width - 5}] 4]] A:}
    {type "\x0b"}
    {type "\r"}
    {check "right in DEST to receive" [path [right]] "\\DEST"}
    {type "\t"}
    {forget_progress}
    {type "4"}
    {type "y"}
    {type "y"}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {pause}
    {check "folder moved" [panel 0 2] {DEST/ AUTOEXEC.BAT}}
    {check "moved folder listed in DEST" [panel [right] 4] {../ OTHER/ TREE/ Z.TXT}}
    {check "move progress counts items once" $final {30/30 TREE 26 100%}}
    {check "move title" [expr {[string first "Moving..." $final_screen] >= 0}] 1}
}
