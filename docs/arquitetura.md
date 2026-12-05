# Arquitetura do Trabalho Final — Compressor PGM com AMBTC

Este documento define a organização modular planejada para o compressor de imagens PGM baseado em **AMBTC (Absolute Moment Block Truncation Coding)** na branch `trabalho-final`.

> **Estado atual:** os módulos de **bitstream** (`include/bitstream.h`, `src/bitstream.c`, `tests/test_bitstream.c`) e **PGM** (`include/pgm.h`, `src/pgm.c`, `tests/test_pgm.c`) foram implementados e validados com compilação separada (`make check`). Os demais módulos (`ambtc`, `metricas` e `apps/`) permanecem **pendentes de implementação**. O código da fase anterior está preservado no histórico Git.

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

### 2.1 `include/pgm.h` e `src/pgm.c` — Manipulação de imagens PGM *(implementado)*

- **Responsabilidade:** leitura, validação e escrita de imagens em tons de cinza no formato PGM (`P2` ASCII e `P5` binário).
- **Implementado:**
  - Estrutura `ImagemPGM` (`largura`, `altura`, `maxval`, `uint8_t *pixels`) e códigos de erro `ErroPGM` com descrições via `pgm_mensagem`.
  - Parser de cabeçalho e amostras `P2`/`P5` com suporte a comentários (`#` até LF ou CR), rejeição de bytes NUL em tokens, proteção contra overflow de dimensões/`maxval`/amostras e leitura segura de bytes especiais (`0x23`, `0x0A`, `0x20`) no raster `P5`.
  - Política explícita para `maxval` (`1..255`, limite superior) e tolerância a um único `LF` final em `P5` (rejeitando demais excedentes).
  - Validação de dimensões do trabalho (`pgm_dimensoes_trabalho`), escrita `P2` (linhas ≤ 70 caracteres) e `P5`, e liberação explícita (`pgm_liberar`).
  - Documentação em [`docs/pgm.md`](pgm.md) e suíte em `tests/test_pgm.c` (`make check-pgm`).

### 2.2 `include/bitstream.h` e `src/bitstream.c` — E/S de bitstream *(implementado)*

- **Responsabilidade:** leitura e escrita estruturada de campos de `0` a `32` bits e bytes em arquivo binário, usando contextos explícitos (`EscritorBits` e `LeitorBits`) sem estado global.
- **Implementado:**
  - Escrita e leitura bit a bit em ordem **MSB-first** e preenchimento (padding) com bits `0` nos bits menos significativos do último byte parcial.
  - Validação de larguras (`0..32` bits) e verificação se o valor cabe na largura solicitada antes de alterar o acumulador.
  - Alinhamento explícito em fronteira de byte (`alinhar_escritor_byte`, `alinhar_leitor_byte`) e finalização com checagem de padding zero, bytes extras opcionais (`exigir_fim_arquivo`) e distinção entre `BITSTREAM_ERR_EOF` e `BITSTREAM_ERR_IO` via `ferror`.
  - Documentação detalhada em [`docs/bitstream.md`](bitstream.md) e suíte unitária/negativa em `tests/test_bitstream.c` (`make check-bitstream`).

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

- **`pgm.h`:** struct `ImagemPGM`, enum `ErroPGM`, constantes `PGM_FORMATO_P2`/`PGM_FORMATO_P5` e funções `pgm_ler`, `pgm_escrever`, `pgm_liberar`, `pgm_dimensoes_trabalho` e `pgm_mensagem`. Ver [`docs/pgm.md`](pgm.md).
- **`bitstream.h`:** contextos `EscritorBits` e `LeitorBits`, enum `BitstreamErro`, funções `iniciar_escritor`/`escrever_bits`/`escrever_byte`/`alinhar_escritor_byte`/`finalizar_escritor` e `iniciar_leitor`/`ler_bits`/`ler_byte`/`alinhar_leitor_byte`/`finalizar_leitor` (até 32 bits por chamada, MSB-first, padding em zero). Ver [`docs/bitstream.md`](bitstream.md).
- **`ambtc.h`:** assinatura da função de codificação/decodificação por bloco e por imagem inteira, sem dependência direta de `FILE *`.
- **`metricas.h`:** struct de resultados (`mse`, `psnr`, `bpp`, `cr`, bytes comprimidos) e formatação padronizada para o `avaliador`.

---

## 4. Experimento posterior: filtro aprendido

Fica registrado como **experimento posterior** (fora do escopo mínimo obrigatório da entrega base) o estudo de um **filtro aprendido de pós-processamento** aplicado às imagens reconstruídas pelo `decoder`:

- **Motivação:** a compressão por blocos AMBTC pode introduzir artefatos de blocagem (*blocking artifacts*) e degraus de quantização em regiões suaves ou bordas diagonais.
- **Abordagem prevista:** após estabilizar o pipeline determinístico `encoder → decoder → avaliador` em C e estabelecer a linha de base em `resultados.csv`, investigar um filtro leve (por exemplo, regressão linear local / kernel aprendido em conjunto de treino separado) para pós-processar a imagem reconstruída e medir o ganho de PSNR/MSE sem alterar o bitstream do AMBTC.
- **Regra de isolamento:** esse experimento não deve bloquear nem complicar o contrato binário base entre `encoder` e `decoder`.

---

## 5. Histórico do projeto anterior

O código de sensores está no commit `cdb55d4` da branch `fase-1.0-runtime-hardening`. Consulte, por exemplo, `git show cdb55d4:src/runtime/codificador/bit_writer.c`. As primitivas de bits e suas estratégias de teste foram adaptadas em `src/bitstream.c` e `tests/test_bitstream.c`.
