# Compressor de Imagens em Tons de Cinza — AMBTC e VOLANTE

Projeto em C11 para o Trabalho Final de Laboratório de Programação (IFCE Maracanaú, prof. Daniel Ferreira). O compressor reduz o tamanho de imagens em tons de cinza no formato **PGM** usando **AMBTC** e a estratégia **VOLANTE** de alocação de bits.

## Equipe

| Integrante | Matrícula |
|---|---:|
| Ana Marcela Lucena Pontes | 20261045050426 |
| Bruno Vinicius Peregrino Bomfim | 20261045050043 |
| Ruan Fernandes Azevedo | 20261045050353 |
| Cauê Cavalcante Pereira | 20261045050612 |

---

## Objetivo e regra da Categoria B

O foco principal do projeto é a **Categoria B**:

- **Limite rígido de taxa:** cada imagem oficial comprimida deve ocupar **no máximo 1,0 bit por pixel (bpp)** considerando o arquivo físico completo em disco (cabeçalho, sinalização, dados dos blocos e preenchimento final do último byte).
- **Critério de qualidade:** entre as soluções que cumprem o teto de 1,0 bpp em todas as 39 imagens oficiais, vence a que atingir o **maior PSNR médio aritmético**.

Para uma imagem quadrada de lado $W$, o limite físico em bytes é exatamente $\lfloor W^2 / 8 \rfloor$ (por exemplo, 32.768 bytes para uma imagem 512×512).

---

## Conceitos principais

- **PGM (Portable GrayMap):** formato de imagem em tons de cinza com cabeçalho de largura, altura e intensidade máxima (`maxval` entre 1 e 255), seguido pelos pixels em texto (`P2`) ou binário (`P5`). O compressor aceita imagens quadradas de lado 128, 256, 512 ou 1024.
- **AMBTC (Absolute Moment Block Truncation Coding):** divide a imagem em blocos de 4×4 pixels e representa cada bloco por dois tons representativos e um mapa binário de 16 bits indicando qual tom ocupa cada pixel. Além da divisão clássica pela média, o codificador também implementa uma busca do corte de menor erro quadrático dentro de cada bloco.
- **Encoder (`./encoder`):** lê a imagem PGM original, escolhe a representação dos blocos e grava o arquivo comprimido.
- **Bitstream:** fluxo contínuo de bits gravado no arquivo comprimido (`.bin`). Contém o cabeçalho autossuficiente (assinatura, versão, dimensões, intensidade máxima) e os blocos codificados, permitindo a reconstrução sem acesso à imagem original.
- **Decoder (`./decoder`):** lê apenas o arquivo `.bin`, identifica automaticamente o formato pelo cabeçalho e gera a imagem PGM reconstruída.
- **Avaliador (`./avaliador`):** compara a imagem original, a imagem reconstruída e o tamanho físico do `.bin`, imprimindo as métricas no terminal e registrando uma linha em CSV.

### Fluxo de execução

```mermaid
flowchart LR
    ORIG["Imagem original (.pgm)"] --> ENC["encoder"]
    ENC --> BIN["Arquivo comprimido (.bin)"]
    BIN --> DEC["decoder"]
    DEC --> REC["Imagem reconstruída (.pgm)"]
    ORIG --> AVAL["avaliador"]
    REC --> AVAL
    BIN --> AVAL
    AVAL --> CSV["Métricas e resultados.csv"]
```

---

## Como o VOLANTE distribui o orçamento de bits (versão 1.0)

Com o limite de **1,0 bpp**, não há espaço para aplicar AMBTC detalhado em todos os blocos 4×4 da imagem. Na versão 1.0, o **VOLANTE** trata a imagem em **macroblocos de 8×8 pixels** e avalia quatro formas de representação por macrobloco:

1. **Econômica (1 tom):** um único tom para os 64 pixels (9 bits, ou 11 bits com escape quando o tom é 255). Serve como reserva segura inicial para garantir que o orçamento caiba.
2. **Mapa interpolado (4×4 → 8×8):** dois tons e uma grade binária reduzida 4×4 expandida para 8×8 por interpolação bilinear inteira reproduzida de forma idêntica no `decoder` (43 bits).
3. **Mapa completo (8×8):** dois tons e mapa binário completo de 64 bits (91 bits).
4. **Detalhada (quatro blocos AMBTC 4×4):** subdivide o macrobloco em quatro blocos 4×4 com busca de menor erro quadrático (65 a 125 bits).

A escolha dos modos combina **busca por penalidade (multiplicador λ) com garantia de viabilidade** (que mantém sempre uma seleção admissível dentro da folga de bits, inclusive quando muitos macroblocos são idênticos), preenchimento das sobras e ajustes locais. O codificador verifica o tamanho físico final em bytes antes de publicar o arquivo, garantindo **≤ 1,0 bpp** em todas as imagens válidas.

```mermaid
flowchart TD
    M["Macrobloco 8×8"] --> C["Avaliar 4 modos (1 tom, mapa interpolado, mapa 8×8, 4×4 AMBTC)"]
    C --> L["Busca λ com limite viável (mantém folga >= 0)"]
    L --> P["Preencher sobras de orçamento e ajustes locais"]
    P --> V["Conferir limite físico <= 1,0 bpp e gravar bitstream"]
```

---

## Estrutura do repositório

| Pasta / arquivo | Conteúdo |
|---|---|
| `apps/` | Programas principais: `encoder.c`, `decoder.c` e `avaliador.c`. |
| `include/` e `src/` | Interfaces e implementação modular em C11 (PGM, bitstream, AMBTC, formatos binários, VOLANTE e métricas). |
| `tests/` | Suítes automatizadas de teste em C e Python (unitárias, integração, reconstrução independente e preservação de `maxval`). |
| `docs/` | Documentação técnica, guia do desafio, auditoria de prontidão (`docs/auditoria_v1_0.md`) e materiais da equipe. |
| `experimentos/` | Estudos, lotes comparativos, análises de histogramas e propostas experimentais ainda fora do modo padrão. |
| `dados/` | Local para extrair as 39 imagens oficiais (`dados/oficiais/`, ignoradas no Git) e os 5 exemplos com ruído (`dados/exemplos/`). |
| `resultados/` | CSVs oficiais consolidados, metadados e manifesto SHA-256 dos artefatos gerados. |
| `scripts/` | Scripts auxiliares em Python para avaliação em lote e perfil estatístico dos conjuntos de imagens. |
| `Makefile` | Regras de compilação separada, testes, demonstração e avaliação em lote. |

---

## Dependências e comandos do Makefile

### Requisitos
- **Compilador C11 e Make:** `gcc` e `make` (Linux ou MinGW/MSYS2 no Windows).
- **Opcional:** `python3` (para as suítes auxiliares em Python e scripts em `scripts/`).

### Comandos principais

Na raiz do repositório:

```sh
make              # compila os executáveis ./encoder, ./decoder e ./avaliador
make check        # compila e executa todas as 13 suítes de teste em C (incluindo regressão de viabilidade)
make demo         # demonstra o VOLANTE v1.0 (<= 1,0 bpp) em 1 imagem
make benchmark    # avalia todas as imagens em dados/oficiais/ com o VOLANTE v1.0 em build/benchmark/
make clean        # remove executáveis, objetos e saídas temporárias de build/
make help         # lista todos os comandos disponíveis
```

Comandos auxiliares (fora do fluxo padrão):

```sh
make check-python       # executa as suítes de integração e lote em Python
make validar-imagens    # valida leitura PGM, reconstrução independente e maxval nas imagens em dados/
make check-mapa-parcial # executa os testes da bancada experimental de simulação em memória
```

### Exemplos concretos com as CLIs

Os programas **não sobrescrevem** arquivos de saída já existentes (proteção intencional contra perda acidental).

```sh
# 1. Modo oficial v1.0 da Categoria B — VOLANTE com mapas interpolados (<= 1,0 bpp)
./encoder dados/oficiais/house.pgm build/house.bin --formato v1
./decoder build/house.bin build/house_rec.pgm
./avaliador dados/oficiais/house.pgm build/house_rec.pgm build/house.bin \
  --parametros volante_v1_m01 --csv build/resultados_demo.csv

# 2. Modo anterior da Categoria B — VOLANTE 8x8 de dois modos (<= 1,0 bpp, referência)
./encoder dados/oficiais/house.pgm build/house_anterior.bin --formato v0 --volente guloso
./decoder build/house_anterior.bin build/house_anterior_rec.pgm

# 3. Modo AMBTC 4x4 compacto com busca de menor erro (Categoria A, <= 2,0 bpp)
./encoder dados/oficiais/house.pgm build/house_cat_a.bin --formato a1 --corte otimo
./decoder build/house_cat_a.bin build/house_cat_a_rec.pgm
```

*Nota sobre os identificadores de CLI:* nomes curtos como `a0`, `a1`, `v0` e `v1` em `--formato` são identificadores internos preservados temporariamente por compatibilidade com o cabeçalho do bitstream e com as suítes existentes. O `decoder` lê o formato automaticamente pelo cabeçalho e aceita apenas `--p2` ou `--p5` (padrão `P5`).

---

## Como usar o conjunto oficial e consultar os resultados

1. Extraia as **39 imagens PGM oficiais** diretamente em `dados/oficiais/` (os arquivos `.pgm` ficam fora do Git pelo `.gitignore`).
2. Opcionalmente, confira a integridade das 39 entradas com o manifesto SHA-256:
   ```sh
   (cd dados/oficiais && sha256sum -c ../../experimentos/a0/entradas.sha256)
   ```
3. Execute `make benchmark` para comprimir, decodificar e avaliar todas as 39 imagens com o **VOLANTE v1.0** (`--formato v1`), gerando o CSV por imagem em `build/benchmark/resultados.csv`.

### Resultados medidos com arquivos reais (39 imagens oficiais)

Todos os números abaixo vêm de execução real (`./encoder` → arquivo físico `.bin` em disco → `./decoder` → `./avaliador`), com entradas conferidas pelo manifesto SHA-256:

| Estratégia | Limite atendido | bpp máximo físico | PSNR médio (39 imagens) | Onde consultar o CSV | Situação |
|---|---|---:|---:|---|---|
| Base econômica 8×8 (1 tom por macrobloco) | 39/39 ≤ 1,0 bpp | 0,140869 | 22,817602 dB | `experimentos/b2_maratona/oficiais-resultados-base-b.csv` | Referência |
| VOLANTE 8×8 de dois modos (`--formato v0 --volente guloso`) | 39/39 ≤ 1,0 bpp | 1,000000 | 31,722597 dB | `experimentos/b2_maratona/oficiais-resultados-volente.csv` | Referência anterior |
| **VOLANTE v1.0 com mapas interpolados (`--formato v1`)** | **39/39 ≤ 1,0 bpp** | **1,000000** | **31,896792 dB** *(31,896791 dB pela média do CSV a 6 casas)* | `resultados/categoria_b/resultados.csv` | **Versão oficial 1.0** |
| Seletor guloso binário sobre mapas interpolados (`S1`) | 39/39 ≤ 1,0 bpp | 1,000000 | 31,956364 dB | `experimentos/marcela_volante_b/s1/resultados/oficiais_mediana.csv` | Próxima etapa (patch isolado) |
| AMBTC 4×4 compacto de menor erro (Categoria A) | 39/39 ≤ 2,0 bpp | 1,937744 | `inf` *(33,810045 dB nas 38 finitas)* | `resultados/categoria_a/resultados.csv` | Integrado (Cat. A) |

Os 39 bitstreams da versão oficial 1.0 totalizam **1.202.812 bytes**, respeitam `8 × bytes ≤ largura × altura` em 39/39 imagens e coincidem **39/39 por SHA-256** com a validação independente da equipe (`experimentos/marcela_volante_b/m2/resultados/oficiais_comparacao.csv`). Os 5 exemplos com ruído (`dados/exemplos/img01..05_Salt_Pepper.pgm`) são avaliados **separadamente** em `experimentos/b2_maratona/exemplos-resultados-volente.csv` e não entram na média oficial.

### Resultados de simulação em memória (não são compressão com arquivo real)

Os estudos abaixo **não gravam nem decodificam arquivos `.bin` físicos** para seus modos novos — servem apenas para orientar decisões futuras:

- `experimentos/b_mapa_parcial/oficiais.csv` (cenários **B a F**): estimam bits e reconstrução em memória para candidatos 4×4 de mapa parcial e 4 níveis. Apenas o cenário A dessa bancada usa arquivo real.
- `experimentos/marcela_volante_b/m2/resultados/campanha_100k_*`: 100.000 instâncias sintéticas pequenas de otimização de mochila em memória para comparar heurísticas contra oráculo exato.

---

## Métricas utilizadas

- **bpp (bits por pixel):** `8 × tamanho_em_bytes / (largura × altura)`. Usa o tamanho físico real do arquivo `.bin`, incluindo cabeçalho e preenchimento final.
- **MSE (Erro Quadrático Médio):** média dos quadrados das diferenças entre cada pixel original e reconstruído (`SSE / (largura × altura)`). Quanto menor, melhor.
- **PSNR (Peak Signal-to-Noise Ratio):** qualidade em decibéis definida por `10 × log10(255² / MSE)`, com pico fixo em 255 conforme o enunciado. Quanto maior o PSNR, mais fiel é a reconstrução; quando `MSE = 0`, o PSNR é infinito (`inf`).

---

## Limitações e pendências

O histórico da auditoria e da liberação da versão 1.0 está registrado em [docs/auditoria_v1_0.md](docs/auditoria_v1_0.md). Principais pontos ainda pendentes ou planejados para próximas etapas:

1. **Ambiente do laboratório e Windows:** os tempos de codificação medidos até agora são locais (muito abaixo de 1 s/imagem), mas ainda precisam ser confirmados no computador do laboratório (limite oficial de 60 s/imagem). A validação nativa em Windows também segue pendente.
2. **Confirmações com o professor:** política oficial para `PSNR = inf` na média, uso de pico fixo 255 quando `maxval < 255`, tratamento de `LF` final em arquivos `P5` e uso da interface adaptada de `pgm.c`.
3. **Versão de apresentação (§6):** antes da exibição dos fontes na apresentação, confirmar a retirada dos comentários do corpo do código mantendo apenas o cabeçalho de identificação da equipe.
4. **Próximas evoluções (fora da v1.0):** investigação do preenchimento guloso pós-λ e integração eventual do seletor binário `S1` (`experimentos/marcela_volante_b/s1/`).

---

## Declaração de uso de IA

A equipe utilizou ferramentas de IA generativa (Antigravity/Gemini, ChatGPT e Codex) como apoio técnico à implementação, auditoria de código, criação e execução de testes automatizados, organização de experimentos e redação de documentação. As decisões de arquitetura, critérios de aceitação, revisão de resultados e responsabilidade integral pelo código pertencem à equipe. Os registros detalhados por etapa e exemplos de prompts constam em [docs/equipe/SKILL.md](docs/equipe/SKILL.md) e nos relatórios de cada experimento (como [experimentos/marcela_volante_b/README.md](experimentos/marcela_volante_b/README.md)).

---

## Documentação complementar

- [Auditoria de prontidão para a versão 1.0 (GO/NO-GO)](docs/auditoria_v1_0.md)
- [Requisitos do trabalho](docs/desafio.md)
- [Arquitetura técnica e contratos binários](docs/arquitetura.md)
- [AMBTC 4×4 com o exemplo da Figura 3](docs/ambtc.md)
- [Módulo de bitstream](docs/bitstream.md) e [Módulo PGM](docs/pgm.md)
- [Validação independente de reconstrução e maxval](docs/bruno-reconstrucao-maxval.md)
- [Análise de histogramas das 39 imagens oficiais](experimentos/histogramas/docs/bruno-histogramas.md)
- [Relatório da maratona de testes do VOLANTE](experimentos/b2_maratona/resumo.md)
- [Investigação VOLANTE B (M01, M2 e S1)](experimentos/marcela_volante_b/RELATORIO_TECNICO.md)
