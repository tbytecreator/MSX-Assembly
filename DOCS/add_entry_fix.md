# Correção do Bug em add_entry

## Problema

Após a adição de data e hora na entrada de arquivo, os arquivos nos discos não apareciam mais no grid. A razão foi um erro crítico na implementação da função `add_entry`.

## Raiz do Problema

Na versão anterior, o código tentava copiar dados usando:

```asm
call entry_addr        ; HL = entrada
ld de,DMA+1           ; DE = 0x9001
ld bc,11
ldir                  ; copia (HL) para (DE)
```

Esse código estava **copiando de entry para DMA**, não de DMA para entry! 

A instrução `ldir` copia de HL para DE, portanto:
- Copiava conteúdo da entrada para o endereço DMA+1
- Depois tentava copiar de DMA+29 para o novo HL (que havia mudado)
- Resultado: dados corrompidos e nenhum arquivo aparecia

## Solução

A correção envolve:

1. **Trocar HL e DE** logo após `call entry_addr`:
   ```asm
   call entry_addr        ; HL = entrada
   ex de,hl              ; DE = entrada, HL = ??
   ```

2. **Preservar DMA no stack** entre as cópias:
   ```asm
   pop hl               ; HL = DMA
   push hl              ; stack = [DMA]
   ```

3. **Usar stack para recuperar DMA** em cada cópia:
   - Primeira cópia: `pop hl + push hl` antes de `inc hl`
   - Segunda cópia: `pop hl + push hl` antes de `add hl,bc`
   - Terceira cópia: `pop hl + push hl` antes de `add hl,bc`
   - Quarta cópia: `pop hl` (sem push, não precisa mais)

4. **Corrigir zeroing do marcador**:
   - Após a última cópia, DE aponta para entrada+19
   - Use `ex de,hl` para colocar o endereço correto em HL
   - Faça `ld (hl),0` para zerar o marcador

## Resultado

Agora o programa:
- Lê corretamente os arquivos do disco
- Copia nome, tamanho, data e hora para a estrutura interna
- Zeroa corretamente o marcador de diretório
- Exibe todos os arquivos no grid com data e hora

## Arquivos Modificados

- `MSX/APPS/TBC/SRC/DIR.INC`: Função `add_entry`

## Commit

- **Hash**: ca513b5
- **Mensagem**: "Fix add_entry stack management and marker zeroing"
