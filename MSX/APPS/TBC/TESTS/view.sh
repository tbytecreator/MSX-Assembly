#!/usr/bin/env bash
set -euo pipefail

cd -- "$(dirname -- "$0")/.."
tmp=$(mktemp -d "$PWD/.dist/view-XXXXXX")
cleanup() {
    rm -f "$tmp/diskA/MSXDOS.SYS" "$tmp/diskA/COMMAND.COM" "$tmp/diskA/TBC.COM" \
        "$tmp/diskA/AUTOEXEC.BAT" "$tmp/diskB/A.BIN" "$tmp/diskB/B.DAT" \
        "$tmp/diskB/C" "$tmp/diskB/D.TXT" "$tmp/diskB/E.BIN" \
        "$tmp/diskB/F" "$tmp/result-view40.txt" "$tmp/result-view80.txt"
    rmdir "$tmp/diskA" "$tmp/diskB" "$tmp"
}
trap cleanup EXIT

mkdir "$tmp/diskA" "$tmp/diskB"
cp DOS/A/MSXDOS.SYS DOS/A/COMMAND.COM .dist/TBC.COM "$tmp/diskA/"
printf 'TBC\r\n' > "$tmp/diskA/AUTOEXEC.BAT"
printf '\x00\x01\x09\x0A\x0D\x1A\x1F\x20\x41\x5A\x61\x7A\x7E\x7F\x80\xFF' > "$tmp/diskB/A.BIN"
dd if=/dev/zero bs=168 count=1 status=none >> "$tmp/diskB/A.BIN"
printf '\xA1\xB2' >> "$tmp/diskB/A.BIN"
dd if=/dev/zero bs=182 count=1 status=none >> "$tmp/diskB/A.BIN"
printf '\xC3\xD4' >> "$tmp/diskB/A.BIN"
dd if=/dev/zero bs=30 count=1 status=none >> "$tmp/diskB/A.BIN"
dd if=/dev/zero bs=368 count=1 status=none > "$tmp/diskB/B.DAT"
printf 'AB\x00CD\x7F!' > "$tmp/diskB/C"
printf 'HELLO\r\nWORLD\t!' > "$tmp/diskB/D.TXT"
: > "$tmp/diskB/E.BIN"
printf '%4096s' '' | tr ' ' X > "$tmp/diskB/F"
printf '\x00' >> "$tmp/diskB/F"

for width in 40 80; do
    if [[ $width == 40 ]]; then
        machine=Gradiente_Expert_GPC-1
    else
        machine=Sanyo_PHC-23
    fi
    timeout 80 flatpak run --env=TBC_TEST_DIR="$tmp" --env=TBC_WIDTH="$width" \
        --command=openmsx org.openmsx.openMSX -machine "$machine" \
        -ext Mitsubishi_ML-30DC_ML-30FD -diska "$tmp/diskA" -diskb "$tmp/diskB" \
        -script "$PWD/TESTS/view.tcl"
    if ! grep -q "^view width=$width actual=ok$" "$tmp/result-view$width.txt"; then
        cat "$tmp/result-view$width.txt" >&2
        echo "Falhou: view$width" >&2
        exit 1
    fi
    echo "OK: view$width"
done
