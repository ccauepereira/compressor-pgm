# Arquitetura do Trabalho Final — Compressor PGM com AMBTC

Este documento define a organização modular planejada para o compressor de imagens PGM baseado em **AMBTC (Absolute Moment Block Truncation Coding)** na branch `trabalho-final`.

> **Estado atual:** os módulos **bitstream** (`include/bitstream.h`, `src/bitstream.c`, `tests/test_bitstream.c`), **PGM** (`include/pgm.h`, `src/pgm.c`, `tests/test_pgm.c`), **AMBTC 4×4** (`include/ambtc.h`, `src/ambtc.c`, `tests/test_ambtc.c`), a **referência A0** (`include/formato_a0.h`, `src/formato_a0.c`, `apps/encoder.c`, `apps/decoder.c`, `tests/test_a0.c`) e o módulo de **métricas/avaliador** (`include/metricas.h`, `src/metricas.c`, `apps/avaliador.c`, `tests/test_metricas.c`) foram implementados e validados com compilação separada (`make check`). A avaliação oficial completa das 39 imagens (`resultados.csv`, Fase 2.3) e as melhorias futuras (A1, A2, volante A3, categoria B e filtro) permanecem **pendentes**. O código da fase anterior está preservado no histórico Git.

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

- **`apps/encoder.c`** *(implementado — referência A0)*: recebe `./encoder <entrada.pgm> <saida.bin>`, aceita `P2` e `P5` quadrados (`128`, `256`, `512` ou `1024`), codifica todos os blocos `4×4` via `formato_a0`/`ambtc`/`bitstream` em arquivo temporário próprio e publica em um destino novo somente após fechamento sem erro.
- **`apps/decoder.c`** *(implementado — referência A0)*: recebe `./decoder <entrada.bin> <reconstruida.pgm> [--p2|--p5]`, valida o cabeçalho e todos os blocos A0 (incluindo EOF estrito) em memória antes de abrir o destino, grava `P5` por padrão (ou `P2` com `--p2`, preservando `maxval`) em temporário próprio e publica em um destino novo.
- **`apps/avaliador.c`** *(implementado)*: recebe `./avaliador <entrada.pgm> <reconstruida.pgm> <saida.bin> [--parametros TEXTO] [--csv CAMINHO]`, lê as duas imagens via `pgm`, mede os bytes reais do binário, calcula e exibe `bytes`, `MSE`, `PSNR` (ou infinito) e `bpp`, e acrescenta uma linha ao CSV (padrão `resultados.csv`, com `--parametros nao_informado` se omitido).

### 2.6 Verificações em `tests/` *(unitários, A0 e métricas implementados)*

- `tests/test_pgm.c` (`make check-pgm`): parsing `P2`/`P5`, comentários, bytes especiais, `pgm_escrever_fluxo` e entradas malformadas.
- `tests/test_bitstream.c` (`make check-bitstream`): ida e volta de bits, padding, truncamento e erros de E/S.
- `tests/test_ambtc.c` (`make check-ambtc`): Figura 3, blocos uniformes, dois tons, arredondamento, extremos e argumentos inválidos.
- `tests/test_a0.c` (`make check-a0`): vetores de cabeçalho e Figura 3 (`C2 19 C7 11`), arquivo completo `128×128` (`4.098` B), limite `1024×1024` (`65.536` blocos / `262.146` B), ida e volta `P2`/`P5`, `maxval` customizado (`180`), regras canônicas de blocos uniformes, todos os arquivos inválidos do contrato A0 e proteção de arquivos.
- `tests/test_metricas.c` (`make check-metricas`): testes numéricos independentes (incluindo Figura 3 e `1024×1024` anti-overflow), `bpp` real e categorias inteiras, política de CSV, erros/aliases e fluxo ponta a ponta `encoder → decoder → avaliador` em diretório isolado.
- **Pendente (Fase 2.3):** execução oficial em lote das 39 imagens, medição de tempo do encoder e consolidação oficial de `resultados.csv`.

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

### 3.2 Contratos internos de API (`include/*.h`)

- **`pgm.h`:** struct `ImagemPGM`, enum `ErroPGM`, constantes `PGM_FORMATO_P2`/`PGM_FORMATO_P5` e funções `pgm_ler`, `pgm_escrever`, `pgm_escrever_fluxo`, `pgm_liberar`, `pgm_dimensoes_trabalho` e `pgm_mensagem`. Ver [`docs/pgm.md`](pgm.md).
- **`bitstream.h`:** contextos `EscritorBits` e `LeitorBits`, enum `BitstreamErro`, funções `iniciar_escritor`/`escrever_bits`/`escrever_byte`/`alinhar_escritor_byte`/`finalizar_escritor` e `iniciar_leitor`/`ler_bits`/`ler_byte`/`alinhar_leitor_byte`/`finalizar_leitor` (até 32 bits por chamada, MSB-first, padding em zero). Ver [`docs/bitstream.md`](bitstream.md).
- **`ambtc.h`:** struct `BlocoAMBTC4x4` (`tom_alto`, `tom_baixo`, `mapa`), enum `AmbtcErro` e funções `ambtc_codificar_bloco_4x4`, `ambtc_decodificar_bloco_4x4`, `ambtc_obter_bit_mapa_4x4` e `ambtc_mensagem_erro`, sem dependência de `FILE *`. Ver [`docs/ambtc.md`](ambtc.md).
- **`formato_a0.h`:** camada de arquivo da referência A0 (`CabecalhoA0`, `A0Erro`, `a0_quantidade_blocos`, `a0_escrever_cabecalho`/`a0_ler_cabecalho`, `a0_validar_bloco`/`a0_escrever_bloco`/`a0_ler_bloco`, `a0_codificar_imagem`/`a0_decodificar_imagem` e utilitários `a0_abrir_temporario` com abertura exclusiva `wbx` e `a0_publicar_temporario` exigindo caminho de destino novo).
- **`metricas.h`:** struct `ResultadoMetricas`, enum `MetricasErro` e funções `metricas_calcular`, `metricas_medir_tamanho_arquivo`, `metricas_respeita_categoria_a`/`b`, `metricas_nome_arquivo`, `metricas_campo_csv_valido`, `metricas_formatar_linha_csv`, `metricas_anexar_csv` e `metricas_mensagem_erro`.

---

## 4. Experimento posterior: filtro aprendido

Fica registrado como **experimento posterior** (fora do escopo mínimo obrigatório da entrega base) o estudo de um **filtro aprendido de pós-processamento** aplicado às imagens reconstruídas pelo `decoder`:

- **Motivação:** a compressão por blocos AMBTC pode introduzir artefatos de blocagem (*blocking artifacts*) e degraus de quantização em regiões suaves ou bordas diagonais.
- **Abordagem prevista:** após estabilizar o pipeline determinístico `encoder → decoder → avaliador` em C e estabelecer a linha de base em `resultados.csv`, investigar um filtro leve (por exemplo, regressão linear local / kernel aprendido em conjunto de treino separado) para pós-processar a imagem reconstruída e medir o ganho de PSNR/MSE sem alterar o bitstream do AMBTC.
- **Regra de isolamento:** esse experimento não deve bloquear nem complicar o contrato binário base entre `encoder` e `decoder`.

---

## 5. Histórico do projeto anterior

O código de sensores está no commit `cdb55d4` da branch `fase-1.0-runtime-hardening`. Consulte, por exemplo, `git show cdb55d4:src/runtime/codificador/bit_writer.c`. As primitivas de bits e suas estratégias de teste foram adaptadas em `src/bitstream.c` e `tests/test_bitstream.c`.
