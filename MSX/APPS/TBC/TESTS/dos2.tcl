set base $::env(TBC_TEST_DIR)
set system $::env(TBC_SYSTEM)
set width $::env(TBC_WIDTH)
set panel_width [expr {$width / 2}]
set output [open "$base/result-$system.txt" w]
set errors {}
set throttle off

proc bytes {row x len} {
    global width
    binary scan [debug read_block VRAM [expr {$row * $width + $x}] $len] cu* result
    return $result
}

proc text {row x len} {
    set result {}
    foreach byte [bytes $row $x $len] {append result [format %c [expr {$byte & 127}]]}
    return $result
}

# Primeiras linhas do painel: NOME.EXT, "/" em diretorios e "*" na marca
proc panel {x count} {
    global panel_width
    set result {}
    for {set row 4} {$row < 4 + $count} {incr row} {
        set name [string trim [text $row [expr {$x + 1}] 8]]
        set ext [string trim [text $row [expr {$x + 10}] 3]]
        if {$ext ne ""} {append name ".$ext"}
        if {[text $row [expr {$x + $panel_width - 6}] 5] eq "<DIR>"} {append name "/"}
        append name [string trim [text $row [expr {$x + 13}] 1]]
        lappend result $name
    }
    return $result
}

proc cursor {x} {
    for {set row 4} {$row < 20} {incr row} {
        if {[lindex [bytes $row [expr {$x + 1}] 1] 0] >= 128} {
            return [lindex [panel $x [expr {$row - 3}]] end]
        }
    }
    return ""
}

proc right {} {
    global panel_width
    return $panel_width
}

proc path {x} {
    global panel_width
    return [string trim [text 3 [expr {$x + 1}] [expr {$panel_width - 2}]]]
}

proc screen {} {
    set result {}
    for {set row 0} {$row < 24} {incr row} {
        global width
        append result [text $row 0 $width] "\n"
    }
    return $result
}

proc check {label actual expected} {
    global errors
    if {$actual ne $expected} {
        lappend errors "$label: expected '$expected', got '$actual'"
    }
}

proc shows {label wanted} {
    global errors
    if {[string first $wanted [screen]] < 0} {
        lappend errors "$label: '$wanted' not on screen:\n[screen]"
    }
}

# Janela de progresso: contador, nome, celulas cheias da barra e percentual
proc progress {} {
    global panel_width
    set x [expr {$panel_width - 16}]
    set full 0
    # celula cheia = espaco em video inverso
    foreach byte [bytes 12 $x 26] {if {$byte == 160} {incr full}}
    return [list [string trim [text 10 [expr {$panel_width + 4}] 12]] \
        [string trim [text 11 $x 12]] $full \
        [string trim [text 12 [expr {$x + 27}] 4]]]
}

proc symbol {name} {
    set file [open $::env(TBC_SYM)]
    regexp -line "^$name\\s+EQU 0(\[0-9A-F\]+)H" [read $file] -> address
    close $file
    return 0x$address
}

# A BIOS tambem passa pelos enderecos da pagina 0: o script so roda se os bytes
# em memoria forem os do TBC.
proc on_routine {name script} {
    set address [symbol $name]
    set file [open [file rootname $::env(TBC_SYM)].COM rb]
    seek $file [expr {$address - 0x100}]
    set code [read $file 8]
    close $file
    debug set_bp $address {} [list if_tbc $address $code $script]
}

proc if_tbc {address code script} {
    if {[debug read_block memory $address 8] eq $code} {uplevel #0 $script}
}

# frames: a janela no inicio de cada item; final: antes de reler os paineis
proc watch_progress {} {
    forget_progress
    on_routine prog_item {lappend ::frames [progress]}
    on_routine reload_all {
        set ::final [progress]
        set ::final_screen [screen]
    }
}

proc forget_progress {} {
    set ::frames {}
    set ::final {}
    set ::final_screen {}
}

proc saw {label frame} {
    global errors
    if {[lsearch -exact $::frames $frame] < 0} {
        lappend errors "$label: no frame '$frame' in '$::frames'"
    }
}

# F7 = SHIFT+F2 e F8 = SHIFT+F3 (linha 6: bit 0 = SHIFT, 6 = F2, 7 = F3)
proc press_f7 {} {
    keymatrixdown 6 0x41
    after time 0.3 {keymatrixup 6 0x41}
}

proc press_f8 {} {
    keymatrixdown 6 0x81
    after time 0.3 {keymatrixup 6 0x81}
}

proc finish {} {
    global output errors system
    foreach error $errors {puts $output $error}
    puts $output [expr {[llength $errors] ? "$system actual=failed" : "$system actual=ok"}]
    close $output
    quit
}

proc run {steps} {
    if {![llength $steps]} {
        finish
        return
    }
    if {[catch {uplevel #0 [lindex $steps 0]} message]} {
        global errors
        lappend errors "tcl: $message"
        finish
        return
    }
    # o acesso ao disco descarta teclas: espera folgada entre os passos
    after time 8 [list run [lrange $steps 1 end]]
}

set system_name [expr {$system eq "nextor" ? "Nextor" : "DOS2"}]
set keybar [expr {$width == 40 ? "1Drv2View3Cpy4Move5Ren6Del7Srt8MkD10Quit" : "4Move 5Ren 6Del 7Sort 8MkDir 10Quit"}]

# O DOS 2 em MSX sem relogio pergunta a data antes do AUTOEXEC.BAT.
after time 20 {
    if {[string first "Enter date" [screen]] >= 0} {type "\r"}
}

after time 40 {
    run $steps
}

set steps {
        {watch_progress}
        {check "header" [text 0 0 [string length "\[TByteCreator Commander\] $system_name"]] "\[TByteCreator Commander\] $system_name"}
        {shows "keybar" $keybar}
        {check "folders first" [panel 0 3] {SUB/ TREE/ A.TXT}}
        {check "root has no path" [path 0] ""}
        {type "\x0b"}
        {type "\x1f"}
        {type "9"}
        {check "9 does nothing" [list [path 0] [cursor 0]] {{} TREE/}}
        {type "6"}
        {shows "Del warns about folder" "ALL its contents will be erased!"}
        {shows "Del names the folder" "Remove folder TREE?"}
        {shows "Del asks" "(Y/N)"}
        {type "n"}
        {check "Del refused" [panel 0 3] {SUB/ TREE/ A.TXT}}
        {type "6"}
        {type "\x1b"}
        {check "Del cancelled" [panel 0 3] {SUB/ TREE/ A.TXT}}
        {type "\t"}
        {type "\x1f"}
        {type "\r"}
        {check "other panel inside tree" [path [right]] "\\TREE"}
        {type "6"}
        {shows "Del on parent" "Cannot delete the parent folder."}
        {type " "}
        {type "\t"}
        {type "6"}
        {type "y"}
        {}
        {}
        {}
        {check "tree removed" [panel 0 2] {SUB/ A.TXT}}
        {check "Del folder progress" $final {46/46 TREE 26 100%}}
        {check "other panel back to root" [path [right]] ""}
        {check "other panel reread after Del" [panel [right] 2] {SUB/ A.TXT}}
        {type "\x0b"}
        {shows "folders not counted" "5 files"}
        {press_f8}
        {shows "F8 dialog" "Dir name: "}
        {type "new\r"}
        {check "created" [panel 0 3] {NEW/ SUB/ A.TXT}}
        {check "cursor on new folder" [cursor 0] NEW/}
        {check "other panel reread" [panel [right] 3] {NEW/ SUB/ A.TXT}}
        {press_f7}
        {shows "F7 sorts" "Sort: N=Name"}
        {type "n"}
        {check "reversed, folders first" [panel 0 3] {SUB/ NEW/ TBC.COM}}
        {type "7"}
        {type "n"}
        {type "\x1f"}
        {type "\r"}
        {type "7"}
        {type "n"}
        {check "reversed, parent first" [panel 0 3] {../ C.TXT BIG.BIN}}
        {type "7"}
        {type "n"}
        {type "\r"}
        {check "back from sort" [cursor 0] SUB/}
        {type "\x0b"}
        {type "8"}
        {type "new\r"}
        {shows "duplicate folder" "exists"}
        {type " "}
        {type "8"}
        {type "a.txt\r"}
        {shows "name of a file" "exists"}
        {type " "}
        {type "8"}
        {type "x:y\r"}
        {shows "path rejected" "Invalid name."}
        {type " "}
        {type "8"}
        {type "\x1b"}
        {check "cancel" [panel 0 3] {NEW/ SUB/ A.TXT}}
        {type "\r"}
        {check "empty folder" [panel 0 2] {../ {}}}
        {check "path" [path 0] "\\NEW"}
        {shows "no files" "0 files"}
        {type "\r"}
        {check "back to root" [path 0] ""}
        {check "cursor returns" [cursor 0] NEW/}
        {type "\x1f"}
        {type "\r"}
        {check "sub" [panel 0 4] {../ BIG.BIN C.TXT {}}}
        {check "sub path" [path 0] "\\SUB"}
        {check "other panel stays" [path [right]] ""}
        {type " "}
        {check "parent not markable" [panel 0 1] {../}}
        {type "6"}
        {shows "delete parent refused" "Cannot delete the parent folder."}
        {type " "}
        {type "5"}
        {shows "rename parent refused" "Not available for folders."}
        {type " "}
        {type "4"}
        {shows "move parent refused" "Not available for folders."}
        {type " "}
        {type "2"}
        {shows "view parent refused" "Not available for folders."}
        {type " "}
        {type "\x1f"}
        {type "\x1f"}
        {type "5"}
        {type "d.txt\r"}
        {check "renamed" [panel 0 3] {../ BIG.BIN D.TXT}}
        {type "\x1f"}
        {type "\x1f"}
        {type "2"}
        {shows "view inside folder" "ccc"}
        {type "\x1b"}
        {type "\x0b"}
        {type "\x1f"}
        {type "3"}
        {type "y"}
        {}
        {check "copied to root" [lsearch -inline [panel [right] 8] BIG.BIN] BIG.BIN}
        {check "single file: no window" [string first "Copying" $final_screen] -1}
        {type "3"}
        {type "y"}
        {shows "overwrite asked" "Overwrite?"}
        {type "y"}
        {}
        {type " "}
        {type "\x1f"}
        {type " "}
        {check "marked" [panel 0 3] {../ BIG.BIN* D.TXT*}}
        {type "\t"}
        {type "\x1f"}
        {type "\r"}
        {check "both in sub" [path [right]] "\\SUB"}
        {type "\t"}
        {type "3"}
        {shows "same folder" "Both panels show the same folder."}
        {type " "}
        {type "4"}
        {shows "move to same folder" "Both panels show the same folder."}
        {type " "}
        {type "\t"}
        {type "\x0b"}
        {type "\r"}
        {check "right back at root" [path [right]] ""}
        {type "\t"}
        {check "marks kept" [panel 0 3] {../ BIG.BIN* D.TXT*}}
        {forget_progress}
        {type "3"}
        {type "y"}
        {shows "marked: overwrite asked" "Overwrite?"}
        {type "y"}
        {}
        {}
        {check "marked copied to root" [lsearch -inline [panel [right] 10] D.TXT] D.TXT}
        {saw "half copied" {1/2 BIG.BIN 13 50%}}
        {check "copy progress" $final {2/2 D.TXT 26 100%}}
        {check "source kept" [panel 0 3] {../ BIG.BIN D.TXT}}
        {type "\x0b"}
        {type "\x1f"}
        {type " "}
        {type "\x1f"}
        {type " "}
        {check "marked for delete" [panel 0 3] {../ BIG.BIN* D.TXT*}}
        {forget_progress}
        {type "6"}
        {shows "only files: plain question" "Delete selected file?"}
        {type "y"}
        {}
        {check "deleted in folder only" [panel 0 2] {../ {}}}
        {saw "half deleted" {1/2 BIG.BIN 13 50%}}
        {check "delete progress" $final {2/2 D.TXT 26 100%}}
        {check "root copy kept" [lsearch -inline [panel [right] 10] BIG.BIN] BIG.BIN}
        {type "\x0b"}
        {type "\r"}
        {check "cursor back on sub" [cursor 0] SUB/}
        {type "\t"}
        {type "\x0b"}
        {type "\r"}
        {type "\t"}
        {type "3"}
        {shows "copy folder asks" "Copy to other panel drive?"}
        {type "n"}
        {type "\x0b"}
        {type "8"}
        {type "longname\r"}
        {type "\r"}
        {type "8"}
        {type "another1\r"}
        {type "\r"}
        {type "8"}
        {type "deepest\r"}
        {type "\r"}
        {check "long path" [path 0] [expr {$width == 40 ? "<\\ANOTHER1\\DEEPEST" : "\\LONGNAME\\ANOTHER1\\DEEPEST"}]}
        {type "%"}
        {}
        {type "cd\r"}
        {shows "shell stays in active folder" "A:\\LONGNAME\\ANOTHER1\\DEEPEST"}
}

# Outro roteiro (por exemplo dos2copy.tcl) usa as mesmas rotinas
if {[info exists ::env(TBC_STEPS)]} {
    source $::env(TBC_STEPS)
}
