# Manual do TBC Spider Flasher

## Requisitos

- MSX-DOS.
- Cartucho Spider Flash instalado no slot do cartucho.
- Arquivo ROM gravavel no disco da unidade atual.
- `WRTSST.COM` na unidade A.

## Inicializacao

O arquivo `AUTOEXEC.BAT` da unidade A inicia automaticamente o programa:

```text
TBCSFLSH.COM
```

Para iniciar manualmente no prompt do MSX-DOS:

```text
A:
TBCSFLSH.COM
```

## Uso

A tela apresenta um painel unico com os arquivos `.ROM` encontrados no disco atual.

- Use as setas para cima e para baixo para selecionar uma ROM. O simbolo `>` indica o arquivo selecionado.
- Pressione `Enter`, `F1` ou `1` para iniciar o flash.
- Pressione `0`, `Esc` ou Shift+F10 para sair.

Ao iniciar o flash, o programa chama:

```text
WRTSST <nome-da-rom>
```

`WRTSST.COM` deve mostrar o progresso e o resultado da gravacao na tela. Leia a mensagem final antes de remover a energia ou reiniciar o MSX.

No MSX-DOS 2, o programa tenta retornar automaticamente ao painel apos o encerramento do utilitario. No MSX-DOS 1, o programa cria `FLASH.BAT`, que executa o `WRTSST.COM` e depois relanca `TBCSFLSH.COM`. Execute:

```text
FLASH.BAT
```

## Solucao de problemas

- Se nenhum arquivo aparecer, confirme que a unidade possui arquivos `.ROM` na raiz.
- Se `WRTSST.COM` nao for encontrado, copie-o para a unidade A.
- Se a ROM nao for gravada, confira a documentacao da Spider Flash e a compatibilidade do cartucho.
- Sempre faca uma copia da ROM original antes de gravar.
