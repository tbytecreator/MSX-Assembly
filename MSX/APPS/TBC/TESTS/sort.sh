#!/usr/bin/env bash
set -euo pipefail

cd -- "$(dirname -- "$0")/.."
tmp=$(mktemp -d "$PWD/.dist/sort-XXXXXX")
cleanup() {
    rm -f "$tmp/diskA/MSXDOS.SYS" "$tmp/diskA/COMMAND.COM" "$tmp/diskA/TBC.COM" \
        "$tmp/diskA/AUTOEXEC.BAT" "$tmp/diskB/A.TXT" "$tmp/diskB/B.TXT" \
        "$tmp/diskB/C.TXT" "$tmp/diskB/D.TXT" "$tmp/diskB/E.TXT" \
        "$tmp/diskA/a.txt" "$tmp/diskA/d.txt" "$tmp/result-sort.txt"
    rmdir "$tmp/diskA" "$tmp/diskB" "$tmp"
}
trap cleanup EXIT

mkdir "$tmp/diskA" "$tmp/diskB"
cp DOS/A/MSXDOS.SYS DOS/A/COMMAND.COM .dist/TBC.COM "$tmp/diskA/"
printf 'TBC\r\n' > "$tmp/diskA/AUTOEXEC.BAT"

# nome, tamanho em bytes, data
while read -r name size date; do
    head -c "$size" /dev/zero > "$tmp/diskB/$name"
    touch -d "$date 12:00" "$tmp/diskB/$name"
done <<'EOF'
A.TXT 300 1999-10-31
B.TXT 70000 1988-03-05
C.TXT 5000 2026-12-28
D.TXT 5000 1999-08-01
E.TXT 256 1999-07-31
EOF

timeout 80 flatpak run --env=TBC_TEST_DIR="$tmp" \
    --command=openmsx org.openmsx.openMSX -machine Gradiente_Expert_GPC-1 \
    -ext Mitsubishi_ML-30DC_ML-30FD -diska "$tmp/diskA" -diskb "$tmp/diskB" \
    -script "$PWD/TESTS/sort.tcl"

if ! grep -q "^sort actual=ok$" "$tmp/result-sort.txt"; then
    cat "$tmp/result-sort.txt" >&2
    echo "Falhou: sort" >&2
    exit 1
fi
echo "OK: sort"
