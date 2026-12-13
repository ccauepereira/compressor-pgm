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

## Como o VOLANTE distribui o orçamento de bits

Com o limite de **1,0 bpp**, não há espaço para aplicar AMBTC detalhado em todos os blocos 4×4 da imagem. O **VOLANTE** trata a imagem em **macroblocos de 8×8 pixels** e decide onde gastar os bits disponíveis:

1. **Reserva segura inicial:** todos os macroblocos começam com a representação econômica de 1 único tom (9 bits por macrobloco, somados ao cabeçalho do arquivo).
2. **Cálculo de ganho por bit:** para cada macrobloco, o codificador mede a versão detalhada (quatro blocos AMBTC 4×4 com busca de menor erro), calcula quanto erro quadrático ela elimina e quantos bits adicionais exige.
3. **Alocação sob orçamento:** os macroblocos são ordenados pela razão `ganho de erro / bits adicionais` (em aritmética inteira exata). O seletor promove os mais vantajosos enquanto couberem na folga total de bits, garantindo que o arquivo final respeite o teto físico de 1,0 bpp.

```mermaid
flowchart TD
    M["Macrobloco 8×8"] --> E["Opção econômica (1 tom, 9 bits)"]
    M --> D["Opção detalhada (4 blocos AMBTC 4×4)"]
    E --> R["Calcular redução de erro por bit extra"]
    D --> R
    R --> O["Ordenar macroblocos por prioridade"]
    O --> C{"Cabe na folga restante?"}
    C -- "Sim" --> P["Promover para detalhado"]
    C -- "Não" --> K["Manter econômico e testar o próximo"]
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
make check        # compila e executa todas as 12 suítes de teste em C
make demo         # demonstra compressão, decodificação e avaliação em 1 imagem
make benchmark    # avalia todas as imagens em dados/oficiais/ e salva o CSV em build/benchmark/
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
# 1. Modo VOLANTE estável da Categoria B (<= 1,0 bpp)
./encoder dados/oficiais/house.pgm build/house.bin --formato v0 --volente guloso
./decoder build/house.bin build/house_rec.pgm
./avaliador dados/oficiais/house.pgm build/house_rec.pgm build/house.bin \
  --parametros volante_categoria_b --csv build/resultados_demo.csv

# 2. Modo AMBTC 4x4 compacto com busca de menor erro (Categoria A, <= 2,0 bpp)
./encoder dados/oficiais/house.pgm build/house_cat_a.bin --formato a1 --corte otimo
./decoder build/house_cat_a.bin build/house_cat_a_rec.pgm

# 3. Modo experimental com mapas interpolados 4x4->8x8 (em análise — ver Limitações)
./encoder dados/oficiais/house.pgm build/house_exp.bin --formato v1
./decoder build/house_exp.bin build/house_exp_rec.pgm
```

*Nota sobre os identificadores de CLI:* nomes curtos como `a0`, `a1`, `v0` e `v1` em `--formato` são identificadores internos preservados temporariamente por compatibilidade com o cabeçalho do bitstream e com as suítes existentes. O `decoder` lê o formato automaticamente pelo cabeçalho e aceita apenas `--p2` ou `--p5` (padrão `P5`).

---

## Como usar o conjunto oficial e consultar os resultados

1. Extraia as **39 imagens PGM oficiais** diretamente em `dados/oficiais/` (os arquivos `.pgm` ficam fora do Git pelo `.gitignore`).
2. Opcionalmente, confira a integridade das 39 entradas com o manifesto SHA-256:
   ```sh
   (cd dados/oficiais && sha256sum -c ../../experimentos/a0/entradas.sha256)
   ```
3. Execute `make benchmark` para comprimir, decodificar e avaliar todas as 39 imagens com o modo VOLANTE estável, gerando o CSV por imagem em `build/benchmark/resultados.csv`.

### Resultados medidos com arquivos reais (39 imagens oficiais)

Todos os números abaixo vêm de execução real (`./encoder` → arquivo físico `.bin` em disco → `./decoder` → `./avaliador`), com entradas conferidas pelo manifesto SHA-256:

| Estratégia | Limite atendido | bpp máximo físico | PSNR médio (39 imagens) | Onde consultar o CSV | Situação |
|---|---|---:|---:|---|---|
| Base econômica 8×8 (1 tom por macrobloco) | 39/39 ≤ 1,0 bpp | 0,140869 | 22,817602 dB | `experimentos/b2_maratona/oficiais-resultados-base-b.csv` | Integrado |
| **VOLANTE 8×8 estável** (`--formato v0 --volente guloso`) | **39/39 ≤ 1,0 bpp** | **1,000000** | **31,722597 dB** | `resultados/categoria_b/resultados.csv` | **Integrado e estável** |
| VOLANTE com mapas interpolados (`--formato v1`) | 39/39 ≤ 1,0 bpp | 1,000000 | 31,896792 dB | `experimentos/marcela_volante_b/m2/resultados/oficiais_comparacao.csv` | Integrado, mas com pendência aberta (`DIV-001`) |
| Seletor guloso binário sobre mapas interpolados (`S1`) | 39/39 ≤ 1,0 bpp | 1,000000 | 31,956364 dB | `experimentos/marcela_volante_b/s1/resultados/oficiais_mediana.csv` | Experimental em patch isolado (não integrado) |
| AMBTC 4×4 compacto de menor erro (Categoria A) | 39/39 ≤ 2,0 bpp | 1,937744 | `inf` *(33,810045 dB nas 38 finitas)* | `resultados/categoria_a/resultados.csv` | Integrado (referência Cat. A) |

Os 5 exemplos com ruído (`dados/exemplos/img01..05_Salt_Pepper.pgm`) são avaliados **separadamente** em `experimentos/b2_maratona/exemplos-resultados-volente.csv` (5/5 ≤ 1,0 bpp, PSNR médio de 21,818524 dB) e não entram na média oficial.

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

## Limitações e o que ainda está em análise

O relatório detalhado de auditoria e a recomendação **NO-GO** atual para a versão 1.0 estão em [docs/auditoria_v1_0.md](docs/auditoria_v1_0.md). Principais pontos em aberto:

1. **Pendência de código no modo experimental com mapas interpolados (`DIV-001`):** em `src/formato_v1.c`, a busca por penalidade `λ` pode ultrapassar a folga de bits quando muitos macroblocos são idênticos, fazendo `--formato v1` abortar sem gerar arquivo. Há correções experimentais (`M01` e `S1`) em `experimentos/marcela_volante_b/`, ainda pendentes de decisão da equipe.
2. **Definição do algoritmo oficial da Categoria B:** a equipe ainda decidirá entre manter o VOLANTE 8×8 estável (`31,72 dB`), corrigir o modo com mapas interpolados (`31,90 dB`) ou adotar o seletor binário `S1` (`31,96 dB`).
3. **Cabeçalhos de identificação pendentes (§6):** os arquivos adicionados pelo modo experimental (`formato_v1.*`, `interpolacao_mapa.*`, `test_v1.c`) ainda contêm `Matricula: [PREENCHER]`, e as suítes `test_reconstrucao_v0.c` e `test_maxval.c` ainda precisam do cabeçalho padrão.
4. **Ambiente de laboratório e regras de borda:** os tempos medidos até agora são locais (máximo de ~0,29 s no VOLANTE estável), mas ainda precisam ser confirmados no computador do laboratório (limite de 60 s/imagem). Também seguem pendentes a validação nativa em Windows e a confirmação com o professor sobre `PSNR = inf`, pico 255 para `maxval < 255` e `LF` final em `P5`.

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
