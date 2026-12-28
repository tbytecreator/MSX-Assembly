#!/usr/bin/env bash
# Testes de subdiretorios no MSX-DOS 2 (turbo R, 80 colunas) e no Nextor
# (MSX 1, 40 colunas). Os arquivos de sistema nao sao distribuidos:
#   TBC_DOS2_DIR    pasta com MSXDOS2.SYS e COMMAND2.COM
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
    for name in SUB/BIG.BIN SUB/D.TXT; do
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
        --env=TBC_WIDTH="$width" --command=openmsx org.openmsx.openMSX \
        "$@" -script "$PWD/TESTS/dos2.tcl"
}

make_files "$tmp/expected"

if [[ -n ${TBC_DOS2_DIR:-} ]]; then
    make_files "$tmp/diskA"
    cp "$tmp/expected/SUB/BIG.BIN" "$tmp/diskA/SUB/"
    cp "$TBC_DOS2_DIR/MSXDOS2.SYS" "$TBC_DOS2_DIR/COMMAND2.COM" "$tmp/diskA/"
    run_openmsx dos2 80 -machine Panasonic_FS-A1ST -diska "$tmp/diskA"
    report dos2 "$tmp/diskA"
fi

if [[ -n ${TBC_NEXTOR_DIR:-} ]]; then
    make_files "$tmp/hd"
    cp "$tmp/expected/SUB/BIG.BIN" "$tmp/hd/SUB/"
    cp "$TBC_NEXTOR_DIR/NEXTOR.SYS" "$TBC_NEXTOR_DIR/COMMAND2.COM" "$tmp/hd/"
    image=$tmp/hd.img
    truncate -s 16M "$image"
    printf 'label: dos\nstart=2048, type=6, bootable\n' | sfdisk -q "$image"
    mformat -i "$image@@1M" -h 16 -s 63 -H 2048 -T $((15 * 2048)) ::
    mcopy -s -i "$image@@1M" "$tmp"/hd/* ::
    run_openmsx nextor 40 -machine Gradiente_Expert_GPC-1 \
        -ext "${TBC_NEXTOR_EXT:-nextor-ide}" -ext ram512k -command "hda {$image}"
    mkdir "$tmp/result-hd"
    mcopy -s -n -i "$image@@1M" '::*' "$tmp/result-hd/"
    report nextor "$tmp/result-hd"
fi
