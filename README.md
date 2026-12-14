# Compressor PGM com AMBTC e VOLANTE

Trabalho final da disciplina **Laboratório de Programação** (`04.505.23` — 2026.2, IFCE, Prof. Daniel Ferreira).

**Categoria B · 36,65 dB · 37/37 imagens em até 1,0000 bpp**
[CSV oficial](resultados/categoria_b/resultados.csv) · [Estudo do algoritmo](docs/estudo/notebook_estudos.ipynb) · [Reprodução](#3-compilar-testar-e-reproduzir)

## 1. Objetivo

O projeto implementa, em C11, um compressor de imagens em tons de cinza no formato **PGM** (`P2` e `P5`) com três programas independentes: `encoder`, `decoder` e `avaliador`.

A entrega concorre na **Categoria B**: cada imagem oficial deve ocupar no máximo **1 bit por pixel**, contando o arquivo comprimido inteiro (cabeçalho, sinalização, dados e preenchimento final):

```text
8 × bytes_físicos <= largura × altura
```

A solução parte do **AMBTC básico** e usa o seletor **VOLANTE** para escolher, em cada macrobloco `8×8`, a representação que minimiza o erro quadrático total (SSE) dentro do orçamento de 1 bpp. Os candidatos incluem tom único, planos, paletas, bordas, quadrantes `4×4` (com AMBTC), **mapa compacto de dois tons** e **resíduo opcional**.

## 2. Equipe

| Integrante | Matrícula | Guia individual |
| --- | --- | --- |
| Ana Marcela Lucena Pontes | 20261045050426 | [docs/equipe/marcela.md](https://github.com/ccauepereira/compressor-pgm/blob/main/docs/equipe/marcela.md) |
| Bruno Vinicius Peregrino Bomfim | 20261045050043 | [docs/equipe/bruno.md](https://github.com/ccauepereira/compressor-pgm/blob/main/docs/equipe/bruno.md) |
| Cauê Cavalcante Pereira | 20261045050612 | [docs/equipe/caue.md](https://github.com/ccauepereira/compressor-pgm/blob/main/docs/equipe/caue.md) |
| Ruan Fernandes Azevedo | 20261045050353 | [docs/equipe/fernandes.md](https://github.com/ccauepereira/compressor-pgm/blob/main/docs/equipe/fernandes.md) |

Os guias da equipe e os relatórios internos de validação ficam no repositório do GitHub (pastas `docs/equipe/` e `docs/entrega/`), fora deste pacote. Guias gerais: [docs/equipe/SKILL.md](https://github.com/ccauepereira/compressor-pgm/blob/main/docs/equipe/SKILL.md) e [docs/equipe/roteiro_trabalho_final.pdf](https://github.com/ccauepereira/compressor-pgm/blob/main/docs/equipe/roteiro_trabalho_final.pdf).

## 3. Compilar, testar e reproduzir

**Requisitos:** GCC com C11, GNU Make, `libm` (só o `avaliador` usa `log10`) e Python 3 padrão (apenas para os testes complementares e os scripts de lote). Os executáveis do compressor não usam Python nem bibliotecas externas.

Sequência recomendada:

```sh
make CFLAGS='-Wall -Wextra -Werror -pedantic -O2 -std=c11'
make testar
make executar IMAGEM=dados/oficiais/house.pgm
make verificar
```

| Comando | O que faz |
| --- | --- |
| `make compilar` | Gera `encoder`, `decoder` e `avaliador`. |
| `make executar IMAGEM=...` | Codifica, decodifica e avalia uma imagem em um diretório novo `build/execucao.XXXXXX`; mostra bytes, MSE, PSNR e bpp. Sem `IMAGEM`, usa `house.pgm`. |
| `make testar` | Roda as 8 suítes C e os 24 testes Python. |
| `make avaliar` | Roda só o benchmark das imagens de `BENCH_DIR` (padrão `dados/oficiais`) em `build/benchmark/`. |
| `make verificar` | Testes + benchmark + comparação byte a byte do CSV versionado + conferência dos 74 hashes SHA-256 (37 `.bin` e 37 `.pgm`). Qualquer divergência ou estouro de 1 bpp encerra com erro. |
| `make limpar` | Apaga só executáveis e saídas conhecidas do build; preserva `dados/`, `resultados/` e documentação. |
| `make ajuda` | Lista os comandos. |

Outros alvos: `make demo` (saída em `build/demo/`), `make benchmark-v4` e `make demo-v4` (referência histórica sem flags), `make validar-imagens` (leitura PGM e `maxval` das imagens em `dados/`), `make apresentacao` (ver seção 10) e `make check-<suíte>` para uma suíte C específica (`bitstream`, `pgm`, `ambtc`, `volante`, `volante-lambda`, `metricas`, `maxval`, `passarinho`). Os nomes antigos `make run`, `make test`, `make benchmark`, `make check`, `make clean`, `make help` e `make verify` continuam funcionando.

Variáveis aceitas na linha de comando: `V=1` (mostra os comandos do compilador), `CFLAGS`, `LDFLAGS`, `LDLIBS`, `BUILD_DIR`, `ENCODER_FLAGS`, `BENCH_PARAM`, `BENCH_DIR`, `IMAGEM` (ou `DEMO_IMG`). As dependências de cabeçalhos são geradas com `-MMD -MP`.

### Execução manual

Os executáveis nunca sobrescrevem arquivos: use sempre caminhos de saída novos.

```sh
./encoder dados/oficiais/house.pgm house.bin \
  --preditivo=95 --residuo-ajustado --omitir-flag-final --mapa-ambtc=ambos --estatisticas
./decoder house.bin house-reconstruida.pgm
./avaliador dados/oficiais/house.pgm house-reconstruida.pgm house.bin \
  --parametros 'preditivo=95;residuo-ajustado=1;omitir-flag-final=1;mapa-ambtc=ambos' --csv resultados-demo.csv
```

Opções do `encoder` na configuração da entrega:

- `--preditivo=95`: ativa âncoras regionais `32×32` para predição de tons, bordas direcionais, compactação de mapas, resíduo cosseno `8×8`, coeficientes esparsos e passos intermediários de quantização (máscara `1 + 2 + 4 + 8 + 16 + 64 = 95`).
- `--residuo-ajustado`: usa critério de custo/distorção ao quantizar os coeficientes do resíduo.
- `--omitir-flag-final`: omite o bit redundante de presença do último coeficiente não nulo.
- `--mapa-ambtc=ambos`: habilita o mapa compacto de dois tons puro e como base do resíduo.
- `--estatisticas` *(opcional)*: imprime `sse_depois`, `bits_depois` e `limite_inferior_sse`.

Sem opções, `./encoder entrada.pgm saida.bin` executa a referência histórica (quatro modos `8×8`, sem predição nem resíduo).

## 4. Fluxograma geral

```mermaid
flowchart LR
    P["Imagem PGM<br/>(original)"] --> E["Encoder<br/>(gera candidatos 8x8 e 4x4)"]
    E --> V["VOLANTE<br/>(fronteira, seleção por lambda<br/>e preenchimento até 1 bpp)"]
    V --> B["Bitstream<br/>(arquivo .bin)"]
    B --> D["Decoder<br/>(independente, sem PGM original)"]
    D --> R["PGM reconstruído"]
    P --> A["Avaliador<br/>(SSE, MSE, PSNR, bytes, bpp)"]
    R --> A
    B --> A
```

## 5. Como o compressor funciona

### AMBTC básico

Em [src/ambtc/ambtc.c](src/ambtc/ambtc.c), os 16 pixels do bloco `4×4` são comparados à média com aritmética inteira (`16 × pixel >= soma`). Pixels maiores ou iguais à média recebem bit `1` (tom alto `a`, média arredondada do grupo alto); os demais recebem bit `0` (tom baixo `b`). Em blocos uniformes, `a = b = pixel`, evitando divisão por zero. O módulo também tem a busca de corte, que testa separações entre intensidades distintas e fica com a de menor SSE.

### Candidatos de cada macrobloco 8×8

- um tom uniforme;
- dois tons com mapa reduzido interpolado (`4×4` → `8×8`) ou mapa completo de 64 bits;
- plano (tom central + inclinações horizontal e vertical);
- paleta de 4 tons com mapa reduzido ou completo;
- borda direcional (faixa por projeção linear, dois tons);
- quatro quadrantes `4×4`, cada um uniforme, AMBTC, mapa híbrido, plano, três ou quatro tons;
- mapa compacto de dois tons, puro ou com resíduo;
- resíduo cosseno `8×8` sobre base uniforme ou sobre base de dois tons.

O encoder mede o custo real em bits de cada candidato (prefixos, tons preditos pela âncora `32×32`, mapas compactados) e o SSE da mesma reconstrução que o decoder fará. Candidatos dominados (custo igual ou maior sem reduzir o SSE) são descartados.

### Seleção pelo VOLANTE

Em [src/volante/misto.c](src/volante/misto.c):

1. **Seleção por `λ`:** busca binária em `λ` minimizando `SSE + λ × bits` por bloco até a soma de bits caber no orçamento.
2. **Preenchimento da folga:** fila de prioridades que promove os blocos com maior redução de SSE por bit extra (comparação cruzada em inteiros), enquanto houver folga.

A busca local por trocas (PASSARINHO, [src/volante/passarinho.c](src/volante/passarinho.c)) existe só como opção `--passarinho` da configuração histórica e **não** faz parte da entrega.

### Mapa compacto de dois tons

Em [src/volante/predicao.c](src/volante/predicao.c) (`predicao_analisar_mapa_ambtc`), o encoder calcula o mapa binário pela média do macrobloco e procura o corte reto mais próximo (4 orientações × 2 polaridades), com os dois tons por média inteira de cada lado. Em vez de 64 bits de mapa, grava direção (3 bits), escape (3 bits), posição do corte (3 ou 4 bits), presença de resíduo (1 bit) e os dois tons preditos.

### Resíduo opcional

Em [src/volante/residual.c](src/volante/residual.c), a diferença `original − previsão` passa por uma base cosseno inteira `8×8`; os coeficientes são quantizados em zigue-zague e codificados com comprimento variável. A previsão pode ser:

- **base uniforme** (um tom), usada na maior parte dos blocos com resíduo;
- **base de dois tons** do mapa compacto (`--mapa-ambtc=ambos`), quando o ganho de SSE compensa os bits extras. O formato também aceita resíduo sobre mapa interpolado quando a flag correspondente está ativa.

### Exemplo concreto (bits e SSE)

Macrobloco do teste [tests/test_mapa_ambtc.py](tests/test_mapa_ambtc.py) (`test_base_e_residuo_da_borda`), âncora `40`: metade esquerda centrada em `40`, metade direita em `120`, com ondulação vertical `[+11, +9, +6, +2, −2, −6, −9, −11]`.

| Candidato | Representação | Custo | SSE | Redução de SSE por bit extra |
| --- | --- | ---: | ---: | ---: |
| Um tom uniforme (`80`) | 3 bits de modo + 10 bits do tom | **13 bits** | **106.272** | referência |
| Mapa compacto sem resíduo | corte vertical em `x = 4`, tons `40` e `120` | **27 bits** | **3.872** | `7.314,3` (+14 bits) |
| Mapa compacto com resíduo | mesma base + 1 coeficiente vertical (`+64`) | **51 bits** | **0** | `161,3` (+24 bits) |

O VOLANTE decide até onde vale investir nesse bloco comparando esse ganho marginal com o dos outros blocos da imagem.

## 6. Encoder, bitstream, decoder e avaliador

- **`encoder`** ([apps/encoder.c](apps/encoder.c)): valida o PGM (lados `128`, `256`, `512` ou `1024`), gera candidatos, executa o VOLANTE, grava em arquivo temporário exclusivo (`"wbx"`) e só publica se o destino não existir.
- **bitstream** ([src/formato/bitstream.c](src/formato/bitstream.c), [src/volante/formato_volante.c](src/volante/formato_volante.c)): campos MSB-first, sem variáveis globais, último byte completado com zeros. Cabeçalho da entrega: assinatura `0xAC`, subversão `0` (3 bits), código do lado (2 bits), bloco `8×8` (2 bits), flag de `maxval` (1 bit + byte opcional se `maxval != 255`), byte de flags (`95`) e grade de âncoras `32×32`.
- **`decoder`** ([apps/decoder.c](apps/decoder.c)): recebe **apenas** o `.bin`, identifica assinatura e versão, valida limites, faixas de tons, padding zero e ausência de bytes extras, e grava o PGM via temporário. Lê o formato da entrega (`0xAC`/0) e os anteriores (`0xAB`, versões 4 a 7).
- **`avaliador`** ([apps/avaliador.c](apps/avaliador.c), [src/avaliacao/metricas.c](src/avaliacao/metricas.c)): lê original, reconstrução e o `.bin`; calcula `SSE` em `uint64_t`, `MSE = SSE / (W × H)`, `PSNR = 10 × log10(255² / MSE)` (`SSE = 0` gera `inf`) e `bpp = 8 × bytes / (W × H)`; acrescenta a linha no CSV de 8 colunas.

### Como o limite de 1 bpp é garantido

1. **Orçamento prévio:** para `L × L`, o limite é `L²` bits (`L²/8` bytes). Os bits fixos (cabeçalho, flags, âncoras) são descontados antes da seleção.
2. **Seleção restrita:** o VOLANTE só aceita `bits_blocos <= L² − bits_fixos`.
3. **Conferência na escrita:** o encoder confere `bits_escritos` contra o previsto, `bytes_escritos == ceil(bits_escritos / 8)` e `bytes_escritos <= L²/8`; qualquer divergência cancela a gravação.
4. **Conferência na leitura e avaliação:** o decoder recusa fluxos acima de `L²` bits; o avaliador e o benchmark medem `8 × bytes_físicos <= largura × altura` no arquivo em disco.

## 7. Estrutura do repositório

```text
apps/          CLIs (encoder.c, decoder.c, avaliador.c)
dados/         37 imagens oficiais versionadas em dados/oficiais/
docs/          Notebook de estudo do algoritmo (docs/estudo/)
ferramentas/   Utilitário C que remove comentários do corpo para a apresentação
include/       Interfaces (.h) por domínio: ambtc, avaliacao, formato, imagem, volante
resultados/    CSV oficial da Categoria B, metadados, manifesto SHA-256 e histórico
saidas/        37 bitstreams (.bin) e 37 reconstruções (.pgm) da versão entregue
scripts/       Scripts Python de benchmark, demonstração, verificação e auditoria
src/           Implementações (.c), na mesma divisão de include/
tests/         8 suítes em C e 5 módulos de teste em Python (unittest)
```

Práticas de Engenharia de Software:

- **Separação de responsabilidades:** as CLIs em `apps/` não têm lógica de compressão; cada domínio tem interface em `include/` e implementação em `src/`.
- **Sem estado global:** `EscritorBits`, `LeitorBits`, `struct pgm`, `BlocoAMBTC4x4` e `ResultadoMetricas` passam por parâmetros.
- **Contratos explícitos:** enums de erro (`ErroPGM`, `BitstreamErro`, `AmbtcErro`, `VolanteErro`, `MetricasErro`), validação antes de abrir arquivos e gravação via temporário.
- **Testes automatizados:** vetores de bytes escritos à mão, testes negativos (truncamento, padding inválido, bytes extras, estouro de 1 bpp) e determinismo ponta a ponta.
- **Reprodutibilidade:** saídas determinísticas conferidas pelo manifesto [resultados/categoria_b/artefatos.sha256](resultados/categoria_b/artefatos.sha256).

## 8. Perguntas frequentes sobre o código

- **Onde está o AMBTC básico?** Em [include/ambtc/ambtc.h](include/ambtc/ambtc.h) e [src/ambtc/ambtc.c](src/ambtc/ambtc.c): `ambtc_codificar_bloco_4x4`, `ambtc_codificar_bloco_4x4_otimo` e `ambtc_decodificar_bloco_4x4`.
- **O que o VOLANTE recebe e decide?** Recebe os pixels e, para cada macrobloco, a lista de candidatos com custo e SSE (`gerar_bloco` em [src/volante/misto.c](src/volante/misto.c)). Em `selecionar`, escolhe exatamente uma representação por bloco com `escolher_lambda` e `preencher`.
- **Como são calculados custo e erro?** O custo soma prefixo do modo, tons preditos ([src/volante/predicao.c](src/volante/predicao.c)), mapas/índices e resíduo ([src/volante/residual.c](src/volante/residual.c)), exatamente como será gravado. O SSE é calculado sobre a reconstrução idêntica à do decoder.
- **O que é o mapa compacto?** A aproximação do mapa binário `8×8` por um corte reto (`predicao_analisar_mapa_ambtc` e `predicao_reconstruir_mapa_ambtc`).
- **Quando o resíduo usa base de dois tons?** Quando o candidato de `gerar_mapa_ambtc` (mapa compacto + `gerar_residuo_base`) é o escolhido. Nos demais blocos com resíduo, a base é uniforme.
- **Como o decoder identifica o modo?** `volante_ler_cabecalho` ([src/volante/formato_volante.c](src/volante/formato_volante.c)) lê assinatura e versão (`0xAC`/0). Para cada bloco, `volante_ler_preditivo_versao` ([src/volante/misto.c](src/volante/misto.c)) lê 3 bits de modo; no código `111`, 1 bit separa resíduo sobre base uniforme de borda/mapa compacto, e o escape `111` no início da borda indica o mapa compacto.
- **Como verificamos o teto de 1 bpp?** Em `codificar` ([src/volante/misto.c](src/volante/misto.c)), em `volante_decodificar_payload` ([src/volante/formato_volante.c](src/volante/formato_volante.c)) e no `avaliador`/benchmark (seção 6).
- **O que os testes cobrem?** Suítes C: bitstream (202 verificações), PGM P2/P5 (109), AMBTC `4×4` e Figura 3 (119), formato/VOLANTE (193), regressão lambda (1.369), métricas/CSV (135), `maxval < 255` (434) e busca por trocas (50.749), total 53.310. Os 5 módulos Python (24 testes) cobrem vetores binários manuais, teto físico exato e +1 bit, padding/truncamento, determinismo do encoder, a ferramenta de remoção de comentários e o formato do CSV oficial.

## 9. Resultados

### CSV (seção 3.3 do enunciado)

O benchmark grava uma linha por imagem em `build/benchmark/resultados.csv`, com ponto decimal e vírgula entre os oito campos. Em `parametros`, `;` separa opções e `1` indica opção ativa.

```csv
imagem,largura,altura,bytes,bpp,mse,psnr,parametros
4.1.01.pgm,256,256,8192,1.000000,8.0538,39.070794,preditivo=95;residuo-ajustado=1;omitir-flag-final=1;mapa-ambtc=ambos
```

`make verificar` compara esse arquivo byte a byte com [resultados/categoria_b/resultados.csv](resultados/categoria_b/resultados.csv). O PSNR médio é a média aritmética dos 37 valores, arredondada só no final para duas casas.

### Tabela de evolução (37 imagens oficiais, teto de 1 bpp)

Conforme o comunicado de 14/12/2026, `gray21.512.pgm` e `ruler.512.pgm` foram excluídas. A média usa as 37 imagens restantes, sem converter valores infinitos (nenhum dos 37 valores é infinito).

| Configuração | Flags do encoder | Conjunto | Bytes totais | PSNR médio | Observação |
| --- | --- | --- | ---: | ---: | --- |
| Referência histórica (4 modos `8×8`) | *(sem flags)* | 37/37 | 1.161.701 | 31,123974 dB | Resultado arquivado ([resultados_v4_historico.csv](resultados/categoria_b/resultados_v4_historico.csv)) |
| Preditivo com resíduo ajustado | `--preditivo=95 --residuo-ajustado` | 37/37 | — | 36,566664 dB | Experimento auditado (`64490d0`, na branch `trabalho-final`) |
| Resíduo com flag final implícita | `--preditivo=95 --residuo-ajustado --omitir-flag-final` | 37/37 | — | 36,621602 dB | Experimento auditado (`26ce1fb`, na branch `trabalho-final`) |
| **Mapa compacto com resíduo (entrega)** | `--preditivo=95 --residuo-ajustado --omitir-flag-final --mapa-ambtc=ambos` | **37/37** | **1.163.264** | **36,647659 dB** | **Versão entregue** ([resultados.csv](resultados/categoria_b/resultados.csv)) |

**Nota sobre a referência histórica:** a primeira linha é o resultado arquivado. Hoje, `make benchmark-v4` produz 31,124067 dB, 1.161.699 bytes e máximo de 0,999985 bpp, e 18 dos 74 hashes do manifesto histórico não conferem. A mesma divergência aparece com o Makefile anterior (`f30936a`), então ela não veio da simplificação do Makefile; a causa não foi investigada. Os arquivos históricos foram preservados. Isso não afeta a versão entregue, conferida por `make verificar`.

Os 37 bitstreams e as 37 imagens reconstruídas da versão entregue estão em [saidas/bitstreams/](saidas/bitstreams/) e [saidas/reconstruidas/](saidas/reconstruidas/), conferidos pelo manifesto [artefatos.sha256](resultados/categoria_b/artefatos.sha256) (74/74). Para conferir sem recomprimir:

```sh
python3 scripts/verificar_benchmark.py --csv-gerado resultados/categoria_b/resultados.csv \
  --csv-referencia resultados/categoria_b/resultados.csv --artefatos saidas \
  --manifesto resultados/categoria_b/artefatos.sha256
```

Metadados da medição: [resultados/metadados.txt](resultados/metadados.txt). Experimentos intermediários e relatórios de auditoria estão na branch `trabalho-final`.

## 10. Cópia limpa para a apresentação

O enunciado exige que os fontes exibidos não tenham comentários no corpo, preservando o cabeçalho de identificação. A ferramenta [ferramentas/remover_comentarios.c](ferramentas/remover_comentarios.c) trata comentários de linha e de bloco, literais de texto/caractere, macros e continuações com `\`.

```sh
make apresentacao
make -C build/apresentacao CFLAGS='-Wall -Wextra -Werror -pedantic -O2 -std=c11' test
```

Para estudar a matemática e o código passo a passo, veja o [notebook de estudos](docs/estudo/notebook_estudos.ipynb).

## 11. Declaração de uso de IA

Esta seção segue os itens pedidos no enunciado (§5): ferramentas e versões, propósito, arquivos e funções, como a equipe verificou e adaptou, e exemplos de prompts. Os itens marcados com **[A EQUIPE PRECISA INFORMAR]** ainda não têm registro confiável e não foram inventados.

### 11.1 Ferramentas e versões por integrante

| Integrante | Ferramentas | Modelo/versão |
| --- | --- | --- |
| Ana Marcela Lucena Pontes | ChatGPT e Codex | Não registrados nas sessões; nenhuma versão é presumida |
| Bruno Vinicius Peregrino Bomfim | Claude | Não registrados nas sessões; nenhuma versão é presumida |
| Cauê Cavalcante Pereira | Claude, Codex e Gemini | Não registrados nas sessões; nenhuma versão é presumida |
| Ruan Fernandes Azevedo | Claude, Codex e Gemini | Não registrados nas sessões; nenhuma versão é presumida |

### 11.2 Propósito do uso

Revisão crítica de hipóteses de taxa-distorção, escrita e refatoração modular de código C11, criação de vetores de teste manuais e negativos, diagnóstico de casos-limite na ferramenta de remoção de comentários, revisão de documentação técnica e conferência final da entrega (reprodução do benchmark, medição de tempo e revisão do README e do notebook).

### 11.3 Arquivos e funções com contribuição assistida

- **Código e testes:** predição, resíduo e seleção em [src/volante/misto.c](src/volante/misto.c), [src/volante/predicao.c](src/volante/predicao.c) e [src/volante/residual.c](src/volante/residual.c); despacho de cabeçalho em [src/volante/formato_volante.c](src/volante/formato_volante.c); CLI em [apps/encoder.c](apps/encoder.c); [ferramentas/remover_comentarios.c](ferramentas/remover_comentarios.c); testes [tests/test_misto.py](tests/test_misto.py), [tests/test_predicao.py](tests/test_predicao.py), [tests/test_mapa_ambtc.py](tests/test_mapa_ambtc.py) e [tests/test_remover_comentarios.py](tests/test_remover_comentarios.py).
- **Refatoração de nomes no fechamento** (sessões de Marcela com Codex): `ambtc.c`, `interpolacao_mapa.c`, `metricas.c`, `pgm.c`, `bitstream.c`, `predicao.c`, `residual.c` e `misto.c` (ver [docs/entrega/CONTINUIDADE.md](https://github.com/ccauepereira/compressor-pgm/blob/main/docs/entrega/CONTINUIDADE.md)).
- **Documentação e infraestrutura:** `Makefile`, `README.md` e o [notebook de estudos](docs/estudo/notebook_estudos.ipynb). Com Claude, Bruno revisou este README e corrigiu as células 2, 8, 10, 28, 29 e 30 do notebook (detalhes na seção 11.6).
- Contribuições de IA de Cauê e Ruan: **[A EQUIPE PRECISA INFORMAR]**.

### 11.4 Como a equipe verificou e adaptou

Compilação com `-Wall -Wextra -Werror -pedantic -std=c11`, sanitizadores (`-fsanitize=address,undefined`), decodificação independente sem acesso ao PGM original, conferência de SSE/PSNR e do tamanho físico nas 37 imagens oficiais e determinismo por SHA-256. Na conferência final de 14/12/2026, `make verificar` foi repetido e o CSV e os 74 hashes conferiram (seção 11.6).

### 11.5 Exemplos de prompts

- Regras de trabalho registradas em [docs/equipe/SKILL.md](https://github.com/ccauepereira/compressor-pgm/blob/main/docs/equipe/SKILL.md), resumidas: *"Leia o enunciado e o código antes de editar; confira o contrato binário entre encoder e decoder e faça uma mudança pequena de cada vez."*
- *"Confira cada mudança com um exemplo pequeno calculável à mão em C, com vetores de bytes esperados e testes de truncamento, padding e estouro de orçamento."*
- *"Verifique casos-limite de continuação de linha com barra invertida na ferramenta de remoção de comentários e crie testes de regressão."*
- Bruno (Claude, 14/12/2026): *"Faça o seguinte, faça essas tarefas para mim, e salve tudo numa pasta chamada entrega, essa pasta vai ficar dentro de task_14_12"*. As tarefas eram: limpar o README, revisar o notebook, conferir a declaração de IA, medir o tempo por imagem, rodar `make verificar` e escrever um relatório final.
- **[A EQUIPE PRECISA INFORMAR]**: confirmar que o segundo e o terceiro prompt foram de fato usados (não há registro literal deles no repositório) e incluir exemplos de Cauê e Ruan. Os guias [caue.md](https://github.com/ccauepereira/compressor-pgm/blob/main/docs/equipe/caue.md) e [fernandes.md](https://github.com/ccauepereira/compressor-pgm/blob/main/docs/equipe/fernandes.md) já têm prompts reais que podem ser citados.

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

o Cauê usou IA como apoio para pensar nos algoritmos, com Gemini, Claude e Codex. Cauê é o autor da ideia e do nome do VOLANTE (notebook de estudos, células 0 e 23) e quem mais fez commits no repositório: 69 commits a partir de 04/12/2026.

Contribuições registradas no histórico do Git:

Base do compressor (05 a 07/12): adaptação do módulo de bits e do PGM (incluindo a interface do professor); núcleo AMBTC 4×4; formatos A0 e A1; avaliador de métricas; corte ótimo A2; formato V0, Base B e seletor VOLENTE BTV guloso; maratona de testes B2 (experimentos/b2_maratona/).
Guias: guia de estudo e notebook (10 e 11/12). docs/equipe/caue.md traz a auditoria da trabalho-final, exemplos do bitstream e da Figura 3, a proposta do volante de taxa-distorção com referências (Lema e Mitchell, Delp e Mitchell, Yang et al.) e prompts pessoais.
Experimentos de 13/12: release 1.0 integrando o VOLANTE V1 com a correção M01 (bc5fce0), busca local PASSARINHO, VOLANTE misto (V5), predição de tons e bordas, resíduo cosseno e o preparo da versão com mapa compacto (147c0c7).
Organização da entrega (14/12): organização da main, do README e do Makefile e correção da ferramenta de remoção de comentários (24e6a5b).

Resultados negativos e limites:

O filtro de restauração das emendas, proposto em caue.md, não tem commit de implementação nem medição.
As variantes V5 misto (34,123737 dB) e V6 (36,258681 dB) ficaram abaixo da configuração final. O limite dual de 36,258709 dB mostrou que outro seletor, sozinho, não chegaria a 40 dB naquele recorte.
O PASSARINHO ficou fora da entrega.
Autoria de commit não é autoria exclusiva: Cauê integrou trabalho de outras pessoas por merge (por exemplo, arquivos-bruno e experimento/marcela-volante-b). Este registro não separa o que é dele do que ele só integrou.


#### Ruan

Ele usou o Codex para executar o V1 nas imagens e no avaliador; analisar a branch experimental, seus documentos e experimentos; e conduzir testes sintéticos de seleção e comparações experimentais, incluindo análises relacionadas ao PDF do enunciado. O Codex trabalhou em cópias temporárias, fora das fontes oficiais. A cópia temporária da branch, os diretórios e os scripts auxiliares criados para essas análises foram removidos a pedido dele, então não estão no repositório. A mensagem não informa modelo nem versão; nenhuma versão é presumida. No repositório, Ruan (conta Fe0072007) tem 2 commits, na frente de decoder e avaliador e no formato V1.

Contribuições registradas no histórico do Git:

Guia individual (07/12, 27faa86): docs/equipe/fernandes.md, sobre decoder e avaliador. Explica as fórmulas de SSE, MSE, PSNR e bpp, as categorias e o CSV, os testes e as perguntas para a apresentação, e traz um prompt inicial para tarefas com IA. O mesmo commit acrescentou a matrícula dele no README.
Formato V1 (11/12, 4ffb009): 14 arquivos e 4.401 linhas acrescentadas. Interpolação de mapas binários 4×4 para 8×8 (interpolacao_mapa.c/.h), com a seleção entre um tom, mapa interpolado, mapa completo e quatro blocos AMBTC 4×4; leitura automática pelo decoder via versão 4 do cabeçalho e a suíte test_v1.c. Segundo a anotação do commit (docs/anotacao_commit_v1.md), a suíte passou com 184 verificações e 0 falhas, e o lote das 39 imagens deu 31,896791 dB e 0,976297 bpp. O V1 foi a base da versão 1.0 da main.

Resultados negativos e limites:

Os arquivos gerados pelo lote do V1 foram apagados antes do commit, então o número de 31,896791 dB se apoia na anotação. O mesmo valor foi reproduzido depois na auditoria da main feita por Bruno em 13/12.
As análises e os testes conduzidos com o Codex foram feitos em cópias temporárias que foram removidas, então não podem ser conferidos no repositório.
O resultado do V1 é de uma versão antiga, com 39 imagens, e não é métrica da versão final.
O guia fernandes.md ainda fala de A0/A1, que não existem mais na main.

### 11.7 Responsabilidade

A referência `12f6bae` contém o fluxo final de mapa compacto com resíduo; este registro não atribui individualmente a autoria dos módulos integrados sem evidência de revisão da equipe. Todo integrante é responsável pelo código entregue e deve saber explicar os módulos apresentados.

## 12. Limitações e pendências

| # | Pendência | Situação em 14/12/2026 | Quem resolve |
| --- | --- | --- | --- |
| 1 | Tempo de até 60 s por imagem no computador do laboratório | Medição local feita (notebook pessoal, i5-1334U, WSL2, GCC 15.2.0, `-O2`): maior tempo 10,8 s (`7.2.01.pgm`, 1024×1024, encoder + decoder). Na auditoria de 14/12 à tarde, o encoder levou de 4,4 a 5,6 s nessa imagem (uma rodada com o notebook sobrecarregado chegou a 30,4 s). **Não substitui a medição no laboratório.** | Equipe, no laboratório |
| 2 | Política de `maxval` e LF final em imagens surpresa | O leitor trata `maxval` como limite permitido (Netpbm; 29 imagens oficiais não o atingem) e aceita um único LF após o raster P5 (4 imagens oficiais). Falta a confirmação do professor. | Professor |
| 3 | Revisão humana final, defesa e regras de apresentação | Não registrada. | Toda a equipe |
