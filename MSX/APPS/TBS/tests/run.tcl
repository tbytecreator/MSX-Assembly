set base $::env(TBS_TEST_DIR)
set symbols $::env(TBS_SYM)
set program $::env(TBS_COM)
set system $::env(TBS_SYSTEM)
set output [open "$base/result.txt" w]
set pause off
set throttle off
set renderer none

proc symbol {name} {
    global symbols
    set f [open $symbols]
    set found [regexp -line "^$name\\s+EQU 0(\[0-9A-F\]+)H" [read $f] -> address]
    close $f
    if {!$found} {error "missing symbol $name"}
    return 0x$address
}

proc done {} {
    global output
    set status [debug read memory [symbol RESULT]]
    puts $output "status=$status"
    screen
    close $output
    quit
}

proc screen {} {
    global output system
    set width [expr {$system eq "dos2" ? 80 : 40}]
    set base [expr {$system eq "dos2" ? 0x1800 : 0}]
    for {set row 0} {$row < 12} {incr row} {
        set data [debug read_block VRAM [expr {$base + $row * $width}] $width]
        binary scan $data cu* bytes
        set text ""
        foreach byte $bytes {append text [format %c [expr {$byte & 127}]]}
        puts $output [string trimright $text]
    }
}

proc check {address code} {
    if {[debug read_block memory $address 8] eq $code} {done}
}

set address [symbol exit_ready]
set f [open $program rb]
seek $f [expr {$address - 0x100}]
set code [read $f 8]
close $f
debug set_bp $address {} [list check $address $code]
after realtime 240 {
    puts $output "timeout"
    screen
    flush $output
    close $output
    quit
}
