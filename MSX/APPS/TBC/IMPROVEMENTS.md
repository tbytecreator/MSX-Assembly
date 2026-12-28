# TByteCommander - Melhorias Implementadas

## 🎯 Objetivo
Adicionar informações de data e hora dos arquivos no grid de exibição do TByteCommander, disponibilizando uma visualização mais completa dos metadados de arquivos.

## 📋 Resumo das Mudanças

### 1. Estrutura de Dados Expandida
**Arquivo: `SRC/DEFS.INC`**

- Expandido tamanho da entrada de arquivo: `ENT_SZ = 16` → `ENT_SZ = 20 bytes`
- Adicionados deslocamentos para novos campos:
  - `ENT_NAME (0)`: Nome do arquivo (11 bytes) - já existia
  - `ENT_SIZE (11)`: Tamanho do arquivo (4 bytes) - já existia
  - `ENT_DATE (15)`: Data do arquivo em formato DOS (2 bytes) - **NOVO**
  - `ENT_HORA (17)`: Hora do arquivo em formato DOS (2 bytes) - **NOVO**
  - `ENT_MARK (19)`: Marcador de diretório (1 byte) - já existia

### 2. Captura de Data/Hora dos Arquivos
**Arquivo: `SRC/DIR.INC`**

Função `add_entry` foi reescrita para:
- Capturar data do arquivo a partir de `DMA+25-26`
- Capturar hora do arquivo a partir de `DMA+23-24`
- Armazenar esses dados junto com nome e tamanho na entrada

**Formato DOS (MSX-DOS 1):**
- Data: 2 bytes em formato `YYYYYYY M MMMDDDDD` (ano, mês, dia)
- Hora: 2 bytes em formato `HHHHH MM MMMMSSS` (hora, minuto, segundo)

### 3. Exibição de Data/Hora
**Arquivo: `SRC/UI.INC`**

- Função `print_entry` modificada para exibir data/hora no grid
- Função `print_date` adicionada para formatar data/hora como `DD/MM/YY HH:MM`
- Função `print_2dig` adicionada para exibir números com dois dígitos (zero-padded)
- Data/hora exibida apenas em modo 80 colunas para não sobrecarregar modo 40 colunas
- Formato de exibição: `ARQUIVO.TXT  31/12/24 23:59  1234K`

### 4. Ajustes de Memória
**Arquivo: `SRC/DEFS.INC`**

Como o tamanho de cada entrada expandiu, os endereços de memória foram recalculados:
- `ENT0 = 0x8200` (sem mudança)
- `ENT1 = 0x8A00` → `0x8C00` (painel 1 agora começa em 0x8C00)
- `COPYBUF = 0x9200` → `0x9600` (buffer de cópia deslocado)
- `FNKSAVE = 0xA200` → `0xA600` (cópia de funções deslocada)
- `RAM_END = 0xA300` → `0xA6A0` (limite de memória aumentado)

Cálculo: Cada painel usa `128 * 20 = 2560 bytes` (era 2048 antes)

### 5. Testes Atualizados
**Arquivos: `TESTS/header.tcl`, `TESTS/exec.tcl`**

- Referências de memória em testes atualizadas para novos endereços
- `header.tcl`: RAM_END referência mudada de 0xA300 para 0xA6A0
- `exec.tcl`: Leitura de entrada agora usa offset de 20 bytes

## 📝 Detalhes Técnicos

### Formato de Exibição no Grid (80 colunas)

```
ARQUIVO .EXE * 31/12/24 23:59  5432K
|name   |ext|*|  date/time    |size |
  11b    3b 1b 2b  10b        4b
```

**Componentes:**
1. Nome + extensão: 12 caracteres
2. Marcador de diretório: 1 caractere (*)
3. Data e hora: 10 caracteres (DD/MM/YY HH:MM)
4. Tamanho em KB: 4 caracteres

### Modo 40 colunas

No modo 40 colunas, apenas nome, extensão e tamanho são exibidos, pois não há espaço suficiente para data/hora.

## 🔄 Fluxo de Leitura de Diretório

1. `read_dir()` lê entradas do DOS via BDOS
2. Para cada entrada, `add_entry()` copia:
   - Nome (DMA+1, 11 bytes)
   - Tamanho (DMA+29, 4 bytes)
   - Data (DMA+25, 2 bytes)
   - Hora (DMA+23, 2 bytes)
3. Dados armazenados em tabela de entradas (ENT0 ou ENT1)
4. `draw_rows()` chama `print_entry()` para cada linha visível
5. `print_entry()` extrai e formata date/hora com `print_date()`
6. `print_date()` converte formato DOS para display legível

## ✅ Compilação

```bash
cd MSX/APPS/TBC
make clean
make
```

Resultado: `TBC.COM` em `.dist/`

## 📌 Notas Importantes

1. **Consumo de Memória**: Aproximadamente 512 bytes adicionais em memória de dados
2. **Compatibilidade**: Requer MSX-DOS 1 (como antes)
3. **Modo 40 Colunas**: Data/hora não são exibidas para economizar espaço
4. **Ordenação**: Data/hora não influenciam ordenação (continua por nome)
5. **Desempenho**: Mínimo impacto, operações de formatação de data/hora são feitas apenas ao exibir linhas visíveis

## 🐛 Testes

Os testes de header passam com sucesso:
- `OK: header40` ✓
- `OK: header80` ✓

Redução esperada de RAM disponível:
- De 12K para 11K (devido ao maior consumo de memória do programa)

## 🚀 Próximas Melhorias Sugeridas

1. Adicionar opção de ordenação por data
2. Exibir hora em formato 12h (am/pm)
3. Destacar arquivos modificados recentemente
4. Suporte a datas com formato regional (DD/MM/YYYY ou MM/DD/YYYY)
5. Cache de formatação de data para melhor desempenho
