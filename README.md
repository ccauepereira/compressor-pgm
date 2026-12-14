# Compressor PGM com AMBTC e VOLANTE

Trabalho final da disciplina **Laboratório de Programação** (`04.505.23` — 2026.2, IFCE, Prof. Daniel Ferreira).

**Categoria B · 36,65 dB · 37/37 imagens em até 1,0000 bpp**
[CSV oficial](resultados/categoria_b/resultados.csv) · [Estudo do algoritmo](docs/estudo/notebook_estudos.ipynb) · [Reprodução](#13-testes-resultados-e-reprodução)

## 1. Objetivo e Categoria B

O projeto implementa, em C padrão (C11), um compressor de imagens em tons de cinza no formato **PGM** (`P2` e `P5`) com três programas independentes: `encoder`, `decoder` e `avaliador`.

A entrega visa à **Categoria B**, em que **cada imagem oficial** deve ocupar no máximo **1 bit por pixel (1 bpp)** considerando o tamanho físico integral do arquivo comprimido (cabeçalho, sinalização, dados dos blocos e preenchimento final):

```text
8 × bytes_físicos <= largura × altura
```

A solução escolhida parte do **AMBTC básico** como referência e candidato de detalhe e usa o seletor **VOLANTE** para escolher, por macrobloco `8×8`, a representação que minimiza o erro quadrático total (SSE) dentro do orçamento físico de 1 bpp — combinando modos econômicos, planos, paletas, bordas, quadrantes `4×4` (incluindo AMBTC), **mapa compacto de dois tons** e **resíduo opcional**.

## 2. Equipe

| Integrante | Matrícula | Guia individual |
| --- | --- | --- |
| Ana Marcela Lucena Pontes | 20261045050426 | [docs/equipe/marcela.md](docs/equipe/marcela.md) |
| Bruno Vinicius Peregrino Bomfim | 20261045050043 | [docs/equipe/bruno.md](docs/equipe/bruno.md) |
| Cauê Cavalcante Pereira | 20261045050612 | [docs/equipe/caue.md](docs/equipe/caue.md) |
| Ruan Fernandes Azevedo | 20261045050353 | [docs/equipe/fernandes.md](docs/equipe/fernandes.md) |

Guias gerais da equipe: [docs/equipe/SKILL.md](docs/equipe/SKILL.md) e [docs/equipe/roteiro_trabalho_final.pdf](docs/equipe/roteiro_trabalho_final.pdf).

## 3. Requisitos

- Compilador C11 (`gcc` — testado com GCC 13.3.0 em Linux).
- `make` e biblioteca matemática padrão (`-lm`, usada apenas no `avaliador` para `log10`).
- **Python 3** para a suíte complementar de testes (`unittest`) e para o script de avaliação em lote (`scripts/avaliar_volante.py`). Os executáveis do compressor não chamam Python nem bibliotecas externas.

## 4. Compilação e execução

Compilação com avisos estritos e otimização `-O2` (recomendada para reproduzir as medições):

```sh
make CFLAGS='-Wall -Wextra -Werror -pedantic -O2 -std=c11'
```

Execução manual completa (`encoder` → `decoder` → `avaliador`) usando a configuração escolhida na entrega (informe sempre caminhos de saída novos, pois os executáveis não sobrescrevem arquivos existentes):

```sh
./encoder dados/oficiais/house.pgm house.bin \
  --preditivo=95 --residuo-ajustado --omitir-flag-final --mapa-ambtc=ambos --estatisticas
./decoder house.bin house-reconstruida.pgm
./avaliador dados/oficiais/house.pgm house-reconstruida.pgm house.bin \
  --parametros 'preditivo=95;residuo-ajustado=1;omitir-flag-final=1;mapa-ambtc=ambos' --csv resultados-demo.csv
```

Papel de cada opção do `encoder` nessa configuração:

- `--preditivo=95`: ativa o conjunto de recursos preditivos (âncoras regionais `32×32` para predição de tons, bordas direcionais, compactação de mapas, resíduo cosseno `8×8`, coeficientes esparsos e passos intermediários de quantização; máscara `1 + 2 + 4 + 8 + 16 + 64 = 95`).
- `--residuo-ajustado`: avalia critérios de custo/distorção ao quantizar os coeficientes do resíduo.
- `--omitir-flag-final`: omite o bit redundante de presença do último coeficiente não nulo do resíduo (sintaxe compacta).
- `--mapa-ambtc=ambos`: habilita o **mapa compacto de dois tons** tanto puro (sem resíduo) quanto como base para o resíduo.
- `--estatisticas` *(opcional)*: imprime `sse_depois`, `bits_depois` e o limite inferior dual `limite_inferior_sse`.

Sem opções, `./encoder entrada.pgm saida.bin` executa a referência histórica mais simples (quatro modos `8×8` no VOLANTE, sem predição nem resíduo).

## 5. Comandos simples do Makefile

```sh
make compilar
make executar IMAGEM=dados/oficiais/house.pgm
make testar
make avaliar
make verificar
make limpar
make ajuda
```

`compilar` gera os três programas independentes: `encoder`, `decoder` e `avaliador`. `executar` processa uma imagem com os três programas; o caminho padrão é `DEMO_IMG`, e `IMAGEM=...` permite escolher outra imagem. `testar` executa as oito suítes C e todos os testes Python. `avaliar` roda o benchmark completo de `BENCH_DIR` (padrão `dados/oficiais`).

`verificar` executa testes, benchmark oficial, comparação byte a byte do CSV versionado e conferência de todos os 74 hashes SHA-256. Divergência ou excedente do orçamento encerra o comando com erro. `limpar` apaga somente executáveis e saídas conhecidas do build; preserva `dados/`, `resultados/`, documentação, estudos e evidências locais de auditoria.

Os nomes antigos continuam disponíveis: `make`, `make run`, `make test`, `make benchmark`, `make clean` e `make help`; `make verify` também é alias de `make verificar`. Permanecem `make check` (testes C), `make demo`, `make benchmark-v4`, `make demo-v4`, `make validar-imagens` e `make apresentacao`. Os alvos `make check-bitstream`, `make check-pgm`, `make check-ambtc`, `make check-volante`, `make check-volante-lambda`, `make check-metricas`, `make check-maxval` e `make check-passarinho` executam uma suíte C específica. A referência V4 não recebe as flags da configuração atual.

`make V=1 compilar` mostra as linhas de comando completas do compilador. `CFLAGS`, `LDFLAGS`, `LDLIBS`, `BUILD_DIR`, `ENCODER_FLAGS`, `BENCH_PARAM`, `BENCH_DIR`, `IMAGEM` e o nome histórico `DEMO_IMG` podem ser definidos na linha de comando. A regra genérica de objetos gera dependências de cabeçalhos com `-MMD -MP`, de modo que uma alteração em `.h` recompila os módulos que o incluem.

Alvos auxiliares úteis:

- `make apresentacao`: compila [ferramentas/remover_comentarios.c](ferramentas/remover_comentarios.c) e gera uma cópia dos fontes sem comentários no corpo (preservando o cabeçalho de identificação) em `build/apresentacao/`.
- `make demo`: executa a configuração escolhida em `build/demo/` (aceita `IMAGEM=...` ou `DEMO_IMG=...`).
- `make benchmark-v4` e `make demo-v4`: executam a referência histórica anterior (encoder sem flags adicionais) em `build/benchmark-v4/` e `build/demo-v4/`.
- `make validar-imagens`: valida leitura PGM e preservação de `maxval` nas imagens em `dados/`.

`make executar` cria sempre um diretório temporário novo (`build/execucao.XXXXXX`), imprime os caminhos dos artefatos e as métricas (`Bytes`, `MSE`, `PSNR` e `bpp`) e não sobrescreve resultados anteriores.

## 6. Fluxograma geral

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

## 7. Como funcionam AMBTC, VOLANTE, mapa compacto e resíduo

### AMBTC básico

No **AMBTC básico** (`4×4`, em [src/ambtc/ambtc.c](src/ambtc/ambtc.c)), os 16 pixels do bloco são comparados à média usando apenas aritmética inteira (`16 × pixel >= soma`): pixels maiores ou iguais à média recebem bit `1` (tom alto `a`, média arredondada do grupo alto) e os demais recebem bit `0` (tom baixo `b`, média arredondada do grupo baixo). Em blocos uniformes, evita-se divisão por zero usando `a = b = pixel`. O módulo também implementa a busca de corte que testa separações entre intensidades distintas para minimizar o SSE do bloco `4×4`.

### Seleção pelo VOLANTE

Cada macrobloco `8×8` admite várias representações candidatas com custos e erros distintos:

- **Um tom uniforme** (`8×8` constante);
- **Dois tons `8×8`** com mapa reduzido interpolado (`4×4` → `8×8`) ou mapa completo de 64 bits;
- **Plano `8×8`** (tom central + inclinações horizontal e vertical);
- **Paleta de 4 tons** com mapa reduzido (`4×4`) ou completo (`8×8`);
- **Borda direcional** (faixa definida por projeção linear e dois tons);
- **Quatro quadrantes `4×4`** combinando livremente uniforme, AMBTC de dois tons, mapa híbrido, plano, três ou quatro tons;
- **Mapa compacto de dois tons**, puro ou combinado com resíduo;
- **Resíduo cosseno `8×8`** sobre **base uniforme** (um tom) ou sobre **base de dois tons**.

Para cada macrobloco, o encoder mede o custo real em bits (já contando prefixos, tons preditos em relação à âncora da região `32×32` e mapas compactados) e o **SSE** da reconstrução idêntica à do decoder. Candidatos dominados (mesmo ou maior custo sem reduzir SSE) são descartados, formando a fronteira de custo e erro do macrobloco.

Em seguida, o **VOLANTE** ([src/volante/misto.c](src/volante/misto.c)) executa:

1. **Seleção por multiplicador `λ`**: busca binária sobre `λ` minimizando `SSE + λ × bits` por bloco até que a soma de bits caiba no orçamento restante da imagem.
2. **Preenchimento de folga**: fila de prioridades que promove macroblocos pela maior redução de SSE por bit adicional (comparação cruzada em inteiros, sem ponto flutuante) enquanto houver folga no orçamento.

> **Nota sobre busca local por trocas:** o repositório mantém a implementação de busca local por trocas (apelidada de PASSARINHO em [src/volante/passarinho.c](src/volante/passarinho.c)), disponível via `--passarinho` apenas na configuração histórica sem `--preditivo`. Ela **não** faz parte do fluxo principal da configuração escolhida.

### Mapa compacto de dois tons

Em [src/volante/predicao.c](src/volante/predicao.c) (`predicao_analisar_mapa_ambtc`), o encoder calcula o mapa binário por média do macrobloco `8×8` e procura o corte reto (entre 4 orientações com 2 polaridades cada) mais próximo desse mapa, calculando os dois tons representativos por média inteira de cada lado. Em vez de transmitir 64 bits de mapa, o bitstream transmite apenas direção (3 bits), escape (3 bits), posição de corte (3 ou 4 bits), bit de presença de resíduo (1 bit) e os dois tons preditos.

### Resíduo opcional

Em [src/volante/residual.c](src/volante/residual.c), o resíduo transforma a diferença `original − previsão` em uma base cosseno inteira `8×8`, quantiza coeficientes em ordem zigue-zague e os codifica com comprimento variável. A previsão **não** é sempre AMBTC:

- **Resíduo sobre base uniforme:** parte de um único tom constante do macrobloco `8×8` (usado na maior parte dos blocos residuais da configuração escolhida).
- **Resíduo sobre base de dois tons:** na configuração escolhida (`--mapa-ambtc=ambos`), parte da reconstrução gerada pelo **mapa compacto de dois tons**, refinando a diferença restante quando o ganho de SSE compensa os bits extras. (Há também suporte no formato para resíduo sobre mapa interpolado de dois tons quando a flag de base interpolada está ativa.)

## 8. Exemplo concreto de candidatos (bits e SSE)

Considere o macrobloco `8×8` verificado no teste unitário [tests/test_mapa_ambtc.py](tests/test_mapa_ambtc.py) (`test_base_e_residuo_da_borda`), com âncora regional igual a `40`: metade esquerda (`x < 4`) centrada em `40` e metade direita (`x >= 4`) centrada em `120`, somadas à ondulação vertical `[+11, +9, +6, +2, −2, −6, −9, −11]` ao longo das 8 linhas.

| Candidato para o mesmo macrobloco `8×8` | Como representa o bloco | Custo real | SSE | Redução de SSE por bit extra |
| --- | --- | ---: | ---: | ---: |
| Um tom uniforme (`80`) | 3 bits de modo + 10 bits do tom `80` (âncora `40`) | **13 bits** | **106.272** | referência |
| Mapa compacto sem resíduo | Corte vertical em `x = 4`, tons `40` e `120`, sem resíduo | **27 bits** | **3.872** | `7.314,3` SSE/bit (+14 bits) |
| Mapa compacto com resíduo | Mesma base de dois tons + 1 coeficiente cosseno vertical (`+64`) | **51 bits** | **0** | `161,3` SSE/bit (+24 bits) |

Com folga no orçamento, o VOLANTE decide até onde vale investir nesse macrobloco comparando esse ganho marginal com o dos demais macroblocos da imagem.

## 9. Relação entre encoder, bitstream, decoder e avaliador

- **`encoder`** ([apps/encoder.c](apps/encoder.c)): valida o PGM (dimensões quadradas `128`, `256`, `512` ou `1024`), gera candidatos, executa o VOLANTE, grava o bitstream em arquivo temporário exclusivo (`"wbx"`) e só publica se o destino ainda não existir.
- **`bitstream`** ([src/formato/bitstream.c](src/formato/bitstream.c) e [src/volante/formato_volante.c](src/volante/formato_volante.c)): grava e lê campos MSB-first sem variáveis globais, preenchendo o último byte com zeros. Na configuração escolhida, o cabeçalho usa assinatura `0xAC`, subversão `0` (3 bits), código do lado (2 bits), bloco `8×8` (2 bits), flag de `maxval` (1 bit + byte opcional se `maxval != 255`), byte de flags (`95`) e grade de âncoras `32×32`.
- **`decoder`** ([apps/decoder.c](apps/decoder.c)): recebe **apenas** o arquivo `.bin`, identifica assinatura e versão no cabeçalho, valida limites, faixas de tons, padding zero e ausência de bytes extras, e grava o PGM reconstruído em arquivo temporário antes de publicar. Suporta tanto o formato escolhido (`0xAC`/0) quanto os formatos anteriores do projeto (`0xAB`, versões 4 a 7).
- **`avaliador`** ([apps/avaliador.c](apps/avaliador.c) e [src/avaliacao/metricas.c](src/avaliacao/metricas.c)): lê o PGM original, o PGM reconstruído e mede os bytes físicos do `.bin`. Calcula `SSE` em `uint64_t`, `MSE = SSE / (W × H)`, `PSNR = 10 × log10(255² / MSE)` (tratando `SSE = 0` como `inf`) e `bpp = 8 × bytes / (W × H)`, anexando a linha no CSV oficial de 8 colunas.

## 10. Como o limite de 1 bpp é garantido

1. **Orçamento prévio:** para uma imagem `L × L`, o limite físico é `B_max = L² / 8` bytes, isto é, `L²` bits. Antes de selecionar os blocos, o encoder subtrai os bits fixos (cabeçalho, byte de flags e âncoras `32×32`).
2. **Seleção restrita:** o VOLANTE só aceita seleções cuja soma de bits dos macroblocos respeite `bits_blocos <= L² − bits_fixos`.
3. **Conferência na escrita:** após `finalizar_escritor`, o encoder verifica que `bits_escritos` coincide exatamente com o previsto, que `bytes_escritos == ceil(bits_escritos / 8)` e que `bytes_escritos <= B_max`; qualquer divergência cancela a gravação.
4. **Conferência na leitura e avaliação:** o decoder rejeita fluxos cujo total lido exceda `L²` bits, e o avaliador e o `make benchmark` medem `8 × bytes_físicos <= largura × altura` diretamente no arquivo gravado em disco.

## 11. Estrutura do repositório e Engenharia de Software

```text
apps/          Pontos de entrada de CLI (encoder.c, decoder.c, avaliador.c)
dados/         Conjunto oficial versionado (37 imagens PGM em dados/oficiais/)
docs/          Guias da equipe (docs/equipe/) e material de estudo (docs/estudo/)
ferramentas/   Utilitário C para remover comentários do corpo na apresentação
include/       Interfaces públicas (.h) separadas por domínio
  ambtc/       Núcleo AMBTC 4x4 e busca de corte
  avaliacao/   Cálculo de SSE, MSE, PSNR, bpp e escrita de CSV
  formato/     Escritor e leitor de bits (MSB-first)
  imagem/      Leitura, escrita e validação PGM (P2/P5)
  volante/     Formato, interpolação, predição, resíduo, seletor e busca opcional
resultados/    CSV oficial da Categoria B, metadados, manifesto SHA-256 e histórico
saidas/        Diretórios reservados para bitstreams e reconstruções locais
scripts/       Script auxiliar para execução em lote e conferência de manifesto
src/           Implementações (.c) espelhando a divisão de include/
tests/         8 suítes em C e 4 módulos de teste em Python (unittest)
```

Práticas de Engenharia de Software aplicadas diretamente no código:

- **Separação de responsabilidades:** CLIs em `apps/` não contêm lógica de compressão; cada domínio (`imagem`, `formato`, `ambtc`, `volante`, `avaliacao`) isola sua interface em `include/` e sua implementação em `src/`.
- **Módulos e interfaces sem estado global:** `EscritorBits`, `LeitorBits`, `struct pgm`, `BlocoAMBTC4x4` e `ResultadoMetricas` trafegam estado por parâmetros explícitos, permitindo compilação separada e testes isolados.
- **Contratos explícitos:** funções retornam enums de erro (`ErroPGM`, `BitstreamErro`, `AmbtcErro`, `VolanteErro`, `MetricasErro`), validam entradas antes de abrir arquivos e usam gravação via temporário para não corromper arquivos existentes.
- **Testes automatizados:** testes unitários, vetores de bytes escritos à mão, testes negativos (truncamento, padding inválido, bytes extras, estouro de 1 bpp) e testes de determinismo ponta a ponta.
- **Reprodutibilidade:** saídas determinísticas byte a byte, conferidas por manifesto SHA-256 em [resultados/categoria_b/artefatos.sha256](resultados/categoria_b/artefatos.sha256).

## 12. Entendendo as decisões do projeto

- **Onde está o AMBTC básico?** Em [include/ambtc/ambtc.h](include/ambtc/ambtc.h) e [src/ambtc/ambtc.c](src/ambtc/ambtc.c) (`ambtc_codificar_bloco_4x4`, `ambtc_codificar_bloco_4x4_otimo` e `ambtc_decodificar_bloco_4x4`).
- **O que o VOLANTE recebe e decide?** Recebe os pixels do PGM e, para cada macrobloco `8×8`, gera a lista de candidatos válidos com custo em bits e SSE em `gerar_bloco` ([src/volante/misto.c](src/volante/misto.c)). Em `selecionar`, decide exatamente uma representação por macrobloco usando busca binária em `λ` (`escolher_lambda`) e preenchimento da folga (`preencher`).
- **Como são calculados custo e erro?** O custo soma prefixo do modo, bits dos tons (preditos pela âncora em [src/volante/predicao.c](src/volante/predicao.c)), bits de mapa/índices e bits de resíduo ([src/volante/residual.c](src/volante/residual.c)), espelhando exatamente o que será gravado. O erro (`SSE`) é calculado pixel a pixel sobre a reconstrução inteira idêntica à do decoder.
- **O que é o mapa compacto?** É a aproximação de um mapa binário AMBTC `8×8` por um corte reto em 4 orientações e 2 polaridades, com dois tons representativos (`predicao_analisar_mapa_ambtc` e `predicao_reconstruir_mapa_ambtc` em [src/volante/predicao.c](src/volante/predicao.c)).
- **Quando o resíduo usa uma base de dois tons?** Na configuração escolhida (`--mapa-ambtc=ambos`), quando o candidato gerado em `gerar_mapa_ambtc` ([src/volante/misto.c](src/volante/misto.c)) combina o mapa compacto de dois tons com o resíduo cosseno (`gerar_residuo_base`) e é escolhido pelo VOLANTE. Nos demais casos residuais dessa configuração, a base é uniforme (um único tom).
- **Como o decoder identifica o modo?** Primeiro lê a assinatura e a versão no cabeçalho em `volante_ler_cabecalho` ([src/volante/formato_volante.c](src/volante/formato_volante.c)) — `0xAC` com subversão `0` para a configuração escolhida. Depois, para cada macrobloco `8×8`, `volante_ler_preditivo_versao` ([src/volante/misto.c](src/volante/misto.c)) lê 3 bits de modo; no código de borda/resíduo (`111`), lê 1 bit que separa resíduo sobre base uniforme de borda/mapa compacto, e o escape `111` no início da borda ([src/volante/predicao.c](src/volante/predicao.c)) distingue o mapa compacto (com seu bit de resíduo) de uma faixa de borda comum.
- **Como verificamos o teto de 1 bpp?** Em três camadas: reserva de orçamento e checagem final em `codificar` ([src/volante/misto.c](src/volante/misto.c)), rejeição de excesso em `volante_decodificar_payload` ([src/volante/formato_volante.c](src/volante/formato_volante.c)) e conferência física `8 × bytes <= largura × altura` no `avaliador` ([src/avaliacao/metricas.c](src/avaliacao/metricas.c)) e no `make benchmark`.
- **O que os testes cobrem?** As 8 suítes C em [tests/](tests/) cobrem bitstream (202 verificações), PGM P2/P5 (109), AMBTC `4×4` e Figura 3 (119), formato/VOLANTE (193), regressão lambda (1.369), métricas/CSV (135), preservação de `maxval < 255` (434) e busca por trocas (50.749). As 5 suítes Python cobrem vetores binários manuais, teto físico exato e +1 bit, padding/truncamento/erros, determinismo do encoder a ferramenta de remoção de comentários e o formato do CSV oficial (24 testes).

## 13. Testes, resultados e reprodução

### Rodando os testes e o lote completo

```sh
make CFLAGS='-Wall -Wextra -Werror -pedantic -O2 -std=c11'
make testar
make executar IMAGEM=dados/oficiais/house.pgm
make verificar
```

`make verificar` é o caminho único para repetir as suítes, o benchmark oficial, a comparação byte a byte do CSV e os 74 hashes. `make avaliar` executa somente o benchmark quando não for necessária a verificação integral.

Para conferir também o manifesto SHA-256 dos 74 artefatos gerados (37 `.bin` + 37 `.pgm`):

```sh
python3 scripts/avaliar_volante.py --manifesto-bitstreams resultados/categoria_b/artefatos.sha256
```

O comando `make benchmark` grava os 37 bitstreams e as 37 reconstruções em `build/benchmark/`.

### Como conferir o CSV da seção 3.3 do enunciado

O avaliador grava uma linha por imagem em `build/benchmark/resultados.csv`. O arquivo usa ponto decimal e vírgula entre os oito campos. Em `parametros`, o ponto e vírgula separa opções e o valor 1 indica uma opção ativa.

```csv
imagem,largura,altura,bytes,bpp,mse,psnr,parametros
4.1.01.pgm,256,256,8192,1.000000,8.0538,39.070794,preditivo=95;residuo-ajustado=1;omitir-flag-final=1;mapa-ambtc=ambos
```

Para conferir a reprodução, rode `cmp build/benchmark/resultados.csv resultados/categoria_b/resultados.csv` depois de `make benchmark`. A planilha usa a média dos 37 valores de PSNR arredondada ao final para duas casas decimais. O teto é conferido pelos bytes físicos de cada arquivo.

### Tabela de evolução (37 imagens oficiais, teto de 1 bpp)

Conforme o comunicado de 14/12/2026, excluímos `gray21.512.pgm` e `ruler.512.pgm` do trabalho. Calculamos a média aritmética dos PSNRs das 37 imagens restantes sem converter valores infinitos. **Categoria B — 36,65 dB e máximo de 1,0000 bpp.**

| Configuração | Flags do encoder | Conjunto e teto 1 bpp | Bytes totais | PSNR médio (37 imagens) | Observação |
| --- | --- | --- | ---: | ---: | --- |
| Referência histórica (4 modos `8×8`) | *(sem flags)* | 37/37 oficiais | 1.161.701 | 31,123974 dB | ([resultados_v4_historico.csv](resultados/categoria_b/resultados_v4_historico.csv)) |
| Preditivo com resíduo ajustado | `--preditivo=95 --residuo-ajustado` | 37/37 oficiais | — | 36,566664 dB | Experimento auditado (`64490d0`, preservado em `trabalho-final`) |
| Resíduo com flag final implícita | `--preditivo=95 --residuo-ajustado --omitir-flag-final` | 37/37 oficiais | — | 36,621602 dB | Experimento auditado (`26ce1fb`, preservado em `trabalho-final`) |
| **Mapa compacto com resíduo (entrega)** | `--preditivo=95 --residuo-ajustado --omitir-flag-final --mapa-ambtc=ambos` | **37/37 oficiais** | **1.163.264** | **36,647659 dB** | **Confirmado nesta branch** ([resultados.csv](resultados/categoria_b/resultados.csv)) |

**Nota sobre a referência V4:** a linha da tabela acima registra o resultado arquivado (31,123974 dB e 1.161.701 bytes) e não deve ser confundida com a reprodução atual. O comando make benchmark-v4 produziu 31,124067 dB, 1.161.699 bytes e máximo de 0,999985 bpp; o CSV produzido difere do CSV arquivado e 18/74 hashes do manifesto V4 não conferem. A receita do Makefile original f30936a reproduziu o mesmo CSV atual, então a divergência antecede a simplificação do Makefile. Os CSVs e manifestos históricos foram preservados sem alterações. Essa divergência não se aplica à configuração escolhida, cujo CSV e 74 hashes são conferidos por make verificar.

Metadados completos da medição: [resultados/metadados.txt](resultados/metadados.txt). Detalhes dos experimentos intermediários, ablações e relatórios de auditoria permanecem preservados na branch `trabalho-final` e no histórico do Git.

### Cópia limpa para apresentação

O enunciado exige que os fontes exibidos na apresentação não contenham comentários no corpo, preservando o cabeçalho de identificação. A ferramenta em [ferramentas/remover_comentarios.c](ferramentas/remover_comentarios.c) trata comentários de linha e bloco, literais de texto/caractere, macros e continuações de linha com `\` (incluindo marcadores divididos entre linhas). Para gerar e testar a cópia limpa em `build/apresentacao/`:

```sh
make apresentacao
make -C build/apresentacao CFLAGS='-Wall -Wextra -Werror -pedantic -O2 -std=c11' test
```

Para estudar o funcionamento matemático e o código passo a passo, consulte também o [notebook de estudos](docs/estudo/notebook_estudos.ipynb).

## 14. Declaração de uso de IA

Conforme exigido pelo enunciado do trabalho final (§5):

- **Ferramentas utilizadas por Marcela:** ChatGPT e Codex. Nos registros destas sessões não constam os modelos nem as versões exatas; eles não são inferidos aqui. A declaração geral do projeto também menciona Antigravity (Gemini), sem atribuição individual confirmada; a lista e as versões por pessoa ainda precisam de conferência da equipe.
- **Propósito do uso:** revisão crítica de hipóteses de taxa-distorção, escrita e refatoração modular de código C11, criação de vetores de teste manuais e negativos, diagnóstico de casos-limite de pré-processamento na ferramenta de remoção de comentários e revisão de documentação técnica.
- **Arquivos e funções com contribuição assistida:** módulos de predição, resíduo e seleção em [src/volante/misto.c](src/volante/misto.c), [src/volante/predicao.c](src/volante/predicao.c), [src/volante/residual.c](src/volante/residual.c), despacho de cabeçalho em [src/volante/formato_volante.c](src/volante/formato_volante.c), CLI em [apps/encoder.c](apps/encoder.c), ferramenta [ferramentas/remover_comentarios.c](ferramentas/remover_comentarios.c), suítes [tests/test_misto.py](tests/test_misto.py), [tests/test_predicao.py](tests/test_predicao.py), [tests/test_mapa_ambtc.py](tests/test_mapa_ambtc.py) e [tests/test_remover_comentarios.py](tests/test_remover_comentarios.py), além do `Makefile`, `README.md` e notebook de estudos.
- **Como a equipe verificou e adaptou as sugestões:** compilação com avisos estritos (`-Wall -Wextra -Werror -pedantic -std=c11`), execução de sanitizadores (`-fsanitize=address,undefined`) em verificações direcionadas, decodificação independente sem acesso ao PGM original, conferência de SSE/PSNR e tamanho físico em disco nas 37 imagens oficiais e verificação de determinismo por SHA-256.
- **Exemplos de prompts utilizados:**
  - *"Leia o enunciado e o código antes de editar; confira o contrato binário entre encoder e decoder e faça uma mudança pequena de cada vez."* (registrado em [docs/equipe/SKILL.md](docs/equipe/SKILL.md))
  - *"Confira cada mudança com um exemplo pequeno calculável à mão em C, com vetores de bytes esperados e testes de truncamento, padding e estouro de orçamento."*
  - *"Verifique casos-limite de continuação de linha com barra invertida na ferramenta de remoção de comentários e crie testes de regressão."*

### Registro individual de Marcela

Nos registros das sessões, Marcela usou o **ChatGPT** como tutor técnico, para formular hipóteses, pedir revisão crítica e elaborar prompts de investigação; e o **Codex** para implementação experimental, execução de experimentos e testes, auditoria e refatoração. Os registros disponíveis não identificam modelo ou versão do Codex/ChatGPT; nenhuma versão é presumida.

Na Sessão 15, Marcela também simplificou o Makefile e validou a infraestrutura de compilação: regra genérica de objetos com dependências automáticas de cabeçalhos, aliases em português, saídas concisas com modo verboso opcional, benchmark/verificação compartilhados e limpeza restrita a artefatos conhecidos. A validação cobriu build incremental, mudança de cabeçalho em cópia isolada, testes C/Python, sanitizadores, benchmark oficial, CSV e hashes.

As contribuições de pesquisa registradas incluem: M01, viabilidade da seleção por lambda e regressões da heurística; M2, bancada e oráculo exato, auditoria adversarial da dominância de Pareto e campanha determinística; S1, simplificação experimental do seletor; sessões AMBTC, avaliação de bases residuais, tons/mapas/limiares, inconsistência metodológica S10/S11 e hipóteses para 40 dB. Os arquivos e resultados permanecem na branch experimental [`trabalho-final`](https://github.com/ccauepereira/compressor-pgm/tree/trabalho-final): [M01/M2/S1](https://github.com/ccauepereira/compressor-pgm/tree/trabalho-final/experimentos/marcela_volante_b), [relatório cumulativo AMBTC](https://github.com/ccauepereira/compressor-pgm/blob/trabalho-final/experimentos/ambtc_continuidade.md), [S09–S12 AMBTC](https://github.com/ccauepereira/compressor-pgm/tree/trabalho-final/experimentos/ambtc_s09) e [Operação 40 dB](https://github.com/ccauepereira/compressor-pgm/blob/trabalho-final/experimentos/ambtc_s12_operacao_40db/RELATORIO_OPERACAO_40DB.md), separados da versão de entrega.

**Resultados negativos e limites também fazem parte do registro:** a integração direta de Pareto foi rejeitada após regressões em imagens; a auditoria S11 encontrou limitação na cobertura da DP experimental, portanto não justifica rejeição geral de H1/H1T e não avaliou H2/H2T; H3 ainda carecia de validação pelo decoder, H4B aumentou custos nas variantes examinadas e a simulação a 2 bpp não é elegível para a Categoria B. O piloto H4A reportou ganho médio de 0,0151 dB, com risco computacional. Esses resultados são experimentais, não métricas da versão final.

A referência `12f6bae` contém o fluxo final de mapa compacto com resíduo; este registro não atribui individualmente a autoria dos módulos integrados sem evidência de revisão da equipe. Os patches experimentais M01/Pareto/H1/H2 e variantes AMBTC não são apresentados como código integrado.

Todo integrante da equipe é responsável pelo código entregue e deve saber explicar os módulos apresentados.

## 15. Limitações e validações pendentes

1. **Tempo de execução no computador do laboratório:** o limite de 60 segundos por imagem oficial precisa ser medido na máquina real do laboratório; medições locais (em máquina pessoal com GCC 13.3.0 e `-O2`) não substituem essa verificação.

2. **Política de `maxval` e LF final em imagens surpresa:** o leitor PGM trata `maxval` como limite superior permitido (conforme Netpbm e 29 imagens oficiais) e tolera um único LF final após o raster P5 (presente em 4 imagens oficiais). Confirmar com o professor para eventuais imagens surpresa.
3. **Inspeção visual do notebook:** confirmar a renderização visual de fórmulas LaTeX, tabelas e diagramas de [docs/estudo/notebook_estudos.ipynb](docs/estudo/notebook_estudos.ipynb) no Jupyter e no GitHub.
4. **Conferência final da equipe:** preencher a versão exata do compilador do laboratório nos cabeçalhos dos arquivos (atualmente marcados com `[CONFERIR NA ENTREGA]`), completar a lista de versões de ferramentas de IA e registrar a revisão humana final antes da entrega.
