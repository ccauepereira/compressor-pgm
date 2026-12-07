# Arquitetura do Trabalho Final — Compressor PGM com AMBTC

Este documento define a organização modular planejada para o compressor de imagens PGM baseado em **AMBTC (Absolute Moment Block Truncation Coding)** na branch `trabalho-final`.

> **Estado atual:** os módulos **bitstream**, **PGM**, **AMBTC 4×4**, formatos A0/A1, estratégia A2 e avaliador foram compilados e testados separadamente. As rodadas A0, A1 e A2 nas 39 imagens oficiais estão preservadas em `experimentos/a0/`, `experimentos/a1/` e `experimentos/a2/`. A medição no computador do laboratório, a interpretação do PSNR infinito para classificação, o volante/modos adaptativos, a categoria B e o filtro aprendido permanecem pendentes. O código da fase anterior está preservado no histórico Git.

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
  - Estrutura `struct pgm` de Daniel (`tipo`, `c`, `r`, `mv`, `unsigned char *pData`), funções `readPGMImage`, `writePGMImage`, `viewPGMImage` e códigos `ErroPGM` descritos por `pgm_mensagem`.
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

### 2.3 `include/ambtc.h` e `src/ambtc.c` — Núcleo AMBTC *(bloco 4×4 implementado; imagem completa pendente)*

- **Responsabilidade:** codificação e decodificação de blocos da imagem pelo método AMBTC, sem dependência direta de `FILE *`.
- **Implementado (bloco 4×4 em memória):**
  - Estrutura `BlocoAMBTC4x4` (`tom_alto`, `tom_baixo`, `mapa` em `uint16_t`), enum `AmbtcErro` e constantes `AMBTC_LADO_BLOCO_4X4 = 4U` e `AMBTC_PIXELS_BLOCO_4X4 = 16U`.
  - `ambtc_codificar_bloco_4x4`: calcula a soma em `uint32_t`, classifica pixels por `16 * pixel >= soma` (sem ponto flutuante), empacota o mapa de 16 bits com o primeiro pixel no bit 15 e o último no bit 0 (`<<`, `|`), calcula `a` (tom alto, grupo `1`) e `b` (tom baixo, grupo `0`) com arredondamento inteiro ao mais próximo (empate `0,5` para cima) e trata blocos uniformes (`mapa = 0xFFFF`, `tom_alto = tom_baixo = pixel`) sem divisão por zero.
  - `ambtc_decodificar_bloco_4x4` e `ambtc_obter_bit_mapa_4x4`: extraem os bits via `>>` e `&` e reconstroem os 16 pixels atribuindo `tom_alto` (`a`) para bit `1` e `tom_baixo` (`b`) para bit `0`.
  - Documentação em [`docs/ambtc.md`](ambtc.md) e suíte determinística em `tests/test_ambtc.c` (`make check-ambtc`), incluindo a Figura 3 do enunciado (`a = 194`, `b = 25`, `mapa = 0xC711`).
- **Pendente (próximas etapas):**
  - Iteração sobre os blocos inteiros de uma imagem PGM quadrada (`128`, `256`, `512` ou `1024`) e integração com o contrato binário do arquivo comprimido.
  - Eventuais melhorias futuras (limiar de menor erro, quantização de tons, blocos maiores/adaptativos) após fechar o baseline completo.

### 2.4 `include/metricas.h` e `src/metricas.c` — Métricas de avaliação *(implementado)*

- **Responsabilidade:** cálculo objetivo de compressão e distorção e formatação/acréscimo seguro de linhas em CSV, sem depender do parser específico da A0.
- **Implementado:**
  - `metricas_calcular`: valida dimensões positivas iguais, isola a decisão inicial da equipe de exigir `maxval` igual (`METRICAS_ERR_MAXVAL`), valida amostras `<= maxval` em ambas as imagens (`METRICAS_ERR_AMOSTRA`), acumula `SSE` em `uint64_t` (suportando o máximo `68.183.654.400` de `1024×1024`, que excede `uint32_t`), calcula `MSE = SSE / (W * H)`, `PSNR = 10 * log10(255^2 / MSE)` (pico 255 conforme §2.2 do PDF; `MSE == 0` marcado explicitamente com `psnr_infinito = true` sem divisão por zero) e `bpp = 8 * bytes / (W * H)`.
  - `metricas_medir_tamanho_arquivo`: mede o tamanho físico completo do binário em C11 padrão usando `fread` com buffer fixo em `uint64_t` (sem `stat()` nem `fseek`/`ftell`), rejeitando arquivo vazio (`0` bytes) e arquivos iniciados pelo cabeçalho exato do CSV de resultados (`METRICAS_ERR_BINARIO_CSV`).
  - `metricas_respeita_categoria_a` / `metricas_respeita_categoria_b`: verificações inteiras exatas exigindo `bytes > 0` e comparando `bytes <= pixels / 4` e `bytes <= pixels / 8` sem risco de transbordamento de produto.
  - `metricas_formatar_linha_csv` e `metricas_anexar_csv`: cabeçalho exato da §3.3 (`imagem,largura,altura,bytes,bpp,mse,psnr,parametros`), ponto decimal (localidade `"C"`), 6 casas em `bpp` e PSNR individual (4 em MSE), `inf` provisório para `MSE == 0`, basename em `imagem`, rejeição de `,`/`\n`/`\r`/`"`, criação exclusiva via `"wbx"` quando inexistente, rejeição de CSV vazio, cabeçalho incompatível ou registros sem oito campos preenchidos e LF final. A validação e a escrita usam o mesmo fluxo. Execute uma instância por CSV e confira o arquivo após falha de E/S.

### 2.5 Aplicações CLI em `apps/` *(encoder, decoder e avaliador implementados)*

- **`apps/encoder.c`** *(implementado — A0 padrão, `--formato a1` e estratégia A2 com `--formato a1 --corte otimo`)*: recebe `./encoder <entrada.pgm> <saida.bin> [--formato a0|a1] [--corte media|otimo]`, aceita `P2` e `P5` quadrados (`128`, `256`, `512` ou `1024`), codifica todos os blocos `4×4` via `ambtc`/`bitstream` (usando `formato_a0` por padrão, `formato_a1` com `--formato a1`, ou corte ótimo A2 no formato A1 com `--formato a1 --corte otimo`; `--corte otimo` exige `--formato a1`) em arquivo temporário próprio e publica em um destino novo somente após fechamento sem erro.
- **`apps/decoder.c`** *(implementado — despacho automático A0 e A1)*: recebe `./decoder <entrada.bin> <reconstruida.pgm> [--p2|--p5]`, identifica automaticamente A0 (versão `1`) ou A1 (versão `2`) pelo cabeçalho do arquivo sem flag externa, valida todos os blocos, padding final e EOF estrito em memória antes de abrir o destino, grava `P5` por padrão (ou `P2` com `--p2`, preservando `maxval`) em temporário próprio e publica em um destino novo.
- **`apps/avaliador.c`** *(implementado)*: recebe `./avaliador <entrada.pgm> <reconstruida.pgm> <saida.bin> [--parametros TEXTO] [--csv CAMINHO]`, lê as duas imagens via `pgm`, mede os bytes reais do binário, calcula e exibe `bytes`, `MSE`, `PSNR` (ou infinito) e `bpp`, e acrescenta uma linha ao CSV (padrão `resultados.csv`, com `--parametros nao_informado` se omitido).

### 2.6 Verificações em `tests/` *(unitários, A0 e métricas implementados)*

- `tests/test_pgm.c` (`make check-pgm`): parsing `P2`/`P5`, comentários, bytes especiais, `pgm_escrever_fluxo` e entradas malformadas.
- `tests/test_bitstream.c` (`make check-bitstream`): ida e volta de bits, padding, truncamento e erros de E/S.
- `tests/test_ambtc.c` (`make check-ambtc`): Figura 3, blocos uniformes, dois tons, arredondamento, extremos e argumentos inválidos.
- `tests/test_a0.c` (`make check-a0`): vetores de cabeçalho e Figura 3 (`C2 19 C7 11`), arquivo completo `128×128` (`4.098` B), limite `1024×1024` (`65.536` blocos / `262.146` B), ida e volta `P2`/`P5`, `maxval` customizado (`180`), regras canônicas de blocos uniformes, todos os arquivos inválidos do contrato A0 e proteção de arquivos.
- `tests/test_a1.c` (`make check-a1`): cabeçalhos A1 (`AB 40`/`48`/`50`/`58` e `maxval` explícito), despacho automático A0/A1, vetores unitários independentes (Figura 3 `C2 19 71 DC`, primeiro pixel baixo `19 C2 71 DC`, `U→N`, `N→U`, padding inválido `...4B`, forma não canônica `C2 19 00 00`, mapa cheio `0x7FFF` e sequências com todos os desalinhamentos `0..7`), imagem sintética `128×128` com zero diferenças contra A0, erros e proteção de arquivos.
- `tests/test_a2.c` (`make check-a2`): vetores unitários independentes da estratégia A2 (incluindo Figura 3 `2A E0 0E 22`, empates e `maxval=180`), oráculo exaustivo independente de otimalidade, duas imagens sintéticas `128×128` (`maxval=255` e `maxval=180`) ponta a ponta com o mesmo `decoder` e `avaliador`, e testes de CLI/regressão.
- `tests/test_metricas.c` (`make check-metricas`): testes numéricos independentes (incluindo Figura 3 e `1024×1024` anti-overflow), `bpp` real e categorias inteiras, política de CSV, erros/aliases e fluxo ponta a ponta `encoder → decoder → avaliador` em diretório isolado.
- `tests/test_avaliar_lote.py` (`python3 -B tests/test_avaliar_lote.py -v`): 27 testes de consolidação, comparação A0/A1 (incluindo P2/P5, economia agregada e empates), integridade das entradas, proteção de saídas e falhas do fluxo em lote.

### 2.7 Linha de base A0 — Fase 2.3

A fase mede a referência 4×4 sobre o conjunto oficial para comparar as próximas variantes. A rodada verificada usou o codec do commit `69c0e4f15152f4d25eb6b7cb214a665b7a356b13` e o script de lote local identificado por SHA-256 nos metadados. O [registro leve em `experimentos/a0/`](../experimentos/a0/) reúne o CSV de oito colunas, tempos, resumo, metadados, log de compilação e manifesto SHA-256 derivado do ZIP oficial. Os caminhos pessoais das cópias auxiliares foram substituídos por marcadores. Os bytes do CSV de resultados foram preservados integralmente.

| Indicador | Linha de base verificada |
|---|---|
| Entradas oficiais | 39/39. São 14 de 256×256, 22 de 512×512 e 3 de 1024×1024. |
| PSNR médio dos 39 | **+∞**. O MSE de `ruler.512.pgm` é zero, confirmado nos 262.144 pixels. Dos blocos 4×4 dessa imagem, 9.786 têm um tom e 6.598 têm dois. |
| Média auxiliar dos 38 PSNRs finitos | **33,159909 dB**. |
| Menor e maior PSNR finitos | **26,617875 dB** em `5.1.13.pgm` e **64,531796 dB** em `gray21.512.pgm`. |
| bpp máximo | **2,000244140625**, calculado pelos bytes físicos. Empate nas 14 imagens 256×256. O CSV registra **2,000244**. |
| Elegibilidade por imagem, em inteiros | **0/39 em A e 0/39 em B**. A0 está fora das duas categorias. |
| Maior tempo do encoder | **0,039854 s** em `7.2.01.pgm`, no Intel Core i5-1035G1 com Ubuntu 24.04.4 LTS. Build padrão com GCC 13.3.0, `-Wall -Wextra -pedantic -std=c11` e sem sanitizers. |

O tempo é medido com `time.perf_counter()` (`CLOCK_MONOTONIC` neste Linux), incluindo o lançamento do processo e a espera pela saída. O teto do PDF é de 60 segundos por imagem no computador do Lab e ainda requer medição naquele ambiente.

#### Reprodução do lote

A partir da raiz do checkout com o script da Fase 2.3 e os 39 PGMs em `dados/oficiais/`, execute em Bash:

```bash
set -euo pipefail
python3 -B tests/test_avaliar_lote.py -v

base=69c0e4f15152f4d25eb6b7cb214a665b7a356b13
rodada=$(mktemp -d)
mkdir "$rodada/build-isolado"
git archive "$base" | tar -x -C "$rodada/build-isolado"
(
  cd "$rodada/build-isolado"
  gcc --version
  uname -srmo
  make encoder decoder avaliador
  sha256sum encoder decoder avaliador
) > "$rodada/build.log" 2>&1

LC_ALL=C python3 -B scripts/avaliar_lote.py \
  --dados dados/oficiais --esperados 39 \
  --manifesto experimentos/a0/entradas.sha256 \
  --saida "$rodada/lote" \
  --encoder "$rodada/build-isolado/encoder" \
  --decoder "$rodada/build-isolado/decoder" \
  --avaliador "$rodada/build-isolado/avaliador" \
  --log-build "$rodada/build.log"

cmp experimentos/a0/resultados.csv "$rodada/lote/resultados.csv"
(cd dados/oficiais && sha256sum -c ../../experimentos/a0/entradas.sha256)
```

O manifesto preservado foi gerado dos membros PGM do ZIP oficial, por nome de arquivo e SHA-256 do conteúdo. O script compara esse manifesto antes da execução e verifica as entradas novamente ao final. Tempos variam entre execuções. A comparação com `cmp` verifica o resultado no formato gravado. A publicação do CSV usa link físico e requer um sistema de arquivos que o suporte no diretório de destino.

#### Leitura exploratória para A1, A2 e volante

- A diferença entre o menor e o maior PSNR finitos foi de **37,913921 dB**. É uma medida descritiva do lote, separada da média e dos critérios do PDF.
- O cabeçalho de dois bytes soma 16 bits ao payload de 2 bpp. O acréscimo é de aproximadamente **0,000244141 bpp** em 256×256, **0,000061035 bpp** em 512×512 e **0,000015259 bpp** em 1024×1024. As imagens 256×256 têm a maior pressão de taxa nesta linha de base.
- **Fase 3, A1:** testar se o bit fantasma e a omissão do mapa em blocos uniformes preservam os pixels decodificados e reduzem bytes do arquivo inteiro. Os 9.786 blocos uniformes de `ruler.512.pgm` são um caso mensurável. Incluir no custo a sinalização e o padding.
- **Fase 4, A2:** comparar o corte ótimo com o corte pela média, mantendo a representação e a precisão dos tons constantes na comparação. Medir o SSE da reconstrução efetiva, os bytes e o tempo por imagem.
- **Fase 5, volante:** erro alto numa imagem ou num bloco, por si só, não prova ganho barato. Medir a redução real de SSE por bit adicional entre candidatos concretos, incluindo o custo de sinalizar a escolha. A proposta do Cauê está no [guia da equipe](equipe/caue.md#proposta-de-cauê-ambtc-com-volante-de-taxadistorção).

#### Questões para o professor Daniel

- Como representar `inf` na planilha e tratar a média quando ao menos uma imagem tem MSE zero? A média finita acima é auxiliar.
- Para `maxval < 255`, confirmar se o pico deve permanecer em 255, como na fórmula da §2.2.
- Há um número obrigatório de casas por coluna no CSV? A implementação usa seis para bpp e PSNR finito e quatro para MSE.
- O script Python pode ser usado como auxiliar de reprodução do lote, com os três programas da entrega em C?
- Qual regra de registro da planilha se aplica à linha de base e à entrega final? A referência fica fora das duas categorias.

---

## 3. Contratos técnicos a combinar pela equipe

Antes de iniciar a implementação paralela dos `.c`, a equipe deve fechar formalmente estes contratos nos arquivos de cabeçalho (`include/*.h`):

### 3.1 Proposta de contrato binário A0

Esta proposta descreve a referência AMBTC 4×4 para revisão da equipe. A0 é o nome da referência. O número gravado no arquivo é **versão 1**.

#### Exigências do PDF

| Tema | Regra do enunciado |
|---|---|
| Entrada e saída PGM | A §4 (pp. 6–7) descreve P2 textual e P5 binário, com comentários e `maxval` positivo de até 255 para o trabalho. A rubrica de entrada e saída menciona os dois formatos (§6, p. 8). |
| Dimensões e blocos | A §2.3 (p. 3) especifica imagens quadradas de lado 128, 256, 512 ou 1024 e blocos inteiros de lado potência de dois a partir de 4. O encoder recusa dimensões fora do padrão com mensagem clara. A referência começa com 4×4 (§2.1, pp. 2–3). |
| Referência | A média do bloco separa os grupos. Pixel maior ou igual à média recebe 1. Os tons alto `a` e baixo `b` são as médias dos respectivos grupos, arredondadas ao inteiro mais próximo. Em bloco uniforme, ambos valem o pixel. São dois tons de 8 bits e um mapa de 16 bits (§2.1, pp. 2–3). |
| Independência | O cabeçalho binário leva dimensões, tamanho do bloco e parâmetros necessários. O decoder recebe o bitstream e um caminho de destino e obtém do próprio bitstream todos os dados de reconstrução. Usa-se o mesmo decoder em todas as imagens, sem dados específicos de imagens no código (§§2, 2.3 e 3.4, pp. 2–3 e 5). |
| Taxa | `bpp = 8 × bytes do arquivo / (largura × altura)`. Cabeçalho, dados e qualquer alinhamento contam. Os tetos são 2,0 bpp (A) e 1,0 bpp (B) por imagem oficial (§§2.2 e 3.2, pp. 3–4). |
| Avaliação | `./avaliador entrada.pgm reconstruida.pgm saida.bin` exibe MSE, PSNR e bpp e acrescenta uma linha a `resultados.csv`. MSE é a média dos quadrados das diferenças, e o PSNR usa pico 255. O cabeçalho do CSV é `imagem,largura,altura,bytes,bpp,mse,psnr,parametros`, com vírgula como separador e ponto decimal (§§2.2, 2.3 e 3.3, pp. 3–5). |
| Implementação e reprodução | Biblioteca padrão C, sem bibliotecas de compressão ou chamadas a programas externos pelo codec. O limite é um minuto por imagem oficial no Lab. O professor pode reproduzir o CSV a partir do commit informado. Os fontes são modulares e compilados separadamente. Mantenha o cabeçalho de identificação e retire os demais comentários dos fontes exibidos na apresentação. Declare o uso de IA conforme a §5 (§§3.3–3.4, 5 e 6, pp. 4–5 e 7–9). |

#### Decisão proposta: cabeçalho compacto

| Alternativa | Representação concreta | Vantagem e custo |
|---|---|---|
| A, explícita | 4 bytes ASCII `41 4D 42 54` (`AMBT`), 1 de versão, 2 de largura, 2 de altura (inteiros sem sinal, byte mais significativo primeiro), 1 de lado do bloco e 1 de `maxval`. | 11 bytes. Os campos são fáceis de inspecionar, e a assinatura mais longa reduz colisões acidentais. Exige validar separadamente as duas dimensões e sua igualdade. |
| B, compacta | 1 byte de assinatura, 1 byte de controle e 1 byte condicional para `maxval`. | 2 ou 3 bytes. A tabela cobre todos os lados da referência e impede representar um retângulo. Exige extrair campos e rejeitar códigos reservados. |

O custo adicional em bpp é `8 × bytes do cabeçalho / lado²`.

| Lado | A explícita, 11 B | B, 2 B | B, 3 B |
|---:|---:|---:|---:|
| 128 | 0,005371094 | 0,000976563 | 0,001464844 |
| 256 | 0,001342773 | 0,000244141 | 0,000366211 |
| 512 | 0,000335693 | 0,000061035 | 0,000091553 |
| 1024 | 0,000083923 | 0,000015259 | 0,000022888 |

Recomenda-se B porque a dimensão quadrada já faz parte do domínio e o cabeçalho tem uma única ramificação, para `maxval`. O campo de tamanho de bloco tem quatro códigos. A tabela candidata dá nomes a 4, 8 e 16, sem cobrir todos os tamanhos que uma versão futura possa usar. O A0 usa somente 4×4. A economia de 8 ou 9 bytes não torna a referência elegível na categoria A. A assinatura de um byte custa 8 bits e coincide com o primeiro byte de um arquivo aleatório uniforme em 1 de 256 casos. O decoder deve validar também versão, campos, payload e comprimento. Nenhuma das assinaturas fornece verificação de integridade.

#### Decisão proposta: layout e validação

Os deslocamentos de bytes começam em zero. Abra o binário em modo `rb` ou `wb`.

| Posição | Campo | Regra A0 |
|---|---|---|
| Byte 0 | Assinatura | `AB`. |
| Byte 1, bits 7–5 | Versão | `001` (1). Rejeite qualquer outra antes de interpretar o restante. |
| Byte 1, bits 4–3 | Lado da imagem | `00` = 128, `01` = 256, `10` = 512, `11` = 1024. O valor define largura e altura. |
| Byte 1, bits 2–1 | Lado do bloco | Só `00` = 4. Os rótulos candidatos `01` = 8 e `10` = 16 ficam reservados para outras versões. `11` também fica reservado. |
| Byte 1, bit 0 | Presença de `maxval` | 0 significa `maxval = 255` e payload no byte 2. 1 significa que o `maxval` está no byte 2 e o payload começa no byte 3. |
| Byte 2, se presente | `maxval` explícito | Inteiro sem sinal de 1 a 254. Rejeite zero e 255 explícito. A forma implícita é a única representação proposta para 255. |

O decoder A0 reconhece somente a assinatura `AB` seguida da versão 1. A alternativa explícita serve à comparação e não integra o formato. Uma versão futura pode definir seus próprios campos depois do identificador de versão ou adotar outra assinatura se mudar o prefixo. A versão 1 já fixa a orientação, a ordem dos campos, a regra de reconstrução e a saída PGM padrão.

A partir do canto superior esquerdo, percorra blocos da esquerda para a direita e de cima para baixo. A origem de cada bloco avança quatro pixels na horizontal ou na vertical. Dentro do bloco, leia e restitua pixels na mesma ordem de linhas. O índice local é `i = 4 × linha + coluna`, com linha e coluna entre 0 e 3. Na imagem, use a largura inteira como passo entre linhas.

Cada bloco ocupa exatamente quatro bytes: **tom alto `a`, tom baixo `b`, byte alto do mapa, byte baixo do mapa**. Campos são MSB primeiro, do bit mais significativo ao menos significativo. No mapa `uint16_t`, o pixel local `i` ocupa o bit `15 − i`. Bit 1 reconstrói `a` e bit 0 reconstrói `b`. No encoder, use a regra da média do PDF e o desempate de arredondamento atual para cima em 0,5. Em bloco uniforme, grave o valor duas vezes e o mapa `FF FF`.

Para lado `L`, há `(L/4)²` blocos inteiros, com `4 × (L/4)² = L²/4` bytes de payload, sem preenchimento de borda nem bits de padding. No encoder, valide a geometria e as amostras PGM, e confira que os dois tons calculados respeitam `0 ≤ b ≤ a ≤ maxval`. O decoder aplica o mesmo limite aos tons e as regras canônicas propostas para os mapas: para tons iguais, só `FFFF`; para tons diferentes, o mapa deve conter pelo menos um 0 e um 1. Isso verifica a estrutura sem tentar inferir os pixels descartados. A API de bloco em memória aceita mapas arbitrários, portanto essas validações cabem à camada de arquivo.

Leia o número exato de blocos, rejeite EOF prematuro em qualquer campo como truncamento e comunique erro de E/S separadamente. Depois do último bloco, exija fim de arquivo imediato. Qualquer byte adicional, inclusive `00` ou LF, invalida o binário. Rejeite cabeçalho ou bloco inválido com mensagem clara e saída de erro da CLI. Só apresente a reconstrução como bem-sucedida depois da validação do arquivo.

#### Módulos existentes e escala PGM

- [AMBTC](ambtc.md) já usa `BlocoAMBTC4x4` com dois `uint8_t` e mapa `uint16_t`. Os buffers de entrada e saída de bloco devem ter 16 posições válidas. O mapa e os tons usam a convenção desta proposta. Serialize os campos individualmente, pois gravar a struct inteira dependeria do alinhamento e da ordem de bytes da máquina.
- [Bitstream](bitstream.md) já lê e escreve campos e bytes em ordem MSB primeiro. Use `escrever_byte` para os tons e `escrever_bits(..., mapa, 16)` para o mapa, com as funções de leitura correspondentes. `BITSTREAM_ERR_EOF` indica que faltaram dados e `BITSTREAM_ERR_IO` indica falha de E/S. `finalizar_leitor(..., true)` valida padding zero, se houver, e rejeita bytes extras. Em A0 a leitura termina alinhada, sem padding. O escritor completa eventuais bytes parciais com zeros e verifica a descarga da saída. A abertura e o fechamento pertencem ao chamador.
- [PGM](pgm.md) já lê P2/P5, oferece `pgm_dimensoes_trabalho` e guarda largura e altura em `size_t`, `maxval` em `unsigned int` e pixels em buffer linear `uint8_t *`. O escritor valida as amostras e suporta P2 e P5. A proposta é produzir **P5 por padrão**, com o mesmo `maxval` da entrada, sem LF após o raster. A CLI também oferece `--p2` para gravar a mesma reconstrução em P2 e `--p5` para selecionar explicitamente o padrão.

**Ponto a confirmar com o professor.** A §4 chama `maxval` de maior elemento da matriz, mas a [especificação Netpbm](https://netpbm.sourceforge.net/doc/pgm.html) o define como limite da escala. O leitor atual segue o Netpbm. No exemplo com `maxval=255` e maior amostra 180, conserve 255. Declarar 180 colocaria a amostra 180 no branco da escala, mudando sua interpretação. Se a entrada declarar 180 de fato, conserve 180 e valide os tons contra 180. Use o pico 255 no PSNR em ambos os casos, conforme a fórmula da §2.2. Com MSE zero, o PSNR é infinito.

**Perguntas para o professor.** Podemos preservar o `maxval` declarado mesmo quando o raster original ou reconstruído não alcança esse valor? Para imagens com `maxval < 255`, confirma-se o pico 255 da fórmula? Podemos aceitar um LF após o raster P5 na entrada, como já ocorre em quatro PGMs oficiais? Para a rubrica de P2 e P5, basta ler ambos e produzir P5 por padrão ou é preciso oferecer também saída P2 na CLI?

#### Vetores para a próxima fase e contas de taxa

- **Bloco isolado da Figura 3.** `194 = C2`, `25 = 19`. As linhas do mapa são `1100 0111 0001 0001`. As duas primeiras formam `C7` e as duas últimas `11`. O payload é **`C2 19 C7 11`**.
- **Cabeçalho de 512×512, 4×4 e `maxval=255`.** Junte os campos `001 10 00 0` para obter `00110000 = 30`. Com a assinatura, o vetor é **`AB 30`**. Exemplo com `maxval=180` explícito: **`AB 31 B4`**.
- **Arquivo completo de 128×128.** Use `AB 20`, depois `C2 19 C7 11` para o primeiro bloco e `00 00 FF FF` repetido 1.023 vezes para blocos de zeros. O payload tem 4.096 bytes. O arquivo tem 4.098 bytes e **2,0009765625 bpp**. Na próxima fase, monte o binário diretamente a partir desses bytes. Confira que o decoder produz a Figura 3(c) no canto superior esquerdo e zeros no restante, sem acesso ao PGM original. Para testar o encoder, componha um PGM com a Figura 3(a) nessa posição e compare o arquivo gravado com o vetor.

| Lado | Blocos | Payload (B) | Total A0 (B), implícito / explícito | bpp A0, implícito / explícito | Limite A (B) | Limite B (B) | Excesso A (B) | Excesso B (B) |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 128 | 1.024 | 4.096 | 4.098 / 4.099 | 2,000976563 / 2,001464844 | 4.096 | 2.048 | 2 / 3 | 2.050 / 2.051 |
| 256 | 4.096 | 16.384 | 16.386 / 16.387 | 2,000244141 / 2,000366211 | 16.384 | 8.192 | 2 / 3 | 8.194 / 8.195 |
| 512 | 16.384 | 65.536 | 65.538 / 65.539 | 2,000061035 / 2,000091553 | 65.536 | 32.768 | 2 / 3 | 32.770 / 32.771 |
| 1024 | 65.536 | 262.144 | 262.146 / 262.147 | 2,000015259 / 2,000022888 | 262.144 | 131.072 | 2 / 3 | 131.074 / 131.075 |

O total soma 2 ou 3 bytes ao payload, conforme `maxval`. Os limites A e B são `L²/4` e `L²/8` bytes. A0 ultrapassa A pelo tamanho do cabeçalho, ainda que o excesso desapareça ao arredondar o bpp para exibição.

**Testes negativos propostos para a implementação.** Parta do vetor completo e faça uma alteração por teste. Verifique a mensagem e o retorno de erro:

| Alteração | Resultado esperado |
|---|---|
| Trocar `AB` por `AC` | Assinatura inválida. |
| Trocar `AB 20` por `AB 40` | Versão desconhecida. |
| Trocar `AB 20` por `AB 22` ou `AB 26` | Código de bloco sem suporte na A0 ou reservado. |
| Usar cabeçalho `AB 21 00` | `maxval` inválido. |
| Usar cabeçalho `AB 21 FF` | Combinação inválida de flag e `maxval`. |
| Usar `AB 21 B4` com primeiro tom `C2` | Tom 194 ultrapassa `maxval=180`. |
| Usar mapa `FFFF` com tons `C2 19` | Combinação inválida de tons e mapa. |
| Entregar somente `AB 21` | Cabeçalho truncado, faltou `maxval`. |
| Remover o último byte | Payload truncado. |
| Acrescentar um byte `00` | Bytes extras. |

#### Evolução em estudo

**A1** investiga o bit fantasma. Com tons diferentes, trocar os dois valores gravados e inverter o mapa preserva a reconstrução. Uma convenção fixa para o primeiro pixel pode permitir que ele seja inferido, restando 15 bits a gravar. Tons iguais podem permitir omitir todo o mapa. Encoder e decoder precisam compartilhar a regra, e a equivalência pixel a pixel ainda precisa ser testada.

**A2** investiga escolher no encoder o corte que reduz o erro sob a mesma representação. **A3** investiga o volante de taxa e distorção proposto por Cauê, para escolher alternativas de bloco sob um orçamento por imagem. Nenhum desses experimentos tem ganho ou elegibilidade medidos pelo contrato A0. O escape de quatro níveis, o formato para a categoria B e os filtros ficam para propostas próprias. Consulte o [registro do Cauê](equipe/caue.md).

O Codex auxiliou na leitura do enunciado, na redação desta proposta e na conferência independente das contas e vetores.

### 3.2 Contrato binário A1 ("bit fantasma" — Fase 3.1)

A variante experimental **A1** preserva exatamente a reconstrução do núcleo AMBTC `4×4` da A0 (`include/ambtc.h`), mas explora duas propriedades estruturais para reduzir o número de bits sem alterar os pixels reconstruídos: (1) blocos com `a == b` dispensam o mapa de 16 bits; (2) em blocos com `a != b`, o tom do pixel 0 fica implícito no primeiro campo (`t0`), exigindo apenas os 15 bits dos pixels `1..15`.

**Organização modular:** a A1 foi implementada em módulo dedicado (`include/formato_a1.h` e `src/formato_a1.c`), mantendo `include/formato_a0.h` e `src/formato_a0.c` intactos. Isso evita misturar contratos distintos e o erro específico de padding (`A1_ERR_PADDING`) no código da A0, sem duplicar módulos: `formato_a1.c` delega blocos A0 a `a0_ler_bloco`, a reconstrução de pixels a `ambtc_decodificar_bloco_4x4`, a E/S bit a bit a `bitstream.h` e a validação PGM a `pgm.h`.

#### Cabeçalho e despacho A0/A1

A A1 mantém o mesmo envelope compacto da A0 (`2` bytes quando `maxval == 255`; `3` bytes quando `maxval` explícito em `1..254`), trocando apenas o campo de versão (bits `7..5` do byte 1) para **`010` (`2`)**:

| Dimensão | `maxval = 255` (A0, v1) | `maxval = 255` (A1, v2) | `maxval = 180` (A1, v2) |
|---|---|---|---|
| `128×128` | `AB 20` | `AB 40` | `AB 41 B4` |
| `256×256` | `AB 28` | `AB 48` | `AB 49 B4` |
| `512×512` | `AB 30` | `AB 50` | `AB 51 B4` |
| `1024×1024` | `AB 38` | `AB 58` | `AB 59 B4` |

- **Assinatura:** `0xAB` (qualquer outro byte retorna `A1_ERR_ASSINATURA`).
- **Versão (bits `7..5`):** validada antes de interpretar os demais campos do byte 1. Versão `1` despacha para leitura de blocos A0 (`a0_ler_bloco`); versão `2` despacha para blocos A1 (`a1_ler_bloco`); qualquer outra (`0`, `3..7`) retorna `A1_ERR_VERSAO`.
- **Dimensões e bloco:** mesmos códigos da A0 (`00..11` = `128/256/512/1024`; apenas bloco `00` = `4×4` é aceito; `01`, `10` e `11` permanecem reservados).
- **`maxval`:** `flag = 0` implica `255`; `flag = 1` lê byte 2 exigindo `1..254` (`0` e `255` explícito são rejeitados).

#### Regras de payload, ordem de bits e exemplo da Figura 3

O núcleo `ambtc_codificar_bloco_4x4` permanece inalterado (mesma média inteira, limiar `16 * pixel >= soma` e arredondamento). A escolha entre bloco de 1 tom e de 2 tons usa exclusivamente os tons efetivos produzidos pelo núcleo (`a == b` vs `a != b`):

- **Bloco de um tom (`a == b`):** grava `t0 = a` (8 bits) e `t1 = b` (8 bits), sem mapa (**16 bits**). Na leitura, `t0 == t1` reconstrói os 16 pixels com `t0`.
- **Bloco de dois tons (`a != b`):** grava `t0` (8 bits), `t1` (8 bits) e `map15` (15 bits para os pixels `1..15`, ordem de linhas, MSB-first — **31 bits**). O pixel `0` usa `t0`; para os pixels `1..15`, bit `0` seleciona `t0` e bit `1` seleciona `t1`. Tanto `t0 > t1` quanto `t0 < t1` são válidos:
  - se bit 15 do mapa A0 (`p0_alto`) vale `1`: `t0 = a`, `t1 = b`, `map15 = (mapa_a0 ^ 0x7FFF) & 0x7FFF`;
  - se `p0_alto` vale `0`: `t0 = b`, `t1 = a`, `map15 = mapa_a0 & 0x7FFF`.
- **Exemplo da Figura 3 (`a = 194 = C2`, `b = 25 = 19`, `mapa A0 = C711`):** `p0_alto = 1` → `t0 = C2`, `t1 = 19`, `map15 = 38EE`. Em teste isolado (31 bits + 1 bit zero de padding final): **`C2 19 71 DC`**. No bloco complementar (`mapa A0 = 38EE`, `p0_alto = 0`): **`19 C2 71 DC`**.
- **Concatenação e padding:** os `(L/4)²` blocos (ordem de linhas, esquerda para direita e cima para baixo) formam um fluxo contínuo de bits sem alinhamento intermediário. Apenas o último byte do arquivo recebe `0..7` bits zero de padding via `finalizar_escritor`. O decoder chama `finalizar_leitor(&leitor, true)`, exigindo padding zero (`A1_ERR_PADDING` se algum bit for `1`) e EOF imediato (`A1_ERR_BYTES_EXTRAS` se sobrarem bytes).

#### Regra canônica escolhida e limitações

- **Regra canônica (decisão do formato A1):** quando `t0 != t1`, rejeita-se `map15 == 0` (`A1_ERR_MAPA_NAO_CANONICO`), pois o pixel 0 e todos os demais usariam apenas `t0`, tornando `t1` ocioso diante da forma de 16 bits. Essa restrição é uma **decisão de formato** da equipe (coerente com a A0), não uma impossibilidade matemática nem uma exigência explícita do PDF. Já `map15 == 0x7FFF` é **válido** (pixel 0 usa `t0` e pixels `1..15` usam `t1`).
- **Limitações:** a A1 não possui checksum; uma inversão de bit dentro dos dados (ou truncamentos que por acaso coincidam com outra sequência válida de blocos de 16/31 bits e padding zero) pode produzir outro arquivo estruturalmente válido. O formato rejeita todos os truncamentos e inconsistências detectáveis pelo contrato.

#### Comandos CLI (Fase 3.1)

```sh
./encoder entrada.pgm saida-a0.bin               # padrao mantido em A0 (versao 1)
./encoder entrada.pgm saida-a1.bin --formato a1  # seleciona A1 (versao 2)
./decoder saida-a0.bin rec-a0.pgm                # identifica A0 automaticamente
./decoder saida-a1.bin rec-a1.pgm                # identifica A1 automaticamente (aceita --p2/--p5)
```

#### Validação em vetores e previsão para o lote

- **Já verificado (somente vetores e imagem sintética):** `make check` (`BITSTREAM: 202/0`, `PGM: 101/0`, `AMBTC: 119/0`, `A0: 255/0`, `A1: 382/0`, `METRICAS: 134/0`) em build isolado com `-Wall -Wextra -pedantic -std=c11` e também com `-Wconversion -Wsign-conversion -Wshadow -Werror -g -fsanitize=address,undefined` (`0` avisos, `0` falhas). Na imagem sintética `128×128` (`679` blocos uniformes + `345` blocos de 2 tons, `21.559` bits úteis + `1` bit de padding), A0 gerou `4.098` bytes e A1 gerou exatamente `2.697` bytes, com **zero diferenças nos 16.384 pixels** reconstruídos pelo mesmo `decoder`.
- **Previsão para `ruler.512.pgm`:** os 9.786 blocos de um tom e 6.598 de dois do baseline A0 previam 361.114 bits úteis, 45.140 bytes de payload e 45.142 bytes no arquivo com cabeçalho. A comparação oficial confirmou esses valores na seção 3.4.
- **Revisão independente da Fase 3.1:** o conversor A1 valida o bloco de origem com `a0_validar_bloco` antes de omitir o mapa, inclusive quando os tons são iguais. O formato em disco não mudou. Um teste de regressão confirma que `{165, 165, 0x0000}` é recusado antes de gravar qualquer bit. A revisão conferiu todos os mapas A0 de `0x0001` a `0xFFFE` para os pares alto/baixo `255/0`, `255/254`, `1/0` e `180/25` (o último com `maxval=180`). Também comparou encoder e decoder com A0 anterior em cinco entradas válidas e 14 arquivos inválidos. Na imagem sintética 128×128 com `maxval=180`, a A1 gerou `AB 41 B4`, 2.698 bytes e os mesmos pixels da A0.
- **Aprimoramento da revisão:** o encoder compartilha o fechamento do arquivo temporário, a liberação do PGM e a limpeza em falha entre A0 e A1. O formato escolhido continua determinando a codificação e sua mensagem de erro. A validação em cópia isolada confirmou os mesmos bytes em cinco entradas sintéticas, nos dois formatos, antes e depois. Os testes do despacho também conferem os códigos de erro da A0. A suíte A1 passou com 404 verificações, incluindo a preparação obrigatória das entradas dos testes de E/S.

### 3.3 Contratos internos de API (`include/*.h`)

- **`pgm.h`:** `struct pgm` e as funções `readPGMImage`, `writePGMImage` e `viewPGMImage` do professor, enum `ErroPGM`, constantes `PGM_FORMATO_P2`/`PGM_FORMATO_P5` e funções `pgm_ler`, `pgm_escrever`, `pgm_escrever_fluxo`, `pgm_liberar`, `pgm_dimensoes_trabalho` e `pgm_mensagem`. Ver [`docs/pgm.md`](pgm.md).
- **`bitstream.h`:** contextos `EscritorBits` e `LeitorBits`, enum `BitstreamErro`, funções `iniciar_escritor`/`escrever_bits`/`escrever_byte`/`alinhar_escritor_byte`/`finalizar_escritor` e `iniciar_leitor`/`ler_bits`/`ler_byte`/`alinhar_leitor_byte`/`finalizar_leitor` (até 32 bits por chamada, MSB-first, padding em zero). Ver [`docs/bitstream.md`](bitstream.md).
- **`ambtc.h`:** struct `BlocoAMBTC4x4` (`tom_alto`, `tom_baixo`, `mapa`), enum `AmbtcErro` e funções `ambtc_codificar_bloco_4x4`, `ambtc_codificar_bloco_4x4_otimo`, `ambtc_calcular_sse_bloco_4x4`, `ambtc_decodificar_bloco_4x4`, `ambtc_obter_bit_mapa_4x4` e `ambtc_mensagem_erro`, sem dependência de `FILE *`. Ver [`docs/ambtc.md`](ambtc.md).
- **`formato_a0.h`:** camada de arquivo da referência A0 (`CabecalhoA0`, `A0Erro`, `a0_quantidade_blocos`, `a0_escrever_cabecalho`/`a0_ler_cabecalho`, `a0_validar_bloco`/`a0_escrever_bloco`/`a0_ler_bloco`, `a0_codificar_imagem`/`a0_decodificar_imagem` e utilitários `a0_abrir_temporario` com abertura exclusiva `wbx` e `a0_publicar_temporario` exigindo caminho de destino novo).
- **`formato_a1.h`:** camada de arquivo experimental A1 (`CabecalhoA1`, `BlocoA1`, `A1Erro` com `A1_ERR_PADDING`, `a1_escrever_cabecalho`/`a1_ler_cabecalho`/`a1_ler_cabecalho_auto`, `a1_validar_bloco`/`a1_converter_de_ambtc`/`a1_converter_para_ambtc`, `a1_escrever_bloco`/`a1_ler_bloco`, `a1_codificar_imagem`/`a1_codificar_imagem_corte_otimo`/`a1_decodificar_imagem`/`a1_decodificar_imagem_auto` e `a1_mensagem_erro`).
- **`metricas.h`:** struct `ResultadoMetricas`, enum `MetricasErro` e funções `metricas_calcular`, `metricas_medir_tamanho_arquivo`, `metricas_respeita_categoria_a`/`b`, `metricas_nome_arquivo`, `metricas_campo_csv_valido`, `metricas_formatar_linha_csv`, `metricas_anexar_csv` e `metricas_mensagem_erro`.

### 3.4 Comparação A0/A1 nas 39 imagens oficiais

Os executáveis vieram do commit `4491c21ce7431104c97bc27ab2b28a9e5d981f84`, compilado em uma cópia de `git archive`. A rotina Python é a revisão local indicada pelo SHA-256 em `metadados.json`. O ZIP oficial e o manifesto foram conferidos por nome, tamanho e SHA-256 de cada PGM, sem faltantes, extras ou duplicatas. Os cinco exemplos com ruído ficaram fora. Os hashes dos originais coincidiram antes e depois. As duas rodadas usaram a ordem dos bytes do nome-base, formatada no script com `os.fsencode`.

O lote gerou novas reconstruções A0 com os mesmos executáveis usados na A1. O CSV A0 coincidiu byte a byte com o baseline `experimentos/a0/resultados.csv`. A rotina leu os cabeçalhos P5 gerados pelo decoder e comparou dimensões, `maxval` e todos os 9.830.400 pixels. Houve zero diferenças. O decoder identificou ambos os formatos pelo bitstream, sem receber o original ou um argumento de formato. Uma verificação independente recalculou MSE e PSNR com pico 255, conferiu os bytes físicos e comparou os rasters com os originais para identificar reconstruções exatas.

A economia foi de 130.146 bytes no total (5,295486%, distinta da média simples dos percentuais individuais de 5,881905%), com reduções individuais entre 3,124619% (512 bytes, empate em oito imagens 256×256: `4.1.01.pgm`, `4.1.04.pgm`, `4.1.05.pgm`, `4.1.06.pgm`, `5.1.09.pgm`, `5.1.10.pgm`, `5.1.11.pgm` e `5.1.12.pgm`) e 47,462541% (31.106 bytes em `gray21.512.pgm`). O bpp máximo físico caiu de 2,000244140625 para 1,937744140625. No CSV, os máximos foram 2,000244 e 1,937744. A A1 passou no teto A em 39/39 imagens e no B em 0/39, usando as desigualdades em inteiros da §3.2 do PDF (p. 4). O `resultados.csv` tem as oito colunas da §3.3 (pp. 4–5). Cada formato usa o tamanho completo na fórmula de bpp da §2.2 (p. 3).

Em `ruler.512.pgm`, a leitura direta da A1 encontrou cabeçalho de dois bytes `AB 50`, 9.786 blocos de um tom, 6.598 de dois, 361.114 bits úteis e seis bits zero no fim. A previsão de 45.142 bytes (1,37762451171875 bpp) coincide com o arquivo físico. A A0 produziu 65.538 bytes. A leitura dos blocos A1, com o primeiro pixel em `t0` e o mapa de 15 bits quando os tons diferem, recompôs os mesmos 262.144 pixels da A0 e da imagem original. Ambas têm MSE zero e PSNR `inf`. A média matemática dos 39 PSNRs é +∞. A média aritmética das 38 finitas no CSV é 33,159909 dB, como indicador auxiliar. A planilha ainda requer confirmação de Daniel sobre como representar +∞.

O build padrão usou GCC 13.3.0 com `-Wall -Wextra -pedantic -std=c11` e `-Iinclude` na compilação. O avaliador foi ligado com `-lm`. A máquina pessoal tem Intel Core i5-1035G1 e Ubuntu 24.04.4 LTS. `perf_counter()` (`CLOCK_MONOTONIC`) mede tempo de parede de cada subprocesso, incluindo lançamento e espera. Os maiores tempos por imagem do encoder foram 0,091241 s em A0 e 0,114345 s em A1, ambos em `5.3.02.pgm`. As somas do encoder foram 0,8990 s e 0,9535 s, respectivamente. O limite de 60 s por imagem no computador do laboratório (§3.4, p. 5) ainda precisa ser medido. Esta rodada posiciona a A1 como referência de taxa para avaliar o corte ótimo A2. A escolha do formato de entrega e a publicação na planilha dependem da revisão da equipe.

#### Reprodução da comparação

Execute da raiz com a revisão local do script e os 39 PGMs disponibilizados pelo professor. O SHA-256 do script deve coincidir com o registrado. O comparativo usa diretórios novos e não precisa das reconstruções de rodadas anteriores.

```bash
set -euo pipefail
base=4491c21ce7431104c97bc27ab2b28a9e5d981f84
rodada=$(mktemp -d)
mkdir "$rodada/codec"
git archive "$base" | tar -x -C "$rodada/codec"
(
  cd "$rodada/codec"
  gcc --version
  uname -srmo
  make encoder decoder avaliador
  sha256sum encoder decoder avaliador
) > "$rodada/build.log" 2>&1

python3 -B tests/test_avaliar_lote.py -v
sha256sum scripts/avaliar_lote.py
comuns=(--dados dados/oficiais --esperados 39
  --manifesto experimentos/a0/entradas.sha256 --log-build "$rodada/build.log"
  --encoder "$rodada/codec/encoder" --decoder "$rodada/codec/decoder"
  --avaliador "$rodada/codec/avaliador")
LC_ALL=C python3 -B scripts/avaliar_lote.py "${comuns[@]}" --formato a0 --saida "$rodada/a0"
LC_ALL=C python3 -B scripts/avaliar_lote.py "${comuns[@]}" --formato a1 \
  --comparar-a0 "$rodada/a0" --saida "$rodada/a1"
cmp experimentos/a0/resultados.csv "$rodada/a0/resultados.csv"
cmp experimentos/a1/resultados.csv "$rodada/a1/resultados.csv"
cmp experimentos/a1/comparacao.csv "$rodada/a1/comparacao.csv"
wc -c "$rodada/a1/bitstreams/ruler.512.a1.bin"
(cd dados/oficiais && sha256sum -c ../../experimentos/a0/entradas.sha256)
```

O CSV por imagem, os tempos de cada versão, o resumo, o manifesto e os metadados ficam em [experimentos/a1/](../experimentos/a1/). Os tempos variam entre execuções. O comparativo não exige os tempos históricos para verificar os resultados. Para as demais perguntas sobre a entrega, consulte as questões para Daniel na seção 2.7.

#### Revisão independente da Fase 3.2

A revisão independente conferiu o commit `4491c21ce7431104c97bc27ab2b28a9e5d981f84` (executáveis idênticos por SHA-256 em cópia isolada, `make check` com 1.215 verificações C sem falhas também com avisos estritos e ASan/UBSan), a integridade dos 39 PGMs contra `imagens_pgm.zip`, o recálculo independente das métricas, a decodificação independente do bitstream `ruler.512.a1.bin` (`45.142` bytes, `AB 50`, `9.786` blocos de 1 tom, `6.598` de 2 tons, `361.114` bits úteis, 6 bits zero de padding, reconstrução exata) e a reprodução byte a byte de `experimentos/a0/resultados.csv`, `experimentos/a1/resultados.csv` e `experimentos/a1/comparacao.csv`.

Procedência do script de lote: a versão no commit `4491c21` (`7ff320cb...`) corresponde à Fase 2.3 (sem `--formato`/`--comparar-a0`); a rodada preservada em `experimentos/a1/` usou a revisão local `0a654d90...`; após as correções desta revisão, `scripts/avaliar_lote.py` passou ao SHA-256 `585e6f589127008c34942d0e61aa6c3a3cbfb93729eb0e075654bc691ef2aa05` (mantendo `resultados.csv` e `comparacao.csv` idênticos byte a byte aos preservados). As correções no script cobriram: leitura PGM completa (`P2` e `P5` com comentários) na comparação de rasters, inclusão da economia agregada e empates de bpp no `resumo.txt` (qualificando teto de bpp e medição local de tempo separadamente da aprovação oficial/Lab), preservação do espaço inicial em `git_status` (`--porcelain`), rejeição de `--csv`/`--tempos` ancestrais de `--saida`, publicação de `tempos.csv` com LF (`\n`) apenas no fechamento do lote e verificação de coerência `MSE × PSNR` (`tests/test_avaliar_lote.py`: 27 testes). Os artefatos preservados em `experimentos/a1/` não foram sobrescritos; registra-se apenas que seus arquivos originais da revisão `0a654d90...` contêm CRLF em `tempos.csv`/`tempos_a0.csv` e espaço inicial omitido na primeira linha de `git_status` em `metadados.json`.

### 3.5 Estratégia A2 — Corte ótimo de menor erro (Fase 4.1)

A **estratégia A2** escolhe os dois tons e o mapa de cada bloco `4×4` no encoder minimizando o `SSE` inteiro, mas grava exatamente o **mesmo formato binário A1 (versão 2)**. O cabeçalho e o payload continuam compatíveis com o decoder A1. O avaliador calcula as mesmas métricas:

- **Seleção explícita na CLI:** `./encoder entrada.pgm saida.bin --formato a1 --corte otimo` (preservando A0 como padrão, `--formato a0`, `--formato a1` e `--corte media`; `--formato a2` e `--corte otimo` sem `--formato a1` são recusados).
- **Decodificação transparente:** `./decoder saida.bin reconstruida.pgm` identifica o cabeçalho A1 (versão 2) e reconstrói tanto A1 quanto A2 sem flag externa.
- **Regras matemáticas e de desempate:** detalhadas em [`docs/ambtc.md`](ambtc.md#51-estratégia-a2--corte-ótimo-de-menor-erro-fase-41). Sob o contrato atual, blocos uniformes produzem 16 bits e blocos não uniformes produzem 31 bits canônicos em A1 e A2 (`bytes_A2 == bytes_A1` para a mesma imagem válida).
- **Validação:** vetores unitários independentes, oráculo exaustivo de otimalidade, duas imagens sintéticas `128×128` (`maxval=255` e `maxval=180`) via `make check-a2`, e comparação oficial A1 × A2 descrita na seção seguinte.

### 3.6 Comparação A1/A2 nas 39 imagens oficiais

A comparação preserva o formato e a taxa do A1 e muda apenas a regra de escolha por bloco: A1 usa a média; A2 busca o corte de menor SSE. Ambos foram codificados com os mesmos fontes C limpos do commit `09003dda2771baefd395d9c5fa3da476be2fe739`, compilados em árvore temporária com `make encoder decoder avaliador`, GCC 13.3.0 e flags `-Wall -Wextra -pedantic -std=c11 -Iinclude` (avaliador com `-lm`, sem sanitizers). A rotina `scripts/avaliar_lote.py`, SHA-256 `48b524a1eca1baf1ba45d970dc659a7821a38dabea46000d94a4feba964cf731`, e `tests/test_avaliar_lote.py` eram alterações locais não commitadas; o hash consta também nos metadados.

Os 39 originais foram conferidos por SHA-256 antes e depois. São 9.830.400 pixels e 614.400 blocos 4×4. A2 melhorou 280.913 blocos, empatou 333.487 e piorou zero. SSE agregado: 405.540.021 (A1) e 353.032.156 (A2), queda de 12,947641%. MSE ponderado pelo total de pixels: 41,253664 e 35,912288; médias aritméticas dos MSEs por imagem: 45,883546 e 39,381043. A média matemática de PSNR nas duas versões é +∞ por `ruler.512.pgm`; a média auxiliar dos 38 PSNRs finitos é 33,159909 dB (A1) e 33,810045 dB (A2), não devendo ser apresentada como média oficial das 39. O CSV conserva `inf` na linha de `ruler.512.pgm`; o método oficial para a classificação ainda depende de confirmação do professor.

Cada versão ocupou 2.327.532 bytes no total, com igualdade de bytes A1/A2 em todas as imagens; bpp máximo físico de 1,937744140625. Pelos limites inteiros por imagem, 39/39 atendem ao teto A e 0/39 ao teto B. O maior tempo local do encoder foi 0,099124 s em A1 (`7.2.01.pgm`) e 0,256484 s em A2 (`5.3.02.pgm`). Mediu-se com `perf_counter()` (`CLOCK_MONOTONIC`), incluindo lançamento e espera, em máquina local Intel Core i5-1035G1, Ubuntu 24.04.4, GCC 13.3.0. Isso não comprova o limite de 60 s no computador do laboratório.

`experimentos/a2/resultados.csv` é o resultado oficial A2 de oito colunas; `resultados-a1.csv` registra a comparação de referência; `comparacao.csv` contém SSE, contagens de blocos, bytes, bpp, categorias e PSNR por imagem. `tempos.csv` e `tempos-a1.csv` separam as medições. O manifesto, os três JSONs de metadados, `build.log`, `resumo.txt` e `higienizacao.txt` documentam procedência, resultado e normalização de caminhos. CSVs de resultados, tempos e manifesto foram preservados byte a byte. Não foram incluídos executáveis, bitstreams, imagens ou temporários.

Para reproduzir a partir da raiz do repositório, com os 39 PGMs oficiais em `dados/oficiais/` e a versão do script indicada em `metadados.json`, use caminhos de saída inéditos:

```bash
set -euo pipefail
commit=09003dda2771baefd395d9c5fa3da476be2fe739
rodada=$(mktemp -d)
mkdir "$rodada/codec"
git archive "$commit" | tar -x -C "$rodada/codec"
(
  cd "$rodada/codec"
  make encoder decoder avaliador
  sha256sum encoder decoder avaliador
) > "$rodada/build.log" 2>&1
sha256sum scripts/avaliar_lote.py
python3 -B tests/test_avaliar_lote.py -v
env LC_ALL=C python3 -B scripts/avaliar_lote.py --comparar-a1-a2 \
  --dados dados/oficiais --esperados 39 \
  --manifesto experimentos/a0/entradas.sha256 \
  --saida "$rodada/lote" --fontes-c "$rodada/codec" \
  --encoder "$rodada/codec/encoder" --decoder "$rodada/codec/decoder" \
  --avaliador "$rodada/codec/avaliador" --log-build "$rodada/build.log"
```

O teste Python da versão usada passou com 37 testes. A A2 aqui medida é apenas a busca de corte ótimo compatível com A1. Volante/modos adaptativos, categoria B, entropia e filtro aprendido são propostas distintas e não foram implementadas ou avaliadas nesta rodada. A assistência de IA nesta fase foi feita com ChatGPT Codex (versão exata não exposta): revisão da rotina e dos testes, auditoria dos artefatos e apoio à documentação; o hash e a situação não commitada do script estão registrados para revisão humana.

---

## 4. Experimento posterior: filtro aprendido

Fica registrado como **experimento posterior** (fora do escopo mínimo obrigatório da entrega base) o estudo de um **filtro aprendido de pós-processamento** aplicado às imagens reconstruídas pelo `decoder`:

- **Motivação:** a compressão por blocos AMBTC pode introduzir artefatos de blocagem (*blocking artifacts*) e degraus de quantização em regiões suaves ou bordas diagonais.
- **Abordagem prevista:** após estabilizar o pipeline determinístico `encoder → decoder → avaliador` em C e estabelecer a linha de base em `resultados.csv`, investigar um filtro leve (por exemplo, regressão linear local / kernel aprendido em conjunto de treino separado) para pós-processar a imagem reconstruída e medir o ganho de PSNR/MSE sem alterar o bitstream do AMBTC.
- **Regra de isolamento:** esse experimento não deve bloquear nem complicar o contrato binário base entre `encoder` e `decoder`.

---

## 5. Histórico do projeto anterior

O código de sensores está no commit `cdb55d4` da branch `fase-1.0-runtime-hardening`. Consulte, por exemplo, `git show cdb55d4:src/runtime/codificador/bit_writer.c`. As primitivas de bits e suas estratégias de teste foram adaptadas em `src/bitstream.c` e `tests/test_bitstream.c`.
