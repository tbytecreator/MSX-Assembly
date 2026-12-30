# TBC - TByteCreator Commander: Manual de Uso

TBC é um gerenciador de arquivos de dois painéis, inspirado no Norton
Commander, para **MSX 1 ou superior com MSX-DOS 1, MSX-DOS 2 ou Nextor**.

## Requisitos

- MSX com MSX-DOS 1 (ou superior) e pelo menos uma unidade de disco.
- Subdiretórios (navegação, MkDir e apagar pastas) exigem MSX-DOS 2 ou Nextor.
- Para usar as operações entre unidades (copiar), duas unidades de disco ou
  duas unidades lógicas. No DOS 2 e no Nextor também é possível copiar entre
  pastas diferentes da mesma unidade.
- O TBC seleciona automaticamente 80 colunas em MSX 2 e superiores, ou
  40 colunas em MSX 1. A detecção usa a versão informada pela BIOS; expansões
  de vídeo de 80 colunas para MSX 1 não são detectadas.
- **Memory Mapper** e **MegaRAM** são opcionais. Se houver, o TBC os detecta e
  usa automaticamente.

## Memory Mapper e MegaRAM

Ao iniciar, o TBC procura Memory Mappers (internas ou em cartucho) e MegaRAMs
em todos os slots. A memória encontrada acelera as operações que movem dados:

- **Copiar** (**3**) e **mover** (**4**): leem o máximo que couber na memória
  extra antes de gravar no destino, para arquivos e pastas. O disco alterna menos entre origem e
  destino e, com um só drive, há menos trocas de disquete.
- **Visualizar** (**2**): o que já foi lido do arquivo fica na memória extra, e
  voltar ou avançar páginas não relê o disco. Um arquivo de texto é carregado
  inteiro ao abrir; o que passar do tamanho da memória extra é lido do disco.

Listar, ordenar, renomear, apagar e criar pastas não transferem dados de
arquivos e funcionam como antes.

A quantidade mostrada no cabeçalho soma a memória extra livre à RAM da TPA. Não
é preciso configurar nada.

> **Atenção:** o conteúdo da MegaRAM é sobrescrito. Não use o TBC enquanto ela
> guardar algo que você queira manter, como um RAMDISK. O mesmo vale, no
> MSX-DOS 1 sem rotinas de mapper, para programas residentes que guardem dados
> em segmentos da mapper. No DOS 2 e no Nextor, o TBC só usa segmentos livres:
> o `RAMDISK` é preservado.

## Instalação e execução

1. Copie `TBC.COM` para o disco de boot (ele é gerado em `.dist/TBC.COM`
   por `make`).
2. No prompt do MSX-DOS, digite:

```dos
A>TBC
```

Em computadores com apenas um drive físico, use `TBC /1`. O MSX-DOS pode
apresentar A: e B: como unidades lógicas do mesmo drive; a opção evita tentar
alternar entre elas.

Para iniciar o TBC automaticamente, coloque `TBC` (ou `TBC /1` para um único
drive físico) no `AUTOEXEC.BAT` do disco.

No emulador openMSX (Linux, Flatpak), use `./make.sh` ou `make run` para
MSX 1, ou `./make80.sh` para MSX turbo R (80 colunas). A pasta `DOS/A`
vira a unidade A: e `DOS/B` a unidade B:.

## A tela

```ascii
[TByteCreator Commander] DOS1   RAM: 12K

┌ Name A-Z ──── A: ┐┌ Name A-Z ──── B: ┐
│                  ││                  │
│AUTOEXEC.BAT    1K││TESTE1  .TXT    1K│
│COMMAND .COM    7K││                  │
│...               ││                  │
├──────────────────┤├──────────────────┤
│4 files 698K      ││1 files 712K      │
└──────────────────┘└──────────────────┘
1Drv2View3Copy4Move5Ren6Del7Sort10Quit
```

No MSX-DOS 2 e no Nextor, as pastas aparecem primeiro, com `<DIR>` no lugar
do tamanho, e a barra ganha a tecla 8 (em 40 colunas os itens ficam sem
espaço entre si e alguns nomes são abreviados):

```ascii
[TByteCreator Commander] Nextor RAM: 12K

┌ Name A-Z ──── A: ┐┌ Name A-Z ──── A: ┐
│\JOGOS            ││                  │
│..           <DIR>││JOGOS        <DIR>│
│SAVES        <DIR>││AUTOEXEC.BAT    1K│
│NEMESIS .ROM  128K││...               │
├──────────────────┤├──────────────────┤
│1 files 15276K    ││5 files 15276K    │
└──────────────────┘└──────────────────┘
1Drv2View3Cpy4Move5Ren6Del7Srt8MkD10Quit
```

- Dois painéis lado a lado, cada um mostrando uma unidade.
- Em 80 colunas, cada painel ocupa 40 colunas; em 40, ocupa 20.
- O título fica na coluna inicial, seguido do sistema detectado (`DOS1`,
  `DOS2` ou `Nextor`), e a RAM livre fica alinhada à direita do
  cabeçalho, em KB inteiros. É a memória da TPA acima da área reservada pelo
  TBC mais a memória livre da Memory Mapper e da MegaRAM (por exemplo,
  `RAM: 522K` com uma MegaRAM de 512 KB); não inclui a RAM de vídeo nem a
  memória do MSX-DOS ou do TBC. No Nextor em 40 colunas, a partir de 1000 KB o
  rótulo é abreviado para `R:`.
- A borda superior de cada painel mostra, à esquerda, a ordem em uso
  (`Name A-Z`, `Name Z-A`, `Date New`, `Date Old`, `Size Max` ou `Size Min`)
  e, à direita, a unidade.
- A linha abaixo da borda mostra o caminho da pasta (vazia na raiz). Se ele
  não couber, aparece o final precedido de `<`.
- A unidade do painel ativo aparece em vídeo inverso e a linha do cursor
  também é destacada.
- Cada linha mostra o nome, a extensão e o tamanho em KB (arredondado para
  cima).
- Em 80 colunas, a linha mostra também a data do arquivo (DD/MM/AA). É a data
  da última modificação: o MSX-DOS 1 não guarda a data de criação.
- Na base de cada painel ficam a quantidade de arquivos (sem contar as
  pastas) e o espaço livre.
- A última linha da tela é a barra de teclas. Em 40 colunas, os itens ficam
  sem espaço entre si para caberem na linha; no DOS 2/Nextor, `Copy`, `Sort` e
  `MkDir` aparecem como `Cpy`, `Srt` e `MkD`.

Os arquivos são listados em ordem alfabética. Cada painel mostra até 128
entradas da pasta atual. O MSX-DOS 1 não tem subdiretórios, então nele o TBC
mostra somente a raiz. O Nextor em modo MSX-DOS 1 é tratado como DOS 1.

Ao iniciar, cada painel abre a pasta atual da sua unidade. Ao sair, cada
unidade fica na pasta mostrada no seu painel (se os dois usam a mesma
unidade, vale a do painel ativo).

## Teclas

As ações usam as teclas **1** a **8** e a barra de espaço no teclado principal. As teclas
**F1** a **F8** funcionam do mesmo jeito.

| Tecla                  | Função                                                       |
|------------------------|--------------------------------------------------------------|
| ↑ / ↓                  | move o cursor                                                |
| HOME                   | vai ao primeiro arquivo                                      |
| SHIFT+HOME             | vai ao último arquivo                                        |
| TAB, ← ou →            | alterna o painel ativo                                       |
| **ENTER**              | entra na pasta ou executa o `.COM`, `.BAT` ou `.EXE`         |
| **ESPAÇO**             | seleciona/desmarca o arquivo ou a pasta sob o cursor         |
| **1** / F1             | troca a unidade do painel ativo (próxima unidade disponível) |
| **2** / F2             | visualiza o arquivo marcado ou sob o cursor                  |
| **3** / F3             | copia arquivos e pastas para a pasta do outro painel         |
| **4** / F4             | move arquivos e pastas para a pasta do outro painel          |
| **5** / F5             | renomeia o arquivo                                           |
| **6** / Shift+F1       | apaga arquivos e pastas                                      |
| **7** / Shift+F2       | escolhe a ordem do painel ativo: nome, data ou tamanho       |
| **8** / Shift+F3       | cria uma pasta (somente DOS 2 e Nextor)                      |
| **Shift+5** / Shift+F5 | sai do TBC                                                   |

## Operações

### Janela de progresso

Ao copiar, mover ou apagar **2 ou mais itens** (teclas **3**, **4** e **6**),
uma janela aparece sobre os painéis:

```ascii
┌──────────────────────────────────┐
│ Copying...          12/33        │
│ F8.DAT                           │
│ █████████................. 36%   │
└──────────────────────────────────┘
```

Ela mostra os itens concluídos e o total, o nome do item atual, a barra e o
percentual. O título é `Deleting...` ao apagar e `Moving...` ao mover (a
contagem do Move é a dos itens copiados; ela não avança enquanto a origem de
uma pasta é apagada). Nas pastas, cada
arquivo e cada subpasta (vazia ou não) conta como um item; antes de começar,
aparece `Counting files...` enquanto o conteúdo é contado. A barra avança a
cada item concluído, não durante a cópia de um único arquivo grande. Com um só
item a janela de progresso não aparece. Se surgir uma pergunta ou um erro, a
caixa correspondente toma o lugar da janela, que volta se a operação
continuar.

### ENTER - Entrar em pasta ou executar

Sobre uma pasta, abre o seu conteúdo no painel ativo. A entrada `..` volta à
pasta anterior, com o cursor na pasta de onde você saiu.

Sobre um arquivo, executa somente o arquivo sob o cursor, mesmo se houver
arquivos marcados.
O nome e a unidade vêm do painel ativo; não é preciso trocar de unidade.
O TBC restaura a tela e as teclas de função antes de entregar o controle ao
MSX-DOS. Ao terminar o programa ou lote, volta ao prompt do MSX-DOS, não ao
TBC. Para abrir o TBC novamente, digite `TBC`.

**A execução funciona somente no MSX-DOS 1.** No DOS 2 e no Nextor, o TBC
mostra `Cannot find MSX-DOS shell.`.

`.COM` e `.EXE` são carregados como programas Z80, sem argumentos.
`.EXE` não significa compatibilidade com executáveis MZ do MS-DOS/Windows.
`.BAT` é processado pelo COMMAND.COM do MSX-DOS 1, incluindo seus comandos e
programas. ENTER não faz nada em outros tipos de arquivo.

### 1 - Trocar de unidade

Passa o painel ativo para a próxima unidade existente (A:, B:, ...),
voltando à primeira depois da última, e relê o diretório.
Com `TBC /1`, ou se não houver outra unidade lógica disponível, uma mensagem
é exibida e o painel permanece na unidade atual.

### 2 - Visualizar

Abre o arquivo sob o cursor se ele estiver marcado; caso contrário, abre o
primeiro arquivo marcado no painel ativo. Sem marcações, abre o arquivo sob o
cursor. Se houver vários marcados, desmarque os demais ou coloque o cursor
sobre o que deseja ver.

Arquivos com extensões binárias conhecidas (`.COM`, `.EXE`, `.SYS`, `.BIN`,
`.DAT`, entre outras) ou com bytes não textuais abrem em hexadecimal. Os demais
aparecem como texto bruto, com 23 linhas de 40 ou 80 caracteres por página.

No modo hexadecimal, cada linha mostra o endereço de 32 bits em hexadecimal
à esquerda, os bytes em hexadecimal no centro e seus equivalentes ASCII à
direita, entre `|`. Bytes não imprimíveis aparecem como `.` na coluna ASCII.
Em 40 colunas são exibidos 8 bytes por linha; em 80, 16 bytes, separados por
espaços e agrupados em dois blocos. Cada página contém 23 linhas (184 ou
368 bytes). A visualização é somente leitura; não altera o arquivo.

- **SPACE**: próxima página.
- **BACKSPACE**: página anterior.
- **↓** / **↑**: também avançam / retrocedem uma página.
- **ESC** (ou **2**): fecha o visualizador.

### 3 - Copiar

Copia os itens marcados do painel ativo para a unidade e pasta do **outro**
painel, mantendo os nomes. Sem marcações, copia apenas o item sob o cursor.
Arquivos e pastas podem ser copiados; uma pasta leva toda a sua estrutura de
subpastas (inclusive vazias) e arquivos (inclusive ocultos e de sistema).

- Pressione **ESPAÇO** para marcar arquivos e pastas; os marcados mostram `*`
  antes do tamanho. A entrada `..` não pode ser marcada.
- Pressione **ESPAÇO** novamente para desmarcar.

1. Pressione **3**.
2. Confirme com **Y** (ou cancele com **N** / **ESC**).
3. Se alguma pasta já existir no destino, o TBC pergunta uma única vez
   `Folder exists. Overwrite files?`, antes de copiar qualquer coisa. **Y**
   mescla o conteúdo: arquivos de mesmo nome são sobrescritos e os demais do
   destino são mantidos. **N** ou **ESC** cancelam a cópia inteira.
4. Para cada arquivo marcado (fora de pastas) que já exista no destino, o TBC
   pergunta se deve sobrescrever.

Nas pastas copiadas, os atributos oculto e de sistema são mantidos; o de
somente leitura não. Um arquivo somente leitura no destino não é sobrescrito:
o TBC mostra o erro e para.

A cópia é recusada se os dois painéis estiverem na mesma unidade e pasta, ou
se uma pasta a copiar contiver o destino (ou estiver dentro dele), por exemplo
ao copiar uma pasta para dentro dela mesma. Se o disco de destino encher, a
cópia é abortada e o arquivo parcial é removido; o que já foi copiado
permanece. Ao final, os painéis são relidos.

### 4 - Mover

Copia os itens para a pasta do **outro** painel e os apaga do painel ativo.
A seleção, as perguntas (`Move to other panel drive?`, pasta existente e
arquivo existente) e as recusas são as mesmas do **Copiar**.

Cada item (arquivo ou pasta inteira) só é apagado da origem depois de copiado
por completo. Se a cópia falhar (disco cheio, por exemplo) ou você responder
**N** a `File exists. Overwrite?`, a operação para: o item atual e os
seguintes continuam na origem, e os já movidos permanecem no destino.

- Mover sempre copia os dados, mesmo dentro da mesma unidade, e por isso exige
  espaço livre no destino.
- Como na cópia de pastas, o atributo somente leitura não é mantido nos
  arquivos de dentro das pastas.
- Se o MSX-DOS recusar a exclusão de um arquivo de origem (por exemplo, somente
  leitura), o TBC mostra `Delete failed.` e o arquivo fica nos dois lugares.

### 5 - Renomear

Abre uma caixa pedindo o novo nome. Digite o nome (formato `NOME.EXT`) e
pressione **ENTER**; **ESC** cancela. **BACKSPACE** apaga o último
caractere.

### 6 - Apagar

Apaga todos os arquivos e pastas marcados com a barra de espaço. Sem seleção,
apaga apenas o item sob o cursor. O TBC reconhece o que foi escolhido e pede
confirmação (**Y** / **N** / **ESC**) de acordo:

| Escolhido                  | Caixa de confirmação                                         |
|----------------------------|--------------------------------------------------------------|
| somente arquivos           | `Delete selected file?`                                      |
| uma pasta                  | `Remove folder NOME?` e `ALL its contents will be erased!`   |
| vários itens, com pasta(s) | `Delete marked items?` e `Entire folders will be removed!`   |

De cada pasta (DOS 2 e Nextor) são apagados ela própria, os arquivos e todas
as subpastas, inclusive arquivos ocultos, de sistema e somente leitura. A
entrada `..` não pode ser apagada. A operação não pode ser desfeita.

Se o sistema recusar a exclusão de um arquivo marcado, o TBC mostra
`Delete failed.` e segue para o próximo item. Se a recusa for dentro de uma
pasta, mostra a mensagem de erro do sistema e para: o que já tinha sido
apagado não é recuperado e os itens restantes são mantidos. Isso acontece, por
exemplo, com pastas marcadas como somente leitura em um PC, pois o MSX-DOS não
permite retirar esse atributo de uma pasta.

Se o outro painel estiver dentro de uma pasta apagada, ele volta para a raiz.

### 7 - Ordenar

Abre uma caixa para escolher a ordem do painel ativo:

| Tecla | Critério | Primeira escolha          | Escolhendo de novo        |
|-------|----------|---------------------------|---------------------------|
| N     | nome     | A a Z                     | Z a A                     |
| D     | data     | mais novo primeiro        | mais antigo primeiro      |
| S     | tamanho  | maior primeiro            | menor primeiro            |

ESC cancela. A data usada é a da última modificação, sem considerar a hora;
arquivos com a mesma data ou o mesmo tamanho são ordenados pelo nome. As
pastas ficam sempre antes dos arquivos, e `..` sempre no topo. Cada
painel mantém sua ordem até o programa ser encerrado, inclusive depois de
copiar, apagar, renomear ou trocar de unidade. O cursor volta ao primeiro
arquivo e as marcas de seleção acompanham os arquivos.

### 8 - Criar pasta (DOS 2 e Nextor)

Digite o nome da nova pasta (formato `NOME` ou `NOME.EXT`) e pressione
**ENTER**; **ESC** cancela. A pasta é criada na pasta do painel ativo, e o
cursor vai para ela. Caminhos (`\`, `/`) e letras de unidade (`:`) não são
aceitos. Se o nome já existir, o TBC mostra a mensagem de erro do sistema e
não altera nada.

Visualizar e renomear não atuam sobre pastas. **2** ignora as pastas marcadas
ao escolher o arquivo.

### Shift+5 - Sair

Sai do TBC, restaura as teclas de função do MSX, limpa a tela e volta ao
MSX-DOS.

## Mensagens

| Mensagem                          | Significado                                                   |
|-----------------------------------|---------------------------------------------------------------|
| Both panels use the same drive.   | no DOS 1, copiar e mover exigem unidades diferentes           |
| Folder exists. Overwrite files?   | o destino já tem uma pasta com esse nome                      |
| Source and destination overlap.   | a pasta a copiar contém o destino ou está dentro dele         |
| Both panels show the same folder. | no DOS 2/Nextor, origem e destino são a mesma pasta           |
| Not available for folders.        | a operação não atua sobre pastas                              |
| Invalid name.                     | o nome da pasta contém `\`, `/` ou `:`                        |
| Cannot delete the parent folder.  | a entrada `..` não pode ser apagada                           |
| No other drive available.         | não há outra unidade disponível para trocar                   |
| File exists. Overwrite?           | o destino já tem um arquivo com esse nome                     |
| Cannot open file.                 | falha ao abrir o arquivo de origem                            |
| Cannot create file.               | falha ao criar o arquivo no destino                           |
| Cannot close file.                | falha ao concluir o arquivo no destino                        |
| Disk full. Copy aborted.          | o destino não tem espaço                                      |
| Delete failed. / Rename failed.   | o MSX-DOS recusou a operação (por exemplo, nome já existente) |
| Cannot find MSX-DOS shell.        | não foi possível localizar o COMMAND.COM compatível           |
| Program too big to fit in memory. | o programa não cabe na memória disponível                     |
| Cannot execute empty file.        | o programa `.COM` ou `.EXE` está vazio                        |
| Not enough memory.                | a TPA é pequena demais para o TBC                             |

## Limitações

- Subdiretórios somente no MSX-DOS 2 e no Nextor (limitação do MSX-DOS 1).
- Pastas ainda não podem ser renomeadas pelo TBC. Pastas ocultas não aparecem
  nos painéis (mas são copiadas e apagadas junto com a pasta que as contém).
- Execução de programas (ENTER) somente no MSX-DOS 1.
- Máximo de 128 entradas por pasta.
- Erros de disco do próprio DOS (por exemplo, unidade sem disco) mostram o
  prompt padrão do MSX-DOS por cima da tela.

## Beta Testers

. Leonardo Binda
