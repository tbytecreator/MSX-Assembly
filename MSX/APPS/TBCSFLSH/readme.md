# TBC Spider Flasher

Aplicativo em Assembly Z80 para MSX-DOS que lista arquivos `.ROM` e tem como objetivo gravá-los no cartucho [Spider Flash](https://github.com/konkotgit/MSX-Spider-Flash-Cart) usando o [WRTSST.COM](https://github.com/hra1129/MSX_MegaSCC_for_SST39SF040/tree/main/tools/wrtsst).

**Atenção:** a rotina de gravação apresenta falhas conhecidas. Não use a opção de flash até que ela seja corrigida.

## Documentação e pastas

- [DOCS/MANUAL.MD](DOCS/MANUAL.MD): manual de uso.
- [DOCS/REQUISITOS.MD](DOCS/REQUISITOS.MD): descrição e requisitos do projeto.
- [SRC/](SRC/): código-fonte em Assembly Z80.
- [DOS/A/](DOS/A/): arquivos de inicialização do MSX-DOS, aplicativo e WRTSST.COM.
- [DOS/B/](DOS/B/): arquivos da segunda unidade usada pelo emulador.
- [.dist/](.dist/): arquivos gerados pela compilação.

## Compilação e emulação

Execute `./make.sh` para compilar com PASMO, copiar `TBCSFLSH.COM` para `DOS/A/` e iniciar o openMSX com a máquina Gradiente Expert GPC-1. O script requer PASMO, Flatpak e o aplicativo Flatpak `org.openmsx.openMSX`.
