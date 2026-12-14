# Compressor PGM com AMBTC e VOLANTE

Trabalho final de **Laboratório de Programação** (`04.505.23`, 2026.2, IFCE Maracanaú, Prof. Daniel Ferreira).
Categoria **B (alta compressão)**: **37/37 imagens em até 1 bpp, PSNR médio de 36,65 dB.**

[CSV oficial](resultados/categoria_b/resultados.csv) · [Notebook de estudo](docs/estudo/notebook_estudos.ipynb) · [Como rodar](#4-como-compilar-e-rodar)

## 1. Equipe

| Integrante | Matrícula | Guia individual (no GitHub) |
| --- | --- | --- |
| Ana Marcela Lucena Pontes | 20261045050426 | [marcela.md](https://github.com/ccauepereira/compressor-pgm/blob/main/docs/equipe/marcela.md) |
| Bruno Vinicius Peregrino Bomfim | 20261045050043 | [bruno.md](https://github.com/ccauepereira/compressor-pgm/blob/main/docs/equipe/bruno.md) |
| Cauê Cavalcante Pereira | 20261045050612 | [caue.md](https://github.com/ccauepereira/compressor-pgm/blob/main/docs/equipe/caue.md) |
| Ruan Fernandes Azevedo | 20261045050353 | [fernandes.md](https://github.com/ccauepereira/compressor-pgm/blob/main/docs/equipe/fernandes.md) |

Os guias da equipe ([SKILL.md](https://github.com/ccauepereira/compressor-pgm/blob/main/docs/equipe/SKILL.md), [roteiro](https://github.com/ccauepereira/compressor-pgm/blob/main/docs/equipe/roteiro_trabalho_final.pdf)) e os relatórios internos de validação ([docs/entrega](https://github.com/ccauepereira/compressor-pgm/blob/main/docs/entrega/)) ficam no GitHub. Os experimentos estão na branch [`trabalho-final`](https://github.com/ccauepereira/compressor-pgm/tree/trabalho-final).

## 2. O que o projeto faz

- Imagens em tons de cinza no formato **PGM** (`P2` e `P5`).
- Três programas em C11 separados: `encoder` (PGM → bitstream), `decoder` (bitstream → PGM, sem acesso à imagem original) e `avaliador` (MSE, PSNR e bpp, com uma linha no CSV).
- O ponto de partida é o **AMBTC básico**: blocos 4×4, média, mapa de bits e tons `a` e `b`.
- A melhoria é o **VOLANTE**. Para cada macrobloco 8×8, ele escolhe a representação de menor erro (SSE) entre várias candidatas, de modo que o arquivo inteiro caiba em **1 bit por pixel**, contando cabeçalho, sinalização, dados e preenchimento final (`8 × bytes_físicos <= largura × altura`).

```mermaid
flowchart LR
    P["Imagem PGM"] --> E["Encoder<br/>(candidatos 8x8 e 4x4)"]
    E --> V["VOLANTE<br/>(escolha por lambda<br/>até 1 bpp)"]
    V --> B["Bitstream .bin"]
    B --> D["Decoder<br/>(só o .bin)"]
    D --> R["PGM reconstruído"]
    P --> A["Avaliador<br/>(MSE, PSNR, bpp)"]
    R --> A
    B --> A
```

## 3. Resultado final

| Medida | Valor |
| --- | --- |
| Imagens oficiais | 37 (sem `ruler.512` e `gray21.512`, seção 9) |
| Imagens dentro de 1 bpp | 37/37 |
| bpp máximo | 1,000000 |
| Bytes totais dos 37 bitstreams | 1.163.264 |
| **PSNR médio** | **36,647659 dB** (36,65 dB) |
| Parâmetros | `preditivo=95;residuo-ajustado=1;omitir-flag-final=1;mapa-ambtc=ambos` |

Os arquivos de resultado são estes:
- [resultados.csv](resultados/categoria_b/resultados.csv);
- os 37 bitstreams em [saidas/bitstreams/](saidas/bitstreams/);
- as 37 imagens reconstruídas em [saidas/reconstruidas/](saidas/reconstruidas/);
- o manifesto SHA-256 dos 74 arquivos em [artefatos.sha256](resultados/categoria_b/artefatos.sha256).

## 4. Como compilar e rodar

**Requisitos:** GCC (C11), GNU Make e Python 3. O `avaliador` usa `libm` por causa do `log10`. Python só é usado pelos testes e scripts de lote; os três programas são C puro, só com a biblioteca padrão.

```sh
make clean        # apaga executáveis e saídas do build
make              # compila encoder, decoder e avaliador
make run          # comprime, descomprime e avalia house.pgm
make test         # 8 suítes C (53.310 verificações) e 24 testes Python
make benchmark    # roda as 37 imagens e gera build/benchmark/resultados.csv
make verificar    # testes + benchmark + CSV idêntico + 74 hashes SHA-256
make apresentacao # cópia dos fontes sem comentários em build/apresentacao/
```

Também existem nomes em português (`compilar`, `executar`, `testar`, `avaliar`, `limpar`, `ajuda`) e os nomes `help`, `verify` e `check` (só as suítes C). O `make run` trabalha num diretório novo `build/execucao.XXXXXX`, e o `make clean` apaga só executáveis e saídas do build, preservando `dados/`, `resultados/`, `saidas/` e a documentação. Compilação estrita usada na entrega: `make CFLAGS='-Wall -Wextra -Werror -pedantic -O2 -std=c11'`. Para outra imagem, use `make run IMAGEM=dados/oficiais/boat.512.pgm`. O `make verificar` termina com erro se alguma imagem passar de 1 bpp, se o CSV mudar ou se algum hash não bater.

Outros alvos:

| Alvo | O que faz |
| --- | --- |
| `make demo` | Demonstração com saída em `build/demo/` |
| `make benchmark-v4`, `make demo-v4` | Referência histórica, sem flags |
| `make validar-imagens` | Leitura do PGM e do `maxval` das imagens em `dados/` |
| `make check-<suíte>` | Roda uma suíte C (`bitstream`, `pgm`, `ambtc`, `volante`, `volante-lambda`, `metricas`, `maxval`, `passarinho`) |

Variáveis aceitas: `V=1` (mostra os comandos), `CFLAGS`, `LDFLAGS`, `LDLIBS`, `BUILD_DIR`, `ENCODER_FLAGS`, `BENCH_PARAM`, `BENCH_DIR` e `IMAGEM` (ou `DEMO_IMG`). As dependências de cabeçalhos são geradas com `-MMD -MP`.

### Execução manual

Os programas nunca sobrescrevem arquivos, então use nomes de saída novos.

```sh
./encoder dados/oficiais/house.pgm house.bin \
  --preditivo=95 --residuo-ajustado --omitir-flag-final --mapa-ambtc=ambos
./decoder house.bin house-reconstruida.pgm
./avaliador dados/oficiais/house.pgm house-reconstruida.pgm house.bin \
  --parametros 'preditivo=95;residuo-ajustado=1;omitir-flag-final=1;mapa-ambtc=ambos' --csv resultados-demo.csv
```

Opções do `encoder` usadas na entrega:

| Opção | O que faz |
| --- | --- |
| `--preditivo=95` | Âncoras `32×32` para prever tons, bordas direcionais, mapas compactados, resíduo cosseno `8×8`, coeficientes esparsos e passos intermediários de quantização (máscara `1+2+4+8+16+64`) |
| `--residuo-ajustado` | Quantiza o resíduo pelo critério custo/distorção |
| `--omitir-flag-final` | Omite o bit redundante do último coeficiente não nulo |
| `--mapa-ambtc=ambos` | Usa o mapa compacto de dois tons, puro e como base do resíduo |
| `--estatisticas` (opcional) | Mostra `sse_depois`, `bits_depois` e `limite_inferior_sse` |

Sem opções, `./encoder entrada.pgm saida.bin` roda a referência histórica: quatro modos `8×8`, sem predição nem resíduo.

## 5. Como o compressor funciona

### AMBTC básico

Fica em [src/ambtc/ambtc.c](src/ambtc/ambtc.c). Cada pixel do bloco 4×4 é comparado com a média usando só inteiros (`16 × pixel >= soma`). Quem fica acima recebe bit `1` e o tom alto `a`; quem fica abaixo recebe bit `0` e o tom baixo `b`. Os tons são as médias arredondadas de cada grupo. Em bloco uniforme, `a = b = pixel`, o que evita divisão por zero. O exemplo da Figura 3 do enunciado está nos testes. O módulo também tem uma busca de corte, que fica com a separação de menor SSE.

### Candidatos de cada macrobloco 8×8

- um tom uniforme;
- dois tons com mapa reduzido interpolado (`4×4` → `8×8`) ou mapa completo de 64 bits;
- plano (tom central com inclinações horizontal e vertical);
- paleta de 4 tons com mapa reduzido ou completo;
- borda direcional (dois tons separados por uma reta);
- quatro quadrantes `4×4`, cada um uniforme, AMBTC, mapa híbrido, plano, três ou quatro tons;
- **mapa compacto de dois tons** ([src/volante/predicao.c](src/volante/predicao.c)): o mapa binário é trocado pelo corte reto mais próximo (4 orientações × 2 polaridades). Em vez de 64 bits, grava direção (3 bits), escape (3 bits), posição do corte (3 ou 4 bits), presença de resíduo (1 bit) e os dois tons preditos;
- **resíduo cosseno 8×8** ([src/volante/residual.c](src/volante/residual.c)): a diferença `original − previsão` passa por uma base cosseno inteira `8×8`. A previsão é de um tom (a maioria dos blocos com resíduo) ou de dois tons, do mapa compacto, quando o ganho de SSE compensa os bits extras. Os coeficientes são quantizados em zigue-zague e gravados com comprimento variável. O formato também aceita resíduo sobre mapa interpolado quando a flag correspondente está ativa.

Para cada candidato, o encoder mede o custo real em bits, exatamente como será gravado, e o SSE da mesma reconstrução que o decoder fará. Os candidatos que custam mais sem errar menos são descartados.

### Seleção pelo VOLANTE

Fica em [src/volante/misto.c](src/volante/misto.c) e funciona em duas etapas:
1. **Seleção por λ:** uma busca binária em λ minimiza `SSE + λ × bits` em cada bloco até o total caber no orçamento.
2. **Preenchimento da folga:** uma fila de prioridades dá os bits que sobram aos blocos que mais reduzem o SSE por bit extra (comparação cruzada em inteiros).

A busca local por trocas PASSARINHO ([src/volante/passarinho.c](src/volante/passarinho.c)) existe só como opção `--passarinho` da configuração histórica e **não** faz parte da entrega.

**Exemplo:** este é um macrobloco do teste `test_base_e_residuo_da_borda` ([tests/test_mapa_ambtc.py](tests/test_mapa_ambtc.py)). A âncora é `40`, a metade esquerda fica centrada em `40` e a direita em `120`, com ondulação vertical `[+11, +9, +6, +2, −2, −6, −9, −11]`.

| Candidato | Representação | Custo | SSE | Redução de SSE por bit extra |
| --- | --- | ---: | ---: | ---: |
| Um tom uniforme (`80`) | 3 bits de modo + 10 bits do tom | 13 bits | 106.272 | referência |
| Mapa compacto sem resíduo | corte vertical em `x = 4`, tons `40` e `120` | 27 bits | 3.872 | 7.314,3 (+14 bits) |
| Mapa compacto com resíduo | mesma base + 1 coeficiente vertical (`+64`) | 51 bits | 0 | 161,3 (+24 bits) |

O VOLANTE compara esse ganho por bit com o dos outros blocos da imagem para decidir até onde vale gastar bits neste.

### Bitstream, decoder e avaliador

- **Bitstream** ([src/formato/bitstream.c](src/formato/bitstream.c), [src/volante/formato_volante.c](src/volante/formato_volante.c)): os bits são gravados de verdade, MSB primeiro, sem variáveis globais, e o último byte é completado com zeros. O cabeçalho tem:
  - assinatura `0xAC` e subversão `0` (3 bits);
  - código do lado (2 bits) e bloco `8×8` (2 bits);
  - flag de `maxval` (1 bit, com um byte extra se `maxval` for diferente de 255);
  - byte de flags (`95`) e a grade de âncoras `32×32`.
- **`encoder`** ([apps/encoder.c](apps/encoder.c)): aceita só imagens quadradas de 128, 256, 512 ou 1024 e recusa as outras com mensagem de erro. Grava num arquivo temporário exclusivo (`"wbx"`) e só publica o resultado se o destino não existir.
- **`decoder`** ([apps/decoder.c](apps/decoder.c)): recebe **apenas** o `.bin`. Valida a assinatura, os limites, os tons, o padding e a ausência de bytes extras. Também lê os formatos antigos `0xAB` (versões 4 a 7).
- **`avaliador`** ([apps/avaliador.c](apps/avaliador.c), [src/avaliacao/metricas.c](src/avaliacao/metricas.c)): lê a original, a reconstrução e o `.bin`; calcula `SSE` em `uint64_t`, `MSE = SSE / (W × H)`, `PSNR = 10 × log10(255² / MSE)` e `bpp = 8 × bytes / (W × H)`. Com `SSE = 0`, mostra `inf`. Acrescenta uma linha no CSV.

**Como o limite de 1 bpp é garantido:**
1. O orçamento é calculado antes: para `L × L`, o limite é `L²` bits (`L²/8` bytes), e os bits fixos (cabeçalho, flags, âncoras) são descontados.
2. O VOLANTE só aceita `bits_blocos <= L² − bits_fixos`.
3. Na escrita, o encoder confere `bits_escritos` contra o previsto, `bytes_escritos == ceil(bits_escritos / 8)` e `bytes_escritos <= L²/8`, e cancela o arquivo se houver qualquer diferença.
4. O decoder recusa arquivos acima de `L²` bits, e o avaliador e o benchmark medem o tamanho real em disco.

### Onde está cada parte (para a defesa)

| Pergunta | Resposta |
| --- | --- |
| Onde está o AMBTC básico? | `ambtc_codificar_bloco_4x4`, `ambtc_codificar_bloco_4x4_otimo` e `ambtc_decodificar_bloco_4x4` ([include/ambtc/ambtc.h](include/ambtc/ambtc.h), [src/ambtc/ambtc.c](src/ambtc/ambtc.c)) |
| Onde o VOLANTE decide? | `gerar_bloco` monta os candidatos com custo e SSE; `selecionar` escolhe um por bloco com `escolher_lambda` e `preencher` ([src/volante/misto.c](src/volante/misto.c)) |
| Onde está o mapa compacto? | `predicao_analisar_mapa_ambtc` e `predicao_reconstruir_mapa_ambtc` ([src/volante/predicao.c](src/volante/predicao.c)) |
| Quando o resíduo usa base de dois tons? | Quando o candidato de `gerar_mapa_ambtc` (mapa compacto + `gerar_residuo_base`) é o escolhido; nos outros blocos com resíduo a base é um tom |
| Como o decoder sabe o modo de cada bloco? | `volante_ler_cabecalho` ([src/volante/formato_volante.c](src/volante/formato_volante.c)) lê assinatura e versão. Depois, `volante_ler_preditivo_versao` ([src/volante/misto.c](src/volante/misto.c)) lê 3 bits de modo por bloco: no código `111`, 1 bit separa resíduo sobre um tom de borda/mapa compacto, e o escape `111` no início da borda indica o mapa compacto |
| Onde o teto de 1 bpp é conferido? | Em `codificar` ([src/volante/misto.c](src/volante/misto.c)), em `volante_decodificar_payload` ([src/volante/formato_volante.c](src/volante/formato_volante.c)) e no avaliador/benchmark |

## 6. Estrutura de pastas

```text
apps/          encoder.c, decoder.c e avaliador.c (só a linha de comando)
include/ src/  módulos .h/.c por assunto: imagem (PGM), formato (bits), ambtc, avaliacao, volante
tests/         8 suítes em C e 5 módulos de teste em Python
scripts/       benchmark, demonstração e verificação (usados pelo Makefile)
ferramentas/   programa C que remove comentários para a apresentação
dados/         as 37 imagens oficiais em dados/oficiais/
resultados/    CSV oficial, manifesto SHA-256, metadados e histórico
saidas/        37 bitstreams (.bin) e 37 reconstruções (.pgm) da entrega
docs/estudo/   notebook de estudo do algoritmo
```

Cada módulo tem interface em `include/` e implementação em `src/`, compilados separadamente e ligados pelo Makefile. Não há variáveis globais: `EscritorBits`, `LeitorBits`, `struct pgm`, `BlocoAMBTC4x4` e `ResultadoMetricas` passam por parâmetro. Os erros são tratados por `enum` (`ErroPGM`, `BitstreamErro`, `AmbtcErro`, `VolanteErro`, `MetricasErro`), com validação antes de abrir arquivos e gravação via arquivo temporário. As CLIs em `apps/` não têm lógica de compressão.

## 7. Arquivo resultados.csv

O CSV segue a seção 3.3 do enunciado. Ele é gerado pelo `avaliador`, tem uma linha por imagem, usa vírgula entre os 8 campos e ponto como separador decimal. Em `parametros`, `;` separa as opções.

```csv
imagem,largura,altura,bytes,bpp,mse,psnr,parametros
4.1.01.pgm,256,256,8192,1.000000,8.0538,39.070794,preditivo=95;residuo-ajustado=1;omitir-flag-final=1;mapa-ambtc=ambos
```

O `make verificar` compara o CSV gerado, byte a byte, com o [CSV oficial](resultados/categoria_b/resultados.csv). O PSNR médio é a média simples dos 37 valores, arredondada só no final (duas casas na planilha). Para conferir os arquivos de `saidas/` sem recomprimir:

```sh
python3 scripts/verificar_benchmark.py --csv-gerado resultados/categoria_b/resultados.csv \
  --csv-referencia resultados/categoria_b/resultados.csv --artefatos saidas \
  --manifesto resultados/categoria_b/artefatos.sha256
```

## 8. Tabela de evolução

Todas as linhas usam as 37 imagens oficiais e o teto de 1 bpp.

| Versão | Flags do encoder | bpp máximo | Bytes totais | PSNR médio | Onde está |
| --- | --- | ---: | ---: | ---: | --- |
| Referência histórica (4 modos `8×8`) | *(sem flags)* | ≤ 1,0 | 1.161.701 | 31,123974 dB | [resultados_v4_historico.csv](resultados/categoria_b/resultados_v4_historico.csv) |
| Preditivo com resíduo ajustado | `--preditivo=95 --residuo-ajustado` | ≤ 1,0 | não registrado | 36,566664 dB | commit `64490d0`, branch `trabalho-final` |
| Resíduo com flag final implícita | `+ --omitir-flag-final` | ≤ 1,0 | não registrado | 36,621602 dB | commit `26ce1fb`, branch `trabalho-final` |
| **Mapa compacto com resíduo (entrega)** | `+ --mapa-ambtc=ambos` | **1,000000** | **1.163.264** | **36,647659 dB** | [resultados.csv](resultados/categoria_b/resultados.csv) |

**Nota sobre a referência histórica:**
- Hoje, `make benchmark-v4` dá 31,124067 dB, 1.161.699 bytes e máximo de 0,999985 bpp, e 18 dos 74 hashes históricos não conferem.
- O Makefile anterior (`f30936a`) dá o mesmo resultado, e a causa não foi investigada. Os arquivos históricos foram preservados.
- Isso não afeta a versão entregue.

## 9. Decisões do professor

Comunicado de 14/12/2026:
- `ruler.512.pgm` e `gray21.512.pgm` foram **excluídas** do trabalho e da competição. Por isso a pasta `dados/oficiais/` tem 37 imagens. O benchmark ignora as duas, e o teste `test_resultados.py` confere que elas não estão no CSV.
- É **proibido converter PSNR infinito** em número (por exemplo, 99 dB). O avaliador mostra `inf` quando `SSE = 0`, e o benchmark nunca troca esse valor. Nenhuma das 37 imagens deu PSNR infinito.

## 10. Ambiente, compilador e testes

- **Resultado oficial:** gerado com `gcc (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0`, flags `-Wall -Wextra -Werror -pedantic -O2 -std=c11`, sem avisos ([metadados.txt](resultados/metadados.txt)). Por isso os cabeçalhos dos fontes dizem `gcc versao 13.3.0`.
- **Conferência de 14/12/2026:** `make clean`, `make`, `make run`, `make test`, `make benchmark` e `make verificar` deram os mesmos números com GCC 15.2.0 (Ubuntu no WSL2), com CSV idêntico e 74/74 hashes.
- **Testes:** as suítes C somam 53.310 verificações:

  | Suíte | Verificações |
  | --- | ---: |
  | bitstream | 202 |
  | PGM P2/P5 | 109 |
  | AMBTC 4×4 e Figura 3 | 119 |
  | formato VOLANTE | 193 |
  | regressão lambda | 1.369 |
  | métricas/CSV | 135 |
  | `maxval < 255` | 434 |
  | busca por trocas | 50.749 |

  Os 24 testes Python cobrem vetores binários feitos à mão, o teto exato de 1 bpp e 1 bit acima, padding e truncamento, determinismo, a ferramenta de comentários e o formato do CSV. Também passaram sanitizadores (ASan/UBSan) e um teste com 17 imagens sintéticas e 8 PGMs inválidos.
- **Código sem comentários:** os fontes não têm comentários no corpo, só o cabeçalho de identificação. A ferramenta [ferramentas/remover_comentarios.c](ferramentas/remover_comentarios.c) trata comentários de linha e de bloco, literais de texto e caractere, macros e continuações com `\`. Para gerar e testar a cópia limpa:

  ```sh
  make apresentacao
  make -C build/apresentacao CFLAGS='-Wall -Wextra -Werror -pedantic -O2 -std=c11' test
  ```

- **Estudo:** o [notebook](docs/estudo/notebook_estudos.ipynb) explica a matemática e o código passo a passo.

## 11. Declaração de uso de IA

Esta seção segue os itens pedidos no enunciado (§5): ferramentas e versões, propósito, arquivos e funções, como a equipe verificou e adaptou, e exemplos de prompts. Os itens marcados com **[A EQUIPE PRECISA INFORMAR]** ou **[CONFIRMAR COM ...]** ainda não têm registro confiável e não foram inventados.

### 11.1 Ferramentas e versões por integrante

| Integrante | Ferramentas | Modelo/versão |
| --- | --- | --- |
| Ana Marcela Lucena Pontes | ChatGPT e Codex | Não registrados nas sessões; nenhuma versão é presumida |
| Bruno Vinicius Peregrino Bomfim | Claude (Anthropic) | Não registrados nas sessões; nenhuma versão é presumida |
| Cauê Cavalcante Pereira | Informado em conjunto com Ruan: "agy", Claude e Codex. Quais dessas Cauê usou: **[CONFIRMAR COM CAUÊ]** | Não informadas |
| Ruan Fernandes Azevedo | Codex (informado por Ruan em 14/12/2026). Se também usou "agy" ou Claude, citados no informe conjunto: **[CONFIRMAR COM RUAN]** | Não informada; nenhuma versão é presumida |

A declaração geral do projeto também cita **Antigravity (Gemini)**, sem atribuição individual confirmada. Bruno não usou essa ferramenta. Cauê e Ruan informaram o uso de "agy"; se "agy" for o Antigravity, isso responde em parte a essa pergunta. **[CONFIRMAR COM CAUÊ E RUAN]**: o nome exato da ferramenta "agy", quem a usou e em quais arquivos.

### 11.2 Propósito do uso

Apoio para pensar nos algoritmos (informado por Cauê e Ruan), revisão crítica de hipóteses de taxa-distorção, escrita e refatoração modular de código C11, criação de vetores de teste manuais e negativos, diagnóstico de casos-limite na ferramenta de remoção de comentários, revisão de documentação técnica e conferência final da entrega (reprodução do benchmark, medição de tempo e revisão do README e do notebook).

### 11.3 Arquivos e funções com contribuição assistida

- **Código e testes:** predição, resíduo e seleção em [src/volante/misto.c](src/volante/misto.c), [src/volante/predicao.c](src/volante/predicao.c) e [src/volante/residual.c](src/volante/residual.c); despacho de cabeçalho em [src/volante/formato_volante.c](src/volante/formato_volante.c); CLI em [apps/encoder.c](apps/encoder.c); [ferramentas/remover_comentarios.c](ferramentas/remover_comentarios.c); testes [tests/test_misto.py](tests/test_misto.py), [tests/test_predicao.py](tests/test_predicao.py), [tests/test_mapa_ambtc.py](tests/test_mapa_ambtc.py) e [tests/test_remover_comentarios.py](tests/test_remover_comentarios.py).
- **Refatoração de nomes no fechamento** (sessões de Marcela com Codex): `ambtc.c`, `interpolacao_mapa.c`, `metricas.c`, `pgm.c`, `bitstream.c`, `predicao.c`, `residual.c` e `misto.c` (ver [docs/entrega/CONTINUIDADE.md](https://github.com/ccauepereira/compressor-pgm/blob/main/docs/entrega/CONTINUIDADE.md)).
- **Documentação e infraestrutura:** `Makefile`, `README.md` e o [notebook de estudos](docs/estudo/notebook_estudos.ipynb). Com Claude, Bruno revisou este README e corrigiu as células 2, 8, 10, 28, 29 e 30 do notebook (detalhes na seção 11.6).
- Contribuições de IA de Cauê: segundo o informe conjunto, IA para pensar nos algoritmos; arquivos e funções com apoio de IA: **[CONFIRMAR COM CAUÊ]**.
- Contribuições de IA de Ruan: com o Codex, execução do V1 nas imagens e no avaliador, análise da branch experimental e testes e comparações experimentais, sempre em cópias temporárias fora das fontes oficiais (detalhes na seção 11.6). Se o commit do V1 (`4ffb009`) teve apoio de IA: **[CONFIRMAR COM RUAN]**.

### 11.4 Como a equipe verificou e adaptou

Compilação com `-Wall -Wextra -Werror -pedantic -std=c11`, sanitizadores (`-fsanitize=address,undefined`), decodificação independente sem acesso ao PGM original, conferência de SSE/PSNR e do tamanho físico nas 37 imagens oficiais e determinismo por SHA-256. Na conferência final de 14/12/2026, `make verificar` foi repetido e o CSV e os 74 hashes conferiram (seção 11.6).

### 11.5 Exemplos de prompts

- Regras de trabalho registradas em [docs/equipe/SKILL.md](https://github.com/ccauepereira/compressor-pgm/blob/main/docs/equipe/SKILL.md), resumidas: *"Leia o enunciado e o código antes de editar; confira o contrato binário entre encoder e decoder e faça uma mudança pequena de cada vez."*
- *"Confira cada mudança com um exemplo pequeno calculável à mão em C, com vetores de bytes esperados e testes de truncamento, padding e estouro de orçamento."*
- *"Verifique casos-limite de continuação de linha com barra invertida na ferramenta de remoção de comentários e crie testes de regressão."*
- Bruno (Claude, 14/12/2026): *"Faça o seguinte, faça essas tarefas para mim, e salve tudo numa pasta chamada entrega, essa pasta vai ficar dentro de task_14_12"*. As tarefas eram: limpar o README, revisar o notebook, conferir a declaração de IA, medir o tempo por imagem, rodar `make verificar` e escrever um relatório final.
- **[A EQUIPE PRECISA INFORMAR]**: confirmar que o segundo e o terceiro prompt foram de fato usados (não há registro literal deles no repositório) e incluir exemplos de Cauê e Ruan (**[CONFIRMAR COM CAUÊ E RUAN]**; nenhum dos dois enviou prompts). Os guias [caue.md](https://github.com/ccauepereira/compressor-pgm/blob/main/docs/equipe/caue.md) e [fernandes.md](https://github.com/ccauepereira/compressor-pgm/blob/main/docs/equipe/fernandes.md) já têm prompts reais que podem ser citados.

### 11.6 Registros individuais

#### Marcela

Nos registros das sessões, Marcela usou o **ChatGPT** como tutor técnico, para formular hipóteses, pedir revisão crítica e elaborar prompts de investigação, e o **Codex** para implementação experimental, experimentos, testes, auditoria e refatoração. Os registros não identificam modelo ou versão; nenhuma versão é presumida. Na Sessão 15, simplificou o Makefile (regra genérica com dependências automáticas, aliases em português, modo verboso opcional, benchmark/verificação compartilhados e limpeza restrita), validado com build incremental, testes C/Python, sanitizadores, benchmark, CSV e hashes.

Contribuições de pesquisa registradas: M01 (viabilidade da seleção por lambda e regressões da heurística); M2 (bancada e oráculo exato, auditoria adversarial da dominância de Pareto e campanha determinística); S1 (simplificação experimental do seletor); sessões AMBTC, bases residuais, tons/mapas/limiares, inconsistência metodológica S10/S11 e hipóteses para 40 dB. Os arquivos estão na branch experimental [`trabalho-final`](https://github.com/ccauepereira/compressor-pgm/tree/trabalho-final): [M01/M2/S1](https://github.com/ccauepereira/compressor-pgm/tree/trabalho-final/experimentos/marcela_volante_b), [relatório cumulativo AMBTC](https://github.com/ccauepereira/compressor-pgm/blob/trabalho-final/experimentos/ambtc_continuidade.md), [S09–S12 AMBTC](https://github.com/ccauepereira/compressor-pgm/tree/trabalho-final/experimentos/ambtc_s09) e [Operação 40 dB](https://github.com/ccauepereira/compressor-pgm/blob/trabalho-final/experimentos/ambtc_s12_operacao_40db/RELATORIO_OPERACAO_40DB.md).

**Resultados negativos e limites:** a integração direta de Pareto foi rejeitada após regressões; a auditoria S11 encontrou limitação na cobertura da DP experimental, então não justifica rejeitar H1/H1T em geral e não avaliou H2/H2T; H3 ainda carecia de validação pelo decoder; H4B aumentou custos nas variantes examinadas; a simulação a 2 bpp não é elegível para a Categoria B; o piloto H4A reportou ganho médio de 0,0151 dB, com risco computacional. São resultados experimentais, não métricas da versão final. Os patches M01/Pareto/H1/H2 e as variantes AMBTC não fazem parte do código entregue.

#### Bruno

Nos registros das sessões, Bruno usou apenas o Claude (Anthropic), como apoio para validação, testes independentes, auditoria e documentação na frente de PGM e imagens. Os registros não identificam modelo ou versão; nenhuma versão é presumida. Na conferência final de 14/12, organizou o README, revisou o notebook e rodou make verificar (53.310 verificações em C, 24 testes Python, 37/37 imagens dentro de 1 bpp, 36,647659 dB, CSV idêntico e 74/74 hashes), com tempo máximo de 10,8 s por imagem, medido em seu notebook pessoal.

Contribuições de pesquisa registradas: guia PGM (formato, maxval, LF final do P5); test_reconstrucao_v0.c (decoder de referência, 0 pixels diferentes em 101 imagens sintéticas e nas 39 oficiais da época); test_maxval.c (434 verificações) e o ponto do PSNR com pico 255 levado ao professor; validação do VOLANTE na Categoria B (rodar_validacao_v0.sh e paineis.py, 7/7 imagens sintéticas sem divergência); histogramas e painel comparativo; auditoria da main com checklist do PDF, seis patches de refatoração e pacote entrega_bruno. Os arquivos estão na branch experimental trabalho-final e no pacote entrega_bruno.

Resultados negativos e limites: o MinGW do computador falhou, então tudo rodou no WSL. A tabela de imagens oficiais da validação B ficou a preencher. As sugestões dos histogramas não foram implementadas nem medidas. Os resultados de 13/12 são de versões antigas e não são métricas da versão final. Os patches 0001 a 0006 não foram aplicados como propostos. Fazem parte do código entregue apenas test_maxval.c e a ferramenta remover_comentarios.c (ampliada depois); o restante não faz parte da entrega. O Claude não alterou o algoritmo, o formato binário nem o decoder entregues.

#### Cauê

Segundo informação repassada em conjunto por Cauê e Ruan em 14/12/2026, os dois usaram IA como apoio para pensar nos algoritmos, com "agy", Claude e Codex. A mensagem não separa o que cada um usou, não informa modelos nem versões e não traz prompts; nenhuma versão é presumida. Depois, Ruan detalhou o próprio uso do Codex (registro dele, abaixo); o que vale para Cauê ainda precisa ser confirmado: **[CONFIRMAR COM CAUÊ]**. O repositório tem ainda 3 commits com autor "Codex" (`11eb24d`, `9aed5bc` e `12f6bae`, de 14/12) que não indicam qual integrante os conduziu. Cauê é o autor da ideia e do nome do VOLANTE (notebook de estudos, células 0 e 23) e quem mais fez commits no repositório: 69 commits a partir de 04/12/2026, nas contas `vvankxs7`, `Cauê Pereira` e `ccauepereira`.

Contribuições registradas no histórico do Git:
- **Base do compressor (05 a 07/12):** adaptação do módulo de bits e do PGM (incluindo a interface do professor); núcleo AMBTC 4×4; formatos A0 e A1; avaliador de métricas; corte ótimo A2; formato V0, Base B e seletor VOLENTE BTV guloso; maratona de testes B2 (`experimentos/b2_maratona/`).
- **Guias:** guia de estudo e notebook (10 e 11/12). [docs/equipe/caue.md](https://github.com/ccauepereira/compressor-pgm/blob/main/docs/equipe/caue.md) traz a auditoria da `trabalho-final`, exemplos do bitstream e da Figura 3, a proposta do volante de taxa-distorção com referências (Lema e Mitchell, Delp e Mitchell, Yang et al.) e prompts pessoais.
- **Experimentos de 13/12:** release 1.0 integrando o VOLANTE V1 com a correção M01 (`bc5fce0`), busca local PASSARINHO, VOLANTE misto (V5), predição de tons e bordas, resíduo cosseno e o preparo da versão com mapa compacto (`147c0c7`).
- **Organização da entrega (14/12):** organização da `main`, do README e do Makefile e correção da ferramenta de remoção de comentários (`24e6a5b`).

**Resultados negativos e limites:**
- O filtro de restauração das emendas, proposto em `caue.md`, não tem commit de implementação nem medição.
- As variantes V5 misto (34,123737 dB) e V6 (36,258681 dB) ficaram abaixo da configuração final. O limite dual de 36,258709 dB mostrou que outro seletor, sozinho, não chegaria a 40 dB naquele recorte.
- O PASSARINHO ficou fora da entrega.
- Autoria de commit não é autoria exclusiva: Cauê integrou trabalho de outras pessoas por merge (por exemplo, `arquivos-bruno` e `experimento/marcela-volante-b`). Este registro não separa o que é dele do que ele só integrou.

**O que faz parte do código entregue:** pelo `git blame` no commit `5b51517`, a maior parte das linhas de `apps/`, `include/`, `src/` e `tests/` vem de commits de Cauê (por exemplo, `src/volante/formato_volante.c` 978 de 978 linhas, `src/volante/misto.c` 1.092 de 1.130 e `src/volante/volante.c` 996 de 1.000), assim como as 389 linhas de `ferramentas/remover_comentarios.c`. Depois, Marcela refatorou nomes em 8 módulos. Os formatos A0/A1/V0, a pasta `experimentos/` e o histórico do projeto de sensores (agosto de 2026) não fazem parte da entrega. **[CONFIRMAR COM CAUÊ]**: quais dessas partes tiveram apoio de IA e de qual ferramenta.

#### Ruan

Segundo o próprio Ruan (mensagem de 14/12/2026), ele usou o **Codex** para executar o V1 nas imagens e no avaliador; analisar a branch experimental, seus documentos e experimentos; e conduzir testes sintéticos de seleção e comparações experimentais, incluindo análises relacionadas ao PDF do enunciado. O Codex trabalhou em cópias temporárias, fora das fontes oficiais. A cópia temporária da branch, os diretórios e os scripts auxiliares criados para essas análises foram removidos a pedido dele, então não estão no repositório. A mensagem não informa modelo nem versão; nenhuma versão é presumida. O informe conjunto com Cauê citava também "agy" e Claude; se Ruan usou essas ferramentas: **[CONFIRMAR COM RUAN]**. Exemplos de prompts: **[CONFIRMAR COM RUAN]**.

No repositório, Ruan (conta `Fe0072007`) tem 2 commits, na frente de decoder e avaliador e no formato V1.

Contribuições registradas no histórico do Git:
- **Guia individual (07/12, `27faa86`):** [docs/equipe/fernandes.md](https://github.com/ccauepereira/compressor-pgm/blob/main/docs/equipe/fernandes.md), sobre decoder e avaliador. Explica as fórmulas de SSE, MSE, PSNR e bpp, as categorias e o CSV, os testes e as perguntas para a apresentação, e traz um prompt inicial para tarefas com IA. O mesmo commit acrescentou a matrícula dele no README.
- **Formato V1 (11/12, `4ffb009`):** 14 arquivos e 4.401 linhas acrescentadas.
  - Interpolação de mapas binários 4×4 para 8×8 (`interpolacao_mapa.c/.h`), com a seleção entre um tom, mapa interpolado, mapa completo e quatro blocos AMBTC 4×4.
  - Leitura automática pelo decoder via versão 4 do cabeçalho e a suíte `test_v1.c`.
  - Segundo a anotação do commit (`docs/anotacao_commit_v1.md`), a suíte passou com 184 verificações e 0 falhas, e o lote das 39 imagens deu 31,896791 dB e 0,976297 bpp. O V1 foi a base da versão 1.0 da `main`.

**Resultados negativos e limites:**
- Os arquivos gerados pelo lote do V1 foram apagados antes do commit, então o número de 31,896791 dB se apoia na anotação. O mesmo valor foi reproduzido depois na auditoria da `main` feita por Bruno em 13/12.
- O resultado é de uma versão antiga, com 39 imagens, e não é métrica da versão final.
- O guia `fernandes.md` ainda fala de A0/A1, que não existem mais na `main`.
- As análises feitas com o Codex foram removidas a pedido, então não podem ser conferidas no repositório; os resultados dessas comparações não são métricas da versão final.

**O que faz parte do código entregue:** pelo `git blame` no commit `5b51517`, seguem do commit de Ruan 24 das 28 linhas de `include/volante/interpolacao_mapa.h`, 18 das 59 linhas de `src/volante/interpolacao_mapa.c` (depois refatorado por Marcela) e 119 das 176 linhas de `tests/test_volante.c`. O decoder entregue ainda aceita os formatos `0xAB` das versões 4 a 7. `formato_v1.c`, `test_v1.c` e os formatos A0/A1 não existem mais na entrega. Pelo que Ruan informou, o Codex trabalhou só em cópias temporárias, fora das fontes oficiais. **[CONFIRMAR COM RUAN]**: se alguma dessas partes teve apoio de IA e de qual ferramenta.

### 11.7 Responsabilidade

A referência `12f6bae` contém o fluxo final de mapa compacto com resíduo; este registro não atribui individualmente a autoria dos módulos integrados sem evidência de revisão da equipe. Todo integrante é responsável pelo código entregue e deve saber explicar os módulos apresentados.

## 12. Limitações e pendências

**Limitações conhecidas**
- Os testes cobrem muitos casos, mas são finitos: não provam ausência de erro para qualquer imagem.
- O leitor PGM trata `maxval` como limite permitido, como no Netpbm (29 imagens oficiais não o atingem) e aceita um único LF depois dos dados de um P5 (acontece em 4 imagens oficiais).
- O PSNR usa pico 255, como no enunciado. Em imagens com `maxval` baixo, isso infla o valor.
- O decoder ainda aceita os formatos antigos `0xAB`. A busca PASSARINHO fica fora da configuração entregue.

**Pendências**

| # | Pendência | Situação em 14/12/2026 | Quem resolve |
| --- | --- | --- | --- |
| 1 | Tempo de até 60 s por imagem no computador do laboratório | Local (notebook i5-1334U, WSL2, GCC 15.2.0, `-O2`): a imagem mais lenta (`7.2.01.pgm`, 1024×1024) levou 10,8 s com encoder e decoder, e de 4,4 a 5,6 s só com o encoder; uma rodada com o notebook sobrecarregado chegou a 30,4 s. Tempo no laboratório: **[A PREENCHER]** | Equipe, no laboratório |
| 2 | Política de `maxval` e LF final em imagens surpresa | Resposta do professor: **[A PREENCHER]** | Professor / equipe |
| 3 | Declaração de IA | Itens marcados **[A EQUIPE PRECISA INFORMAR]** e **[CONFIRMAR COM ...]** na seção 11 | Cauê e Ruan |
| 4 | Planilha da competição | Hash do commit final e "Uso de IA: Sim": **[A PREENCHER]** | Cauê |
| 5 | Notebook renderizado | Estrutura conferida (JSON válido, 31 células Markdown, links e figura). Falta abrir no GitHub | Equipe |
| 6 | Linha "Compilador" | `gcc versao 13.3.0`, a versão do resultado oficial. Se o professor pedir a do laboratório, trocar nos 34 fontes | Equipe, se necessário |
