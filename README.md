# sensor-data — Compressor de Imagens PGM com AMBTC

Repositório oficial do trabalho final da disciplina (branch de desenvolvimento: `trabalho-final`; a branch `main` permanece reservada para a versão de apresentação).

O objetivo do projeto é implementar, em **C (C11)**, um compressor com perdas para imagens em tons de cinza no formato **PGM (Portable GrayMap)** utilizando **AMBTC (Absolute Moment Block Truncation Coding)**, composto por três executáveis principais e uma suíte de verificação em `tests/`.

O enunciado oficial do IFCE está em `trabalho_final.pdf`; a documentação técnica resume seus requisitos em [`docs/desafio.md`](docs/desafio.md).

## Equipe

| Integrante | Matrícula |
| :--- | :--- |
| Ana Marcela Lucena Pontes | 20261045050426 |
| Bruno Vinicius Peregrino Bomfim | 20261045050043 |
| Ruan Fernandes Azevedo | 20261045050353 |
| Cauê Cavalcante Pereira | 20261045050612 |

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

Os módulos **bitstream** (`include/bitstream.h`, `src/bitstream.c`, `tests/test_bitstream.c`), **PGM** (`include/pgm.h`, `src/pgm.c`, `tests/test_pgm.c`), **AMBTC 4×4** (`include/ambtc.h`, `src/ambtc.c`, `tests/test_ambtc.c`), a **referência A0** (`include/formato_a0.h`, `src/formato_a0.c`, `apps/encoder.c`, `apps/decoder.c`, `tests/test_a0.c`), o **formato experimental A1 ("bit fantasma")** (`include/formato_a1.h`, `src/formato_a1.c`, `tests/test_a1.c`) e o módulo de **métricas/avaliador** (`include/metricas.h`, `src/metricas.c`, `apps/avaliador.c`, `tests/test_metricas.c`) estão implementados com compilação separada:

- `make encoder decoder avaliador` — compila separadamente e gera os executáveis `./encoder`, `./decoder` e `./avaliador` na raiz.
- `make check-bitstream` — compila separadamente e executa a suíte de verificação de bits (MSB-first, padding, erros e contextos intercalados).
- `make check-pgm` — compila separadamente e executa a suíte unitária e negativa de leitura/escrita PGM (`P2` e `P5`).
- `make check-ambtc` — compila separadamente e executa a suíte determinística do bloco AMBTC 4×4 (Figura 3, uniformes, dois tons, arredondamento, extremos, argumentos inválidos e independência).
- `make check-a0` — compila `./encoder`, `./decoder` e executa a suíte de formato A0 e ponta a ponta (Figura 3 `C2 19 C7 11`, `128×128`, `1024×1024` com `65.536` blocos, `P2`/`P5`, `maxval` customizado, blocos uniformes, arquivos inválidos e proteção de arquivos).
- `make check-a1` — compila `./encoder`, `./decoder` e executa a suíte do formato experimental A1 (cabeçalhos versão `2`, vetores independentes de payload, padding, forma não canônica, despacho automático A0/A1 no `decoder` e imagem sintética `128×128`).
- `make check-a2` — compila `./encoder`, `./decoder`, `./avaliador` e executa a suíte da estratégia A2 (corte ótimo de menor erro SSE no formato A1, vetores unitários, oráculo exaustivo, duas imagens sintéticas `128×128` e regressões de CLI).
- `make check-v0` — testa os dois modos do formato V0 e o fluxo Base B com imagens sintéticas.
- `make check-volente` — testa candidatos, orçamento da Categoria B, desempates e o oráculo exato pequeno do seletor guloso.
- `make bancada-mapa-parcial` e `make check-mapa-parcial` — compilam e verificam a [simulação de candidatos experimentais 4×4 da Categoria B](experimentos/b_mapa_parcial/README.md).
- `make check-metricas` — compila `./encoder`, `./decoder`, `./avaliador` e executa a suíte numérica, de CSV, de erros e de ponta a ponta.
- `make all` — compila `encoder`, `decoder`, `avaliador` e todos os binários de teste em `build/`.
- `make check` — executa todas as suítes ativas (`check-bitstream`, `check-pgm`, `check-ambtc`, `check-a0`, `check-a1`, `check-a2`, `check-v0`, `check-volente` e `check-metricas`).

#### Como executar A0, A1, A2 e V0

```sh
make encoder decoder avaliador
./encoder entrada.pgm saida.bin                               # padrao A0 (versao 1)
./encoder entrada.pgm saida-a1.bin --formato a1               # formato A1 (versao 2, corte pela media)
./encoder entrada.pgm saida-a2.bin --formato a1 --corte otimo # estrategia A2 no formato A1 (corte otimo SSE)
./encoder entrada.pgm saida-v0.bin --formato v0              # Base B: um tom por macrobloco 8x8
./encoder entrada.pgm saida-volente.bin --formato v0 --volente guloso # seleção gulosa sob orçamento B
./decoder saida-v0.bin rec-v0.pgm                            # o mesmo decoder identifica A0, A1/A2 e V0
./avaliador entrada.pgm rec-v0.pgm saida-v0.bin --parametros variante=V0-Base-B --csv base-b.csv
./decoder saida.bin reconstruida.pgm                          # P5 padrao
./decoder saida-a2.bin rec-p2.pgm --p2                        # identifica A1/A2 automaticamente e grava P2
./avaliador entrada.pgm reconstruida.pgm saida.bin
./avaliador entrada.pgm reconstruida.pgm saida.bin --parametros 'versao=A0;bloco=4' --csv saida.csv
```

> **Dica de shell:** ao usar `;` dentro de `--parametros`, coloque o valor entre aspas simples ou duplas (ex.: `'versao=A0;bloco=4'`), para que o shell não interprete `;` como separador de comandos.

**Política do avaliador, métricas e CSV:**
- **Fórmulas (PDF §2.2):** `MSE = SSE / (W * H)` com `SSE` acumulado em `uint64_t` (suportando `68.183.654.400` em `1024×1024`; o GCC 13.3/Linux x86_64 verificado usa `double` com radix 2 e 53 bits de precisão e representa esse SSE exatamente), `PSNR = 10 * log10(255² / MSE)` com pico fixo `255`, e `bpp = 8 * bytes / (W * H)` medindo os bytes físicos completos do arquivo binário em C11 padrão via `fread` (sem `stat()` nem `fseek`/`ftell`; comportamento em diretórios depende do sistema operacional).
- **`MSE == 0` e `maxval`:** `MSE == 0` é tratado antes de qualquer divisão (`psnr_infinito = true`, exibindo infinito no terminal e gravando `inf` provisoriamente no CSV — a compatibilidade com a planilha e o cálculo da média com infinito aguardam confirmação com o professor). Como decisão inicial isolada da equipe, o avaliador exige `maxval` igual entre original e reconstruída e mantém pico `255` na fórmula (pontos a confirmar com o professor).
- **Taxa e domínio:** o cálculo aceita de 1 até `UINT64_MAX/8` bytes. A multiplicação inteira por 8 é verificada antes da conversão para `double`. Para contagens muito grandes, a conversão pode arredondar. Para categorias, compare bytes inteiros com `floor(W * H / 4)` (A) ou `floor(W * H / 8)` (B), independentemente da precisão exibida.
- **CSV:** o padrão é `resultados.csv`. Use `--csv` para isolar uma rodada. O cabeçalho segue a §3.3. As linhas usam ponto decimal, 6 casas para bpp e PSNR e 4 para MSE. O nome é o basename da entrada, e `--parametros` usa `nao_informado` por padrão. Os campos de texto rejeitam vazio, vírgula, aspas, CR e LF.
- **Atualização do CSV:** um CSV novo é criado exclusivamente com `wbx`. Um CSV existente é lido e escrito pelo mesmo fluxo. Arquivo vazio, cabeçalho incompatível ou registro com campos vazios, contagem diferente de 8 ou sem LF é rejeitado. A validação é estrutural. Execute uma instância por CSV de cada vez. C11 não garante bloqueio nem rollback: em falha de E/S, a CLI retorna erro e o arquivo pode ter ficado parcial ou até conter a linha completa. A CLI não remove o CSV. Confira o arquivo antes de repetir a execução.
- **Independência e proteção de entradas:** comparar um PGM consigo mesmo é permitido. A CLI rejeita caminhos textualmente iguais para CSV e entradas e rejeita como binário um arquivo que comece com o cabeçalho do CSV de resultados. Isso protege o caso em que um CSV existente é passado como binário e também como saída por um alias. C padrão não identifica aliases arbitrários nem garante segurança se outro processo trocar arquivos durante a execução. Use entradas estáveis e um CSV exclusivo da rodada. Medir bytes não valida o formato A0 nem demonstra que o PGM veio do binário. A rotina futura deve executar o decoder independente e controlar o caminho da reconstrução.

**Arquivos de saída.** Escolha um caminho novo a cada execução. As CLIs validam a entrada antes de criar o temporário. A abertura exclusiva `wbx` (C11) cria o temporário no diretório do destino, e o programa grava pelo próprio fluxo aberto. Após verificar a escrita e o fechamento, a CLI reserva o destino também com `wbx` e publica com `rename()`. Um destino existente é recusado, inclusive se for outro caminho para a entrada.

No Linux testado, `rename()` substitui a reserva vazia pelo resultado. A reserva pode ficar brevemente visível, e uma interrupção abrupta pode deixar arquivos da execução. Em plataformas que recusam `rename()` para um destino existente, a publicação pode falhar. O programa tenta remover os arquivos que criou quando detecta falha. Use um diretório sob controle da equipe. C padrão não oferece as operações necessárias para garantir a identidade de um caminho se outro processo renomear ou trocar entradas naquele diretório. Nomes que excedam o limite do sistema após acrescentar o sufixo do temporário falham sem truncamento.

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

### Linha de base A0, formato A1 e próximas fases

A referência A0 (`encoder`, `decoder` e `avaliador`) e a variante experimental A1 ("bit fantasma", selecionável por `--formato a1` no `encoder` e detectada automaticamente no `decoder`) estão implementadas e testadas (detalhes em [`docs/arquitetura.md`](docs/arquitetura.md)):

- **Fase 2.3 — Linha de base A0 nas 39 imagens oficiais (concluída):** a rodada verificada, com os artefatos leves em [`experimentos/a0/`](experimentos/a0/), está fora dos limites de taxa das duas categorias (`2,000244` bpp máximo pelo cabeçalho). Consulte os [resultados consolidados e comandos de reprodução](docs/arquitetura.md#27-linha-de-base-a0--fase-23).
- **Formato A1 ("bit fantasma"):** armazena blocos de um tom em 16 bits e blocos de dois tons em 31 bits. Na comparação oficial, preservou largura, altura, `maxval` e os 9.830.400 pixels reconstruídos pela A0. Os CSVs, tempos e metadados estão em [`experimentos/a1/`](experimentos/a1/). Veja os [comandos de reprodução](docs/arquitetura.md#34-comparação-a0a1-nas-39-imagens-oficiais).
- **Fase 4.1 — Estratégia A2:** corte ótimo de menor erro SSE implementado e testado em vetores, oráculo e imagens sintéticas. A2 escolhe os tons e o mapa de cada bloco `4×4` no encoder (`--formato a1 --corte otimo`), reutilizando o formato binário A1 (versão 2) e o mesmo `decoder`.
- **Fase 4.2 — Comparação A1 × A2 nas 39 imagens oficiais:** concluída e registrada em [`experimentos/a2/`](experimentos/a2/) e em [`docs/arquitetura.md`](docs/arquitetura.md#36-comparação-a1a2-nas-39-imagens-oficiais). A2 reduziu o SSE agregado em 12,947641%, sem piorar blocos ou alterar bytes por imagem; todas as 39 imagens ficaram no teto A. `ruler.512.pgm` teve PSNR `inf` nos dois modos.
- **V0 e B2.1 do VOLENTE BTV:** `--formato v0` produz a Base B; `--formato v0 --volente guloso` escolhe entre modo seguro e quatro quadrantes AMBTC A2 sob o orçamento inteiro. A bancada sintética 128×128 reduziu SSE de 94.400 para 0, com 290→297 bytes. Em uma bancada de seleção, o guloso escolheu ganho 230.400, enquanto enumeração exata encontrou ganho 345.600 — o seletor é determinístico, mas não garante ótimo inteiro. Nenhum resultado das 39 imagens foi produzido nesta etapa. Consulte o [contrato V0 e o VOLENTE](docs/arquitetura.md#37-formato-v0-e-base-b).
- **Próximos experimentos:** lote oficial da Categoria B, quantização de tons, entropia e filtro aprendido.

| Evolução | Bytes totais | bpp máximo no CSV | Imagens no teto A | Imagens no teto B |
|---|---:|---:|---:|---:|
| A0 — AMBTC pela média, 32 bits por bloco | 2.457.678 | 2,000244 | 0/39 | 0/39 |
| A1 — mesmo AMBTC, com mapa abreviado ou omitido | 2.327.532 | 1,937744 | 39/39 | 0/39 |
| A2 — corte ótimo SSE, formato A1 | 2.327.532 | 1,937744 | 39/39 | 0/39 |

A1 e A2 tiveram média matemática de PSNR +∞ porque `ruler.512.pgm` foi reconstruída exatamente. A média auxiliar das 38 imagens finitas foi 33,159909 dB em A1 e 33,810045 dB em A2; não substitui a média oficial que inclui o infinito. Ambas ficaram no teto A em 39/39 imagens. A regra de registro do infinito ainda depende de confirmação com Daniel, e o tempo deve ser medido no computador do laboratório.

---

## Estrutura do repositório

```text
apps/               # Pontos de entrada (encoder.c com A0/A1/A2/V0, decoder.c auto A0/A1/V0 e avaliador.c)
include/            # Headers públicos (inclui formato_v0.h e volente_btv.h)
src/                # Implementações (inclui formato_v0.c e volente_btv.c)
tests/              # Suítes C, inclusive test_v0.c e test_volente_btv.c, mais o lote Python
scripts/            # Scripts auxiliares de perfil e avaliação em lote
experimentos/a0/    # CSVs, manifesto e procedência da linha de base A0
experimentos/a1/    # CSVs, comparação A0/A1, tempos e procedência da Fase 3.2
experimentos/a2/    # CSVs, comparação A1/A2, tempos e procedência da Fase 4.2
dados/              # Diretórios locais dos datasets (oficiais/ e exemplos/ ignorados no Git; .gitkeep versionados)
saidas/             # Destinos reservados para bitstreams e PGMs reconstruídos
docs/
  arquitetura.md    # Responsabilidades dos módulos, contratos A0/A1/A2/V0 e decisões técnicas
  ambtc.md          # Contrato, aritmética inteira, Figura 3, corte ótimo A2 e testes do bloco AMBTC 4×4
  bitstream.md      # Contrato, estrutura e testes do módulo de bitstream
  pgm.md            # Contrato, adaptação da interface do professor, portabilidade e testes do módulo PGM
  desafio.md        # Resumo do enunciado oficial do trabalho final
  perfil/           # Método e CSVs leves do perfil exploratório dos datasets (oficiais e exemplos)
  equipe/
    SKILL.md        # Guia de uso de IA e prompt inicial para a equipe
    bruno.md        # Guia pessoal da frente PGM e imagens
    caue.md         # Auditoria, explicações didáticas (bits, AMBTC, A0, A1 e avaliador), perfil e ideias futuras
    fernandes.md    # Guia pessoal da frente decoder e avaliador
    ideias_volante_btv.md # Proposta de divisão da equipe, Categoria B, VOLENTE BTV e catálogo de ideias
    marcela.md      # Guia pessoal da frente AMBTC e encoder
  referencias/
    codigo-professor/ # Cópias originais sem alteração de PGM, listagem e temporização (fora do build; o módulo PGM ativo em src/pgm.c foi adaptado)
Makefile            # Alvos do trabalho final (all, encoder, decoder, avaliador, check-*, check, clean)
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
- [`docs/equipe/bruno.md`](docs/equipe/bruno.md): guia pessoal da frente PGM e imagens.
- [`docs/equipe/caue.md`](docs/equipe/caue.md): auditoria do legado, explicações didáticas dos módulos de bits, AMBTC (Figura 3), A0, A1 e avaliador, e registro de ideias futuras.
- [`docs/equipe/fernandes.md`](docs/equipe/fernandes.md): guia pessoal da frente decoder e avaliador.
- [`docs/equipe/ideias_volante_btv.md`](docs/equipe/ideias_volante_btv.md): proposta de alinhamento da equipe, Categoria B (V0), VOLENTE BTV e catálogo de ideias futuras.
- [`docs/equipe/marcela.md`](docs/equipe/marcela.md): guia pessoal da frente AMBTC e encoder.

### Comentários e versão de apresentação

Durante o desenvolvimento em `trabalho-final`, use comentários em português para explicar decisões que o código sozinho não deixa claras. Identifique o responsável quando isso ajudar a equipe a tirar dúvidas. Por exemplo, `// Cauê: junta os bits do mapa até formar um byte.`

Na versão de apresentação, retire os comentários do corpo dos fontes exibidos e mantenha o cabeçalho de identificação exigido na §6 do enunciado. Prepare essa versão separadamente em `main` quando o compressor estiver pronto. Revise o diff para confirmar que a retirada dos comentários preservou o código, recompile e repita os testes e a geração dos resultados usados na apresentação.

---

## Declaração de uso de IA

Na Sessão 01 da frente VOLANTE, o **ChatGPT (GPT-6.2)** auxiliou no planejamento das tarefas, na elaboração dos prompts, na fundamentação matemática, na orientação didática e na revisão técnica independente assistida por IA. O **Codex** inspecionou o repositório local, elaborou a documentação, conferiu as fórmulas e executou os testes focados em build isolado. A revisão técnica assistida conferiu as fórmulas, os contraexemplos e os contratos no código de `da4f813`. A revisão humana aguarda confirmação, e a validação nas 39 imagens oficiais continua pendente. O registro detalha os prompts, os arquivos afetados e as verificações executadas. [Registro da Sessão 01](experimentos/marcela_volante_b/README.md#declaração-de-uso-de-ia)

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

### Fase 2.1 — Referência A0 (`encoder` e `decoder`, em revisão pela equipe)

Nesta rodada, o assistente de IA (**Antigravity / Gemini**) foi utilizado para:

1. Conferir o contrato binário A0 em `docs/arquitetura.md` (redigido anteriormente com auxílio do Codex), as alterações locais em `include/ambtc.h` e `include/bitstream.h`, os módulos existentes e o PDF oficial `trabalho_final.pdf`.
2. Implementar a camada de arquivo A0 ([`include/formato_a0.h`](include/formato_a0.h) e [`src/formato_a0.c`](src/formato_a0.c)) e os executáveis independentes [`apps/encoder.c`](apps/encoder.c) e [`apps/decoder.c`](apps/decoder.c) (com P5 padrão, opção `--p2`, validação integral antes de abrir o destino, rejeição de caminhos textualmente iguais e publicação via temporário próprio).
3. Implementar a suíte determinística [`tests/test_a0.c`](tests/test_a0.c) (`243` verificações cobrindo Figura 3 `C2 19 C7 11`, `128×128`, `1024×1024` com `65.536` blocos, `P2`/`P5`, `maxval` `180`, blocos uniformes canônicos, arquivos/argumentos inválidos e proteção de arquivos), integrar os alvos `encoder`, `decoder` e `check-a0` no `Makefile` e atualizar `docs/arquitetura.md`, `docs/equipe/caue.md` e este `README.md`.

- **Exemplo de prompt utilizado:** *"Implemente a referência A0 completa (`encoder` e `decoder`) seguindo o contrato de `docs/arquitetura.md`, reaproveitando `pgm`, `ambtc` e `bitstream` sem duplicar módulos, com proteção de arquivos em C padrão, opção de saída P2, testes para Figura 3 (`C2 19 C7 11`), `128×128`, `1024×1024` (`65.536` blocos), `maxval` customizado, casos inválidos do contrato e teste inicial com imagens oficiais em diretório temporário."*
- **Validação executada:** `make -B check` (`BITSTREAM: 202/0`, `PGM: 89/0`, `AMBTC: 119/0`, `A0: 243/0`), compilação estrita com `-Wconversion -Wsign-conversion -Wshadow -Werror -fsanitize=address,undefined` (`243/0`, `0` avisos, `0` erros de sanitizer) e ida e volta inicial em `/tmp` com `house.pgm` (`512×512`), `4.2.07.pgm` (`512×512`) e `5.3.01.pgm` (`1024×1024`), preservando SHA-256 dos originais.
- **Pendência de revisão humana:** revisar o diff completo dos novos arquivos e da documentação, preencher as matrículas `[PREENCHER]` em todos os cabeçalhos (inclusive módulos anteriores), confirmar com o professor as perguntas de `maxval`/LF/P2 e remover comentários do corpo antes da apresentação (`main`).

### Revisão independente da Fase 2.1

Codex reproduziu a substituição da entrada via alias `./` e a escrita fora do temporário via link pendente. A revisão corrigiu a criação e a publicação da saída nas duas CLIs e adicionou testes de regressão em `tests/test_a0.c`. A suíte completa passou com 202 verificações de bitstream, 89 de PGM, 119 de AMBTC e 255 de A0, também com avisos estritos e ASan/UBSan. As 39 imagens oficiais passaram no fluxo de encoder e decoder em diretório temporário, com dimensões, `maxval`, comprimento binário e SHA-256 das entradas conferidos. Esse fluxo ainda não mede PSNR. O avaliador fica para a Fase 2.2.

### Fase 2.2 — Módulo de métricas e avaliador (em revisão pela equipe)

Nesta rodada, o assistente de IA (**Antigravity / Gemini**) foi utilizado para:

1. Completar testes diretos de `pgm_escrever_fluxo` em `tests/test_pgm.c` (`101` verificações) e alinhar a documentação às correções da revisão da Fase 2.1.
2. Implementar [`include/metricas.h`](include/metricas.h), [`src/metricas.c`](src/metricas.c) e [`apps/avaliador.c`](apps/avaliador.c), reutilizando `pgm` sem duplicar parsers, acumulando `SSE` em `uint64_t`, medindo o tamanho físico do binário em C11 padrão via `fread`, tratando `MSE == 0` explicitamente (`inf` provisório no CSV), isolando a validação de `maxval` igual e implementando política estrita de proteção do CSV (`wbx` para novo, rejeição de vazio/cabeçalho inválido/sem `\n` final).
3. Criar a suíte [`tests/test_metricas.c`](tests/test_metricas.c) (`116` verificações: casos numéricos independentes incluindo Figura 3 e `1024×1024`, `bpp` real e categorias inteiras, CSV, erros/aliases e fluxo ponta a ponta `encoder → decoder → avaliador` em diretório isolado), integrar `avaliador` e `check-metricas` no `Makefile` e atualizar `docs/arquitetura.md`, `docs/equipe/caue.md` e este `README.md`.

- **Exemplo de prompt utilizado:** *"Implemente a Fase 2.2 (`include/metricas.h`, `src/metricas.c`, `apps/avaliador.c` e `tests/test_metricas.c`) seguindo as seções 2.2, 2.3 e 3.3 do PDF oficial: `SSE` em `uint64_t`, `PSNR` com pico `255` tratando `MSE == 0` explicitamente, medição de bytes em C11 padrão com `fread`, opções `--parametros` e `--csv`, política segura para `resultados.csv`, testes numéricos independentes (incluindo Figura 3 e `1024×1024`), testes de erro/proteção e ponta a ponta com `encoder` e `decoder`."*
- **Validação executada:** `make check` (`BITSTREAM: 202/0`, `PGM: 101/0`, `AMBTC: 119/0`, `A0: 255/0`, `METRICAS: 116/0`), compilação estrita com `-Wconversion -Wsign-conversion -Wshadow -Werror -fsanitize=address,undefined` (`116/0`, `0` avisos, `0` erros de sanitizer) e verificação inicial ponta a ponta em `/tmp` sobre `dados/oficiais/house.pgm` (`512×512`, `65.538` B, `bpp = 2.000061`, `MSE = 54.6946`, `PSNR = 30.751363 dB`, SHA-256 original preservado).
- **Pendência de revisão humana:** revisar o diff completo, preencher as matrículas `[PREENCHER]` nos cabeçalhos, confirmar com o professor as perguntas abertas (`inf` e média no CSV, `maxval` igual / pico `255` e `LF` final em `P5`) e remover comentários do corpo antes da apresentação (`main`).

### Revisão independente da Fase 2.2

Codex revisou o cálculo e os limites inteiros do avaliador, reproduziu falhas de validação numérica, argumentos e CSV, corrigiu os casos e ampliou a suíte. O fluxo A0 foi conferido com vetores e com `house.pgm` em diretório temporário. A geração do lote oficial e a consolidação ficaram para a Fase 2.3.

### Fase 2.3 — Auditoria, reprodução e preservação da linha de base

Codex auditou o script de lote e os artefatos, recalculou as métricas e conferiu pixel a pixel a reconstrução de `ruler.512.pgm`. Na Parte 3, corrigiu a validação e a publicação das saídas do lote, adicionou os testes de regressão e reproduziu a avaliação das 39 imagens com build isolado e procedência registrada. Na Parte 4, preservou os seis artefatos leves, higienizou os metadados e documentou as limitações e a reprodução. A equipe deve revisar o código e os resultados antes de incluí-los no Git.

Exemplo de pedido usado: “Aplique apenas correções pequenas e justificadas em scripts/avaliar_lote.py para os defeitos comprovados na Parte 2 [...] e adicione testes de regressão significativos.”

### Fase 3.1 — Formato experimental A1 ("bit fantasma", em revisão pela equipe)

Nesta rodada, o assistente de IA (**Antigravity / Gemini**) foi utilizado para:

1. Conferir o checkout atual (incluindo artefatos locais da Fase 2.3), o contrato A0 (`include/formato_a0.h`, `src/formato_a0.c`) e o PDF oficial `trabalho_final.pdf`.
2. Projetar e implementar a camada dedicada A1 ([`include/formato_a1.h`](include/formato_a1.h) e [`src/formato_a1.c`](src/formato_a1.c)) com versão `2` (`AB 40`/`48`/`50`/`58`), blocos uniformes de `16` bits (sem mapa), blocos de dois tons de `31` bits (`t0`, `t1`, `map15` com pixel 0 implícito em `t0`, aceitando `t0 < t1`), regra canônica (`t0 != t1` exige `map15 != 0`, aceitando `0x7FFF`), fluxo contínuo sem padding entre blocos e despacho automático A0/A1 sem flag externa no decoder.
3. Integrar `--formato a0|a1` (mantendo A0 como padrão) em [`apps/encoder.c`](apps/encoder.c), integrar a detecção automática de versão em [`apps/decoder.c`](apps/decoder.c), atualizar o [`Makefile`](Makefile) com `check-a1`, criar [`tests/test_a1.c`](tests/test_a1.c) (`382` verificações cobrindo os 8 vetores unitários independentes, imagem sintética `128×128`, erros e proteção de arquivos) e documentar o contrato e a previsão (não medida) para `ruler.512.pgm` em `docs/arquitetura.md`, `docs/equipe/caue.md` e neste `README.md`.

- **Exemplo de prompt utilizado:** *"Documente, implemente e teste a representação experimental A1 ('bit fantasma', versão 2) preservando exatamente a reconstrução da A0 e reaproveitando bitstream, PGM, AMBTC e formato A0; integre `--formato a1` ao encoder (mantendo A0 padrão) e despacho automático A0/A1 no decoder; valide todos os vetores independentes, erros e uma imagem sintética 128×128 em build isolado com avisos estritos e ASan/UBSan."*
- **Validação executada (em cópia isolada em `/tmp`, preservando `build/` e executáveis preexistentes no checkout):** `make check` com `-Wall -Wextra -pedantic -std=c11` (`BITSTREAM: 202/0`, `PGM: 101/0`, `AMBTC: 119/0`, `A0: 255/0`, `A1: 382/0`, `METRICAS: 134/0`) e recompilação/execução completa com `-Wconversion -Wsign-conversion -Wshadow -Werror -g -fsanitize=address,undefined` (`0` avisos, `0` falhas, `0` erros de sanitizer). O lote oficial das 39 imagens ainda não foi executado em A1 (fica para a Fase 3.2).
- **Pendência de revisão humana:** revisar o diff completo da Fase 3.1, preencher as matrículas `[PREENCHER]` nos cabeçalhos, conferir que todos os integrantes conseguem explicar a simetria do bit fantasma e o despacho de versões no decoder, e executar a comparação oficial nas 39 imagens na Fase 3.2.

### Revisão independente da Fase 3.1

Codex revisou a compatibilidade A0, conferiu a representação A1 com vetores independentes e comparou todos os mapas válidos para quatro pares de tons representativos. Corrigiu a validação do bloco A0 de origem e acrescentou testes que verificam a rejeição antes de escrever. Em cópia isolada, `make check` passou com 385 verificações A1 e zero falhas, inclusive no build com avisos estritos e ASan/UBSan. A revisão mediu imagens sintéticas. A previsão para `ruler.512.pgm` e a comparação do lote oficial permanecem para a Fase 3.2.

Na revisão seguinte, Codex unificou a limpeza do temporário no encoder A0/A1 e esclareceu o contrato da API A1. Também confirmou, por falha injetada, que um teste de E/S podia passar sem sua entrada de teste e fez a suíte acusar a falha de preparação. Os testes do despacho passaram a conferir códigos de erro da A0. `make check` passou em cópia isolada com 404 verificações A1, também com avisos estritos e ASan/UBSan.

### Comparação A0/A1 nas imagens oficiais

Codex adaptou o script Python de avaliação para selecionar o formato e comparar os rasters de saída do decoder. Acrescentou testes de regressão, executou os dois lotes com os mesmos executáveis C de um build isolado, recalculou as métricas, verificou o bitstream de `ruler.512.pgm` e registrou os resultados e a reprodução. A equipe deve revisar os arquivos locais antes de registrar uma versão na planilha.

### Revisão independente da Fase 3.2

Nesta revisão independente, o assistente de IA (**Antigravity / Gemini**) conferiu o estado do Git, o enunciado oficial (`trabalho_final.pdf`), a procedência dos 39 PGMs contra `imagens_pgm.zip`, os hashes dos artefatos preservados em `experimentos/a1/` e a procedência das versões de `scripts/avaliar_lote.py`. Recompilou o commit `4491c21` em cópia isolada (`make check` com 1.215 verificações C, também com avisos estritos e ASan/UBSan), reexecutou A0 e A1 sobre os 39 PGMs oficiais, recalculou independentemente pixels, MSE, PSNR, bpp e a leitura bit a bit de `ruler.512.a1.bin` (confirmando `45.142` bytes, `AB 50`, 6 bits zero de padding e reprodução byte a byte dos CSVs preservados). Corrigiu defeitos reproduzidos em `scripts/avaliar_lote.py` (comparação de reconstruções para `P2`/`P5` com comentários, resumo comparativo com economia agregada e qualificação de medição local/teto de bpp, preservação do formato `--porcelain` em `git_status`, validação de caminho ancestral em `--csv`/`--tempos`, publicação de `tempos.csv` com LF no encerramento do lote e coerência `MSE × PSNR`), ampliou `tests/test_avaliar_lote.py` para 27 regressões e preservou integralmente `experimentos/a0/` e `experimentos/a1/`. A equipe deve revisar o diff antes de commitar ou registrar resultados na planilha.

### Fase 4.1 — Estratégia A2 (corte ótimo de menor erro SSE, em revisão pela equipe)

Nesta rodada, o assistente de IA (**Antigravity / Gemini**) foi utilizado para:

1. Conferir o estado do repositório, os módulos `ambtc`, `formato_a0`, `formato_a1`, `apps/encoder.c`, `apps/decoder.c`, `apps/avaliador.c`, a suíte `tests/test_a1.c` e a matriz da Figura 3 diretamente em `trabalho_final.pdf` (p. 3).
2. Implementar o corte ótimo de menor erro inteiro (`ambtc_codificar_bloco_4x4_otimo` e `ambtc_calcular_sse_bloco_4x4`) em [`include/ambtc.h`](include/ambtc.h) e [`src/ambtc.c`](src/ambtc.c), reutilizando o arredondamento inteiro do núcleo (empate `.5` para cima), inicialização com o candidato clássico A1 e política de melhoria estrita (`<`).
3. Integrar `a1_codificar_imagem_corte_otimo` em [`include/formato_a1.h`](include/formato_a1.h) e [`src/formato_a1.c`](src/formato_a1.c) e a opção `--corte media|otimo` (exigindo `--formato a1` para `--corte otimo`) em [`apps/encoder.c`](apps/encoder.c), mantendo inalterados o contrato binário A1, `apps/decoder.c` e `apps/avaliador.c`.
4. Criar a suíte [`tests/test_a2.c`](tests/test_a2.c) (`make check-a2`, 109 verificações cobrindo os 8 vetores unitários independentes, oráculo exaustivo de otimalidade, duas imagens sintéticas `128×128` com `maxval=255` e `maxval=180` ponta a ponta e regressões de CLI) e atualizar `Makefile`, `docs/ambtc.md`, `docs/arquitetura.md` e este `README.md`.

- **Validação executada (em cópias isoladas em `/tmp`, preservando `build/` e executáveis da raiz):** `make check` padrão (`BITSTREAM: 202/0`, `PGM: 101/0`, `AMBTC: 119/0`, `A0: 255/0`, `A1: 404/0`, `A2: 109/0`, `METRICAS: 134/0`), compilação e execução estrita com `-Wconversion -Wsign-conversion -Wshadow -Werror -g -fsanitize=address,undefined` (`0` avisos, `0` falhas, `0` erros de sanitizer), regressão Python (`tests/test_avaliar_lote.py`: 27/27) e teste inicial opcional com uma única imagem (`dados/oficiais/house.pgm`, fora do lote oficial da Fase 4.2).
- **Pendência de revisão humana:** revisar o diff completo, preencher matrículas `[PREENCHER]`, confirmar entendimento da busca por cortes e desempates pela equipe e conduzir a avaliação oficial das 39 imagens na Fase 4.2.

### Revisão da estratégia A2 e do módulo PGM

Codex revisou a busca de corte ótimo, conferiu o exemplo da Figura 3 com um oráculo de pares de tons e corrigiu a suíte A2 para reportar uma reconstrução ausente sem acessar o raster. A estratégia A2 e o formato A1 passaram nos testes de regressão. Em `house.pgm`, os bitstreams e as reconstruções de cada modo (A0, A1 e A2) coincidiram byte a byte antes e depois da migração de PGM.

O projeto usa a `struct pgm` e as três assinaturas fornecidas em `pgm.zip`, em uma **implementação ativa adaptada** (`include/pgm.h` e `src/pgm.c`), enquanto a cópia original sem alteração permanece em `docs/referencias/codigo-professor/pgm.c` (fora do build). O módulo compartilhado mantém leitura e escrita P2/P5, preserva `maxval` e usa E/S binária da biblioteca padrão. O teste em Linux preservou pixels de controle no raster P5, inclusive com cabeçalho CRLF. Ainda está **pendente confirmar com o prof. Daniel** se ele exige o uso integral do `pgm.c` original ou se basta manter sua interface e `struct pgm`. Consulte [a origem da interface, a adaptação, a correção de portabilidade e o comando para Windows](docs/pgm.md).

Em cópias isoladas, `make check` passou com 1.332 verificações C. O mesmo conjunto passou com avisos estritos e com ASan/UBSan. `python3 -B tests/test_avaliar_lote.py -v` passou com 27 testes. As duas imagens sintéticas confirmaram bytes A1/A2 iguais e SSE menor em A2. A validação Windows continua pendente.

### Fase 4.2 — Comparação A1 × A2 nas 39 imagens oficiais

A rodada usou fontes C limpos do commit `09003dda2771baefd395d9c5fa3da476be2fe739`, compilados em diretório isolado com o build padrão (`make encoder decoder avaliador`, GCC 13.3.0, `-Wall -Wextra -pedantic -std=c11 -Iinclude`; avaliador ligado com `-lm`, sem sanitizers). A rotina [`scripts/avaliar_lote.py`](scripts/avaliar_lote.py) e seus testes ainda estavam modificados localmente, sem commit, durante a execução; seu SHA-256 foi `48b524a1eca1baf1ba45d970dc659a7821a38dabea46000d94a4feba964cf731`. O procedimento usou os mesmos executáveis para os dois modos, o decoder independente e os 39 arquivos conferidos pelo manifesto. Os metadados guardam hashes dos fontes, executáveis, entradas e script.

Nas 9.830.400 amostras (614.400 blocos), A2 melhorou 280.913 blocos, empatou 333.487 e piorou zero. O SSE total caiu de 405.540.021 para 353.032.156 (12,947641%). Os bytes totais foram 2.327.532 em cada versão e iguais por imagem; bpp máximo 1,937744140625. A elegibilidade pelo limite inteiro foi 39/39 na Categoria A e 0/39 na B. A média matemática dos PSNRs é +∞ em ambas devido a `ruler.512.pgm`; apenas como estatística auxiliar, a média dos 38 valores finitos foi 33,159909 dB em A1 e 33,810045 dB em A2. Os dados não definem como registrar o infinito na classificação oficial.

O maior tempo de encoder medido localmente foi 0,099124 s em A1 (`7.2.01.pgm`) e 0,256484 s em A2 (`5.3.02.pgm`), com `perf_counter()`/`CLOCK_MONOTONIC` na máquina local com Intel Core i5-1035G1 e Ubuntu 24.04.4. São tempos desta máquina, não um benchmark controlado entre ambientes nem prova de cumprimento do limite no computador do laboratório.

O artefato [`resultados.csv`](experimentos/a2/resultados.csv) contém o CSV oficial A2 de oito colunas. `resultados-a1.csv` registra a referência A1; `comparacao.csv` traz SSE, contagens por bloco, bytes, bpp, elegibilidade e PSNR por imagem; `tempos.csv` é a temporização A2 e `tempos-a1.csv` a da referência. `entradas.sha256`, `metadados*.json`, `build.log` e `resumo.txt` registram procedência e síntese. `higienizacao.txt` descreve a normalização de caminhos nos metadados. Não foram preservados executáveis, bitstreams, PGMs ou temporários nessa pasta.

Para reproduzir, obtenha os 39 PGM oficiais e confira que a versão local do script corresponde ao SHA acima. Execute da raiz, usando caminhos de saída inéditos:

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

Os auxiliares são reprodutíveis; tempos podem variar entre execuções. A2 é somente o corte ótimo sob o formato A1. Volante/modos adaptativos e filtro aprendido não participaram do lote. Nesta fase, ChatGPT Codex (versão específica não exposta pelo ambiente) auxiliou a revisão da rotina Python, os testes de regressão, a auditoria independente dos artefatos e esta documentação. Os resultados foram confrontados com os pixels reconstruídos, as entradas e hashes; a equipe deve revisar o diff e os artefatos antes de publicar ou registrar a classificação.

### Integração da equipe, auditoria PGM/Makefile e testes pós-merge

Nesta rodada de integração na branch `trabalho-final`, o assistente de IA (**Antigravity / Gemini**) foi utilizado para:

1. Conferir o estado inicial do checkout, atualizar as referências de `origin/trabalho-final` (`0f03cc3`), registrar localmente os checkpoints da Fase 3.2 (`experimentos/a1/` e `scripts/avaliar_lote.py`) e da Fase 4.1 + adaptação PGM, e integrar via `git merge` os commits remotos da equipe (preservando as quatro matrículas no README e os guias `bruno.md`, `marcela.md` e `fernandes.md`).
2. Auditar o `Makefile` com `gcc -MM -Iinclude`, corrigindo duas dependências transitivas ausentes em `build/encoder.o` e `build/decoder.o` (`include/ambtc.h` e `include/bitstream.h`) e incluindo temporários residuais de teste no alvo `clean`, mantendo os alvos mínimos e a compilação separada.
3. Confrontar `include/pgm.h` e `src/pgm.c` diretamente com o `pgm.c` original de `pgm.zip` e com `trabalho_final.pdf`, registrando o que foi preservado, o que foi corrigido (abertura binária `"rb"`/`"wb"`, validação, CRLF e liberação de memória) e as pendências de confirmação com o professor e teste em Windows.
4. Executar toda a verificação pós-integração em cópias isoladas em `/tmp` (sem executar `make clean` no checkout original e sem rodar o lote oficial da Fase 4.2).

- **Pendência de revisão humana:** a equipe deve revisar os commits locais, o `Makefile` e a adaptação PGM antes de fazer `push`, confirmar os pontos em aberto com o professor Daniel, validar o módulo PGM em Windows e revisar os cabeçalhos `[PREENCHER]` nos arquivos `.c`/`.h` antes da apresentação.


### Formato V0 e Base B da Categoria B

O assistente ChatGPT Codex (GPT-6.2) conferiu o contrato binário existente, implementou `src/formato_v0.c`, integrou o encoder e o despacho no decoder, escreveu a suíte `tests/test_v0.c` e documentou o formato. O pedido orientou a usar a versão 3 somente após confirmar que estava livre, reutilizar a representação A1 nos quadrantes e gerar pela CLI apenas a Base B. A verificação usou vetores de bytes calculados separadamente, arquivos sintéticos de ponta a ponta, regressões A0/A1/A2 e builds isolados com avisos estritos e ASan/UBSan.

Na revisão independente da B1, o assistente **Antigravity / Gemini** recalculou independentemente os vetores V0 (modos 0 e 1), as duas sintéticas `128×128` e o fluxo em `house.pgm`, confirmou a integridade byte a byte de A0/A1/A2 antes e depois da B1 e corrigiu `v0_codificar_base` em `src/formato_v0.c` para validar todas as amostras `<= maxval` antes de gravar o cabeçalho no fluxo (alinhando o contrato ao de A0 e A1, com regressão em `tests/test_v0.c`: `51.079` verificações sem falhas em builds padrão, estrito e ASan/UBSan). A revisão pela equipe está pendente.

Na B2.1, o assistente ChatGPT Codex contribuiu com `src/volente_btv.c` e `include/volente_btv.h`, a análise e codificação dos candidatos V0 em `src/formato_v0.c`, a opção `--volente guloso` em `apps/encoder.c` e testes unitários/oráculo e integração sintética. A equipe deve revisar as mudanças e recalcular as bancadas antes de usá-las como resultado oficial; a seleção gulosa não promete ótimo inteiro.

Na B2.2, ChatGPT Codex acrescentou comentários em português aos algoritmos V0 e VOLENTE, corrigiu o rótulo da falha de escrita na CLI e reforçou as regressões do seletor. A nova bancada `tests/test_volente_integracao.py` conferiu bytes e pixels com uma implementação de referência em Python. A verificação incluiu duas sintéticas, comparação com um build da B1, avisos estritos, ASan/UBSan e um teste isolado de `house.pgm`. Os comandos e valores medidos estão na [verificação da integração](docs/arquitetura.md#verificação-da-integração-b22).

Na auditoria independente da B2.2, o assistente **Antigravity / Gemini** revisou o seletor, o orçamento, a serialização, o decoder, os comentários didáticos e a bancada Python, reproduziu integralmente em cópias isoladas as suítes padrão, estrita (`-Werror`), ASan/UBSan, a compatibilidade byte a byte de A0/A1/A2 contra o commit `713e97d` e o teste isolado de `house.pgm`. Corrigiu um teste de desempate por menor custo em `tests/test_volente_btv.c` (que não detectava a remoção desse critério por coincidir com o menor índice), acrescentou a linha `Compilador:` ausente no cabeçalho desse arquivo e completou dependências transitivas de cabeçalhos no `Makefile` (`formato_a1.o`, `encoder.o`, `decoder.o` e `test_volente_btv.o`). A equipe deve revisar todas as alterações locais antes de commitar ou preparar o lote oficial.

Na maratona de testes adversarial do VOLENTE BTV / Categoria B (código consolidado no commit `5937d78b0ab38796edcffec348266193eeeb69c7`, com os 34 arquivos de build/testes conferidos por SHA-256), o assistente **Antigravity / Gemini** executou em cópias isoladas: suítes C (`52.589` verificações), Python (`37` testes), avisos estritos e ASan/UBSan; bancada de `18` casos dirigidos + `12.000` instâncias determinísticas do seletor contra referência independente em Python (`Fraction`) e oráculo exato (`0` divergências); `16` imagens sintéticas adversariais (`128` a `1024`, `P2`/`P5` com comentários e bytes de controle); `280` casos adversariais do decoder (`30` dirigidos inválidos + `250` mutações de bits sob padrão e ASan/UBSan, `0` aceitações indevidas ou erros de sanitizer); avaliação completa das 39 imagens oficiais (`39/39` no teto B, PSNR médio `22,817602 → 31,722597 dB`, sem `inf`, maior tempo local do encoder `0,289782 s`) e dos 5 exemplos com ruído separadamente (`5/5` no teto B, `16,925385 → 21,818524 dB`); e verificação de reprodutibilidade entre execuções repetidas e builds `-O0`/`-O2` (`100%` idênticos byte a byte). As evidências leves e metadados foram preservados em [`experimentos/b2_maratona/`](experimentos/b2_maratona/resumo.md). Validação nativa no Windows e medição no computador do laboratório continuam pendentes.
