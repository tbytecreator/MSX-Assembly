#!/usr/bin/env bash
# openMSX MSX turbo R com Nextor: DOS/A2 na unidade A: e DOS/B2 na unidade B:
set -euo pipefail

cd -- "$(dirname -- "$0")"

for tool in pasmo flatpak realpath; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "Erro: $tool nao encontrado." >&2
        exit 1
    fi
done

for file in DOS/A2/NEXTOR.SYS DOS/A2/COMMAND2.COM DOS/A2/AUTOEXEC.BAT DOS/nextor-floppy.xml; do
    if [[ ! -f "$file" ]]; then
        echo "Erro: $file nao encontrado; consulte DOCS/DESENVOLVIMENTO.md." >&2
        exit 1
    fi
done

if ! flatpak info org.openmsx.openMSX >/dev/null 2>&1; then
    echo "Erro: Flatpak org.openmsx.openMSX nao instalado." >&2
    exit 1
fi

echo "Compilando TBS..."
mkdir -p .dist DOS/B2
pasmo -I src src/TBS.ASM .dist/TBS.COM .dist/TBS.sym
cp -- .dist/TBS.COM DOS/A2/TBS.COM

# -ext so aceita nomes, procurados em share/extensions: o caminho relativo a
# essa pasta usa o XML do projeto sem instala-lo na configuracao do usuario.
extension=$(realpath -m --relative-to="$HOME/.openMSX/share/extensions" DOS/nextor-floppy)

echo "Iniciando openMSX turbo R com Nextor: DOS/A2 em A: e DOS/B2 em B:..."
# O Nextor da A: ao primeiro drive da Mitsubishi (diskb do openMSX) e B: ao
# drive interno do turbo R (diska).
exec flatpak run org.openmsx.openMSX \
    -machine Panasonic_FS-A1ST -ext "$extension" -ext Mitsubishi_ML-30DC_ML-30FD \
    -diskb "$PWD/DOS/A2" -diska "$PWD/DOS/B2" "$@"
