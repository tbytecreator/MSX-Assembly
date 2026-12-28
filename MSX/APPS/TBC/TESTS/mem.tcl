# Memory Mapper e MegaRAM: deteccao, cabecalho, visualizador e copia em lotes.
set base $::env(TBC_TEST_DIR)
set case $::env(TBC_CASE)
set output [open "$base/result-$case.txt" w]
set errors {}
set batches 0
set reads 0

proc symbol {name} {
    set file [open $::env(TBC_SYM)]
    regexp -line "^$name\\s+EQU 0(\[0-9A-F\]+)H" [read $file] -> address
    close $file
    return [expr {"0x$address"}]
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

proc value {name size} {
    binary scan [debug read_block memory [symbol $name] $size] cu* bytes
    set result 0
    foreach byte [lreverse $bytes] {set result [expr {$result * 256 + $byte}]}
    return $result
}

proc check {label actual expected} {
    global errors
    if {$actual ne $expected} {
        lappend errors "$label: expected '$expected', got '$actual'"
    }
}

proc content {name} {
    set file [open "$::base/diskB/$name" rb]
    set data [read $file]
    close $file
    return $data
}

# A pagina lida pelo visualizador deve ser o trecho do arquivo em VWPOS
proc page {label name position} {
    set size [value VWPAGESZ 2]
    set expected [string range [content $name] $position [expr {$position + $size - 1}]]
    check "$label position" [value VWPOS 4] $position
    check "$label size" [value VWN 2] [string length $expected]
    set actual [debug read_block memory [symbol COPYBUF] [string length $expected]]
    check "$label data" [expr {$actual eq $expected}] 1
}

# Executa o script quando o TBC estiver parado esperando uma tecla: so ali as
# paginas sao certamente as dele (no turbo R o kernel troca a pagina 2 durante
# as interrupcoes) e a proxima tecla nao se perde.
proc idle {script} {
    set ::waiting $script
    set ::breakpoint [on_routine wait_key {
        debug remove_bp $::breakpoint
        uplevel #0 $::waiting
    }]
}

# Executa os passos, um de cada vez, com um intervalo entre eles
proc run {steps} {
    if {![llength $steps]} {
        finish
        return
    }
    lassign [lindex $steps 0] delay script
    uplevel #0 $script
    after time $delay [list idle [list run [lrange $steps 1 end]]]
}

proc finish {} {
    global output errors case
    foreach error $errors {puts $output $error}
    puts $output "$case actual=[expr {[llength $errors] ? {failed} : {ok}}]"
    close $output
    quit
}

proc header {} {
    set width [value SCRWIDTH 1]
    set kb [expr {($::top - [symbol RAM_END]) / 1024 + [value EXT_BLOCKS 2] * 16}]
    set line [debug read_block VRAM 0 $width]
    check header [string range $line end-[expr {[string length "RAM: ${kb}K"] - 1}] end] "RAM: ${kb}K"
}

# O topo da TPA (0006h) so vale com a pagina 0 do DOS mapeada: e guardado
# quando o TBC desenha o cabecalho
on_routine draw_header {
    binary scan [debug read_block memory 6 2] su ::top
}

# Salta para a pagina em $position: poe VWPOS uma pagina antes e avanca
proc jump {position} {
    set previous [expr {$position - [value VWPAGESZ 2]}]
    set address [symbol VWPOS]
    for {set i 0} {$i < 4} {incr i} {
        debug write memory [expr {$address + $i}] [expr {($previous >> (8 * $i)) & 255}]
    }
    type " "
}

proc cursor {index} {
    debug write memory [expr {[symbol PAN1] + 2}] $index
}

proc view_steps {} {
    global extra
    set size [expr {[value SCRWIDTH 1] == 40 ? 184 : 368}]
    set steps {
        {3 {cursor 0; type "2"}}
        {2 {check mode [value VWMODE 1] 1; page first BIG.BIN 0; type " "}}
    }
    lappend steps [list 2 "page second BIG.BIN $size; set before \$::reads; type \"\\b\""]
    # o que esta na memoria auxiliar nao volta a ser lido do disco
    lappend steps {2 {
        page back BIG.BIN 0
        check "reread" [expr {$::reads - $before}] [expr {$::extra ? 0 : 1}]
    }}
    # fronteiras de lote (4 KB), de pagina da MegaRAM (8 KB), de bloco (16 KB),
    # alem da MegaRAM minima e fim do arquivo
    foreach position {4000 8100 16300 30000 39900} {
        lappend steps [list 8 "jump $position"] [list 1 "page jump$position BIG.BIN $position"]
    }
    lappend steps {3 {type "\b"}}
    lappend steps [list 2 "page before-end BIG.BIN [expr {39900 - $size}]; type \"\\x1b\""]
    return $steps
}

after time 20 {
    idle start
}

proc start {} {
    global extra width
    set extra [value EXT_BLOCKS 2]
    set width [value SCRWIDTH 1]
    check blocks $extra $::env(TBC_BLOCKS)
    header
    on_routine xb_reset {incr ::batches}
    on_routine vw_block {incr ::reads}
    run [concat {
        {2 {type "\t"}}
        {5 {type "1"}}
    } [view_steps] {
        {5 {cursor 1; type "2"}}
        {2 {
            check text-mode [value VWMODE 1] 0
            page text BIG.TXT 0
            set before $::reads
            type " "
        }}
        {2 {
            page text2 BIG.TXT [value VWPAGESZ 2]
            # o arquivo foi lido inteiro ao procurar bytes binarios
            if {$::extra} {check cached [expr {$::reads - $before}] 0}
            type "\x1b"
        }}
        {2 {cursor 0; type " "}}
        {2 {cursor 1; type " "}}
        {2 {cursor 2; type " "}}
        {2 {cursor 3; type " "}}
        {2 {type "3"}}
        {60 {type "y"}}
        {1 {check batches $::batches $::env(TBC_BATCHES); header}}
    }]
}
