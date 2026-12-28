set base $::env(TBC_TEST_DIR)
set case $::env(TBC_CASE)
set width $::env(TBC_WIDTH)
set output [open "$base/result-$case.txt" w]

proc word {addr} {
    binary scan [debug read_block memory $addr 2] cu* bytes
    return [expr {[lindex $bytes 0] | ([lindex $bytes 1] << 8)}]
}

proc check_header {top} {
    global width
    set title {[TByteCreator Commander] DOS1}
    set kb [expr {($top - 0xAA40) / 1024}]
    set ram "RAM: ${kb}K"
    set gap [expr {$width - [string length $title] - [string length $ram]}]
    set expected "$title[string repeat " " $gap]$ram"
    set screen [debug read_block VRAM 0 $width]
    if {$screen ne $expected} {
        error "header mismatch: expected [binary encode hex $expected], got [binary encode hex $screen]"
    }
}

proc report {actual redraw} {
    global output width
    puts $output "header width=$width actual=$actual redraw=$redraw"
    close $output
    quit
}

proc check_at_dos {} {
    global width top
    # 0006h so e o topo da TPA com a pagina 0 do DOS (0000h = JP), nao a BIOS
    if {[debug read memory 0] != 0xC3} {
        after time 0.001 check_at_dos
        return
    }
    set top [word 0x0006]
    if {$top < 0xAA40} {
        report "invalid-tpa-$top-screen-[binary encode hex [debug read_block VRAM 0 $width]]-code-[binary encode hex [debug read_block memory 0x0100 16]]" skipped
    } else {
        if {[catch {check_header $top} error]} {
            report $error skipped
        } else {
            type "\t"
            after time 4 {
                if {[debug read memory 0x8020] != 16} {
                    set redraw "wrong-panel-[debug read memory 0x8020]"
                } elseif {[catch {check_header $top} error]} {
                    set redraw $error
                } else {
                    set redraw ok
                }
                report ok $redraw
            }
        }
    }
}

after time 15 check_at_dos
