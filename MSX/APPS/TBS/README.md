# TBS - TByte Sorter

TBS ordena alfabeticamente as entradas da unidade indicada, inclusive as de
todas as subpastas, em **MSX-DOS 2 ou Nextor**. O programa é escrito em
Assembly Z80 e usa acesso a setores do próprio DOS; não requer utilitários
externos no MSX.

## Uso

```text
A>TBS A:
A>TBS B:
```

O argumento é obrigatório e deve ser uma unidade de `A:` a `H:`. Não é
necessário informar um caminho: a ordenação começa na raiz da unidade, não
no diretório atual. Letras minúsculas também são aceitas (`TBS b:`).

- Em cada diretório, os subdiretórios vêm primeiro, em ordem alfabética, e
  depois os arquivos, também em ordem alfabética.
- A comparação ignora diferenças entre maiúsculas e minúsculas; primeiro
  compara o nome de 8 caracteres e depois a extensão de 3. Os espaços de
  preenchimento vêm antes dos demais caracteres. Caracteres acima de 127
  seguem a ordem numérica do conjunto de caracteres do disco (OEM).
- Entradas ocultas e de sistema também são ordenadas. `.` e `..` ficam no
  início de cada subdiretório. O rótulo de volume, se presente, é preservado;
  se não estiver no início da raiz, pode ser movido para o fim.
- As entradas de nome longo (LFN) são movidas junto com o nome curto; os
  metadados e os dados dos arquivos não são alterados.
- Entradas apagadas são preservadas em sua ordem relativa, depois das entradas
  ativas. O programa não é uma ferramenta de recuperação; não há garantia de
  recuperação após a reorganização de diretórios.
- FAT12 e FAT16 são suportados. FAT32, outros sistemas de arquivos e MSX-DOS 1
  não são suportados. No MSX-DOS 2, FAT16 não é suportado pelo próprio DOS.
- A profundidade máxima de subdiretórios é 64. Diretórios repetidos ou cadeias
  de FAT inválidas são recusados.

**Faça backup antes de usar em dados importantes.** O programa altera os
setores dos diretórios, mas não altera o conteúdo dos arquivos nem a FAT.
Se houver erro de mídia ou interrupção durante a escrita, parte da ordenação
pode ter sido aplicada. Não remova a mídia e não desligue o computador durante
a execução. Não execute outro programa que altere a mesma unidade ao mesmo
tempo. Não é necessária confirmação interativa.

Ao trocar entradas, o TBS retira temporariamente os nomes antigos antes de
gravar os novos; uma interrupção nesse intervalo pode exigir recuperação de
entradas apagadas. Isso evita que dispositivos que sincronizam nomes (como a
pasta usada como disco pelo openMSX) interpretem a troca como exclusão.

O programa informa a conclusão ou o erro na tela e retorna um código de
saída. `0` significa sucesso; erros do DOS preservam seu código e os erros
próprios são `F0` (FAT), `F1` (profundidade), `F2` (formato), `F3`
(diretório repetido), `F4` (sistema), `F5` (sintaxe) e `F6` (memória/limite).

## Compilação

Requer `make` e [PASMO](https://pasmo.speccy.org/):

```sh
make
```

O resultado é `.dist/TBS.COM`; copie esse arquivo para um disco MSX-DOS.
Os fontes do programa estão em `src/`.

## Testes

```sh
make test
```

Os testes de integração usam Python 3, `mtools`, `sfdisk` e o openMSX
Flatpak (`org.openmsx.openMSX`). Informe as pastas com os arquivos de
sistema, que não são distribuídos com o projeto:

```sh
TBS_DOS2_DIR=/pasta/com/dos2 \
TBS_NEXTOR_DIR=/pasta/com/nextor \
make test
```

- `TBS_DOS2_DIR`: `MSXDOS2.SYS` e `COMMAND2.COM`; usa turbo R e FAT12.
- `TBS_NEXTOR_DIR`: `NEXTOR.SYS` e `COMMAND2.COM`; usa FAT16 em HD. A
  extensão padrão é `nextor-ide`; altere com `TBS_NEXTOR_EXT` se necessário.
- Se as variáveis não forem definidas, os testes de DOS2 são pulados e o
  Nextor é testado apenas se houver uma instalação detectável no projeto
  irmão TBC.

Os testes verificam sintaxe, ordem (pastas antes dos arquivos) na raiz e em
subdiretórios, nomes longos,
entradas apagadas, conteúdo dos arquivos e idempotência (a segunda execução
não muda a imagem).
