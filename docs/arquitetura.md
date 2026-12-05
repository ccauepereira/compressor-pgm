# Arquitetura do Trabalho Final — Compressor PGM com AMBTC

Este documento define a organização modular planejada para o compressor de imagens PGM baseado em **AMBTC (Absolute Moment Block Truncation Coding)** na branch `trabalho-final`.

> **Estado atual:** todos os módulos do trabalho final listados abaixo estão **pendentes de implementação**. Os arquivos `.c` e `.h` serão criados em `apps/`, `include/`, `src/` e `tests/` somente quando houver código real correspondente. O código da fase anterior (`fase-1.0-runtime-hardening`) foi preservado integralmente em `legacy/`.

---

## 1. Visão geral e dependências entre módulos

```text
          apps/encoder.c              apps/decoder.c             apps/avaliador.c
         /      |       \            /      |       \           /                \
        v       v        v          v       v        v         v                  v
     pgm.h   ambtc.h  bitstream.h  bitstream.h ambtc.h pgm.h  pgm.h           metricas.h
```

A separação em quatro módulos de biblioteca (`pgm`, `ambtc`, `bitstream`, `metricas`) permite que os integrantes da equipe trabalhem em paralelo após o fechamento das interfaces em `include/`.

---

## 2. Módulos pendentes e responsabilidades

### 2.1 `include/pgm.h` e `src/pgm.c` — Manipulação de imagens PGM *(pendente)*

- **Responsabilidade:** leitura, validação e escrita de imagens em tons de cinza no formato PGM (`P2` ASCII e `P5` binário).
- **Escopo previsto:**
  - Estrutura de dados da imagem (largura, altura, valor máximo `maxval`, ponteiro para pixels `uint8_t *`).
  - Ignorar comentários (`# ...`) corretamente durante o parsing do cabeçalho PGM.
  - Validar dimensões positivas, `maxval` compatível (ex.: `1..255` para 8 bits por pixel) e tamanho real dos dados contra EOF prematuro ou estouro de alocação.
  - Funções de alocação e liberação explícita de memória sem vazamentos.

### 2.2 `include/bitstream.h` e `src/bitstream.c` — E/S de bitstream *(pendente)*

- **Responsabilidade:** leitura e escrita estruturada de cabeçalhos, campos de largura variável/fixa e mapas de bits em arquivo binário.
- **Escopo previsto:**
  - Escrita e leitura bit a bit (acumulador de bits com ordem de bits definida) e byte a byte.
  - Preenchimento controlado (padding) ao finalizar a escrita e verificação de EOF / integridade na leitura.
  - Códigos de erro claros para arquivo inexistente, stream truncado ou falha de E/S.

### 2.3 `include/ambtc.h` e `src/ambtc.c` — Núcleo AMBTC *(pendente)*

- **Responsabilidade:** codificação e decodificação de blocos da imagem pelo método AMBTC.
- **Escopo previsto:**
  - Particionamento da imagem em blocos $B \times B$ (ex.: $4 \times 4$, conforme definido no contrato/enunciado), com estratégia explícita para dimensões não múltiplas de $B$ (ex.: padding por replicação de borda ou truncamento no decoder).
  - Para cada bloco (com $m = B^2$ pixels):
    1. Calcular a média $\bar{x}$ do bloco.
    2. Separar os pixels em dois grupos ($x_i \ge \bar{x}$ e $x_i < \bar{x}$) e calcular o desvio absoluto médio ou diretamente os dois níveis representativos $a$ (nível baixo) e $b$ (nível alto) que preservam a média e o primeiro momento absoluto do bloco.
    3. Gerar o bitmap de $m$ bits indicando se cada pixel pertence ao nível baixo (`0`) ou alto (`1`).
  - Reconstrução de cada bloco no decoder atribuindo $a$ ou $b$ conforme o bitmap.

### 2.4 `include/metricas.h` e `src/metricas.c` — Métricas de avaliação *(pendente)*

- **Responsabilidade:** cálculo objetivo de compressão e distorção.
- **Escopo previsto:**
  - **Taxa / BPP (bits por pixel):** $\text{BPP} = \frac{\text{tamanho\_bitstream\_em\_bits}}{\text{largura} \times \text{altura}}$.
  - **Razão de compressão (CR):** $\text{CR} = \frac{\text{tamanho\_pixels\_originais}}{\text{tamanho\_bitstream}}$.
  - **MSE (Mean Squared Error)** e **RMSE** entre imagem original e reconstruída (validando que ambas têm as mesmas dimensões).
  - **PSNR (Peak Signal-to-Noise Ratio)** em dB (incluindo tratamento explícito quando `MSE == 0`).

### 2.5 Aplicações CLI em `apps/` *(pendentes)*

- **`apps/encoder.c`:** recebe imagem `.pgm` de entrada, caminho do bitstream de saída (e eventuais parâmetros como tamanho de bloco), aciona `pgm`, `ambtc` e `bitstream`, e retorna status apropriado.
- **`apps/decoder.c`:** lê o bitstream, valida o formato binário, reconstrói os pixels via `ambtc` e grava a imagem `.pgm` via `pgm`.
- **`apps/avaliador.c`:** recebe imagem original `.pgm`, imagem reconstruída `.pgm` e bitstream (ou diretório/lote), calcula métricas com `metricas` e imprime/anexa linhas compatíveis com `resultados.csv`.

### 2.6 Verificações em `tests/` *(pendentes)*

- Testes unitários de parsing PGM (incluindo comentários, `P2`/`P5` e entradas malformadas).
- Testes de ida e volta de bits no módulo `bitstream`.
- Testes numéricos de blocos AMBTC (bloco constante, bloco binário, bloco genérico e bordas não múltiplas).
- Testes de métricas (imagem idêntica → `MSE = 0`, casos conhecidos).
- Testes ponta a ponta (`encoder → decoder → avaliador`) com imagens `.pgm` pequenas e determinísticas.

---

## 3. Contratos técnicos a combinar pela equipe

Antes de iniciar a implementação paralela dos `.c`, a equipe deve fechar formalmente estes contratos nos arquivos de cabeçalho (`include/*.h`):

### 3.1 Primeiro contrato técnico: formato binário entre `encoder` e `decoder`

Este é o **contrato prioritário** porque acopla diretamente `encoder.c`, `decoder.c`, `bitstream` e `ambtc`. Deve especificar sem ambiguidade:

1. **Assinatura e versão (Magic + Version):** identificador fixo nos primeiros bytes (ex.: `"AMBTC"` + byte de versão) para rejeitar arquivos inválidos logo na abertura.
2. **Cabeçalho da imagem:**
   - Largura (`width`) e altura (`height`) — tipo inteiro exato e endianness (ex.: `uint32_t` big-endian ou little-endian fixo).
   - `maxval` original do PGM (ou confirmação de 8 bits).
   - Tamanho de bloco $B$ (ou parâmetros de bloco) usado na compressão.
3. **Estratégia de bordas:** como blocos parciais na borda direita/inferior são preenchidos no encoder e recortados para `width × height` no decoder.
4. **Ordem de varredura e empacotamento por bloco:**
   - Ordem dos blocos na imagem (*row-major*: esquerda para direita, topo para base).
   - Ordem dos campos de cada bloco (ex.: nível baixo `a` em 8 bits, nível alto `b` em 8 bits, seguidos dos bits do mapa de bits).
   - Ordem dos bits dentro de cada byte (MSB-first ou LSB-first) e ordem dos pixels dentro do bloco.
5. **Finalização do stream:** regra de padding do último byte (bits zerados) e verificação de ausência de lixo após o último bloco (*trailing bytes*).

### 3.2 Contratos internos de API (`include/*.h`)

- **`pgm.h`:** representação da struct `PgmImage`, convenção de retorno de erro (ex.: `0` sucesso / código negativo ou `bool` + enum de erro) e propriedade de memória (`pgm_free`).
- **`bitstream.h`:** abertura para leitura/escrita, assinatura de `write_bits` / `read_bits` (largura máxima em bits por chamada) e fechamento com flush/validação.
- **`ambtc.h`:** assinatura da função de codificação/decodificação por bloco e por imagem inteira, sem dependência direta de `FILE *`.
- **`metricas.h`:** struct de resultados (`mse`, `psnr`, `bpp`, `cr`, bytes comprimidos) e formatação padronizada para o `avaliador`.

---

## 4. Experimento posterior: filtro aprendido

Fica registrado como **experimento posterior** (fora do escopo mínimo obrigatório da entrega base) o estudo de um **filtro aprendido de pós-processamento** aplicado às imagens reconstruídas pelo `decoder`:

- **Motivação:** a compressão por blocos AMBTC pode introduzir artefatos de blocagem (*blocking artifacts*) e degraus de quantização em regiões suaves ou bordas diagonais.
- **Abordagem prevista:** após estabilizar o pipeline determinístico `encoder → decoder → avaliador` em C e estabelecer a linha de base em `resultados.csv`, investigar um filtro leve (por exemplo, regressão linear local / kernel aprendido em conjunto de treino separado) para pós-processar a imagem reconstruída e medir o ganho de PSNR/MSE sem alterar o bitstream do AMBTC.
- **Regra de isolamento:** esse experimento não deve bloquear nem complicar o contrato binário base entre `encoder` e `decoder`.

---

## 5. Código legado (`legacy/`)

Os arquivos da etapa anterior (`fase-1.0-runtime-hardening`) foram movidos para `legacy/` (`apps/`, `include/`, `src/`, `tests/`) apenas como histórico técnico e referência de boas práticas em C11 (escrita/leitura de bits, testes negativos e separação encoder/decoder). Os alvos do `Makefile` foram ajustados para que a suíte legada continue compilando e passando durante a transição.
