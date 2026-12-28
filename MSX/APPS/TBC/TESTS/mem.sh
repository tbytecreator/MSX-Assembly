#!/usr/bin/env bash
# Memory Mapper e MegaRAM no MSX-DOS 1 (no DOS 2/Nextor, veja dos2.sh)
set -euo pipefail

cd -- "$(dirname -- "$0")/.."
mkdir -p .dist
tmp=$(mktemp -d "$PWD/.dist/mem-XXXXXX")
trap 'rm -rf -- "$tmp"' EXIT

# -ext so aceita nomes, procurados em share/extensions
megaram16=$(realpath -m --relative-to="$HOME/.openMSX/share/extensions" TESTS/megaram16)

# nome, blocos de 16 KB esperados, lotes da copia esperados, maquina, extensoes
run_case() {
    local name=$1 blocks=$2 batches=$3 machine=$4
    shift 4
    local drives=(-diska "$tmp/diskA" -diskb "$tmp/diskB")
    if [[ $name == turbor ]]; then
        # os drives da extensao sao A: e B:; diskc so existe como comando
        drives=(-diskb "$tmp/diskA" -command "diskc {$tmp/diskB}")
    fi
    rm -rf -- "$tmp/diskA" "$tmp/diskB"
    mkdir "$tmp/diskA" "$tmp/diskB"
    cp DOS/A/MSXDOS.SYS DOS/A/COMMAND.COM .dist/TBC.COM "$tmp/diskA/"
    printf 'TBC\r\n' > "$tmp/diskA/AUTOEXEC.BAT"
    head -c 40000 /dev/urandom > "$tmp/diskB/BIG.BIN"
    seq -f 'linha %05g' 1000 | head -c 10000 > "$tmp/diskB/BIG.TXT"
    : > "$tmp/diskB/EMPTY.BIN"
    head -c 16384 /dev/urandom > "$tmp/diskB/EXACT.BIN"
    timeout 200 flatpak run --env=TBC_TEST_DIR="$tmp" --env=TBC_CASE="$name" \
        --env=TBC_BLOCKS="$blocks" --env=TBC_BATCHES="$batches" \
        --env=TBC_SYM="$PWD/.dist/TBC.sym" \
        --command=openmsx org.openmsx.openMSX -machine "$machine" \
        -ext Mitsubishi_ML-30DC_ML-30FD "$@" "${drives[@]}" \
        -script "$PWD/TESTS/mem.tcl"
    local failed=0 file copy
    grep -q "^$name actual=ok$" "$tmp/result-$name.txt" || failed=1
    for file in BIG.BIN BIG.TXT EMPTY.BIN EXACT.BIN; do
        # o openMSX grava em minusculas o que o MSX cria
        copy=$(find "$tmp/diskA" -iname "$file")
        if [[ -z $copy ]] || ! cmp "$tmp/diskB/$file" "$copy"; then
            echo "Copia diferente: $file" >&2
            failed=1
        fi
    done
    if ((failed)); then
        cat "$tmp/result-$name.txt" >&2
        echo "Falhou: mem $name" >&2
        exit 1
    fi
    echo "OK: mem $name"
}

expert=Gradiente_Expert_GPC-1
run_case none 0 19 $expert
run_case megaram16 1 7 $expert -ext "$megaram16"
run_case megaram 32 4 $expert -ext megaram
run_case mapper 32 4 $expert -ext ram512k
# o expansor poe os dois cartuchos em subslots
run_case both 64 4 $expert -ext slotexpander -ext ram512k -ext megaram
run_case msx2 32 4 Sanyo_PHC-23 -ext megaram
# turbo R: mesmo em modo DOS 1 ha rotinas de mapper. Dos 16 segmentos (256 KB),
# 4 sao a memoria do DOS, 4 guardam as ROMs do modo DRAM e 2 sao do kernel
run_case turbor 6 4 Panasonic_FS-A1ST
