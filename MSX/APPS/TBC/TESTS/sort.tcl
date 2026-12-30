set base $::env(TBC_TEST_DIR)
set output [open "$base/result-sort.txt" w]
set errors {}
set throttle off

proc text {n x len} {
    binary scan [debug read_block VRAM [expr {$n * 40 + $x}] $len] cu* bytes
    set result {}
    foreach byte $bytes {append result [format %c [expr {$byte & 127}]]}
    return $result
}

# Nomes (com a marca de selecao) das cinco primeiras linhas do painel
proc panel {x} {
    set result {}
    for {set row 4} {$row < 9} {incr row} {
        lappend result [string trim [text $row [expr {$x + 1}] 8]][string trim [text $row [expr {$x + 13}] 1]]
    }
    return $result
}

proc check {label actual expected} {
    global errors
    if {$actual ne $expected} {
        lappend errors "$label: expected '$expected', got '$actual'"
    }
}

proc order {label expected {x 0}} {
    check $label [panel $x] $expected
}

# Borda superior: indicador de ordem a esquerda, unidade a direita
proc title {label sort drive {x 0}} {
    check "$label indicator" [text 2 [expr {$x + 1}] 10] " $sort "
    check "$label drive" [text 2 [expr {$x + 15}] 4] " $drive "
}

proc run {steps} {
    global output errors
    if {![llength $steps]} {
        foreach error $errors {puts $output $error}
        puts $output [expr {[llength $errors] ? "sort actual=failed" : "sort actual=ok"}]
        close $output
        quit
        return
    }
    eval [lindex $steps 0]
    after time 2 [list run [lrange $steps 1 end]]
}

after time 15 {
    run {
        {type "1"}
        {order "name" {A B C D E}}
        {title "name" "Name A-Z" "B:"}
        {title "right panel" "Name A-Z" "A:" 20}
        {check "blank line under header" [string trim [text 1 0 40]] ""}
        {check "gap below title" [string trim [text 3 1 18][text 3 21 18]] ""}
        {check "keybar" [text 23 0 40] "1Drv2View3Copy4Move5Ren6Del7Sort10Quit  "}
        {type "7"}
        {check "dialog" [string first "Sort: N=Name" [text 10 0 40]] 4}
        {type "n"}
        {order "name reversed" {E D C B A}}
        {title "name reversed" "Name Z-A" "B:"}
        {type "7"}
        {type "d"}
        {order "newest first" {C A D E B}}
        {title "newest first" "Date New" "B:"}
        {type "7"}
        {type "d"}
        {order "oldest first" {B E D A C}}
        {title "oldest first" "Date Old" "B:"}
        {type "7"}
        {type "s"}
        {order "largest first" {B C D A E}}
        {title "largest first" "Size Max" "B:"}
        {type "7"}
        {type "s"}
        {order "smallest first" {E A D C B}}
        {title "smallest first" "Size Min" "B:"}
        {type "7"}
        {type "\x1b"}
        {order "cancel keeps order" {E A D C B}}
        {type " "}
        {type "7"}
        {type "n"}
        {order "mark follows its file" {A B C D E*}}
        {type "7"}
        {type "d"}
        {order "other panel untouched" {AUTOEXEC COMMAND MSXDOS TBC {}} 20}
        {type "1"}
        {type "1"}
        {order "order kept after reread" {C A D E B}}
        {type "\x1f"}
        {type " "}
        {type "\x1f"}
        {type " "}
        {type "3"}
        {type "y"}
        {}
        {}
        {type " "}
        {type "\x1e"}
        {type " "}
        {type "6"}
        {type "y"}
        {}
        {}
        {order "marked files deleted" {C E B {} {}}}
        {order "marked files copied" {A AUTOEXEC COMMAND D MSXDOS} 20}

        {type "\x0b"}
        {type " "}
        {type "\x1f"}
        {type " "}
        {type "4"}
        {check "move asks" [string first "Move to other panel drive?" [text 10 0 40]] 4}
        {type "n"}
        {order "move refused" {C* E* B {} {}}}
        {type "4"}
        {type "y"}
        {}
        {}
        {}
        {order "marked files moved" {B {} {} {} {}}}
        {order "moved files arrived" {A AUTOEXEC C COMMAND D} 20}

        {type "\t"}
        {type "\x0b"}
        {type "\x1f"}
        {type "\x1f"}
        {type "3"}
        {type "y"}
        {}
        {type "4"}
        {type "y"}
        {type "n"}
        {}
        {order "source kept when not overwritten" {A AUTOEXEC C COMMAND D} 20}
        {type "4"}
        {type "y"}
        {type "y"}
        {}
        {}
        {order "cursor file moved" {A AUTOEXEC COMMAND D E} 20}
        {order "moved over the old one" {C B {} {} {}}}
    }
}
