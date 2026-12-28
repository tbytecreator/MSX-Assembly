# 📚 Documentação do TByteCommander

## Índice de Documentação

### 📖 Documentação Principal

- **[DESENVOLVIMENTO.md](DESENVOLVIMENTO.md)** - Documentação de desenvolvimento, compilação e testes
- **[IMPROVEMENTS.md](IMPROVEMENTS.md)** - Detalhes técnicos das melhorias implementadas (data/hora)
- **[SUMMARY.md](SUMMARY.md)** - Resumo executivo das melhorias (visão geral para usuários)

---

## 🎯 Guia Rápido por Tópico

### Para Desenvolvedores

1. **Começar a trabalhar no projeto**
   - Veja [DESENVOLVIMENTO.md](DESENVOLVIMENTO.md) - seção "Compilação"
   - Execute `make` para compilar
   - Execute `make test` para rodar testes

2. **Entender a arquitetura do código**
   - Veja [DESENVOLVIMENTO.md](DESENVOLVIMENTO.md) - documentação existente
   - Arquivos principais: `SRC/DEFS.INC`, `SRC/TBC.ASM`, `SRC/DIR.INC`, `SRC/UI.INC`

3. **Adicionar novos recursos**
   - Leia [IMPROVEMENTS.md](IMPROVEMENTS.md) - explica como data/hora foi adicionada
   - Seguir o mesmo padrão para novas colunas ou dados

### Para Implementadores

1. **Implementar ordenação por data**
   - Veja [IMPROVEMENTS.md](IMPROVEMENTS.md) - seção "Próximas Melhorias Sugeridas"
   - Código de ordenação está em `SRC/DIR.INC` - função `sort_entries`
   - Dados de data agora disponíveis em offset `ENT_DATE` na entrada

2. **Adaptar para outros formatos de data**
   - Função `print_date()` em `SRC/UI.INC`
   - Extração de bits em `print_date()` - estudar formato DOS

### Para Usuários

1. **Como usar TByteCommander**
   - Execute `TBC` no MSX-DOS 1
   - As datas e horas aparecem automaticamente ao lado de cada arquivo

2. **Entender o layout da tela**
   - [SUMMARY.md](SUMMARY.md) - seção "Visualização no Grid"
   - Modo 80 colunas exibe: nome + data/hora + tamanho
   - Modo 40 colunas exibe: nome + tamanho

---

## 📊 Resumo das Melhorias Recentes (28/12/2026)

### ✨ Adicionado
- Exibição de **data e hora** de arquivos no grid
- Função `print_date()` para formatar datas
- Captura de metadados DOS (data/hora)
- Documentação completa das mudanças

### 📈 Impacto
- Tamanho do programa: +163 bytes (+3.3%)
- Memória de dados: +512 bytes (+25% na tabela de entradas)
- RAM disponível: redução de ~1KB (12K → 11K)
- Compilação: 100% bem-sucedida, sem erros

### ✅ Validação
- Testes de header: OK (40 e 80 colunas)
- Compilação: OK
- Layout de memória: OK

---

## 🔄 Fluxo de Desenvolvimento

```
1. Análise de Requisitos
   ↓
2. Modificação de Estruturas (DEFS.INC)
   ↓
3. Captura de Dados (DIR.INC)
   ↓
4. Implementação de Exibição (UI.INC)
   ↓
5. Ajustes de Memória (DEFS.INC novamente)
   ↓
6. Atualização de Testes
   ↓
7. Compilação e Validação
   ↓
8. Documentação
   ↓
9. Commit e Deploy
```

---

## 🚀 Próximas Prioridades

1. **Alta Prioridade**
   - [ ] Ordenação de arquivos por data de modificação
   - [ ] Busca rápida por intervalo de datas
   - [ ] Cache de formatação de data para melhor desempenho

2. **Média Prioridade**
   - [ ] Suporte a formatos de data regionais
   - [ ] Destaque visual de arquivos recentes
   - [ ] Modo de visualização em árvore de diretórios

3. **Baixa Prioridade**
   - [ ] Suporte a atributos de arquivo (readonly, hidden, etc)
   - [ ] Integração com sistema de datas do MSX
   - [ ] Modo dark/light configurável

---

## 📋 Estrutura de Arquivos

```
MSX/APPS/TBC/
├── DOCS/                    # Documentação
│   ├── DESENVOLVIMENTO.md   # Docs originais
│   ├── IMPROVEMENTS.md      # Detalhes técnicos das novas features
│   └── SUMMARY.md          # Resumo executivo
├── SRC/                     # Código-fonte
│   ├── DEFS.INC            # Definições e mapa de memória
│   ├── TBC.ASM             # Programa principal
│   ├── DIR.INC             # Leitura de diretório
│   ├── UI.INC              # Interface de usuário
│   ├── VIDEO.INC           # Primitivas de vídeo
│   ├── OPS.INC             # Operações de arquivo
│   └── DATA.INC            # Dados e strings
├── TESTS/                   # Testes automatizados
│   ├── exec.asm            # Código de teste
│   ├── exec.sh             # Script de execução
│   ├── exec.tcl            # Script TCL do emulador
│   └── header.tcl          # Teste de header
├── .dist/                   # Artefatos de compilação
│   ├── TBC.COM             # Programa compilado
│   └── TBC.sym             # Tabela de símbolos
├── Makefile                # Script de compilação
└── readme.md               # README principal
```

---

## 🔗 Referências Úteis

- [MSX-DOS 1 Specification](http://info.komkon.org/EMUL8/MSX-DOS.txt)
- [Z80 Instruction Set](http://www.z80.info/)
- [PASMO Assembler](https://pasmo.speccy.org/)
- [openMSX Emulator](https://openmsx.org/)

---

## 📝 Notas de Desenvolvimento

### Pontos Críticos do Código

1. **Mapa de Memória** (`DEFS.INC`)
   - Qualquer mudança de tamanho de estrutura requer recálculo de todos endereços
   - Incrementos são críticos: ENT_SZ, dimensões de buffer, etc

2. **Leitura de Diretório** (`DIR.INC`)
   - Função `add_entry()` é crítica para captura correta de dados
   - Formato DOS é "little-endian" - cuidado com byte order

3. **Exibição** (`UI.INC`)
   - Função `print_entry()` é chamada muitas vezes - otimizar é importante
   - Modo 40 vs 80 colunas requer lógica condicional

### Pegadinhas Comuns

- ⚠️ Usar `ldir` sem verificar se HL/DE estão corretos
- ⚠️ Esquecer de incrementar `P_CNT` após adicionar entrada
- ⚠️ Misturar offsets de entrada (cada painel tem seu próprio base)
- ⚠️ Não atualizar testes após mudanças de memória

---

**Última atualização**: 28/12/2026
**Versão**: 1.1 (com suporte a data/hora)
