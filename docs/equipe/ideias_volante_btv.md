# Ideias do Cauê, VOLENTE BTV e Plano de Missões da Equipe

> **Aviso de alinhamento:** este documento reúne o diagnóstico real do projeto, a **proposta de divisão de responsabilidades** sugerida por Cauê (como líder, orientador técnico e responsável pelo fechamento/documentação) e o mapa de ideias do **VOLENTE BTV** e da **Categoria B**.
>
> - Nada aqui é uma atribuição já aceita automaticamente: a transição de frentes precisa ser conversada e combinada entre **Ana Marcela**, **Bruno**, **Ruan Fernandes** e **Cauê**.
> - Os guias pessoais ([`bruno.md`](bruno.md), [`marcela.md`](marcela.md), [`fernandes.md`](fernandes.md), [`caue.md`](caue.md)) e o [`SKILL.md`](SKILL.md) foram preservados integralmente e não foram reescritos para impor a nova divisão.
> - Antes de alterar código mantido por outra pessoa em tarefas futuras, alinhe a mudança previamente com o responsável pela frente.
> - Conforme o enunciado oficial (`trabalho_final.pdf`, §5 p. 7 e §6 itens 3 e 7 pp. 8–9), as notas são individuais e **toda a equipe precisa conseguir explicar todas as melhorias submetidas** na apresentação.

Consulte também o resumo normativo em [`docs/desafio.md`](../desafio.md), os contratos em [`docs/arquitetura.md`](../arquitetura.md), [`docs/ambtc.md`](../ambtc.md), [`docs/bitstream.md`](../bitstream.md), [`docs/pgm.md`](../pgm.md) e o [`README.md`](../../README.md).

---

## 1. Estado real do projeto (o que já existe e o que falta)

Referências normativas conferidas diretamente no enunciado oficial `trabalho_final.pdf`: AMBTC 4×4 e Figura 3 (§2.1, pp. 2–3), MSE/PSNR com pico 255 e bpp pelo tamanho total do arquivo (§2.2, p. 3), dimensões quadradas `128/256/512/1024`, blocos potência de 2 a partir de 4 e três executáveis independentes (§2.3, p. 3), categorias A (`<= 2,0` bpp) e B (`<= 1,0` bpp) por imagem, ranking por PSNR médio e planilha até 13/12/2026 às 23h59 (§§3.1–3.3, pp. 4–5), reprodutibilidade, decoder único sem dados de imagens embutidos, biblioteca padrão C, limite de 1 minuto por imagem no laboratório e imagem surpresa (§3.4, p. 5), ideias de melhorias (§3.5, pp. 5–6), formato PGM P2/P5 (§4, pp. 6–7), declaração de uso de IA (§5, p. 7), rubrica, cabeçalhos, compilação separada, ausência de comentários no corpo na apresentação e datas 14/12 e 18/12 (§6, pp. 8–9).

### 1.1 Confirmado no código

- **Núcleo de bits (`bitstream`):** [`include/bitstream.h`](../../include/bitstream.h) e [`src/bitstream.c`](../../src/bitstream.c) com contextos explícitos `EscritorBits` e `LeitorBits`, ordem MSB-first, 0 a 32 bits por chamada, padding zero e separação de erros de EOF, padding, sobra e E/S.
- **Módulo PGM adaptado ao material do professor:** [`include/pgm.h`](../../include/pgm.h) e [`src/pgm.c`](../../src/pgm.c) com `struct pgm` (`tipo`, `c`, `r`, `mv`, `unsigned char *pData`) e as três assinaturas de `pgm.zip` (`readPGMImage`, `writePGMImage`, `viewPGMImage`), acompanhadas de utilitários com código de erro (`pgm_ler`, `pgm_escrever`, `pgm_escrever_fluxo`, `pgm_liberar`, `pgm_dimensoes_trabalho`, `pgm_mensagem`), leitura/escrita `P2`/`P5` em modo binário (`"rb"`/`"wb"`) sem `fseek` relativo e preservação de `mv`.
- **Núcleo AMBTC 4×4 e estratégia A2:** [`include/ambtc.h`](../../include/ambtc.h) e [`src/ambtc.c`](../../src/ambtc.c) com corte clássico pela média (`ambtc_codificar_bloco_4x4`, aritmética inteira `16 * pixel >= soma`), cálculo de SSE inteiro (`ambtc_calcular_sse_bloco_4x4`), corte ótimo A2 (`ambtc_codificar_bloco_4x4_otimo`, ordenação local de 16 pixels e busca de cortes entre intensidades distintas com desempate estrito `<` a favor de A1 ou menor `k`) e decodificação (`ambtc_decodificar_bloco_4x4`).
- **Formatos binários A0 e A1:** [`include/formato_a0.h`](../../include/formato_a0.h) / [`src/formato_a0.c`](../../src/formato_a0.c) (versão 1, 32 bits por bloco) e [`include/formato_a1.h`](../../include/formato_a1.h) / [`src/formato_a1.c`](../../src/formato_a1.c) (versão 2, "bit fantasma": 16 bits em bloco de 1 tom, 31 bits em bloco de 2 tons, despacho automático A0/A1 e ponto de entrada `a1_codificar_imagem_corte_otimo` para A2).
- **Métricas e CSV:** [`include/metricas.h`](../../include/metricas.h) e [`src/metricas.c`](../../src/metricas.c) com acumulador `SSE` em `uint64_t`, `PSNR` com pico 255 tratando `MSE == 0` explicitamente (`inf` provisório), contagem de bytes em C11 padrão via `fread`, checagens inteiras das categorias A (`<= floor(W*H/4)`) e B (`<= floor(W*H/8)`) e atualização validada do CSV de 8 colunas.
- **Três executáveis CLI independentes:** [`apps/encoder.c`](../../apps/encoder.c) (A0 padrão, `--formato a1`, `--formato a1 --corte otimo`), [`apps/decoder.c`](../../apps/decoder.c) (despacho automático A0/A1 sem flag externa, saída `P5` padrão ou `--p2`) e [`apps/avaliador.c`](../../apps/avaliador.c) (`--parametros`, `--csv`, padrão `resultados.csv`).
- **Build e automação:** [`Makefile`](../../Makefile) com compilação separada (`all`, `encoder`, `decoder`, `avaliador`, `check-bitstream`, `check-pgm`, `check-ambtc`, `check-a0`, `check-a1`, `check-a2`, `check-metricas`, `check`, `clean`). Existem modificações locais ainda não commitadas em `scripts/avaliar_lote.py`, `tests/test_avaliar_lote.py`, `.gitignore`, `docs/arquitetura.md` e `README.md` referentes à conclusão da Fase 4.2 (comparação A1 × A2), todas preservadas intactas.
- **Datasets e resultados na raiz:** `dados/oficiais/` (39 PGMs) e `dados/exemplos/` (5 PGMs) existem localmente e ficam fora do Git via `.gitignore`; **não existe `resultados.csv` na raiz** — os resultados oficiais preservados estão isolados em `experimentos/a0/`, `experimentos/a1/` e (como artefatos locais recém-gerados, ainda não commitados) `experimentos/a2/`.

### 1.2 Confirmado por teste ou resultado preservado

- **Linha de base A0 nas 39 imagens oficiais ([`experimentos/a0/resumo.txt`](../../experimentos/a0/resumo.txt), [`metadados.json`](../../experimentos/a0/metadados.json)):** rodada verificada sobre o commit `69c0e4f` em build isolado (GCC 13.3.0, Linux pessoal, 39/39 entradas conferidas por SHA-256). Total: `2.457.678` bytes; `bpp` máximo físico `2,000244141` (`0/39` na Categoria A e `0/39` na B); PSNR médio matemático `+∞` (`ruler.512.pgm` com MSE = 0); média auxiliar das 38 imagens finitas `33,159909 dB`; maior tempo local do encoder `0,039854 s` (`7.2.01.pgm`).
- **Comparação A0 × A1 nas 39 imagens oficiais ([`experimentos/a1/resumo.txt`](../../experimentos/a1/resumo.txt), [`comparacao.csv`](../../experimentos/a1/comparacao.csv), [`metadados.json`](../../experimentos/a1/metadados.json)):** rodada verificada sobre o commit `4491c21` em build isolado (GCC 13.3.0, Linux pessoal). Reconstrução idêntica nos `9.830.400` pixels (`0` diferenças, mesmo MSE e mesma média auxiliar finita `33,159909 dB`); economia total de `130.146` bytes (`2.457.678 → 2.327.532` B, `5,295486%`); `bpp` máximo físico caiu para `1,937744140625` (`39/39` no teto da Categoria A e `0/39` na B); `ruler.512.pgm` confirmada em `45.142` bytes (`AB 50`, `9.786` blocos de 1 tom, `6.598` de 2 tons, 6 bits zero de padding); maior tempo local do encoder em A1 `0,114345 s` (`5.3.02.pgm`).
- **Comparação A1 × A2 nas 39 imagens oficiais — Fase 4.2 ([`experimentos/a2/resumo.txt`](../../experimentos/a2/resumo.txt), [`comparacao.csv`](../../experimentos/a2/comparacao.csv), [`resultados.csv`](../../experimentos/a2/resultados.csv) — artefatos locais preservados, ainda não commitados):** rodada registrada sobre os fontes C do commit `09003dd` em build isolado (GCC 13.3.0, Linux pessoal) com `scripts/avaliar_lote.py` local (`SHA-256 48b524a1...`). Nos `614.400` blocos (`9.830.400` pixels), A2 melhorou `280.913` blocos, empatou `333.487` e piorou `0`; o SSE agregado caiu de `405.540.021` para `353.032.156` (`−12,947641%`); bytes totais permaneceram `2.327.532` (iguais imagem a imagem, `bpp` máximo físico `1,937744140625`, `39/39` na Categoria A e `0/39` na B); PSNR médio matemático `+∞` em ambas (`ruler.512.pgm` reconstruída exatamente com `45.142` B e `MSE = 0`); média auxiliar das 38 imagens finitas subiu de `33,159909 dB` (A1) para `33,810045 dB` (A2) (ganhos individuais finitos entre `+0,382359 dB` em `gray21.512.pgm` e `+1,347980 dB` em `7.1.02.pgm`); maior tempo local do encoder `0,256484 s` em A2 (`5.3.02.pgm`).
- **Verificação pós-merge da A2, PGM, executáveis e Makefile (em Linux, cópia isolada do commit `09003dd`):** `make all && make check` passou com `0` avisos e `1.332` verificações C sem falhas (`BITSTREAM: 202`, `PGM: 109`, `AMBTC: 119`, `A0: 255`, `A1: 404`, `A2: 109`, `METRICAS: 134`), inclusive com flags estritas (`-Wconversion -Wsign-conversion -Wshadow -Werror`) e ASan/UBSan; `tests/test_avaliar_lote.py` (versão do commit `09003dd`) passou `27/27`; `build/test_pgm` leu os 44 PGMs locais sem falhas; `tests/test_a2.c` validou a Figura 3 (`SSE 25.681 → 23.426`, payload A1 `2A E0 0E 22`), oráculo exaustivo e duas imagens sintéticas `128×128` (`bytes_A2 == bytes_A1` e SSE menor em A2); teste pontual isolado em `house.pgm` (`512×512`) deu `63.481` B (`1,937286` bpp) em A1 e A2, com `MSE 54,6946 → 48,6213` e `PSNR 30,751363 → 31,262534 dB`.

### 1.3 Relatado anteriormente, não confirmado nesta rodada

- **Validação nativa no Windows (MinGW / MSVC):** a correção de abertura binária (`"rb"`/`"wb"`) e tratamento de `CRLF` em `src/pgm.c` foi testada em Linux, mas **ainda não foi compilada e executada no Windows**. Em `bruno.md`, a compilação de objetos passou no GCC 16.2.0 MinGW-W64, mas a linkagem falhou por ausência das bibliotecas do Windows na instalação local.
- **Execução no computador do laboratório (IFCE):** todos os tempos registrados até agora (`experimentos/a0/`, `experimentos/a1/` e `experimentos/a2/`) foram medidos em computador pessoal Linux; o limite oficial de 60 segundos por imagem no laboratório (§3.4, p. 5) ainda não foi medido lá.
- **Auditoria independente dos artefatos recém-gerados da Fase 4.2 (`experimentos/a2/` e diff local de `scripts/avaliar_lote.py`):** os arquivos foram preservados intactos durante esta rodada de documentação e ainda aguardam revisão humana/commit pela equipe (não executamos o lote das 39 imagens nem a nova suíte Python nesta rodada).

### 1.4 Ideia ou hipótese ainda não implementada

- **Categoria B (`<= 1,0` bpp) e primeiro experimento V0:** macrobloco `8×8` uniforme + subdivisão em 4 blocos `4×4` A2 selecionados pelo volante — apenas hipótese, ainda sem formato binário, encoder ou decoder.
- **VOLENTE BTV e melhorias futuras:** três tons, mapa parcial com interpolação intra-bloco, previsão binária/híbrida, blocos `8×8`/`16×16` adaptativos, quantização de tons, reaproveitamento conceitual de `CONST`/`DELTA`, predição de tons e entropia (Golomb-Rice/Huffman), filtro de emendas ajustado por imagem, estudos com gradiente/learning rate, pesquisa opcional de ResEncoder/MAE/redes neurais e adaptações inspiradas em JPEG/PNG.
- **Preparação para a entrega final:** preenchimento das matrículas (ainda marcadas como `[PREENCHER]` nos cabeçalhos dos `.c`/`.h`), geração do `resultados.csv` da versão final de competição e preparação da branch `main` sem comentários no corpo dos fontes exibidos (§6, item 7, p. 9).

### 1.5 Pendente de confirmação com o professor Daniel

1. **PSNR infinito (`ruler.512.pgm`):** como registrar `inf` no `resultados.csv` e na planilha compartilhada, e como fica a média aritmética das 39 imagens quando ao menos uma tem `MSE == 0`.
2. **`maxval < 255`:** confirmar que `maxval` é tratado como limite superior permitido (Netpbm, como em 29 dos 39 oficiais), se `maxval` original deve ser preservado na saída e se o pico do PSNR permanece fixo em `255` (§2.2, p. 3).
3. **`LF` final em `P5` e imagem surpresa:** confirmar a tolerância a um único `LF` após o raster `P5` (presente em 4 oficiais e 5 exemplos), se a imagem surpresa respeita as dimensões da §2.3 e se oferecer saída `--p2` além de `P5` atende à rubrica.
4. **Extensões sobre `pgm.zip`:** confirmar se manter funções auxiliares `pgm_*` (com retorno `ErroPGM` sem `exit()`), respeitar `tipo`/`mv` em `writePGMImage` e usar `pgm_escrever_fluxo`/`pgm_ler` no `decoder`/`avaliador` (compartilhando a `struct pgm` e as três assinaturas originais) atende integralmente à orientação de aula.
5. **Regras de competição e modos futuros:** confirmar uso do script Python auxiliar para reprodução do lote (com os três executáveis da entrega 100% em C padrão), casas decimais do CSV, pontuação/obrigatoriedade da planilha e enquadramento de modos futuros (ex.: macroblocos `8×8`/`16×16`, 3 tons, filtro de emendas) dentro do espírito AMBTC do enunciado.

---

## 2. Proposta de divisão de responsabilidades (para alinhamento da equipe)

A distribuição abaixo é uma **proposta do Cauê** para o grupo discutir e confirmar em conjunto antes de redistribuir tarefas. Ela segue o espírito da §6, item 4 do PDF (p. 8) — dois integrantes na frente de compressão e cobertura dedicada de reconstrução/avaliação — somado à coordenação geral e documentação.

### 2.1 Papéis propostos

| Integrante | Frente proposta | Responsabilidades principais propostas | Observações de fronteira |
|---|---|---|---|
| **Cauê Cavalcante Pereira** | **Líder, orientação ("bizus") e documentação** | Conduzir a visão geral e as decisões técnicas; dar orientações sobre matemática, algoritmos, VOLENTE BTV e desenho de experimentos; acompanhar integração e revisões; fechar e documentar decisões, resultados, limitações, pendências e declaração de IA; coordenar a preparação da explicação e da entrega. | Não concentra a implementação de toda a compressão; apoia, revisa e destrava decisões quando necessário. |
| **Ana Marcela Lucena Pontes** e **Ruan Fernandes Azevedo** | **Frente de compressão (em dupla)** | Manter e evoluir o `encoder` e o núcleo AMBTC; revisar e dominar a A2; projetar e implementar a primeira solução da **Categoria B** (`<= 1,0` bpp); construir geradores de candidatos; implementar e testar o **VOLENTE BTV**; pesquisar e testar melhorias uma por vez. | **Sugestão inicial equilibrada (ajustável livremente entre os dois):**<br>• **Marcela:** núcleo AMBTC, revisão/lote A2, geradores de candidatos por bloco (8×8, 4×4, quantização, 3 tons) e critérios de erro/desempate.<br>• **Fernandes:** contrato de bitstream/sinalização de modos no `encoder`, motor de seleção do VOLENTE BTV (papéis Seguro/Atacante/Principal, orçamento exato em bits) e integração CLI do `encoder`.<br>Ambos revisam os PRs/commits um do outro e alinham mudanças de formato com Bruno. |
| **Bruno Vinicius Peregrino Bomfim** | **Reconstrução, avaliação e imagens de execução** | Manter o `decoder` e garantir reconstrução fiel de cada nova versão de formato; manter `avaliador`, métricas e validação de `resultados.csv`; cuidar da biblioteca PGM e da conformidade com `struct pgm` / assinaturas do professor; manter organização e integridade (SHA-256) dos datasets; produzir imagens sintéticas de teste, reproduzir resultados oficiais, conduzir a validação Windows/Linux e apoiar a medição no laboratório. | Acompanha com Marcela e Fernandes qualquer alteração no contrato binário para que `decoder` e `encoder` permaneçam sempre sincronizados. |

### 2.2 Comparação com os guias pessoais existentes (pontos para conversar)

Os guias em `docs/equipe/` foram escritos antes desta proposta e **não foram modificados**:

| Integrante | O que está no guia pessoal atual | Mudança na proposta do Cauê | O que precisa ser combinado antes de virar padrão |
|---|---|---|---|
| **Fernandes** ([`fernandes.md`](fernandes.md)) | Documentado na frente **decoder e avaliador** (`apps/decoder.c`, `apps/avaliador.c`, `src/metricas.c`). | Passaria a formar dupla com Marcela na frente de **compressão** (encoder, Categoria B, VOLENTE BTV). | Confirmar se Fernandes topa migrar para compressão e transferir a liderança operacional de `decoder`/`avaliador` para Bruno, mantendo domínio completo dos dois lados para a apresentação. |
| **Bruno** ([`bruno.md`](bruno.md)) | Documentado na frente **PGM e imagens** (`include/pgm.h`, `src/pgm.c`, `tests/test_pgm.c`, ainda descrevendo `ImagemPGM` antes da migração para `struct pgm`). | Ampliaria sua frente para **reconstrução e imagens de execução**, assumindo também `decoder`, `avaliador`/CSV, imagens sintéticas, testes/reprodução e validação Windows/Lab. | Confirmar disponibilidade e destravar o ambiente de compilação (WSL `build-essential` ou MinGW completo) + download dos ZIPs oficiais. |
| **Marcela** ([`marcela.md`](marcela.md)) | Documentada na frente **AMBTC e encoder** (núcleo 4×4, A0, A1, lote A1 e proposta de A2). | Permanece na frente de **compressão**, agora trabalhando em dupla com Fernandes para Categoria B e VOLENTE BTV. | Combinar entre Marcela e Fernandes a divisão interna das entregas da Categoria B e do volante, além da revisão conjunta da A2 já presente em `15074cd`. |
| **Cauê** ([`caue.md`](caue.md)) | Auditoria do legado, implementações iniciais base, perfil exploratório e proposta do volante. | Foco em liderança, bizus técnicos, revisão, integração, fechamento e documentação. | Alinhar fluxo de revisão de commits/PRs e evitar edições concorrentes nos mesmos arquivos. |

---

## 3. Visão geral do VOLENTE BTV

O **VOLENTE BTV** (*bloco / taxa / variação* — proposta de Cauê para o mecanismo de decisão do encoder) é uma estratégia para combinar opções de codificação baseadas em AMBTC e distribuir o orçamento de bits de cada imagem entre seus blocos, buscando reduzir o erro total de reconstrução dentro do limite da categoria (A ou B).

### Separação honesta entre literatura, proposta, código e testes

- **Ideias conhecidas na literatura (citadas no PDF §1/§3.5 e em [`caue.md`](caue.md)):** AMBTC (Lema & Mitchell, 1984), corte de menor erro em BTC (Delp & Mitchell, 1979), modos adaptativos por bloco com tratamento de bordas/níveis extras (Yang et al., 2020), otimização taxa–distorção com multiplicador de Lagrange (`SSE + lambda * bits`) ou alocação gulosa por ganho por bit, quantização de tons, codificação preditiva, entropia (RLE/Huffman/Rice) e pós-processamento de emendas (*deblocking*).
- **Combinação proposta por Cauê para este trabalho:** aplicar um "volante" determinístico no encoder sobre candidatos derivados de AMBTC, organizado nos papéis conceituais Seguro, Atacante e Principal, sempre verificado contra o tamanho físico real do bitstream por imagem. **Não se afirma que essa combinação seja cientificamente inédita** — ela é uma arquitetura de engenharia adaptada às regras e restrições da disciplina.
- **O que já existe no código:** bloco `4×4` clássico (A0), codificação "bit fantasma" (A1), corte ótimo de menor SSE em `4×4` (A2), formato V0 com macroblocos `8×8` seguro/detalhado e primeira seleção gulosa do VOLENTE BTV (`--formato v0 --volente guloso`). A seleção compara candidatos por ganho SSE/custo adicional, usa a folga calculada em bits inteiros e mantém o modo seguro quando não há promoção elegível.
- **Resultado sintético B2.1, ainda não oficial:** uma bancada 128×128 com um macrobloco dividido em quatro quadrantes uniformes distintos reduziu SSE de 94.400 para 0 e aumentou o arquivo de 290 para 297 bytes. A taxa/qualidade nas imagens oficiais ainda não foi medida.
- **O que ainda não foi implementado:** modos `16×16`, 3 tons, entropia, filtro de emendas e demais ideias da Seção 7. O seletor atual é guloso, determinístico e não garante o ótimo inteiro; a B2.2 deve ampliar as regressões, fazer revisão e preparar o lote oficial em etapa própria.

---

## 4. Os três papéis do volante (modelo conceitual)

Para raciocinar sobre o encoder sem perder a garantia de elegibilidade na categoria, o VOLENTE BTV separa a decisão em **três papéis conceituais**:

1. **Seguro:** constrói rapidamente uma solução válida que **cabe garantidamente no teto de bytes da categoria** (por exemplo, todos os macroblocos no modo mais econômico disponível). Ele define o piso de segurança: a imagem nunca sai acima do limite por falta de orçamento.
2. **Atacante:** propõe alternativas e refinamentos sobre blocos ou parâmetros (ex.: subdividir blocos com maior erro, testar outro limiar, promover blocos difíceis a mais tons ou testar outra configuração de orçamento) para tentar reduzir o SSE total.
3. **Principal:** avalia cada proposta do Atacante medindo erro real e custo real (incluindo cabeçalho, modos e padding), descarta qualquer proposta que estoure o teto de bytes ou piore a qualidade, e mantém guardada a **melhor solução válida encontrada**.

**Regra de parada determinística:** se uma tentativa do Atacante não couber no orçamento ou piorar o SSE, ele pode tentar outras opções dentro de um limite determinístico de trabalho (respeitando o teto de 60 segundos por imagem no laboratório — PDF §3.4, p. 5). Se nenhuma tentativa melhorar, o Principal emite a melhor solução válida guardada (no pior caso, a solução do Seguro).

> **Nota de arquitetura:** Seguro, Atacante e Principal são **papéis conceituais** para organizar a lógica e facilitar a explicação na apresentação. Eles **não obrigam** a criação de três módulos grandes nem de três executáveis (o trabalho exige apenas `encoder`, `decoder` e `avaliador`, PDF §2.3, p. 3).

---

## 5. Matemática do volante

Para uma imagem original $I$ e uma reconstrução $R$ com $N = W \times H$ pixels:

```text
SSE = soma((pixel_original - pixel_reconstruido)²)

ganho por bit = redução do SSE / quantidade de bits adicionais

custo candidato = SSE + lambda × bits
```

Pontos fundamentais que toda a equipe deve dominar:

- **Relação entre SSE, MSE e PSNR:** para uma mesma imagem ($W \times H$ fixo e pico $255$ fixo), minimizar o `SSE` total equivale exatamente a minimizar o `MSE = SSE / (W × H)` e maximizar o `PSNR = 10 × log10(255² / MSE)`. Atenção: maximizar PSNR de cada imagem individualmente é coerente com o critério oficial (média aritmética dos PSNRs das 39 imagens — PDF §3.2, p. 4), mas o orçamento precisa ser fechado **imagem a imagem**.
- **Orçamento integral:** `bits` deve contabilizar **tudo**: cabeçalho, bits de identificação de modo, tons, mapas, eventuais parâmetros de pós-processamento e arredondamento (padding) até o último byte.
- **Conferência física final:** estimativa em bits serve para guiar a busca, mas a elegibilidade final na categoria sempre deve ser verificada pelo **tamanho físico em bytes** do arquivo gravado (`bytes <= floor(W*H/4)` na Categoria A; `bytes <= floor(W*H/8)` na Categoria B).
- **Heurística ≠ ótimo inteiro:** tanto a seleção gulosa por `ganho por bit` quanto o custo lagrangiano `SSE + lambda × bits` são **estratégias de busca** (problemas de mochila/alocação discreta com taxas não convexas podem ter soluções que nenhum `lambda` atinge). Em bancadas pequenas, deve-se comparar a heurística contra enumeração exaustiva ou programação dinâmica para medir quão perto do ótimo ela chega.
- **Dependências entre blocos:** quando os modos são independentes por bloco, o `SSE` e os `bits` somam-se de forma aditiva. Porém, assim que entrarem **predição entre vizinhos, codificação de entropia ou filtros de emendas**, a escolha de um bloco pode alterar o custo ou o erro dos vizinhos — exigindo reavaliação real da reconstrução e do arquivo.
- **Simulação fiel e independência do decoder:** o encoder precisa calcular o `SSE` sobre os pixels **exatamente como o decoder vai reconstruí-los** (após arredondamento, quantização e saturação). O decoder **nunca** tem acesso à imagem original: recebe apenas o bitstream (PDF §2 e §2.3, pp. 2–3).

---

## 6. Referência A2 (corte ótimo de menor erro SSE)

A **A2** mantém exatamente o formato binário **A1 (versão 2)** e o mesmo `decoder`, mudando apenas a escolha do corte de cada bloco `4×4` no `encoder` (`--formato a1 --corte otimo`):

- Em blocos uniformes: retorna `tom_alto = tom_baixo = pixels[0]`, `mapa = 0xFFFF`, `SSE = 0` (`16` bits em A1).
- Em blocos não uniformes: inicializa com o candidato clássico A1, ordena uma cópia local dos 16 pixels e testa todos os cortes entre intensidades distintas (`ordenado[k - 1] < ordenado[k]`), avaliando o SSE inteiro exato com os tons já arredondados (`empate 0,5 para cima`) e trocando apenas em melhoria estrita (`SSE < melhor_SSE`).
- Sob o contrato A1+A2, o número total de bytes de uma imagem válida é igual ao da A1 (`bytes_A2 == bytes_A1`), variando apenas os bits internos dos blocos melhorados.

**Separação do que já está comprovado vs. pendente:**

- **Já comprovado em código/testes unitários:** código integrado em `15074cd`, `tests/test_a2.c` (`109` verificações, incluindo Figura 3 com redução de `SSE` de `25.681` para `23.426`, oráculo exaustivo e duas imagens sintéticas `128×128` com `maxval = 255` e `180`) e verificação isolada em `house.pgm` (`63.481` B em A1/A2, `PSNR 30,751363 → 31,262534 dB`).
- **Registrado localmente na Fase 4.2 (aguardando revisão humana e commit):** os artefatos da comparação oficial A1 × A2 nas 39 imagens foram gravados localmente em [`experimentos/a2/`](../../experimentos/a2/resumo.txt) (`SSE 405.540.021 → 353.032.156`, `−12,947641%`, `280.913` blocos melhorados, `0` piorados, `2.327.532` bytes idênticos em A1 e A2, média auxiliar das 38 finitas `33,159909 → 33,810045 dB`, `ruler.512.pgm` com `PSNR = inf`, tempo máximo local do encoder `0,256484 s`).
- **Ainda pendente sobre A2:** revisão humana e commit dos artefatos de `experimentos/a2/` e medição oficial do tempo no computador do laboratório.

---

## 7. Categoria B e primeiro experimento V0 (hipótese inicial)

A A1 (e, por extensão de tamanho, a A2) atinge no mínimo `1,0` bpp só nos tons de blocos uniformes `4×4` (`16` bits / `16` pixels), mais o cabeçalho — portanto **nunca** cabe na Categoria B (`<= 1,0` bpp por imagem).

### Hipótese do experimento V0 (primeira base funcional para Categoria B)

- **Unidade de decisão:** macrobloco `8×8` (`64` pixels).
- **Modo econômico (papel Seguro):** macrobloco `8×8` representado por **1 único tom** (ex.: média arredondada dos 64 pixels), gastando apenas o indicador de modo + 8 bits de tom (≈ `0,14` bpp por macrobloco), garantindo folga ampla abaixo de `1,0` bpp mesmo com cabeçalho.
- **Modo detalhado (papel Atacante):** subdividir o macrobloco `8×8` em **quatro blocos `4×4` codificados com A2** (no estilo A1, `16` ou `31` bits por sub-bloco), gastando até `124` bits de payload + sinalização de modo.
- **Seleção pelo volante (papel Principal):** começar na solução Segura (todos os macroblocos `8×8` em 1 tom) e promover os macroblocos com maior `ganho por bit = (SSE_8x8 - SSE_4x4_A2) / bits_adicionais` enquanto o total de bits + cabeçalho + padding permanecer dentro de `floor(W * H / 8)` bytes.
- **Requisitos de formato e validação:** exige definir uma **nova versão de cabeçalho** (ex.: versão 3), especificar exatamente os bits de modo de cada macrobloco e estender o `decoder` (em conjunto com Bruno) para reconstruir a nova versão preservando compatibilidade com A0 e A1.
- **Critério de validação:** só será considerado funcional após gerar arquivo binário completo, passar no `decoder` independente, cumprir `bytes <= floor(W * H / 8)` em todas as 39 imagens, registrar `SSE/MSE/PSNR` pelo `avaliador` e ficar com folga abaixo de 60 s por imagem no laboratório.

> **Aviso:** V0 é uma **hipótese inicial ainda não implementada**. Não deve ser tratado como implementado nem como competitivo antes de medições reais. O enquadramento dos modos `8×8` + subdivisão `4×4` na rubrica AMBTC deve ser confirmado com o professor Daniel quando o contrato da versão 3 for rascunhado (o PDF §3.5 p. 5 cita expressamente blocos `8×8` e blocos de tamanho variável).

---

## 8. Ideia de três tons (exemplo matemático da Figura 3)

O enunciado (PDF §3.5, p. 6) sugere explicitamente *"Usar três tons por bloco em regiões com muita textura"*.

No bloco `4×4` da **Figura 3** (`trabalho_final.pdf`, p. 3):

```text
121  114   56   47
 37  200  247  255
 16    0   12  169
 43    5    7  251
```

| Representação (bloco isolado da Figura 3) | Tons | SSE inteiro (conferido) | Bits de dados (antes de sinalizar o modo) | Diferença de bits vs. A2 em A1 |
|---|---|---:|---:|---:|
| A1 (corte pela média `98,75`) | `25`, `194` | `25.681` | `31` bits (2 tons × 8 + mapa de 15 bits) | `0` |
| A2 (corte ótimo de menor SSE, 2 tons) | `42`, `224` | `23.426` | `31` bits (2 tons × 8 + mapa de 15 bits) | `0` |
| **Exemplo ilustrativo de 3 tons** | `25`, `135`, `238` | **`7.288`** | **`56` bits** (3 tons × 8 = 24 + 16 × 2 = 32 bits de mapa) | **`+25` bits** (+ sinalização de modo) |

- Atribuição pixel a pixel no exemplo de 3 tons: `[135, 135, 25, 25, 25, 238, 238, 238, 25, 25, 25, 135, 25, 25, 25, 238]`.
- Redução de SSE neste bloco: `23.426 − 7.288 = 16.138`, o que daria cerca de `645,5` de SSE reduzido por bit de dado adicional (antes de somar os bits de sinalização do modo).
- **Papel do volante:** nem todo bloco ganha tanto quanto a Figura 3. Na Categoria A, os blocos de 1 tom (`16` bits) e o bit fantasma (`31` bits) deixam uma folga de orçamento em relação ao teto de `2,0` bpp; o volante decide se vale gastar esses `+25` bits (mais o ID de modo) promovendo blocos de alta textura para 3 tons em vez de gastá-los em outros blocos.
- **Limite de interpretação:** este exemplo é um cálculo exato de **um único bloco `4×4`** e **não** representa medição nas 39 imagens oficiais. O formato real de 3 tons (por exemplo, se usa 2 bits fixos por pixel ou código de comprimento variável/base 3) ainda é uma decisão de projeto a testar.

---

## 9. Catálogo de ideias para experimentos futuros

Cada ideia abaixo deve ser testada isoladamente (uma variável por experimento), sem presumir ganho de PSNR ou bpp antes da medição real.

### 9.1 Mapa parcial com interpolação intra-bloco
- **O que tenta fazer:** omitir bits do mapa em posições previsíveis (por exemplo, padrão tabuleiro / subamostragem espacial) e reconstruir os pixels omitidos no decoder por interpolação determinística a partir dos vizinhos transmitidos no mesmo bloco.
- **Onde seria testada:** primeiro em bancada pequena (blocos `4×4` e `8×8` sintéticos com rampas e bordas), depois como modo candidato no `encoder`/`decoder` sob orçamento da Categoria B (e opcionalmente A).
- **Hipótese ou risco:** economiza bits de mapa em blocos de variação suave, mas pode degradar bordas finas ou texturas de alta frequência (`ruler.512.pgm`, `5.1.13.pgm`) e exigir sinalização de modo que coma a economia.
- **Como medir:** bytes físicos reais do bitstream (incluindo ID de modo), SSE/MSE/PSNR no PGM reconstruído pelo `decoder` e tempo do `encoder`/`decoder` comparados ao baseline sem o modo.
- **Responsável principal proposto / revisão:** Marcela e Fernandes (compressão) / Bruno (decoder e validação) e Cauê (revisão matemática).
- **Estado:** `hipótese`.

### 9.2 Previsão binária e regra híbrida para posições omitidas
- **O que tenta fazer:** em vez de interpolar tons contínuos nas posições omitidas de um mapa parcial, prever o próprio bit do mapa (0 ou 1) por maioria/vizinhança causal ou alternar por regra híbrida entre previsão binária (bordas) e interpolação (suaves).
- **Onde seria testada:** bancada isolada de blocos `4×4` e `8×8` comparada diretamente ao mapa completo e à interpolação intra-bloco.
- **Hipótese ou risco:** pode preservar nitidez de bordas melhor que a média linear em posições omitidas; risco de empates frequentes, complexidade excessiva de regras para explicar na apresentação e pouco ganho líquido sobre um mapa `8×8` de 2×2.
- **Como medir:** comparar SSE/PSNR e bytes reais no mesmo teto de bpp contra mapa completo e contra interpolação simples, além de tempo por imagem.
- **Responsável principal proposto / revisão:** Marcela e Fernandes / Bruno e Cauê.
- **Estado:** `hipótese`.

### 9.3 Blocos `8×8` e `16×16`, subdivisão e modos adaptativos
- **O que tenta fazer:** combinar blocos maiores (`8×8` com 1 tom, `8×8` com mapa reduzido `4×4` de sub-regiões `2×2`, `8×8` AMBTC completo de 64 bits, e eventualmente `16×16` uniforme em regiões muito planas) com subdivisão recursiva (*quadtree*) para `4×4` apenas onde há detalhe (base para Categoria B e complemento da A).
- **Onde seria testada:** primeiro no experimento V0 (`8×8` uniforme vs. 4×`4×4` A2) em sintéticas e depois nas 39 imagens oficiais.
- **Hipótese ou risco:** é a rota mais direta para atingir `<= 1,0` bpp com qualidade razoável (citada no PDF §3.5, p. 5); risco de artefatos de blocagem acentuados em `8×8`/`16×16` e custo de sinalização de árvore se houver muitos modos.
- **Como medir:** bytes físicos reais (`<= floor(W*H/8)` na B), PSNR médio das 39 imagens, contagem de uso por modo e tempo do encoder.
- **Responsável principal proposto / revisão:** Marcela e Fernandes / Bruno (decoder) e Cauê (revisão).
- **Estado:** `hipótese` (alinhada ao PDF §3.5; confirmar com Daniel se algum modo fugir de AMBTC).

### 9.4 Quantização dos tons com diferentes precisões
- **O que tenta fazer:** gravar os tons `a` e `b` com menos de 8 bits (ex.: 7, 6 ou 5 bits, ou `b` + diferença `a − b` quantizada — PDF §3.5, p. 5) para economizar 2 a 6 bits por bloco e reinvestir em blocos mais difíceis ou baixar a taxa.
- **Onde seria testada:** em `4×4` (Categoria A, ex.: `(7+7+15)/16 = 1,8125` bpp antes de sinalização) e combinada a `8×8` (Categoria B), sempre avaliando o corte ótimo A2 **já com os tons quantizados e reexpandidos** como o decoder os vê.
- **Hipótese ou risco:** economia previsível e simples de explicar; risco de criar degraus visíveis (*banding*) em gradientes suaves e reduzir o PSNR de imagens com poucos níveis (`gray21.512.pgm`, `ruler.512.pgm`).
- **Como medir:** comparar mesmo formato com tons 8 vs. 7 vs. 6 bits em bytes reais, SSE/PSNR e tempo de busca no encoder.
- **Responsável principal proposto / revisão:** Marcela e Fernandes / Bruno e Cauê.
- **Estado:** `hipótese`.

### 9.5 `CONST` e `DELTA` como ideias reaproveitadas do projeto anterior
- **O que tenta fazer:** reaproveitar os **conceitos** do projeto histórico de sensores (commit `cdb55d4`, sem copiar o protocolo antigo): `CONST` inspira blocos de um único tom sem mapa (já parcialmente refletido no caso `a == b` da A1, extensível a "quase uniformes" e a `8×8`/`16×16`); `DELTA` inspira codificar tons ou diferenças `a − b` usando pequenos desvios em relação a blocos vizinhos já reconstruídos.
- **Onde seria testada:** `CONST` (quase uniforme) no seletor de modos de blocos; `DELTA` na camada de serialização dos tons sobre um fluxo já decodificável.
- **Hipótese ou risco:** blocos quase uniformes podem economizar 15+ bits com pouca perda de SSE; deltas de tons dependem da correlação espacial real dos tons AMBTC (que o perfil de pixels originais ainda não comprovou) e criam dependência entre blocos no volante.
- **Como medir:** comparar codec completo com e sem `CONST`/`DELTA` medindo bytes reais em disco, PSNR e tempo, garantindo zero desvio na reconstrução quando a codificação de tons for sem perdas.
- **Responsável principal proposto / revisão:** Marcela e Fernandes / Cauê (contexto histórico) e Bruno (validação no decoder).
- **Estado:** `hipótese` (conceito `a == b` exato já está `implementada` e `testada` na A1).

### 9.6 Predição de tons, Golomb-Rice, Huffman e outras opções de entropia
- **O que tenta fazer:** aplicar predição causal dos tons (a partir dos blocos à esquerda e acima já reconstruídos) seguida de codificação sem perdas (Golomb-Rice, Huffman estático/por imagem ou RLE de blocos uniformes — PDF §3.5, pp. 5–6) sobre tons, IDs de modo ou mapas.
- **Onde seria testada:** primeiro em módulo isolado sobre os tons/modos já produzidos por A1/A2/V0 (verificando que a reconstrução permanece 100% idêntica byte a byte), depois integrada ao bitstream.
- **Hipótese ou risco:** pode gerar ganho extra sem alterar a qualidade (liberando orçamento para modos mais ricos); risco de a tabela de Huffman/parâmetros de Rice custarem mais bits do que economizam em imagens pequenas (`256×256`) ou ruidosas, além de acoplar custos no volante e aumentar a complexidade de explicação.
- **Como medir:** comparar tamanho físico exato em disco (incluindo tabela/parâmetros no cabeçalho), igualdade pixel a pixel contra a versão sem entropia e tempo de encoder/decoder.
- **Responsável principal proposto / revisão:** Fernandes e Marcela / Bruno (decoder) e Cauê (revisão).
- **Estado:** `hipótese`.

### 9.7 Filtro de emendas (*deblocking*), inclusive peso ajustado por imagem e gravado
- **O que tenta fazer:** aplicar no decoder um pós-processamento leve nas fronteiras entre blocos para suavizar degraus de blocagem (PDF §3.5, p. 6), com opção de o encoder ajustar um peso `w` por mínimos quadrados (`w = soma(d × (I − R)) / soma(d²)`) sobre o raster reconstruído `R`, quantizá-lo (ex.: 1 byte) e gravá-lo no cabeçalho (sem jamais vazar a imagem original para o decoder; detalhes iniciais em [`caue.md`](caue.md#experimento-de-restauração)).
- **Onde seria testada:** primeiro sobre a reconstrução A2 (e depois sobre Categoria B, onde a blocagem `8×8` é mais forte), comparando com peso fixo, peso ajustado por imagem e sem filtro sob o mesmo orçamento de bytes.
- **Hipótese ou risco:** custo de sinalização mínimo (1 a 2 bytes por imagem) e explicação matemática limpa; risco de borrar bordas nítidas ou piorar imagens sintéticas/de alto contraste (`ruler.512.pgm`) se o peso não puder zerar (`w = 0` deve preservar a reconstrução exata).
- **Como medir:** bytes reais (incluindo flag/peso), SSE/MSE/PSNR antes e depois do filtro nas 39 oficiais e nos 5 exemplos com ruído, e tempo de encoder/decoder.
- **Responsável principal proposto / revisão:** Cauê (apoio na formulação) com Marcela/Fernandes (ajuste no encoder) e Bruno (aplicação no decoder e validação).
- **Estado:** `hipótese` (e `confirmação necessária` com Daniel caso se use sinalização própria por imagem além de um deblocking fixo).

### 9.8 Gradiente e *learning rate* para parâmetros contínuos adequados
- **O que tenta fazer:** estudar otimização iterativa (descida de gradiente com taxa de aprendizado determinística) exclusivamente para **parâmetros contínuos** (por exemplo, múltiplos pesos de um pequeno filtro linear de pós-processamento ou ajuste suave de parâmetros contínuos), **sem tratar escolhas discretas** (como bits de mapa ou escolha de modo) como funções diferenciáveis.
- **Onde seria testada:** bancada exploratória separada, comparando diretamente contra solução fechada (mínimos quadrados) quando o modelo for linear.
- **Hipótese ou risco:** se houver um único peso linear, mínimos quadrados já dá solução exata sem *learning rate*; risco alto de adicionar complexidade, instabilidade numérica e tempo de CPU sem ganho real sobre solução fechada.
- **Como medir:** SSE/PSNR após quantização dos pesos, convergência determinística, bytes de sinalização e tempo de CPU no encoder.
- **Responsável principal proposto / revisão:** Cauê (estudo exploratório) / Marcela e Fernandes (revisão).
- **Estado:** `hipótese` (pesquisa opcional — só entra no codec se superar solução fechada com ganho comprovado e explicável).

### 9.9 ResEncoder, MAE e redes neurais (pesquisa opcional)
- **O que tenta fazer:** investigar como estudo exploratório posterior ideias de reconstrução residual ou pequenos modelos aprendidos — mantendo fronteira rígida: **não confundir interpolação determinística ou filtro linear simples com rede neural**.
- **Onde seria testada:** apenas fora da trilha principal de entrega, depois de haver soluções sólidas e válidas nas Categorias A e B.
- **Hipótese ou risco:** risco severo de custo de pesos no cabeçalho/código, violação da regra contra dados/ajustes sob medida nas imagens oficiais (PDF §3.4 itens 2 e 5, p. 5), estouro do limite de 60 s em C puro e dificuldade de toda a equipe explicar na apresentação (§6, p. 8).
- **Como medir:** custo total de parâmetros + bitstream em disco, validação fora da amostra (nunca treinar nas 39 oficiais e reportar generalização), PSNR na imagem de validação e tempo em C padrão.
- **Responsável principal proposto / revisão:** Cauê (pesquisa opcional) / toda a equipe (decisão de viabilidade).
- **Estado:** `confirmação necessária` (com o professor sobre enquadramento/regras) e `hipótese` (baixa prioridade).

### 9.10 Ideias inspiradas em JPEG / PNG adaptadas sem abandonar a base AMBTC
- **O que tenta fazer:** aproveitar princípios clássicos de imagem — como filtros preditivos por vizinhos (estilo PNG: esquerda, cima, média, Paeth) aplicados aos **tons AMBTC** entre blocos, ou varredura/agrupamento espacial e RLE de blocos uniformes — preservando a representação por truncamento de blocos (AMBTC) como núcleo.
- **Onde seria testada:** camada de codificação dos planos de tons e mapas de blocos sobre A1/A2/V0.
- **Hipótese ou risco:** preditores simples sobre tons são baratos e 100% em C padrão; risco de não reduzir bits se a variação entre tons de blocos vizinhos for alta ou se exigir overhead de seleção de filtro por linha/imagem; jamais substituir o núcleo AMBTC por DCT/JPEG completo (descaracterizaria o trabalho).
- **Como medir:** bytes físicos reais, preservação exata da reconstrução (quando sem perdas sobre os tons), PSNR e tempo.
- **Responsável principal proposto / revisão:** Fernandes e Marcela / Bruno e Cauê.
- **Estado:** `hipótese` (e `confirmação necessária` caso qualquer técnica se afaste do núcleo AMBTC).

### 9.11 Comparação de estratégias de busca: `SSE/bit`, busca gulosa, `lambda`, programação dinâmica e refinamento iterativo
- **O que tenta fazer:** comparar no motor do VOLENTE BTV algoritmos concretos de alocação de orçamento entre blocos: (a) guloso por maior `redução_SSE / bits_adicionais`, (b) busca por multiplicador `lambda` (`SSE + lambda × bits`, ex.: busca binária em `lambda`), (c) programação dinâmica (mochila exata em casos pequenos/médios com modos independentes) e (d) refinamento iterativo (trocas locais de modo sob o teto de bytes).
- **Onde seria testada:** primeiro em bancada pequena de `4×4` a `32×32` (onde enumeração/DP dá o ótimo exato como oráculo), depois nas 39 imagens oficiais.
- **Hipótese ou risco:** a DP garante ótimo exato quando os blocos são independentes, mas pode custar memória/tempo demais em `1024×1024` (`65.536` blocos); guloso e `lambda` são muito rápidos, mas podem deixar pequenos bytes ociosos perto do teto (onde refinamento iterativo ou ordenação gulosa final recupera qualidade).
- **Como medir:** lacuna de SSE contra o ótimo exato na bancada pequena, aproveitamento real do orçamento (`bytes` vs. teto), PSNR médio nas 39 imagens e tempo máximo do encoder em `1024×1024`.
- **Responsável principal proposto / revisão:** Fernandes e Marcela / Cauê (revisão matemática) e Bruno (medição e reprodução).
- **Estado:** `hipótese`.

---

## 10. Dados, bancadas e política de testes

Para evitar conclusões enganosas e respeitar integralmente as regras do enunciado (§2.3 p. 3 e §3.4 p. 5), cada tipo de dado tem um papel distinto:

| Conjunto / Tipo | Onde fica / Origem | Papel nos testes | Observação crítica |
|---|---|---|---|
| **Bancada interna (blocos/recortes pequenos)** | Fixtures geradas em `tests/` (ex.: `4×4`, `8×8`, `16×16`, `32×32`) | Conferência à mão, oráculos exaustivos e programação dinâmica do volante. | **Não são aceitos pela CLI `./encoder`**, que exige dimensões oficiais da §2.3; testar via funções internas de biblioteca em `tests/`. |
| **Imagens sintéticas oficiais** | Geradas deterministicamente em `tests/` (`128×128`, `maxval=255` e `maxval<255`) | Testes ponta a ponta da CLI (`encoder → decoder → avaliador`), regressões de contrato e casos extremos (toda uniforme, dois tons, alta textura). | Seguem as mesmas regras da CLI oficial, mas **não substituem** medição no conjunto oficial. |
| **39 imagens PGM oficiais** | `dados/oficiais/` (extraídas de `imagens_pgm.zip`, manifesto [`experimentos/a0/entradas.sha256`](../../experimentos/a0/entradas.sha256)) | Avaliação reproduzível de bpp máximo, PSNR médio e tempo; base para a planilha compartilhada. | 14 de `256×256`, 22 de `512×512`, 3 de `1024×1024`. Verificar SHA-256 antes e depois; nunca alterar os arquivos. |
| **5 exemplos com ruído** | `dados/exemplos/` (extraídos de `images.zip`) | Testes complementares de robustez (ruído sal e pimenta, comentários, `LF` final). | Ficam **fora** das médias e do `resultados.csv` oficial das 39 imagens. |
| **Imagem surpresa do professor** | Revelada apenas no dia da apresentação (§3.4, p. 5) | Confirmação ao vivo do ranking e generalização. | Proíbe ajustes sob medida para as 39 oficiais; exige decoder único e tratamento seguro de `P2`/`P5`, `maxval` e dimensões válidas. |
| **Computador do laboratório (IFCE)** | Ambiente real de avaliação | Validação do teto de **60 segundos por imagem** no encoder (§3.4, p. 5) e da compilação limpa no Lab. | Medições em máquina pessoal são apenas referência preliminar. |

---

## 11. Plano de entrega e organização por fase

### 11.1 Sequência recomendada até a entrega

1. **Alinhamento da equipe e revisão do que já foi integrado:** revisar os commits `a0f438f`..`09003dd`, combinar a divisão de responsabilidades proposta na Seção 2 e alinhar as dúvidas pendentes com o professor Daniel (incluindo o tratamento de **PSNR infinito** em `ruler.512.pgm`).
2. **Revisão e registro da Fase 4.2 (`experimentos/a2/`):** revisar os artefatos locais recém-gerados em `experimentos/a2/` e as atualizações de `scripts/avaliar_lote.py`, `tests/test_avaliar_lote.py`, `docs/arquitetura.md` e `README.md` antes de commitar, mantendo `experimentos/a0/` e `experimentos/a1/` intactos.
3. **Base segura da Categoria B (experimento V0):** definir em conjunto o contrato da nova versão binária, implementar o modo Seguro (`8×8` uniforme) e o modo detalhado (`4×4` A2) no encoder e o suporte correspondente no decoder.
4. **Bancada pequena do volante:** validar o seletor (Seguro/Atacante/Principal, `SSE/bit`, `lambda` e DP/força bruta em casos pequenos) com resultados calculáveis à mão.
5. **Integração e testes ponta a ponta:** validar `encoder → decoder → avaliador` em sintéticas `128×128`, nos 44 PGMs locais e com flags estritas + ASan/UBSan + validação Windows.
6. **Melhorias uma por vez:** incorporar somente melhorias que comprovem ganho real em PSNR sob o teto da categoria (ex.: 3 tons na Categoria A, modos intermediários `8×8` na B, quantização de tons, entropia ou filtro de emendas), sempre registrando uma rodada nova sem sobrescrever experimentos anteriores.
7. **Fechamento, laboratório e apresentação:** testar compilação e tempo (`<= 60 s`) no computador do laboratório, gerar e conferir o `resultados.csv` final no commit da planilha (até **13/12/2026 às 23h59**), atualizar tabela de evolução e **Declaração de uso de IA** no `README.md`, preencher as matrículas nos cabeçalhos de todos os `.c`/`.h`, preparar a branch `main` sem comentários no corpo dos fontes exibidos (§6, item 7, p. 9) e ensaiar a apresentação de todos os integrantes (**14/12** e **18/12/2026**).

### 11.2 Tabela por fase *(proposta do Cauê para alinhamento — não é atribuição já aceita)*

| Fase | O que fazer | Responsável principal | Apoio / revisão |
|---|---|---|---|
| **Categoria B e encoder** | Revisar A2, fechar o contrato binário da Categoria B (V0: `8×8` 1 tom + subdivisão `4×4` A2), implementar geração de candidatos e evoluir o `encoder` com uma melhoria por vez. | Marcela e Fernandes | Bruno e Cauê |
| **Bancada do volante** | Implementar e testar em bancada pequena os papéis Seguro/Atacante/Principal, comparar `SSE/bit`, `lambda`, DP e refinamento iterativo, e integrar o seletor ao `encoder` com orçamento exato. | Marcela e Fernandes | Cauê |
| **Decoder e imagens** | Estender o `decoder` para cada nova versão de formato mantendo compatibilidade A0/A1, zelar pelo módulo PGM (`struct pgm` do professor), criar imagens sintéticas e validar Windows/Linux. | Bruno | Marcela e Fernandes |
| **Testes e resultados** | Executar e auditar lotes isolados (Fase 4.2 A2, Categoria B V0 e rodadas seguintes), conferir `avaliador`, `resultados.csv`, SHA-256 dos datasets e medições no laboratório. | Bruno | Toda a equipe |
| **Fechamento e documentação** | Consolidar tabela de evolução, decisões, limitações, dúvidas com Daniel, Declaração de uso de IA (§5), cabeçalhos obrigatórios (§6), branch `main` limpa e roteiro da apresentação. | Cauê | Toda a equipe |

---

## 12. Regras de experimento e modelo de registro

**Regras operacionais para a equipe:**
- Faça **uma mudança por vez** (nunca misture duas melhorias sem medir a primeira separadamente).
- **Nunca sobrescreva experimentos anteriores:** preserve `experimentos/a0/`, `experimentos/a1/` e crie um novo subdiretório (`experimentos/a2/`, `experimentos/b_v0/`, etc.) para cada rodada oficial.
- Não confunda previsão teórica ou teste sintético com medição nas 39 imagens oficiais.

### Modelo curto para registrar cada experimento

```markdown
### Experimento <ID — ex.: A2 / B-V0 / A-3tons>
- **Hipótese:** <o que espera melhorar e sob qual limite de bpp>
- **Responsável e revisor:** <quem executou> / <quem revisou>
- **Estado:** <hipótese | em teste | verificado | descartado>
- **Imagem / dataset:** <bancada sintética | 39 oficiais (SHA-256 conferido) | 5 exemplos>
- **Versão do código e parâmetros:** <commit Git + flags exatas do encoder/decoder>
- **Comandos:** <comandos exatos de build isolado e execução>
- **Bytes reais e bpp:** <bytes totais, bpp máximo físico/CSV e elegibilidade inteira A/B>
- **SSE, MSE e PSNR:** <SSE total ou por bloco-chave, MSE, PSNR médio e média finita auxiliar>
- **Tempo e máquina:** <tempo máximo e total do encoder/decoder, CPU/SO/compilador e se foi no Lab>
- **Resultado e limitações:** <ganho ou perda real medido, casos extremos e limitações observadas>
- **Próximo passo:** <manter, ajustar, descartar ou confirmar ponto com o professor>
```
