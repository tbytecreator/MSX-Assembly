# TBC - Documentação de desenvolvimento

TBC (Tbyte Commander) é um gerenciador de arquivos em dois painéis, inspirado no
[Norton Commander](https://en.wikipedia.org/wiki/Norton_Commander), para **MSX 1 ou superior**
rodando **MSX-DOS 1, MSX-DOS 2 ou Nextor**. Escrito em Assembly Z80, compilado com
[PASMO](https://pasmo.speccy.org/).

## Compilação

```bash
make            # gera .dist/TBC.COM (e .dist/TBC.sym)
# ou diretamente:
pasmo -I SRC SRC/TBC.ASM .dist/TBC.COM .dist/TBC.sym
```

Formato de saída: binário puro (`.COM`), `org 0100h`. Copie `TBC.COM` para um
disco MSX-DOS e execute `TBC`.

`make test` compila e executa os testes no openMSX Flatpak: cabeçalho e RAM
em 40 colunas (Gradiente Expert) e 80 colunas (Sanyo PHC-23); ENTER para COM
e EXE na unidade B sem argumentos, BAT que chama outro programa, TXT sem
ação, COM vazio e seleção exata quando COM e BAT têm o mesmo nome. Também
exercita o visualizador em 40 e 80 colunas: seleção, hexadecimal/ASCII,
paginação e modo texto. Os discos de teste são temporários e não alteram
`DOS/A` nem `DOS/B`. Use `make test-view` para executar apenas os testes
do visualizador.

`make test-mem` (também chamado por `make test`) testa a memória auxiliar no
MSX-DOS 1: sem periférico, MegaRAM de 16 KB (`TESTS/megaram16.xml`, que força
vários lotes) e de 512 KB, mapper externa, as duas em um expansor de slot, um
MSX2 e a mapper interna do turbo R. Confere blocos detectados, cabeçalho,
páginas do visualizador nas fronteiras de 4, 8 e 16 KB e os arquivos copiados
byte a byte.

`make test-dos2` (também chamado por `make test`) exercita MkDir, a remoção de
pastas pelo Del,
navegação e operações em subpastas; um segundo roteiro (`TESTS/dos2copy.tcl`)
testa a cópia e o Move de pastas, inclusive para um RAMDISK e com disco cheio.
No DOS 2 esse segundo roteiro usa uma imagem `.dsk` (extraída com `mtools`),
porque o openMSX 22 falha com a pasta como disco durante o Move. Os dois
conferem a janela de progresso com um breakpoint, usando os endereços de
`.dist/TBC.sym`. Como os
arquivos de sistema não são distribuídos, informe onde estão; sem as variáveis,
o teste é pulado:

```sh
TBC_DOS2_DIR=/pasta/com/dos2 TBC_NEXTOR_DIR=/pasta/com/nextor make test-dos2
```

- `TBC_DOS2_DIR` (`MSXDOS2.SYS` e `COMMAND2.COM`): turbo R, 80 colunas
  (requer `mtools`).
- `TBC_NEXTOR_DIR` (`NEXTOR.SYS` e `COMMAND2.COM`): MSX 1, 40 colunas, com um
  HD FAT16 criado por `sfdisk` e `mtools`. Requer uma extensão do openMSX com
  o kernel Nextor, indicada por `TBC_NEXTOR_EXT` (padrão: `nextor-ide`).

## Execução no openMSX Flatpak

No Linux, execute na pasta do projeto:

```sh
./make.sh
# ou: make run
# MSX turbo R (80 colunas):
./make80.sh
```

`make.sh` é um script Bash para Linux, não um
arquivo de lote do Windows. Ele compila com PASMO, copia `TBC.COM` para `DOS/A/`
e inicia `org.openmsx.openMSX` usando `Gradiente_Expert_GPC-1`, a extensão
`Mitsubishi_ML-30DC_ML-30FD`, `-diska DOS/A/` e `-diskb DOS/B/`.
A extensão Mitsubishi oferece dois drives físicos; a `DDX_3.0` usada no exemplo
HELLODSK emula apenas um drive.
O arquivo `DOS/A/AUTOEXEC.BAT` executa `TBC` quando o MSX-DOS termina de iniciar.
O script cria `DOS/B/` automaticamente se o diretório não existir.
`make80.sh` usa o mesmo fluxo com a máquina `Panasonic_FS-A1ST` e a extensão
Mitsubishi, necessários para executar com as duas pastas de disco. O drive
interno é o `diska` do openMSX, mas os dois drives da extensão são A: e B:
no DOS; por isso o script associa `DOS/A` a `diskb` e `DOS/B` a `diskc`.

### Turbo R com Nextor

```sh
./make2-80.sh
```

`make2-80.sh` compila, copia `TBC.COM` para `DOS/A2/` e inicia o turbo R com o
kernel Nextor, com `DOS/A2` em A: e `DOS/B2` em B:. As duas são pastas comuns:
o que for gravado no MSX aparece no computador.

- `DOS/A2/` é o disco de boot: `NEXTOR.SYS`, `COMMAND2.COM`, `AUTOEXEC.BAT`
  (executa `TBC`) e `TBC.COM`.
- `DOS/nextor-floppy.xml` é uma extensão do openMSX com o kernel Nextor da
  Sunrise IDE, sem HD nem CD-ROM. Com um dispositivo IDE, mesmo vazio, o Nextor
  reserva a letra A: para ele e a pasta de boot passa a ser B:. O script usa o
  XML direto do projeto, sem instalar nada em `~/.openMSX`.
- A ROM do Nextor não está no repositório: ela precisa estar em uma pasta de
  ROMs do openMSX (os SHA1 aceitos estão no XML).
- A: é o primeiro drive da extensão Mitsubishi (`diskb`) e B: é o drive interno
  do turbo R (`diska`).

São necessários o PASMO, o Flatpak do openMSX, os arquivos de ROM para essa
máquina escolhida e extensão e uma cópia de MSX-DOS 1 em `DOS/A/MSXDOS.SYS` e
`DOS/A/COMMAND.COM`. Esses dois arquivos não são distribuídos no repositório;
copie-os de uma instalação de MSX-DOS que você possa utilizar. O Flatpak deve
ter permissão de acesso à pasta do projeto. Confira com
`flatpak info --show-permissions org.openmsx.openMSX`.

Os diretórios `DOS/A/` e `DOS/B/` são discos graváveis compartilhados com o emulador: operações
de apagar, renomear e escrever dentro do MSX alteram os arquivos reais dessa
pasta. Não coloque neles arquivos importantes sem cópia de segurança. Cada
execução do script substitui `DOS/A/TBC.COM` pela versão recém-compilada.

## Estrutura do projeto

| Arquivo         | Conteúdo                                                            |
|-----------------|---------------------------------------------------------------------|
| `SRC/TBC.ASM`   | Ponto de entrada, inicialização, laço principal e saída             |
| `SRC/DEFS.INC`  | Constantes (BDOS, BIOS, VDP, teclas), estruturas e mapa de RAM      |
| `SRC/VIDEO.INC` | Acesso direto ao VDP, fonte de moldura/invertida, impressão decimal |
| `SRC/UI.INC`    | Painéis, barra de teclas e diálogos modais                          |
| `SRC/DIR.INC`   | Leitura/ordenação de diretório, recarga, troca de unidade           |
| `SRC/OPS.INC`   | Copiar, mover, renomear, apagar, visualizar e executar              |
| `SRC/DOS2.INC`  | Detecção do sistema, subdiretórios, MkDir e remoção de pastas       |
| `SRC/MEM.INC`   | Memory Mapper e MegaRAM: detecção, transferências e cópia em lotes  |
| `SRC/DATA.INC`  | Textos da interface                                                 |
| `make.sh`       | Compilação e execução no openMSX Flatpak (Bash no Linux)            |
| `make80.sh`     | Mesmo fluxo no openMSX com MSX turbo R                              |
| `make2-80.sh`   | Turbo R com Nextor                                                  |
| `DOS/A/`        | Disco da unidade A:, com arquivos do DOS e inicialização automática |
| `DOS/B/`        | Disco da unidade B:                                                 |
| `DOS/A2/`       | Disco de boot Nextor (unidade A: em `make2-80.sh`)                  |
| `DOS/B2/`       | Disco da unidade B: em `make2-80.sh`                                |

## Arquitetura

### Alvo

- MSX 1 ou superior, 64 KB de RAM, MSX-DOS 1 (BDOS clássico estilo CP/M,
  FCB, sem subdiretórios), MSX-DOS 2 ou Nextor (subdiretórios).
- Tela: SCREEN 0, 40x24 em MSX 1 e 80x24 em MSX 2 ou superior. A versão é
  lida da ROM principal via `RDSLT`; `LINL40` define a largura antes de
  `INITXT` (chamada com `CALSLT`). Cores branco sobre azul escuro.

### Vídeo

- Escrita direta na VRAM (portas `98h`/`99h`); o endereço da tabela de nomes
  vem de `TXTNAM` e o da tabela de padrões do registrador `RG4SAV` da BIOS
  (normalmente `0800h` em 40 colunas e `1000h` em 80). O endereço é
  configurado com `DI`/`EI` para não
  colidir com a interrupção da BIOS.
- Moldura: padrões próprios nos códigos 1..8 (`CH_*`).
- Seleção: a fonte é duplicada de forma negativa nos códigos `A0h..FFh`
  (`c OR 80h` = negativo de `c`). A variável `INV` (0 ou 80h) é somada a cada
  caractere em `vputc`, produzindo vídeo inverso sem atributos de cor.

### Layout (40 ou 80 colunas)

```ascii
col 0..19 ou 0..39    painel esquerdo
col 20..39 ou 40..79  painel direito
linha 0               nome do programa e sistema à esquerda, RAM livre à direita
linha 1               em branco
linha 2               borda superior: ordem à esquerda e unidade à direita (invertida se painel ativo)
linha 3               caminho da pasta (vazia na raiz)
linhas 4-19           16 entradas (NOME.EXT, tamanho em KB ou <DIR> e, em 80 colunas, data)
linha 20              separador
linha 21              "N files LIVRE K"
linha 22              borda inferior
linha 23              barra de teclas ou instruções do visualizador
```

O cabeçalho mostra a RAM livre da TPA em KB inteiros, calculada a partir do
topo em `0006h` menos `RAM_END` (`AA40h`), somada a 16 KB por bloco da memória
auxiliar (`EXT_BLOCKS`). O valor é alinhado à direita,
separado do título por espaços, e não inclui a área reservada pelo TBC, a
memória do MSX-DOS ou a VRAM. Com o sistema `Nextor` em 40 colunas sobram 9
caracteres; a partir de 1000 KB o rótulo `RAM: ` vira `R:`.

### Teclado

Leitura via BDOS 6 (sem eco). As ações dos painéis usam as teclas numéricas;
`S5` na barra indica Shift+5 (caractere `%` no teclado MSX).
F1–F7 também funcionam (e F8 no DOS 2/Nextor): ao iniciar, o TBC salva os textos de `FNKSTR` (`F87Fh`, F1–F10) e
reprograma F1–F7 para gerar `1`–`7` (F8 para `8` no DOS 2/Nextor; no DOS 1 fica vazia) e Shift+F5 (F10) para gerar `%` (sair); ao sair, restaura os originais.

| Tecla               | Ação                                                          |
|---------------------|---------------------------------------------------------------|
| ↑ / ↓               | move cursor                                                   |
| HOME / SHIFT+HOME   | primeiro / último arquivo                                     |
| TAB, ← , →          | alterna painel ativo                                          |
| ENTER               | entra na pasta ou executa `.COM`, `.BAT` ou `.EXE`            |
| ESPAÇO              | seleciona/desmarca o arquivo sob o cursor                     |
| 1                   | próxima unidade no painel ativo                               |
| 2                   | visualizar texto ou hexadecimal (SPACE/BS paginam, ESC fecha) |
| 3                   | copiar selecionados para a pasta do outro painel              |
| 4                   | mover selecionados para a pasta do outro painel               |
| 5                   | renomear                                                      |
| 6                   | apagar arquivos e pastas selecionados                         |
| 7                   | ordenar o painel ativo: N nome, D data, S tamanho             |
| 8                   | criar pasta (DOS 2 e Nextor)                                  |
| Shift+5             | sair                                                          |

`TBC /1` informa que há um único drive físico. Nesse modo, a troca de unidade
exibe uma mensagem sem sair do programa. Sem `/1`, o vetor de login do BDOS
(`18h`) determina as unidades lógicas; ele pode incluir um B: virtual.

Mensagens, confirmações e a entrada do novo nome aparecem em uma caixa modal
central. As confirmações aceitam Y, N ou ESC; a entrada aceita ENTER ou ESC.
Ao fechar o diálogo, os painéis são redesenhados.

Copiar, mover e apagar 2 ou mais itens (`3`, `4` e `6`) mostra a mesma caixa
com o progresso (`prog_*` em `UI.INC`). `PROG_TOTAL` é calculado antes de começar:
`count_items` soma os itens marcados e `count_tree` percorre cada pasta sem
alterá-la (arquivos, subpastas e a própria pasta). Cada item chama
`prog_item` (nome) e, ao terminar, `prog_done`. `modal_box` zera
`PROG_SHOWN`, por isso a moldura é refeita depois de `Overwrite?` ou de uma
mensagem de erro. A célula cheia da barra é um espaço em vídeo inverso, e
`prog_scale` calcula células e percentual sem estourar 16 bits.
O visualizador prefere o arquivo sob o cursor se estiver marcado; senão usa
o primeiro arquivo marcado ou, sem marcações, a entrada sob o cursor.
O modo texto usa 23 linhas por página: 920 bytes em 40 colunas ou 1840 em
80 colunas. Extensões binárias conhecidas ou bytes fora do ASCII imprimível
e dos controles de texto comuns (`TAB`, `LF`, `FF`, `CR`, `1Ah`) selecionam
o modo hexadecimal. Nesse modo, os endereços de 32 bits ficam à esquerda,
os bytes em hexadecimal no centro e o ASCII à direita; há 8 bytes por linha
em 40 colunas e 16 em 80, com 23 linhas (184/368 bytes por página). O modo
é somente leitura e não avança para uma página vazia depois do fim do arquivo.

### Sistema e subdiretórios

- `detect_os` chama `_DOSVER` (`6Fh`) com os valores mágicos do Nextor
  (`B=5Ah`, `HL=1234h`, `DE=ABCDh`, `IX=0`): `B<2` é DOS 1, `IXh=1` é Nextor e
  o restante é DOS 2. O resultado fica em `OSTYPE`. O Nextor em modo DOS 1 é
  tratado como DOS 1.
- No DOS 2/Nextor a listagem usa `_FFIRST`/`_FNEXT` (`40h`/`41h`), pois as
  funções FCB não devolvem diretórios. `.` é descartado.
- Visualizar, renomear, apagar e copiar arquivos continuam usando FCB, que atua
  no diretório atual de cada unidade. Cada painel guarda o seu caminho
  (`PATH0`/`PATH1`) e **é preciso chamar `panel_chdir` antes de qualquer
  operação com FCB**, principalmente quando os dois painéis usam a mesma
  unidade.
- `MkDir` usa `_CREATE` (`44h`) com o atributo de diretório, que não apaga
  arquivos existentes; erros são traduzidos por `_EXPLAIN` (`66h`).
- O Del (`op_delete`) apaga arquivos por FCB e cada pasta com `remove_tree`.
  Como as pastas vêm antes dos arquivos, `confirm_delete` escolhe a caixa de
  confirmação olhando só o primeiro item.
- `remove_tree` não usa recursão: `PATHBUF` guarda o caminho relativo do nível atual
  e um único FIB percorre o conteúdo com `_FFIRST`/`_FNEXT` (atributos `16h`,
  que incluem ocultos e de sistema). Arquivos são apagados por `_DELETE`
  (`4Dh`) usando o FIB, depois de retirar o somente leitura com `_ATTR`
  (`50h`); ao achar uma subpasta, a busca desce para ela. Um nível vazio é
  apagado e a busca recomeça no nível de cima. Só `.NOFIL` (`D7h`) indica
  nível vazio; qualquer outro erro interrompe a remoção.
- A cópia de pastas usa as funções por *handle* (`_OPEN` `43h` a `_WRITE`
  `49h`) com caminhos absolutos: `PATHBUF` na origem e `CPDST` no destino. O
  arquivo de origem é aberto pelo FIB. Também não há recursão: ao voltar de
  uma subpasta, a busca no nível de cima é refeita até ela. Antes de copiar,
  são recusados origem e destino sobrepostos e, se alguma pasta já existe no
  destino, é pedida a confirmação. `_CREATE` devolve `.DIRX` para uma pasta
  existente (mesclagem) e `.SYSX` para um arquivo de sistema, que é apagado e
  criado de novo.
- O Move (`op_move`) é o próprio `op_copy` com `MOVING=1`: depois de cada
  item copiado sem erro, `remove_source` volta à pasta de origem e o apaga (FCB
  para arquivos, `remove_tree` para pastas). `copy_file` e `copy_tree` devolvem
  C=1 em qualquer falha ou cancelamento, e então nada mais é apagado.
  `PROG_HOLD` impede que a remoção conte de novo na janela de progresso.
- Ao sair, `leave_dirs` deixa cada unidade na pasta do seu painel.

### Dados

- Cada painel (`P_*` em `DEFS.INC`): unidade, contagem, cursor, topo, coluna,
  ponteiro da tabela, espaço livre, ordem e ponteiro do caminho.
- Tabela de entradas: até 128 × 18 bytes (`ENT_SZ`: nome 11, tamanho 4, marca
  1, data DOS 2), ordenada por inserção após a leitura conforme
  `P_SORT` do painel (`SORT_NAME`, `SORT_DATE` ou `SORT_SIZE`, mais
  `SORT_REV` se invertido); empates são decididos pelo nome. Na marca, o bit 0
  indica seleção e o bit 1 (`ENT_DIR`) indica diretório; `..` vem primeiro e
  os diretórios antes dos arquivos.
  `entry_addr` multiplica o índice por `ENT_SZ` e precisa acompanhar qualquer
  mudança nesse valor.
- Listagem no DOS 1: BDOS `11h/12h` com FCB `???????????`; espaço livre: BDOS
  `1Bh` (assume setor de 512 bytes).
- Cópia de arquivos marcados ou sob o cursor: BDOS `27h/26h` (bloco aleatório, registro de 1 byte, blocos de 4096
  bytes); o DOS avança o registro aleatório de cada FCB, o que preserva o
  tamanho exato. A origem é lida em lotes até encher a memória auxiliar
  (`xb_put`) e só então o destino é gravado (`xb_get`); sem memória auxiliar,
  cada lote é o próprio `COPYBUF`. A cópia de pastas usa o mesmo esquema.
- Execução: o COMMAND.COM 1.11 do MSX-DOS 1 fica na página indicada pelo byte
  alto de `0006h` menos `14h`. O TBC confere a assinatura `COMMAND` e os
  pontos de entrada antes de usar o FCB do shell. `.COM` e `.EXE` usam o
  carregador binário Z80 do shell; `.BAT` registra o arquivo no shell e volta
  ao DOS para processá-lo. O programa selecionado é aberto com BDOS `0Fh`
  na unidade do painel, com registro de 1 byte e sem argumentos.

### Memória auxiliar (Mapper e MegaRAM)

`mem_init` (`MEM.INC`) monta em `EXT_TAB` uma lista de blocos de 16 KB (slot e
número; até 512 blocos, 8 MB). O bit 6 do slot (`EXT_MEGA`) marca a MegaRAM.

- **Com rotinas de mapper** (`EXTBIO`, dispositivo 4): DOS 2, Nextor e também o
  turbo R em modo DOS 1. Todos os segmentos livres de todas as mappers são
  alocados com `ALL_SEG`, como segmentos de usuário. O DOS 2 os libera ao sair;
  no DOS 1 são devolvidos logo após a consulta (`FRE_SEG`), pois ninguém mais
  aloca enquanto o TBC roda. Não presuma que os segmentos acima de 3 estejam
  livres: no turbo R o kernel usa dois deles mesmo no DOS 1.
- **Sem rotinas de mapper**: cada slot e subslot é testado pela página 1,
  gravando o número de cada segmento (porta `0FDh`) e contando os distintos.
  Nos slots onde o DOS roda (`RAMAD0..3`), os segmentos 0 a 3 são a TPA. Vale a
  convenção da BIOS: o segmento 2 fica na página 1.
- **MegaRAM**: `OUT (8Eh)` põe no modo de troca de páginas (gravar em
  `4000h` escolhe a página de 8 KB) e `IN (8Eh)` no modo de escrita. É
  reconhecida por aceitar gravação só no modo de escrita. Fora das
  transferências fica no modo de troca, protegida contra gravação.
- Slots que começam com `AB` (cartuchos e interfaces) não são testados.

As transferências (`ext_store`/`ext_load`) usam a página 1 como janela, trocando
o slot com `ENASLT` e o segmento ou a página, e a devolvem antes de retornar.
Por isso **o código precisa terminar antes de `4000h`** (o PASMO recusa a
montagem) e o buffer na RAM principal não pode estar na página 1. Nenhuma
chamada ao BDOS é feita com a página 1 trocada.

O visualizador guarda o arquivo na memória auxiliar em lotes de 4 KB, na ordem
(`VWC` é a quantidade), e lê do disco o que passar dela.

### Convenções do código

- `IX` = painel corrente nas rotinas de painel. Todas as chamadas ao BDOS
  passam por `bdos` (salva/restaura `IX`).
- Nomes em MAIÚSCULAS = constantes/endereços de RAM; minúsculas = rotinas.
- Compatível com PASMO (`include`, `equ`, `defb`, `end start`).
  Saltos curtos (`jr`) fora de alcance devem virar `jp`.

## Mapa de memória

```ascii
0100h        código (≈9 KB; precisa terminar antes de 4000h)
4000h-7FFFh  janela da memória auxiliar
8000h-81FFh  variáveis, painéis, FCBs, DMA/FIB, buffers pequenos e o caminho de
             destino da cópia de pastas (ver DEFS.INC)
8200h/8B00h  tabelas de entradas dos painéis (2,25 KB cada)
9400h        buffer de cópia/visualização (4 KB)
A400h        cópia das teclas de função
A500h        caminhos dos painéis e buffer de caminho/erro
A600h        tabela de blocos da memória auxiliar (1 KB)
AA00h        variáveis da memória auxiliar
```

O programa verifica no início se a TPA chega a `RAM_END` (AA40h).

## Estado e limitações conhecidas

- A memória auxiliar foi testada somente no openMSX, não em hardware real.
- O conteúdo da MegaRAM é sobrescrito, inclusive um RAMDISK nela. A MegaRAM
  Disk (com ROM) não foi testada.
- Sem rotinas de mapper, o TBC não sabe se um programa residente usa segmentos
  acima de 3 e os sobrescreve.
- No openMSX, os modos de 40 e 80 colunas, a paginação do visualizador, o
  diálogo de confirmação e a saída foram exercitados com MSX-DOS 1. As
  operações de arquivos e o funcionamento em hardware real ainda não foram
  validados.
- Tamanhos: o BDOS `11h/12h` (Search First/Next) devolve em `DMA` um byte
  extra seguido da entrada de diretório de 32 bytes: nome em `DMA+1..11` e
  tamanho de 32 bits em `DMA+29..32`. Antes o código lia `DMA+16` (o que
  resultava em `0K`); corrigido e verificado no openMSX (COMMAND.COM 7K,
  MSXDOS.SYS 3K, TBC.COM 3K).
- Ainda a verificar: `CALSLT` em `001Ch` e o retorno de `1Bh` (espaço livre).
- Subdiretórios somente no DOS 2/Nextor. Erros de disco (ex.: sem disco)
  exibem o prompt padrão do DOS por cima da tela.
- ENTER executa programas somente no DOS 1: `find_shell` depende do
  COMMAND.COM 1.11.
- Pastas não podem ser renomeadas. Pastas com o atributo somente leitura não
  podem ser removidas.
- Máximo de 128 entradas por pasta.

## Roadmap

1. Executar programas no MSX-DOS 2 e Nextor.
2. Renomear pastas.
