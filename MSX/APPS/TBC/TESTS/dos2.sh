#!/usr/bin/env bash
# Testes de subdiretorios no MSX-DOS 2 (turbo R, 80 colunas) e no Nextor
# (MSX 1, 40 colunas). Os arquivos de sistema nao sao distribuidos:
#   TBC_DOS2_DIR    pasta com MSXDOS2.SYS e COMMAND2.COM (requer mtools)
#   TBC_NEXTOR_DIR  pasta com NEXTOR.SYS e COMMAND2.COM (requer mtools e sfdisk)
#   TBC_NEXTOR_EXT  extensao openMSX com o kernel Nextor (padrao: nextor-ide)
set -euo pipefail

cd -- "$(dirname -- "$0")/.."

if [[ -z ${TBC_DOS2_DIR:-} && -z ${TBC_NEXTOR_DIR:-} ]]; then
    echo "Pulado: dos2 (defina TBC_DOS2_DIR e/ou TBC_NEXTOR_DIR)"
    exit 0
fi

mkdir -p .dist
tmp=$(mktemp -d "$PWD/.dist/dos2-XXXXXX")
trap 'rm -rf -- "$tmp"' EXIT

make_files() {
    mkdir -p "$1/SUB"
    cp .dist/TBC.COM "$1/"
    printf 'TBC\r\n' > "$1/AUTOEXEC.BAT"
    printf 'aaa' > "$1/A.TXT"
    printf 'ccc' > "$1/SUB/C.TXT"
    head -c 10000 /dev/urandom > "$1/SUB/BIG.BIN"
}

# Arvore removida pelo teste de apagar pasta
make_tree() {
    local i
    mkdir -p "$1/TREE/DEEP/DEEPER" "$1/TREE/EMPTY"
    printf '1' > "$1/TREE/ONE.TXT"
    printf '2' > "$1/TREE/DEEP/DEEPER/TWO.TXT"
    for i in {1..40}; do printf '%s' "$i" > "$1/TREE/DEEP/F$i.DAT"; done
}

# caminho no host, ignorando maiusculas: o openMSX grava em minusculas o que o
# MSX cria num disco que e uma pasta
host() {
    find "$1" -ipath "$1/$2"
}

# nome do sistema, pasta com o conteudo final do disco
report() {
    local system=$1 disk=$2 failed=0 name
    if ! grep -q "^$system actual=ok$" "$tmp/result-$system.txt"; then
        cat "$tmp/result-$system.txt" >&2
        failed=1
    fi
    cmp "$tmp/expected/SUB/BIG.BIN" "$(host "$disk" BIG.BIN)" || failed=1
    cmp "$tmp/expected/SUB/C.TXT" "$(host "$disk" D.TXT)" || failed=1
    cmp "$tmp/expected/A.TXT" "$(host "$disk" A.TXT)" || failed=1
    for name in NEW LONGNAME/ANOTHER1/DEEPEST; do
        [[ -n $(host "$disk" "$name") ]] || { echo "Falta $name" >&2; failed=1; }
    done
    for name in SUB/BIG.BIN SUB/D.TXT TREE; do
        [[ -z $(host "$disk" "$name") ]] || { echo "Sobrou $name" >&2; failed=1; }
    done
    if ((failed)); then
        echo "Falhou: $system" >&2
        exit 1
    fi
    echo "OK: $system"
}

run_openmsx() {
    local system=$1 width=$2
    shift 2
    timeout 120 flatpak run --env=TBC_TEST_DIR="$tmp" --env=TBC_SYSTEM="$system" \
        --env=TBC_WIDTH="$width" --env=TBC_SYM="$PWD/.dist/TBC.sym" \
        ${steps:+--env=TBC_STEPS="$steps"} \
        --command=openmsx org.openmsx.openMSX "$@" -script "$PWD/TESTS/dos2.tcl"
}

# Disco do teste de copia de pastas (TESTS/dos2copy.tcl). DEST/TREE ja existe.
make_copy_files() {
    local i tree=$1/TREE
    mkdir -p "$tree/DEEP/DEEPER" "$tree/DEEP/LAST" "$tree/EMPTY" "$1/OTHER" \
        "$1/NEST/IN/NEST" "$1/DEST/TREE"
    cp .dist/TBC.COM "$1/"
    printf 'RAMDISK 16\r\nASSIGN B: H:\r\nTBC\r\n' > "$1/AUTOEXEC.BAT"
    printf 'zzz' > "$1/Z.TXT"
    printf 'x' > "$1/OTHER/X.TXT"
    printf 'q' > "$1/NEST/IN/NEST/Q.TXT"
    printf 'one' > "$tree/ONE.TXT"
    : > "$tree/ZERO.DAT"
    printf '2' > "$tree/DEEP/DEEPER/TWO.TXT"
    printf '3' > "$tree/DEEP/LAST/THREE.TXT"
    for i in {1..20}; do printf '%s' "$i" > "$tree/DEEP/F$i.DAT"; done
    printf 'stale' > "$1/DEST/TREE/ONE.TXT"
    printf 'keep' > "$1/DEST/TREE/KEEP.TXT"
}

# nome do sistema, pasta com o conteudo final do disco
report_copy() {
    local system=$1 disk=$2 failed=0 name
    if ! grep -q "^$system actual=ok$" "$tmp/result-$system.txt"; then
        cat "$tmp/result-$system.txt" >&2
        failed=1
    fi
    while IFS= read -r name; do
        cmp "$tmp/copy/$name" "$(host "$disk" "DEST/$name")" || failed=1
    done < <(cd "$tmp/copy" && find TREE OTHER Z.TXT -type f)
    for name in TREE/EMPTY TREE/DEEP/DEEPER TREE/DEEP/LAST; do
        [[ -d $(host "$disk" "DEST/$name") ]] || { echo "Falta $name" >&2; failed=1; }
    done
    [[ $(cat "$(host "$disk" DEST/TREE/KEEP.TXT)") == keep ]] || failed=1
    # apagados no fim do roteiro
    for name in NEST OTHER Z.TXT TREE; do
        [[ -z $(host "$disk" "$name") ]] || { echo "Sobrou $name" >&2; failed=1; }
    done
    if ((failed)); then
        echo "Falhou: copia $system" >&2
        exit 1
    fi
    echo "OK: copia $system"
}

# atributos R, H e S de um caminho na imagem do HD
attributes() {
    mattrib -i "$tmp/copy.img@@1M" "::/$1" | sed 's/[A-Z]:\/.*//; s/::.*//; s/[^RHS]//g'
}

# nome da imagem, pasta com o conteudo
make_hd() {
    truncate -s 16M "$1"
    printf 'label: dos\nstart=2048, type=6, bootable\n' | sfdisk -q "$1"
    mformat -i "$1@@1M" -h 16 -s 63 -H 2048 -T $((15 * 2048)) ::
    mcopy -s -i "$1@@1M" "$2"/* ::
}

steps=
make_files "$tmp/expected"
make_copy_files "$tmp/copy"
# conteudo aleatorio maior que a memoria auxiliar do teste de copia no Nextor
head -c 40000 /dev/urandom > "$tmp/copy/TREE/BIG.BIN"

if [[ -n ${TBC_DOS2_DIR:-} ]]; then
    make_files "$tmp/diskA"
    make_tree "$tmp/diskA"
    cp "$tmp/expected/SUB/BIG.BIN" "$tmp/diskA/SUB/"
    cp "$TBC_DOS2_DIR/MSXDOS2.SYS" "$TBC_DOS2_DIR/COMMAND2.COM" "$tmp/diskA/"
    run_openmsx dos2 80 -machine Panasonic_FS-A1ST -diska "$tmp/diskA"
    report dos2 "$tmp/diskA"

    cp -r "$tmp/copy" "$tmp/copyA"
    cp "$TBC_DOS2_DIR/MSXDOS2.SYS" "$TBC_DOS2_DIR/COMMAND2.COM" "$tmp/copyA/"
    steps=$PWD/TESTS/dos2copy.tcl
    rm "$tmp/result-dos2.txt"
    # imagem .dsk: com a pasta como disco, o openMSX 22 falha (segfault) no Move
    run_openmsx dos2 80 -machine Panasonic_FS-A1ST -command \
        "diskmanipulator create $tmp/copyA.dsk -dos2 720; diska $tmp/copyA.dsk; diskmanipulator import diska $tmp/copyA"
    mkdir "$tmp/result-copyA"
    mcopy -s -n -i "$tmp/copyA.dsk" '::*' "$tmp/result-copyA/"
    report_copy dos2 "$tmp/result-copyA"
    steps=
fi

if [[ -n ${TBC_NEXTOR_DIR:-} ]]; then
    nextor=(-machine Gradiente_Expert_GPC-1 -ext "${TBC_NEXTOR_EXT:-nextor-ide}"
        -ext ram512k)
    make_files "$tmp/hd"
    make_tree "$tmp/hd"
    cp "$tmp/expected/SUB/BIG.BIN" "$tmp/hd/SUB/"
    cp "$TBC_NEXTOR_DIR/NEXTOR.SYS" "$TBC_NEXTOR_DIR/COMMAND2.COM" "$tmp/hd/"
    image=$tmp/hd.img
    make_hd "$image" "$tmp/hd"
    # o Del tambem apaga somente leitura, ocultos e de sistema (pastas
    # somente leitura o proprio DOS nao permite apagar)
    mattrib -i "$image@@1M" +r ::/TREE/ONE.TXT
    mattrib -i "$image@@1M" +h ::/TREE/DEEP/DEEPER ::/TREE/DEEP/F1.DAT
    mattrib -i "$image@@1M" +r +h +s ::/TREE/DEEP/F2.DAT
    run_openmsx nextor 40 "${nextor[@]}" -command "hda {$image}"
    mkdir "$tmp/result-hd"
    mcopy -s -n -i "$image@@1M" '::*' "$tmp/result-hd/"
    report nextor "$tmp/result-hd"

    cp -r "$tmp/copy" "$tmp/copy-hd"
    cp "$TBC_NEXTOR_DIR/NEXTOR.SYS" "$TBC_NEXTOR_DIR/COMMAND2.COM" "$tmp/copy-hd/"
    make_hd "$tmp/copy.img" "$tmp/copy-hd"
    mattrib -i "$tmp/copy.img@@1M" +h ::/TREE/DEEP/DEEPER ::/TREE/DEEP/F1.DAT
    mattrib -i "$tmp/copy.img@@1M" +r +h +s ::/TREE/DEEP/F2.DAT
    steps=$PWD/TESTS/dos2copy.tcl
    rm "$tmp/result-nextor.txt"
    # com 160 KB a copia nao cabe de uma vez na memoria auxiliar
    nextor[-1]=$(realpath -m --relative-to="$HOME/.openMSX/share/extensions" TESTS/ram160k)
    run_openmsx nextor 40 "${nextor[@]}" -command "hda {$tmp/copy.img}"
    mkdir "$tmp/result-copy"
    mcopy -s -n -i "$tmp/copy.img@@1M" '::*' "$tmp/result-copy/"
    report_copy nextor "$tmp/result-copy"
    # oculto e de sistema sao mantidos; somente leitura nao
    for pair in DEEPER:H F1.DAT:H F2.DAT:SH; do
        found=$(attributes "DEST/TREE/DEEP/${pair%:*}")
        [[ $found == "${pair#*:}" ]] || {
            echo "Atributos de ${pair%:*}: '$found'" >&2
            exit 1
        }
    done
    echo "OK: atributos nextor"
fi
