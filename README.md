# sensor-data — Compressor de Imagens PGM com AMBTC

Repositório oficial do trabalho final da disciplina (branch de desenvolvimento: `trabalho-final`; a branch `main` permanece reservada para a versão de apresentação).

O objetivo do projeto é implementar, em **C (C11)**, um compressor com perdas para imagens em tons de cinza no formato **PGM (Portable GrayMap)** utilizando **AMBTC (Absolute Moment Block Truncation Coding)**, composto por três executáveis principais e uma suíte de verificação em `tests/`.

O enunciado oficial do IFCE está em `trabalho_final.pdf`; a documentação técnica resume seus requisitos em [`docs/desafio.md`](docs/desafio.md).

## Equipe

| Integrante | Matrícula |
| :--- | :--- |
| Ana Marcela Lucena Pontes | `[PREENCHER]` |
| Bruno Vinicius Peregrino Bomfim | `[PREENCHER]` |
| Ruan Fernandes Azevedo | `[PREENCHER]` |
| Cauê Cavalcante Pereira | `[PREENCHER]` |

---

## Fluxo previsto do sistema

```text
imagem_original.pgm
        │
        ▼
    [ encoder ]  ──►  bitstream (.ambtc)
                            │
                            ▼
                      [ decoder ]  ──►  imagem_reconstruida.pgm
                                                │
imagem_original.pgm + bitstream + reconstruída  ▼
                                          [ avaliador ]  ──►  resultados.csv
```

1. **`encoder`** (`apps/encoder.c`): lê uma imagem `.pgm`, aplica a codificação AMBTC por blocos e grava o bitstream comprimido.
2. **`decoder`** (`apps/decoder.c`): lê o bitstream comprimido, valida cabeçalho/payload e reconstrói a imagem `.pgm`.
3. **`avaliador`** (`apps/avaliador.c`): compara a imagem original com a reconstruída e contabiliza o tamanho do bitstream, produzindo métricas (como BPP, razão de compressão, MSE e PSNR) para consolidação em `resultados.csv`.

---

## Status do projeto

### O que já funciona e compila hoje

Os módulos de **bitstream** (`include/bitstream.h`, `src/bitstream.c`, `tests/test_bitstream.c`), **PGM** (`include/pgm.h`, `src/pgm.c`, `tests/test_pgm.c`) e o núcleo **AMBTC de um bloco 4×4 em memória** (`include/ambtc.h`, `src/ambtc.c`, `tests/test_ambtc.c`) estão implementados com compilação separada:

- `make check-bitstream` — compila separadamente e executa a suíte de verificação de bits (MSB-first, padding, erros e contextos intercalados).
- `make check-pgm` — compila separadamente e executa a suíte unitária e negativa de leitura/escrita PGM (`P2` e `P5`).
- `make check-ambtc` — compila separadamente e executa a suíte determinística do bloco AMBTC 4×4 (Figura 3, uniformes, dois tons, arredondamento, extremos, argumentos inválidos e independência).
- `make all` — compila os binários de teste em `build/`.
- `make check` — executa todas as suítes ativas (`check-bitstream`, `check-pgm` e `check-ambtc`).

O código histórico de sensores permanece no commit `cdb55d4` da branch `fase-1.0-runtime-hardening`.

### Dados de entrada e reprodução dos testes

Os originais são dados locais e não são versionados. Obtenha os mesmos arquivos PGM no Dropbox da disciplina: `imagens_pgm.zip` (39 imagens oficiais) e `images.zip` (cinco exemplos com ruído). O `README.txt` distribuído com o material explica que as imagens vieram do volume Miscellaneous da USC SIPI, foram convertidas de TIFF para PGM P5 em tons de cinza e que alguns comentários foram inseridos manualmente. O volume público da SIPI é a origem TIFF, não substitui o ZIP PGM preparado pelo professor. `LerDiretorio.zip` inclui os mesmos cinco PGM de `images.zip` e fontes/binários de apoio; não extraia os exemplos dos dois pacotes para evitar duplicatas.

Nesta cópia, o ZIP oficial tem 9.836.330 bytes e os 39 PGMs extraídos somam 9.831.126 bytes. `images.zip` tem 721.906 bytes e seus cinco PGMs somam 721.028 bytes. Os tamanhos e a localização de distribuição não justificam incluir os originais no Git nesta etapa; a equipe deve obter o ZIP do Dropbox e manter os arquivos localmente. O `.gitignore` exclui somente os conteúdos de `dados/oficiais/` e `dados/exemplos/`, preservando os `.gitkeep`; fontes de teste e resultados de entrega continuam versionáveis.

Prepare os caminhos a partir da raiz do repositório (extraia apenas os PGMs):

```sh
mkdir -p dados/oficiais dados/exemplos dados/testes
mkdir -p saidas/bitstreams saidas/reconstruidas
unzip -j ~/Downloads/imagens_pgm.zip '*.pgm' -d dados/oficiais
unzip -j ~/Downloads/images.zip '*.pgm' -d dados/exemplos
find dados/oficiais -type f -name '*.pgm' | wc -l  # esperado: 39
find dados/exemplos -type f -name '*.pgm' | wc -l  # esperado: 5
make build/test_pgm
find dados/oficiais dados/exemplos -type f -name '*.pgm' -print0 | sort -z | xargs -0 ./build/test_pgm
```

O último comando valida formato P2/P5, dimensões, `maxval` e raster pelo módulo PGM; confira no relatório que cada arquivo foi lido e que `FALHAS=0`. Para preservar os originais, compare SHA-256 dos arquivos extraídos com os membros do ZIP ou recalcule-os antes e depois de rodar o teste. Nesta auditoria, os 39 oficiais e cinco exemplos passaram. Todos são P5 com `maxval=255`; os oficiais se distribuem em 14 imagens 256×256, 22 de 512×512 e 3 de 1024×1024. Quatro oficiais têm comentários no cabeçalho e um LF depois do raster; 29 têm maior pixel menor que 255, o que é válido porque `maxval` é o limite permitido. Os cinco exemplos também têm LF final; quatro têm comentários. O leitor PGM aceitou os casos sem alterar os bytes dos arquivos.

`saidas/bitstreams/`, `saidas/reconstruidas/` e `resultados.csv` são destinos futuros do encoder, decoder e avaliador. Os artefatos de entrega não são ignorados: quando gerados e revisados, podem ser incluídos no Git conforme o enunciado.

### O que ainda está planejado (pendente de implementação)

Os módulos `bitstream`, `pgm` e o núcleo `ambtc` para um bloco 4×4 já estão implementados e testados. Os demais componentes do compressor permanecem pendentes (detalhes em [`docs/arquitetura.md`](docs/arquitetura.md)):

- **Contrato binário e imagem completa:** formato do arquivo comprimido da imagem e processamento de todos os blocos da imagem.
- **Pontos de entrada (`apps/`):** `encoder.c`, `decoder.c`, `avaliador.c`.
- **Métricas (`include/metricas.h`, `src/metricas.c`):** cálculo de `MSE`, `PSNR`, `bpp` e geração de `resultados.csv`.
- **Testes (`tests/`):** testes unitários de métricas e testes ponta a ponta (`encoder → decoder → avaliador`).
- **Ideias futuras (ainda não implementadas nem medidas):** limiar de menor erro, quantização de tons e blocos adaptativos (categorias A e B) e filtro aprendido por imagem (registrados em `docs/arquitetura.md` e `docs/equipe/caue.md`, fora do núcleo básico e sem ganhos de PSNR ou bpp presumidos antes de medições reais).

---

## Estrutura do repositório

```text
apps/               # Pontos de entrada do trabalho final (encoder, decoder, avaliador - pendentes)
include/            # Headers públicos (bitstream.h, pgm.h e ambtc.h implementados; metricas.h pendente)
src/                # Implementações dos módulos (bitstream.c, pgm.c e ambtc.c implementados; demais pendentes)
tests/              # Suíte de testes do trabalho final (test_bitstream.c, test_pgm.c e test_ambtc.c implementados)
scripts/            # Scripts auxiliares de análise (perfil_datasets.py)
dados/              # Diretórios locais dos datasets (oficiais/ e exemplos/ ignorados no Git; .gitkeep versionados)
saidas/             # Destinos reservados para bitstreams e PGMs reconstruídos
docs/
  arquitetura.md    # Responsabilidades dos módulos, contratos e decisões técnicas
  ambtc.md          # Contrato, aritmética inteira, Figura 3 e testes do bloco AMBTC 4×4
  bitstream.md      # Contrato, estrutura e testes do módulo de bitstream
  pgm.md            # Contrato, política de validação e testes do módulo PGM
  desafio.md        # Resumo do enunciado oficial do trabalho final
  perfil/           # Método e CSVs leves do perfil exploratório dos datasets (oficiais e exemplos)
  equipe/
    SKILL.md        # Guia de uso de IA e prompt inicial para a equipe
    caue.md         # Auditoria, explicação passo a passo de bits e AMBTC, perfil e ideias futuras
Makefile            # Alvos do trabalho final (all, check-bitstream, check-pgm, check-ambtc, check, clean)
README.md           # Este documento
.gitignore          # Ignora binários de compilação, datasets locais e arquivos temporários
```

---

## Caminhos reservados para a entrega

Os caminhos abaixo ficam reservados para os artefatos de avaliação e entrega (ainda não gerados):

| Artefato | Caminho reservado | Descrição |
| :--- | :--- | :--- |
| Planilha de resultados | `resultados.csv` | Consolidação das métricas por imagem/configuração gerada pelo `avaliador`. |
| Bitstreams comprimidos | `saidas/bitstreams/` | Arquivos binários gerados pelo `encoder` (ex.: `saidas/bitstreams/<nome>.ambtc`). |
| Imagens reconstruídas | `saidas/reconstruidas/` | Imagens `.pgm` geradas pelo `decoder` (ex.: `saidas/reconstruidas/<nome>_rec.pgm`). |

Os executáveis produzidos na raiz, objetos e temporários são ignorados pelo `.gitignore`. Gere os novos executáveis de teste em `build/`. Bitstreams `.ambtc` e `.bin` em `saidas/bitstreams/`, PGMs em `saidas/reconstruidas/` e `resultados.csv` podem entrar na entrega.

---

## Documentação da equipe

- [`docs/desafio.md`](docs/desafio.md): resumo normativo do enunciado oficial do trabalho final (`trabalho_final.pdf`).
- [`docs/arquitetura.md`](docs/arquitetura.md): divisão modular, contratos a combinar pela equipe (começando pelo formato binário) e registro do filtro aprendido como experimento posterior.
- [`docs/ambtc.md`](docs/ambtc.md): documentação técnica do núcleo AMBTC para um bloco 4×4, aritmética inteira, mapa de bits, Figura 3 e casos testados.
- [`docs/perfil/README.md`](docs/perfil/README.md): método, resumos leves (`oficiais-perfil.csv` e `exemplos-perfil.csv`) e comando de reprodução do perfil exploratório dos datasets.
- [`docs/bitstream.md`](docs/bitstream.md): documentação técnica do módulo de bits adaptado do legado, structs, contratos e casos testados.
- [`docs/pgm.md`](docs/pgm.md): documentação técnica do módulo PGM (`P2`/`P5`), posse de memória, regras de validação e decisões pendentes.
- [`docs/equipe/SKILL.md`](docs/equipe/SKILL.md): boas práticas para uso assistido por IA no desenvolvimento em C e prompt inicial reutilizável.
- [`docs/equipe/caue.md`](docs/equipe/caue.md): auditoria do legado, explicações didáticas dos módulos de bits e AMBTC (Figura 3) e registro de ideias futuras.

### Comentários e versão de apresentação

Durante o desenvolvimento em `trabalho-final`, use comentários em português para explicar decisões que o código sozinho não deixa claras. Identifique o responsável quando isso ajudar a equipe a tirar dúvidas. Por exemplo, `// Cauê: junta os bits do mapa até formar um byte.`

Na versão de apresentação, retire os comentários do corpo dos fontes exibidos e mantenha o cabeçalho de identificação exigido na §6 do enunciado. Prepare essa versão separadamente em `main` quando o compressor estiver pronto. Revise o diff para confirmar que a retirada dos comentários preservou o código, recompile e repita os testes e a geração dos resultados usados na apresentação.

---

## Declaração de uso de IA

Nesta etapa de organização inicial da branch `trabalho-final`, foi utilizado assistente de IA (Antigravity) para:

1. Inspecionar o estado do repositório, branches e alvos existentes baseados em `fase-1.0-runtime-hardening`.
2. Mover o código legado e os benchmarks para `legacy/`, separando-os da estrutura limpa (`apps/`, `include/`, `src/`, `tests/`).
3. Atualizar o `Makefile` e o `.gitignore` para preservar os alvos legados funcionais e evitar rastreamento de binários e temporários.
4. Redigir a documentação inicial (`README.md`, `docs/arquitetura.md` e `docs/equipe/SKILL.md`).
5. Executar as suítes de verificação existentes (`make check-all`) após a reorganização para confirmar que nada foi quebrado.

### Etapa 2 — Adaptação do módulo de bitstream (em revisão pela equipe)

Na adaptação das primitivas de bits do legado para o compressor AMBTC, foi utilizado assistente de IA (Antigravity / Gemini) para:

1. Auditar `legacy/src/runtime/codificador/bit_writer.c`, `legacy/src/runtime/decodificador/bit_reader.c`, seus cabeçalhos (`writer.h`, `reader.h`) e os testes legados de primitivas e entradas hostis, confrontando com o enunciado oficial (`trabalho_final.pdf`).
2. Propor e implementar `include/bitstream.h` e `src/bitstream.c` com contextos explícitos (`EscritorBits` e `LeitorBits`), ordem MSB-first, preenchimento em zero, validação de largura/faixa (`0..32` bits) e separação entre erros de E/S, truncamento, padding e bytes extras.
3. Escrever a suíte unitária e negativa `tests/test_bitstream.c` com bytes calculados independentemente (`0xB8`, bloco AMBTC `C2 19 C7 11`, cruzamento de bytes, falhas e contextos intercalados) e configurar compilação separada (`make check-bitstream`) no `Makefile`.
4. Redigir `docs/bitstream.md` e atualizar `docs/arquitetura.md`, `docs/equipe/caue.md` e este `README.md`.

**Validação executada:** `make check-bitstream` (`187` verificações, `0` falhas), compilação estrita com `-Wconversion -Wshadow -fsanitize=address,undefined` (`0` avisos, `0` falhas) e regressão dos testes legados (`make check-runtime` e `testes_codec08`).

**Pendência de revisão humana:** a equipe deve revisar integralmente o diff de `include/bitstream.h`, `src/bitstream.c`, `tests/test_bitstream.c` e documentação, preencher os campos `[PREENCHER]` dos cabeçalhos obrigatórios e confirmar que todos os integrantes conseguem explicar o módulo antes do commit.

### Revisão e limpeza com Codex

Codex revisou o bitstream, reforçou a verificação de falhas de criação de arquivos temporários nos testes e atualizou Makefile e documentação para retirar a árvore de sensores. A equipe deve revisar os resultados e preencher os dados de identificação dos fontes.

### Módulo PGM (implementação e auditoria independente)

O exemplo do professor em `pgm.zip` inspirou a representação de dimensões e buffer linear; a leitura, escrita e validação foram reimplementadas do zero.

- **Implementação inicial (Codex):** criou `include/pgm.h`, `src/pgm.c`, `tests/test_pgm.c` e os alvos de compilação PGM no `Makefile`, validando a leitura dos 39 PGMs oficiais e dos cinco exemplos com ruído.
- **Auditoria independente e correções (Antigravity / Gemini):** auditou o código PGM em cópia temporária (`/tmp`) com sanitizers (`-fsanitize=address,undefined`) e testes extras sobre os 39 PGMs oficiais e os cinco exemplos, identificando e corrigindo: rejeição de bytes NUL (`0x00`) dentro de tokens do cabeçalho/amostras P2, códigos de erro específicos de overflow por campo (`PGM_DIMENSOES`, `PGM_MAXVAL`, `PGM_AMOSTRA`), encerramento de comentários em `CR` ou `LF`, quebra de linhas P2 em até 70 caracteres, remoção de arquivo parcial em erro de escrita, refatoração de `src/pgm.c` em funções auxiliares menores, ampliação de `tests/test_pgm.c`, consolidação do `Makefile` e criação de [`docs/pgm.md`](docs/pgm.md).

**Pendência de revisão humana:** a equipe deve revisar o código e os testes, preencher os cabeçalhos obrigatórios (§6 do PDF), confirmar com o professor a política de `maxval` e do `LF` final em `P5`, e remover comentários do corpo na versão de apresentação (`main`).

### Núcleo AMBTC para um bloco 4×4 (em revisão pela equipe)

Nesta etapa foi utilizado assistente de IA (**Antigravity / Gemini**) para:

1. Conferir o estado do repositório, os módulos existentes (`pgm` e `bitstream`) e os requisitos da Seção 2.1, Figura 3, Seção 5 e Seção 6 diretamente no PDF oficial `trabalho_final.pdf`.
2. Projetar e implementar o núcleo AMBTC básico de um bloco `4×4` em memória (`include/ambtc.h` e `src/ambtc.c`) com `BlocoAMBTC4x4`, `AmbtcErro` e funções `ambtc_codificar_bloco_4x4`, `ambtc_decodificar_bloco_4x4`, `ambtc_obter_bit_mapa_4x4` e `ambtc_mensagem_erro`, usando aritmética inteira (`16 * pixel >= soma` e arredondamento com empate `0,5` para cima), operações bit a bit reais (`<<`, `>>`, `&`, `|`) e tratamento do bloco uniforme sem divisão por zero.
3. Escrever a suíte determinística `tests/test_ambtc.c` (Figura 3, blocos uniformes, dois tons, pixel igual à média, grupos unitários, arredondamento, extremos `0`/`255`, argumentos inválidos e independência entre blocos) e integrar a compilação separada (`check-ambtc` e `check`) no `Makefile`.
4. Redigir `docs/ambtc.md` e atualizar `docs/equipe/caue.md`, `docs/arquitetura.md` e este `README.md`, registrando os nomes da equipe (com matrículas marcadas como `[PREENCHER]`) e mantendo as melhorias futuras fora do escopo desta etapa.

- **Exemplo de prompt utilizado:** *"Verifique o estado do Git, leia a documentação e o PDF oficial do trabalho final e implemente apenas o núcleo AMBTC básico para um bloco 4×4 em `include/ambtc.h`, `src/ambtc.c` e `tests/test_ambtc.c`, usando aritmética inteira (`16 * pixel >= soma`), mapa de 16 bits com o primeiro pixel no bit 15, arredondamento com empate 0,5 para cima e tratamento do bloco uniforme sem divisão por zero; valide com a Figura 3, casos de borda, `make check`, `-Wconversion -Wshadow` e sanitizers, e documente o módulo."*
- **Validação executada:** `make check-ambtc` (`119` verificações, `0` falhas), `make -B check` (`BITSTREAM: 202/0`, `PGM: 87/0`, `AMBTC: 119/0`), compilação separada com `-Wall -Wextra -pedantic -std=c11 -Wconversion -Wsign-conversion -Wshadow -Werror` (`0` avisos) e execução com `-fsanitize=address,undefined` (`119` verificações, `0` falhas, `0` erros de sanitizer).
- **Pendência de revisão humana:** Ana Marcela, Bruno, Ruan e Cauê devem revisar o diff completo de `include/ambtc.h`, `src/ambtc.c`, `tests/test_ambtc.c`, `Makefile` e documentação, preencher todas as matrículas `[PREENCHER]` (inclusive atualizar nomes/matrículas nos cabeçalhos dos módulos anteriores `bitstream` e `pgm`), conferir que todos conseguem explicar o cálculo da Figura 3 e a aritmética inteira sem consultar comentários, e remover comentários do corpo dos arquivos exibidos na apresentação (`main`).

### Revisão integrada, restauração de `tests/test_pgm.c` e preservação do perfil dos datasets

Nesta rodada de consolidação na branch `trabalho-final`, o assistente de IA (**Antigravity / Gemini**) foi utilizado para:

1. Inspecionar o estado do checkout e detectar uma regressão local em `tests/test_pgm.c` (sobrescrito por uma versão antiga de 66 linhas), fazer backup em diretório temporário fora do repositório, restaurar a suíte completa de `6409529` e incorporar o caso útil de `P2` encerrando diretamente no último dígito antes de `EOF` (`89` verificações, `0` falhas).
2. Preservar o script reproduzível do perfil em [`scripts/perfil_datasets.py`](scripts/perfil_datasets.py) (tornando opcional o diretório de ZIPs para conferência) e os dois CSVs leves em [`docs/perfil/oficiais-perfil.csv`](docs/perfil/oficiais-perfil.csv) e [`docs/perfil/exemplos-perfil.csv`](docs/perfil/exemplos-perfil.csv), sem incluir imagens, ZIPs, histogramas volumosos nem logs com caminhos pessoais.
3. Reexecutar o perfil sobre `dados/oficiais/` e `dados/exemplos/`, confirmando correspondência byte a byte com os arquivos de referência da execução anterior, documentar o método e os limites de interpretação em [`docs/perfil/README.md`](docs/perfil/README.md) e atualizar [`docs/equipe/caue.md`](docs/equipe/caue.md), [`docs/ambtc.md`](docs/ambtc.md) e este `README.md`.
4. Executar todas as suítes (`make check-bitstream`, `make check-pgm`, `make check-ambtc`, `make check`), a validação em lote dos 44 PGMs locais e `git diff --check`, preparando o commit local para revisão humana.
