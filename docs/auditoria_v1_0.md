# Auditoria de Prontidão para a Versão 1.0 (`trabalho-final`)

**Data:** 13 de dezembro de 2026  
**Branch auditada:** `trabalho-final` (base nos merges `37f55c3` e `d9b9084`, sincronizada com `origin/trabalho-final`)  
**Escopo:** auditoria de integração, organização do repositório e decisão **GO / NO-GO** para promover a branch à versão 1.0 e integrá-la à `main`. Nenhuma refatoração da lógica C foi feita nesta etapa.

---

## 1. Recomendação para a versão 1.0: **GO (após correção M01)**

> **Atualização (13/12/2026 — Liberação v1.0):** os bloqueadores técnicos identificados na auditoria inicial foram resolvidos:
> 1. **Escolha oficial definida:** a equipe escolheu o **VOLANTE V1** (`--formato v1`) como algoritmo oficial da Categoria B na versão 1.0 (deixando a investigação do preenchimento guloso e o seletor `S1` para etapa posterior).
> 2. **Defeito `DIV-001` corrigido (`M01`):** aplicada `v1_selecionar_lambda_viavel` em `src/formato_v1.c` / `src/formato_v1_lambda.h` com regressão `tests/test_v1_lambda.c` (1.359 verificações, 0 falhas). Os dois casos sintéticos de quadrantes que falhavam passaram a gerar arquivos físicos válidos dentro de 1,0 bpp (`2.047 B` / `maxval=255` e `2.048 B` / `maxval=180`), decodificados sem erro.
> 3. **Benchmark oficial nas 39 imagens confirmado:** **39/39 ≤ 1,0 bpp** (total `1.202.812 B`, bpp máximo `1,000000`), **39/39 bitstreams SHA-256 idênticos** ao E1 da Marcela (`PSNR médio exato = 31,896791506 dB` → `31,896792 dB`; média a partir das 6 casas decimais do CSV: `31,896791436 dB` → `31,896791 dB`). CSV oficial atualizado em `resultados/categoria_b/resultados.csv` com manifesto `resultados/categoria_b/artefatos_v1_m01.sha256`.
> 4. **Cabeçalhos (§6) completos:** todas as matrículas foram preenchidas nos arquivos `formato_v1.*`, `interpolacao_mapa.*`, `test_v1.c`, `test_v1_lambda.c`, `test_reconstrucao_v0.c` e `test_maxval.c`.
>
> **Pendências externas mantidas para registro:** medição de tempo no computador do laboratório (limite de 60 s/imagem), teste nativo em Windows, confirmações de regra com o professor (`PSNR = inf`, pico 255 para `maxval < 255`, `LF` final em `P5` e interface `pgm.c`) e retirada de comentários do corpo dos fontes na apresentação (§6).

### Auditoria inicial (histórico antes da correção M01)

### Critérios avaliados e evidências

| Critério | Situação | Evidência concreta |
|---|---|---|
| Encoder e decoder reais funcionam juntos | **Parcial (atenção no modo experimental)** | Todos os modos ativos (`a0`, `a1`/`a2`, `v0` econômico/VOLANTE e `v1`) codificam e decodificam com detecção automática pelo cabeçalho; porém o modo `--formato v1` falha em entradas válidas específicas (`DIV-001`). |
| Limite físico ≤ 1,0 bpp nas 39 imagens oficiais | **Atendido nos modos medidos** | VOLANTE 8×8 estável (`--formato v0 --volente guloso`): **39/39 ≤ 1,0 bpp** (máx. `1,000000 bpp`, `31,722597 dB`). Modo experimental com mapas interpolados (`--formato v1`, medido como E0/E1 em `experimentos/marcela_volante_b/m2/`): **39/39 ≤ 1,0 bpp** (`31,896792 dB`). |
| Resultados por imagem com bytes, bpp, MSE e PSNR | **Atendido para os modos estáveis; incompleto para o modo experimental** | Existem CSVs oficiais completos para AMBTC compacto com busca de menor erro (`resultados/categoria_a/resultados.csv`, `experimentos/a2/resultados.csv`) e VOLANTE 8×8 estável (`resultados/categoria_b/resultados.csv`, `experimentos/b2_maratona/oficiais-resultados-volente.csv`). Para `--formato v1`, há medições em cópias temporárias (`experimentos/marcela_volante_b/`), mas não um `resultados.csv` oficial gerado a partir do `HEAD` integrado. |
| Distinção entre medições reais e simulações | **Corrigido nesta etapa** | Antes da organização havia mistura de arquivos gerados na raiz e experimentos simulados sem separação clara no README. Agora todas as tabelas separam explicitamente medições com arquivo físico `.bin` + decoder de simulações em memória. |
| Pendência de código encontrada na análise da Marcela | **BLOQUEADOR (`DIV-001`)** | Em `src/formato_v1.c` (`selecionar_por_lambda`, linhas 592–629 e bisseção nas linhas 720–745), a seleção por penalidade `λ` ainda contém o defeito `DIV-001`: em imagens com macroblocos idênticos, a fronteira empata em `score == 0`, excede `folga_bits` em 272–280 bits e o `./encoder --formato v1` aborta com erro interno sem gerar arquivo, mesmo quando a base segura cabe. Como a apresentação usa imagem surpresa, um modo ativo no encoder sujeito a falha impede declarar estabilidade. |
| Compilação, execução, decodificação e avaliação por terceiros | **Atendido (Linux/GCC) após simplificação** | `make`, `make check`, `make demo`, `make benchmark` e `make clean` funcionam a partir da raiz usando as CLIs reais; validação nativa em Windows e medição de tempo no computador do laboratório (limite de 60 s/imagem) seguem pendentes. |

### Lista exata de bloqueadores antes da v1.0 e integração à `main`

1. **Decidir qual algoritmo representa a Categoria B na versão 1.0:**
   - Opção 1: manter apenas o **VOLANTE 8×8 estável** (`--formato v0 --volente guloso`, `31,722597 dB`, 0 defeitos abertos) e deixar o modo com mapas interpolados fora da entrega 1.0;
   - Opção 2: corrigir `DIV-001` em `src/formato_v1.c` aplicando e revisando `experimentos/marcela_volante_b/patches/M01-lambda-viable.patch` (`31,896792 dB`);
   - Opção 3: avaliar e decidir pela integração do seletor guloso binário **S1** (`experimentos/marcela_volante_b/s1/patches/S1-guloso-binario.patch`, `31,956364 dB` medido em cópia temporária, sem regressões nas 39 oficiais).
2. **Preencher cabeçalhos de identificação obrigatórios (§6 do enunciado):**
   - `include/formato_v1.h`, `include/interpolacao_mapa.h`, `src/formato_v1.c`, `src/interpolacao_mapa.c` e `tests/test_v1.c` ainda contêm `Matricula: [PREENCHER]`;
   - `tests/test_reconstrucao_v0.c` e `tests/test_maxval.c` ainda não possuem o bloco de cabeçalho da equipe.
3. **Gerar o `resultados.csv` oficial definitivo** a partir do binário compilado no commit escolhido para a versão 1.0 (e verificar se `scripts/avaliar_lote.py` precisa suportar os modos da Categoria B ou se o alvo `make benchmark` atende ao fluxo).
4. **Pendências de apresentação/professor:**
   - Medir tempo de execução no computador do laboratório (limite de 60 s/imagem);
   - Confirmar com o professor as regras sobre `PSNR = inf`, pico `255` quando `maxval < 255` e `LF` final em arquivos `P5`;
   - Na integração final para `main` (versão de apresentação), remover comentários do corpo dos fontes exibidos mantendo apenas o cabeçalho obrigatório (§6).

---

## 2. Classificação do conteúdo integrado

### Implementação ativa do compressor
- **Programas (`apps/`):** `apps/encoder.c`, `apps/decoder.c`, `apps/avaliador.c`.
- **Módulos estáveis (`include/` e `src/`):**
  - `bitstream.{h,c}` — leitura e escrita de fluxo de bits MSB-first;
  - `pgm.{h,c}` — leitura e escrita PGM (`P2` e `P5`, interface compatível com o professor);
  - `ambtc.{h,c}` — núcleo AMBTC 4×4 (divisão pela média e busca de menor erro SSE);
  - `formato_a0.{h,c}` — formato AMBTC 4×4 de referência;
  - `formato_a1.{h,c}` e `src/formato_interno.h` — formato AMBTC 4×4 compacto e cabeçalho comum;
  - `formato_v0.{h,c}` e `volente_btv.{h,c}` — formato 8×8 da Categoria B e seletor guloso VOLANTE;
  - `metricas.{h,c}` — cálculo de SSE, MSE, PSNR, bpp e geração de CSV.
- **Módulo ativo ainda experimental (`include/` e `src/`):**
  - `formato_v1.{h,c}` e `interpolacao_mapa.{h,c}` — modo com mapas interpolados 4×4→8×8 e mapa completo 8×8 (`--formato v1`), compilado no `encoder`/`decoder`, mas com o defeito `DIV-001` em aberto.

### Testes e ferramentas de avaliação
- **Suítes C (`tests/`):** `test_bitstream.c`, `test_pgm.c`, `test_ambtc.c`, `test_a0.c`, `test_a1.c`, `test_a2.c`, `test_v0.c`, `test_v1.c`, `test_volente_btv.c`, `test_metricas.c`, além das duas suítes independentes do Bruno integradas ao `Makefile`: `test_reconstrucao_v0.c` (decoder de referência independente + SSE por macrobloco) e `test_maxval.c` (preservação de `maxval`).
- **Suítes Python (`tests/`):** `test_volente_integracao.py` (validação cruzada do VOLANTE 8×8) e `test_avaliar_lote.py` (37 testes do script de lote).
- **Scripts (`scripts/`):** `avaliar_lote.py` (lote isolado para os modos AMBTC 4×4) e `perfil_datasets.py` (perfil estatístico dos conjuntos de imagens).

### Experimentos ainda não integrados ao formato oficial
- **`experimentos/b_mapa_parcial/`** — bancada de candidatos 4×4 alternativos (mapas parciais binário/interpolado/híbrido e 4 níveis). **Os cenários B–F são simulações em memória**, sem serialização nem decoder real; apenas o cenário A gera e decodifica arquivo real.
- **`experimentos/marcela_volante_b/`** — formalização matemática do orçamento, relatório técnico de divergências (`DIV-001`–`DIV-003`), patches isolados (`M01`, `M02`, `S1`), bancada `m2/` (campanha de 100 mil instâncias sintéticas **em memória** + medições reais E0–E3 em cópias temporárias) e proposta `s1/` (seletor guloso binário medido em cópia temporária, **ainda não integrado**).
- **`experimentos/histogramas/`** *(movido da raiz `bruno-histogramas/`)* — análise exploratória de histogramas das 39 imagens oficiais (Original × AMBTC 4×4 × AMBTC+VOLANTE).

### Documentação necessária
- `README.md` — guia principal do projeto para compilação, execução e avaliação;
- `docs/auditoria_v1_0.md` — este relatório de auditoria e recomendação GO/NO-GO;
- `docs/desafio.md`, `docs/arquitetura.md`, `docs/ambtc.md`, `docs/bitstream.md`, `docs/pgm.md`, `docs/anotacao_commit_v1.md`, `docs/bruno-reconstrucao-maxval.md`;
- `docs/perfil/` — perfil estatístico das 39 imagens oficiais e dos 5 exemplos com ruído;
- `docs/equipe/` — guias individuais da equipe, roteiro em LaTeX/PDF e `SKILL.md`;
- `docs/estudo/` — notebook didático e figuras de estudo;
- `docs/referencias/codigo-professor/` — referência original do professor (fora do build).

### Resultados reproduzíveis preservados

#### Medições REAIS (encoder → arquivo físico `.bin` → decoder → avaliador, 39 imagens oficiais)
| Método | Onde consultar | Elegíveis no teto | bpp máximo físico | PSNR médio (39 imagens) | Status no código |
|---|---|---:|---:|---:|---|
| AMBTC 4×4 de referência (`--formato a0`) | `experimentos/a0/resultados.csv` | 0/39 na Cat. A (excede 2 bpp pelo cabeçalho) | 2,000122 | — (referência) | Integrado |
| AMBTC 4×4 compacto pela média (`--formato a1`) | `experimentos/a1/resultados.csv` | 39/39 ≤ 2,0 bpp | 1,937744 | `inf` (`33,159909 dB` nas 38 finitas) | Integrado |
| AMBTC 4×4 compacto de menor erro (`--formato a1 --corte otimo`) | `experimentos/a2/resultados.csv` e `resultados/categoria_a/resultados.csv` | 39/39 ≤ 2,0 bpp | 1,937744 | `inf` (`33,810045 dB` nas 38 finitas) | Integrado |
| Base econômica 8×8 de 1 tom (`--formato v0`) | `experimentos/b2_maratona/oficiais-resultados-base-b.csv` | 39/39 ≤ 1,0 bpp | 0,140869 | `22,817602 dB` | Integrado |
| **VOLANTE 8×8 guloso (`--formato v0 --volente guloso`)** | `experimentos/b2_maratona/oficiais-resultados-volente.csv` e `resultados/categoria_b/resultados.csv` | **39/39 ≤ 1,0 bpp** | **1,000000** | **`31,722597 dB`** | **Integrado e estável** |
| VOLANTE 8×8 com mapas interpolados (`--formato v1`, E0/E1) | `experimentos/marcela_volante_b/m2/resultados/oficiais_comparacao.csv` | 39/39 ≤ 1,0 bpp | 1,000000 | `31,896792 dB` | Integrado com `DIV-001` aberta |
| VOLANTE 8×8 com mapas + filtro Pareto (E2) | `experimentos/marcela_volante_b/m2/resultados/oficiais_comparacao.csv` | 39/39 ≤ 1,0 bpp | 1,000000 | `29,172857 dB` (regrediu em 37/39) | Rejeitado (patch isolado) |
| VOLANTE 8×8 com mapas + seletor binário S1 | `experimentos/marcela_volante_b/s1/resultados/oficiais_mediana.csv` | 39/39 ≤ 1,0 bpp | 1,000000 | `31,956364 dB` | Experimental (patch isolado) |

*(Os 5 exemplos com ruído Salt & Pepper foram medidos separadamente em `experimentos/b2_maratona/exemplos-resultados-*.csv` e nunca entram na média oficial.)*

#### Simulações EM MEMÓRIA (não representam arquivos `.bin` decodificados)
- `experimentos/b_mapa_parcial/oficiais.csv` (cenários **B–F**): estimam bits e SSE em memória sem escrever/decodificar bitstream físico.
- `experimentos/marcela_volante_b/m2/resultados/campanha_100k_*` e `piloto_m2.*`: bancada sintética de otimização de mochila com 4–6 blocos em memória.

### Conteúdo duplicado, legado ou gerado retirado do caminho principal
- **Removidos do versionamento com manifesto SHA-256 preservado:**
  - 156 arquivos gerados (~23 MB) de `resultados/categoria_{a,b}/{bitstreams,reconstruidas}` → substituídos pelo manifesto `resultados/artefatos.sha256` (os arquivos `resultados/metadados.txt`, `resultados/categoria_a/resultados.csv` e `resultados/categoria_b/resultados.csv` foram mantidos intactos).
  - 39 PNGs individuais por imagem (~2,8 MB) de `experimentos/histogramas/resultados/histogramas/por_imagem/` → substituídos por `por_imagem.sha256` (mantendo o script `histogramas.py`, os CSVs, o painel comparativo e os 3 histogramas agregados).
- **Consolidados fora da raiz:**
  - `ENTREGA.md`, `Makefile.bruno`, `Makefile.diff` e os arquivos úteis de `arquivos_bruno/` (`paineis.py`, `rodar_validacao_v0.sh`, `bruno-validacao-b.md`) foram reunidos em `experimentos/validacao_bruno/`.
  - Cópias antigas e superadas de `arquivos_bruno/` (`Makefile`, `test_bruno_v0.c`, `test_bruno_pgm.c`) foram removidas por já terem versões mais novas em `Makefile`, `tests/test_reconstrucao_v0.c` e `tests/test_maxval.c`.

---

## 3. Mapa de nomenclatura para a etapa futura de refatoração

Para não quebrar a compatibilidade do `decoder` nem refatorar código C nesta etapa, os arquivos C, cabeçalhos e opções de CLI permanecem inalterados. Na etapa posterior de refatoração, a equipe pode avaliar o alinhamento abaixo (preservando os códigos de versão no cabeçalho do bitstream enquanto houver arquivos antigos):

| Identificador interno atual | Significado descritivo recomendado | Observação para refatoração futura |
|---|---|---|
| `--formato a0` / `formato_a0.*` | AMBTC 4×4 de referência (versão 1) | Versão `1` no cabeçalho binário precisa continuar reconhecida pelo decoder se mantida compatibilidade. |
| `--formato a1` / `formato_a1.*` | AMBTC 4×4 compacto (versão 2) | Versão `2` no cabeçalho binário; base do envelope de cabeçalho. |
| `--corte otimo` / `a2` | AMBTC 4×4 com busca de menor erro SSE | Estratégia do codificador; usa o mesmo formato binário da versão `2`. |
| `--formato v0` / `formato_v0.*` | Formato 8×8 econômico (versão 3) | Sem `--volente guloso`, usa apenas 1 tom por macrobloco 8×8. |
| `--formato v0 --volente guloso` / `volente_btv.*` | VOLANTE 8×8 (seletor guloso para ≤ 1 bpp) | Modo estável atual da Categoria B. |
| `--formato v1` / `formato_v1.*` | VOLANTE 8×8 experimental com mapas interpolados (versão 4) | Requer decisão da equipe e correção de `DIV-001` (M01 ou S1) antes da v1.0. |
