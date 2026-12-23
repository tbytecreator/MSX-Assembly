set base $::env(TBC_TEST_DIR)
set case $::env(TBC_CASE)
set cursor $::env(TBC_CURSOR)
set output [open "$base/result-$case.txt" w]

proc log {text} {
    global output
    puts $output $text
    flush $output
}

proc mem {addr} {
    return [expr {[debug read memory $addr] & 255}]
}

proc snapshot {stage} {
    set screen [debug read_block VRAM 0 960]
    set modal [expr {[string first "Cannot execute empty file." $screen] >= 0}]
    set ui [expr {[string first "TByteCreator Commander" $screen] >= 0}]
    log "$stage drive=[mem 0x8010] cursor=[mem 0x8012] marker=[mem 0x9000] modal=$modal ui=$ui batchname=[binary encode hex [debug read_block memory 0xD630 11]]"
}

after time 15 {
    snapshot boot
    type "\t"
    after time 2 {
        type "1"
        after time 2 {
            snapshot drive
            debug write memory 0x8012 $cursor
            log "entry=[binary encode hex [debug read_block memory [expr {0x8A00 + $cursor * 16}] 11]]"
            type "\r"
            after time 4 {
                snapshot enter
                close $output
                quit
            }
        }
    }
}
