set base $::env(TBC_TEST_DIR)
set width $::env(TBC_WIDTH)
set output [open "$base/result-view$width.txt" w]
set errors {}

proc row {n} {
    global width
    return [debug read_block VRAM [expr {$n * $width}] $width]
}

proc check {label actual expected} {
    global errors
    if {$actual ne $expected} {
        lappend errors "$label: expected [binary encode hex $expected], got [binary encode hex $actual]"
    }
}

proc at {n x len} {
    return [string range [row $n] $x [expr {$x + $len - 1}]]
}

proc plain {text} {
    binary scan $text cu* bytes
    set result {}
    foreach byte $bytes {append result [format %c [expr {$byte & 127}]]}
    return $result
}

proc pos {} {
    binary scan [debug read_block memory 0x8036 4] cu* bytes
    return [expr {[lindex $bytes 0] | ([lindex $bytes 1] << 8) | ([lindex $bytes 2] << 16) | ([lindex $bytes 3] << 24)}]
}

proc open_entry {index} {
    debug write memory 0x8012 $index
    type "2"
}

proc step {script} {
    after time 2 $script
}

proc finish {} {
    global output width errors
    if {[llength $errors]} {
        foreach error $errors {puts $output $error}
        puts $output "view width=$width actual=failed"
    } else {
        puts $output "view width=$width actual=ok"
    }
    close $output
    quit
}

after time 15 {
    type "\t"
    step {
        type "1"
        step {
            type " "
            step {
                open_entry 3
                step {
                    check selected [debug read memory 0x816E] 1
                    check address [at 0 0 8] "00000000"
                    if {$width == 40} {
                        check hex [at 0 9 17] "0001090A 0D1A1F20"
                        check ascii [at 0 28 8] "....... "
                    } else {
                        check hex [at 0 9 48] "00 01 09 0A 0D 1A 1F 20  41 5A 61 7A 7E 7F 80 FF"
                        check ascii [at 0 59 16] "....... AZaz~..."
                    }
                    check bar [plain [at 23 0 27]] "SPACE/BS: page   ESC: close"
                    type " "
                    step {
                        if {$width == 40} {
                            check next-address [at 0 0 8] "000000B8"
                            check next-hex [at 0 9 4] "A1B2"
                            check next-ascii [at 0 28 2] ".."
                        } else {
                            check next-address [at 0 0 8] "00000170"
                            check next-hex [at 0 9 5] "C3 D4"
                            check next-ascii [at 0 59 2] ".."
                            check tail [at 4 0 8] "        "
                        }
                        type "\b"
                        step {
                            check previous [pos] 0
                            type "\x1b"
                            step {
                                check panels [string first "TByteCreator Commander" [row 0]] 1
                                check blank-line [row 1] [string repeat " " $width]
                                open_entry 0
                                step {
                                    type " "
                                    step {
                                        if {$width == 40} {
                                            type " "
                                            step {
                                                check tail-address [at 0 0 8] "00000170"
                                                check tail [at 4 0 8] "        "
                                                type "2"
                                                step {unmark}
                                            }
                                        } else {
                                            type "2"
                                            step {unmark}
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

proc unmark {} {
    global width
    type " "
    step {
        open_entry 1
        step {
            check boundary-mode [debug read memory 0x816E] 1
            type " "
            step {
                if {$width == 40} {
                    check boundary-position [pos] 184
                    type " "
                    step {
                        check boundary-end [pos] 184
                        type "2"
                        step {continue_tests}
                    }
                } else {
                    check boundary-end [pos] 0
                    type "2"
                    step {continue_tests}
                }
            }
        }
    }
}

proc continue_tests {} {
    global width
    open_entry 2
    step {
        check sniffed [debug read memory 0x816E] 1
        if {$width == 40} {
            check sniffed-hex [at 0 9 8] "41420043"
            check sniffed-ascii [at 0 28 6] "AB.CD."
            check partial [at 0 35 2] " |"
        } else {
            check sniffed-hex [at 0 9 17] "41 42 00 43 44 7F"
            check sniffed-ascii [at 0 59 6] "AB.CD."
            check partial [at 0 74 2] " |"
        }
        type "2"
        step {
            open_entry 3
            step {
                check text-mode [debug read memory 0x816E] 0
                check text [at 0 0 14] "HELLO..WORLD.!"
                type "2"
                step {
                    open_entry 4
                    step {
                        check empty-mode [debug read memory 0x816E] 1
                        check empty-address [at 0 0 8] "00000000"
                        check empty-row [at 1 0 8] "        "
                        type "2"
                        step {
                            open_entry 5
                            # le 4 KB do disquete antes de decidir o modo
                            after time 4 {
                                check sniffed-late [debug read memory 0x816E] 1
                                type "2"
                                step {finish}
                            }
                        }
                    }
                }
            }
        }
    }
}
