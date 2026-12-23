#!/usr/bin/env bash
set -euo pipefail

cd -- "$(dirname -- "$0")/.."
tmp=$(mktemp -d "$PWD/.dist/test-XXXXXX")
cleanup() {
    rm -f "$tmp/diskA/MSXDOS.SYS" "$tmp/diskA/COMMAND.COM" "$tmp/diskA/TBC.COM" \
        "$tmp/diskA/AUTOEXEC.BAT" "$tmp/diskB/A.COM" "$tmp/diskB/B.BAT" \
        "$tmp/diskB/C.EXE" "$tmp/diskB/D.TXT" "$tmp/diskB/E.COM" \
        "$tmp/diskB/F.BAT" "$tmp/diskB/F.COM" "$tmp/diskB/MARK.COM" \
        "$tmp/result-com.txt" "$tmp/result-bat.txt" "$tmp/result-exe.txt" \
        "$tmp/result-txt.txt" "$tmp/result-empty.txt" "$tmp/result-collision.txt" \
        "$tmp/result-header40.txt" "$tmp/result-header80.txt"
    rmdir "$tmp/diskA" "$tmp/diskB" "$tmp"
}
trap cleanup EXIT

mkdir "$tmp/diskA" "$tmp/diskB"
cp DOS/A/MSXDOS.SYS DOS/A/COMMAND.COM .dist/TBC.COM "$tmp/diskA/"
printf 'TBC\r\n' > "$tmp/diskA/AUTOEXEC.BAT"
for spec in 'A A1 1' 'C C3 1' 'F F1 1' 'MARK B2 0'; do
    read -r name marker args <<< "$spec"
    "${PASMO:-pasmo}" --equ "MARKER=0x$marker" --equ "CHECKARGS=$args" \
        TESTS/exec.asm "$tmp/diskB/$name.COM"
done
mv "$tmp/diskB/C.COM" "$tmp/diskB/C.EXE"
printf 'B:MARK\r\n' > "$tmp/diskB/B.BAT"
printf 'B:MARK\r\n' > "$tmp/diskB/F.BAT"
printf 'TEXT\r\n' > "$tmp/diskB/D.TXT"
: > "$tmp/diskB/E.COM"

run_case() {
    local name=$1 cursor=$2 marker=$3 modal=$4 ui=$5 batch=$6
    timeout 45 flatpak run --env=TBC_TEST_DIR="$tmp" --env=TBC_CASE="$name" \
        --env=TBC_CURSOR="$cursor" --command=openmsx org.openmsx.openMSX \
        -machine Gradiente_Expert_GPC-1 -ext Mitsubishi_ML-30DC_ML-30FD \
        -diska "$tmp/diskA" -diskb "$tmp/diskB" -script "$PWD/TESTS/exec.tcl"
    if ! grep -Eq "^enter drive=2 cursor=$cursor marker=$marker modal=$modal ui=$ui batchname=$batch$" \
        "$tmp/result-$name.txt"; then
        cat "$tmp/result-$name.txt" >&2
        echo "Falhou: $name" >&2
        return 1
    fi
    echo "OK: $name"
}

run_header() {
    local name=$1 width=$2
    local args=()
    if [[ $width == 40 ]]; then
        args=(-machine Gradiente_Expert_GPC-1 -ext Mitsubishi_ML-30DC_ML-30FD
            -diska "$tmp/diskA" -diskb "$tmp/diskB")
    else
        args=(-machine Sanyo_PHC-23 -ext Mitsubishi_ML-30DC_ML-30FD
            -diska "$tmp/diskA" -diskb "$tmp/diskB")
    fi
    timeout 45 flatpak run --env=TBC_TEST_DIR="$tmp" --env=TBC_CASE="$name" \
        --env=TBC_WIDTH="$width" --command=openmsx org.openmsx.openMSX \
        "${args[@]}" -script "$PWD/TESTS/header.tcl"
    if ! grep -Eq "^header width=$width actual=ok redraw=ok$" "$tmp/result-$name.txt"; then
        cat "$tmp/result-$name.txt" >&2
        echo "Falhou: $name" >&2
        return 1
    fi
    echo "OK: $name"
}

run_header header40 40
run_header header80 80
run_case com 0 161 0 0 4155544f45584543424154
run_case bat 1 178 0 0 4220202020202020424154
run_case exe 2 195 0 0 4155544f45584543424154
run_case txt 3 255 0 1 4155544f45584543424154
run_case empty 4 255 1 1 4155544f45584543424154
run_case collision 6 241 0 0 4155544f45584543424154
