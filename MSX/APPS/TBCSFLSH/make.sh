#!/usr/bin/env bash
set -euo pipefail

cd -- "$(dirname -- "$0")"

for tool in pasmo flatpak; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "Erro: $tool nao encontrado." >&2
        exit 1
    fi
done

for file in DOS/A/MSXDOS.SYS DOS/A/COMMAND.COM DOS/A/AUTOEXEC.BAT DOS/A/WRTSST.COM; do
    if [[ ! -f "$file" ]]; then
        echo "Erro: $file nao encontrado." >&2
        exit 1
    fi
done

if ! flatpak info org.openmsx.openMSX >/dev/null 2>&1; then
    echo "Erro: Flatpak org.openmsx.openMSX nao instalado." >&2
    exit 1
fi

echo "Compilando TBCSFLSH..."
mkdir -p .dist DOS/B
pasmo -I SRC SRC/TBCSFLSH.ASM .dist/TBCSFLSH.COM .dist/TBCSFLSH.sym
cp -- .dist/TBCSFLSH.COM DOS/A/TBCSFLSH.COM
rm -f -- DOS/A/TBCFLSH.COM

echo "Iniciando openMSX com o Gradiente GPC-1..."
exec flatpak run org.openmsx.openMSX \
    -machine Gradiente_Expert_GPC-1 -ext Mitsubishi_ML-30DC_ML-30FD \
    -diska "$PWD/DOS/A" -diskb "$PWD/DOS/B" "$@"
