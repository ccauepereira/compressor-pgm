# Relatório de validação do bundle 12f6bae

Data: 14/12/2026. Worktree: `../compressor-pgm-entrega`, branch `entrega/main37-validacao`. Resultado limitado aos procedimentos abaixo; não declara conformidade integral enquanto houver testes humanos/laboratoriais pendentes.

**Nota de escopo:** este documento registra medições do checkout `compressor-pgm` e dos commits explicitamente identificados aqui. O checkout atual é `sensor-data`, com `origin/main` em `3f88782`; os números históricos não substituem uma execução de `make verificar` neste HEAD. A seção de atualização abaixo descreve o estado observado naquela data, não o estado Git atual.

## Atualização de estado — 14/12/2026, tarde

- A `main` avançou por fast-forward até `d760878319dba22bf167a4f4790351aaa2d1a883`, o mesmo commit da branch `entrega/main37-validacao`, sem merge e sem force push. As menções a `origin/main` em `f10f9a8` e a "publicação aguardando autorização" neste arquivo descrevem o momento em que ele foi escrito.
- Depois de `d760878`, Bruno subiu na `main` só documentação: `README.md` reorganizado, `docs/estudo/notebook_estudos.ipynb` corrigido e `docs/entrega/RELATORIO_FINAL.md`, `REVISAO_NOTEBOOK.md`, `DECLARACAO_IA_PENDENCIAS.md` e `evidencias/`. Código, `Makefile`, scripts, testes, `dados/` e `resultados/` continuam idênticos ao checkpoint `acb3c1b`.
- Verificação no commit `5b51517e450bd0ffd1bbde9e23f1def7bf6e6238` da `main` (Ubuntu/WSL2, GCC 15.2.0, `-Werror`): `make verificar` passou com 53.310 verificações C, 24 testes Python, 37/37 imagens até 1 bpp, 1.163.264 bytes, PSNR médio 36,647659 dB, CSV idêntico e 74/74 hashes. `make apresentacao` gerou a cópia, que compilou e passou nos testes.
- A `trabalho-final` não foi alterada (último commit em 13/12).
- Pendências humanas e de laboratório continuam as mesmas listadas abaixo. Novidades: tempo local máximo de 10,8 s por imagem (não substitui o laboratório) e notebook corrigido em 6 células; a visualização no Jupyter ainda não foi registrada.

## Referência e isolamento

- Bundle `~/Downloads/main37.bundle`: verificado; `f10f9a8cfb75fe45e3b2992b0f8cbf6a8f9e7e66` (`origin/main`) é ancestral de `12f6bae3cf467e774f812b83ced8f24d69cf4dac`; a referência do bundle foi integrada por fast-forward em worktree isolado. `12f6bae` também é ancestral da branch de continuidade.
- Branch de validação publicada sem force push. `main` e `trabalho-final` não foram alteradas por esta sessão. Em relação ao bundle, os arquivos-fonte `src/ambtc/ambtc.c` e `src/volante/interpolacao_mapa.c` foram refatorados; portanto não são textualmente idênticos. A equivalência observável foi verificada por testes e pelo benchmark, CSV e hashes nas entradas disponíveis.
- O status do worktree deve ser conferido com `git status --short --branch`; arquivos de auditoria em `build/` são locais/ignorados.

## Reprodução e resultados

### Atualização de encerramento — checkpoint acb3c1b

Validação humana informada por Marcela: ela executou pessoalmente make executar e make verificar. Confirmou 53.310 verificações C sem falhas, 24 testes Python aprovados, 37/37 imagens dentro de 1 bpp, PSNR médio 36,647659 dB, 1.163.264 bytes, CSV idêntico ao versionado e 74/74 hashes SHA-256 idênticos. Como fontes, scripts e configuração não mudaram após esse checkpoint, a suíte completa não foi repetida nesta etapa de encerramento.

Também foi executado novamente o verificador sobre os artefatos do benchmark já existentes, sem recomprimir as imagens: CSV idêntico e 74/74 hashes aprovados. A branch de continuidade estava no checkpoint acb3c1b e limpa antes das alterações documentais; origin/main (f10f9a8) é ancestral da branch, assim como o bundle 12f6bae.

Os oito módulos prioritários foram concluídos: ambtc.c, interpolacao_mapa.c, metricas.c, pgm.c, bitstream.c, predicao.c, residual.c e misto.c. A Sessão 15 simplificou o Makefile de 338 para 238 linhas, preservou os alvos existentes e adicionou aliases em português e verificação consolidada. A limpeza da ferramenta de comentários foi auditada em 34 fontes C/H; nenhuma diferença foi encontrada, pois os corpos já estavam sem comentários.

### Divergência da referência V4

Os valores históricos arquivados permanecem sem alteração. A execução atual de make benchmark-v4 produziu 31,124067 dB, 1.161.699 bytes e máximo de 0,999985 bpp, com divergência em 18/74 hashes do manifesto histórico. A regra do Makefile original f30936a reproduziu o mesmo CSV atual, portanto a divergência não foi introduzida pela refatoração do Makefile; a causa específica não foi investigada. A validação da configuração escolhida continua aprovada pelo CSV e manifesto próprios, conferidos separadamente.

### Pendências para transferência

- Medir o limite de 60 segundos por imagem na máquina do laboratório.
- Confirmar com o professor a política para maxval não atingido e LF final após raster P5.
- Registrar as versões exatas das ferramentas de IA por integrante; não presumir modelo ou versão de Codex/ChatGPT.
- Confirmar o compilador do laboratório e resolver os marcadores de cabeçalho usando evidência real.
- Inspecionar visualmente fórmulas, tabelas, figura e fluxograma do notebook no Jupyter e GitHub.
- Fazer a revisão humana final da equipe, defesa e requisitos de apresentação.

Bruno deve clonar entrega/main37-validacao, conferir o HEAD, executar make executar IMAGEM=dados/oficiais/house.pgm e make verificar, e consultar esta lista antes de propor integração. O candidato estável isolado para a main é 12f6bae3cf467e774f812b83ced8f24d69cf4dac; o HEAD refatorado acb3c1b só poderá ser publicado na main com autorização expressa da Marcela. Não houve publicação na main nesta sessão.

## Rodadas de benchmark e relação com a referência

1. **Baseline exato:** worktree detached no commit `12f6bae3cf467e774f812b83ced8f24d69cf4dac`; build estrito, `make test` (53.310 verificações C e 24 testes Python), `make benchmark`, `cmp` do CSV e verificação integral do manifesto: 74/74 hashes aprovados. Resultado: média `36,647659 dB`, bytes `1.163.264`, bpp máximo `1,000000`, 0/37 acima do teto.
2. **Refatorações C até `dd2404b`:** branch de continuidade até esse checkpoint; build e testes estritos (53.310 verificações C e 24 testes Python), benchmark completo, CSV idêntico e 74/74 hashes aprovados. Uma rodada final isolada ASan/UBSan sobre todos os módulos, com LeakSanitizer ativo, também passou nas suítes sem relatório. Os resultados medidos coincidem com o baseline nas 37 entradas; isso não torna os fontes textualmente iguais nem prova equivalência para todas as entradas.
3. **Execução interrompida:** uma repetição redundante de `make benchmark` foi cancelada após 24 bitstreams; não foi considerada benchmark completo e não embasa métricas, CSV ou hashes.

Até `dd2404b`, os oito módulos C prioritários já estavam refatorados: `src/ambtc/ambtc.c`, `src/volante/interpolacao_mapa.c`, `src/avaliacao/metricas.c`, `src/imagem/pgm.c`, `src/formato/bitstream.c`, `src/volante/predicao.c`, `src/volante/residual.c` e `src/volante/misto.c`. Os diffs revisados tratam de nomes locais e constantes descritivas (incluindo a substituição dos literais `7`/`49` por constantes derivadas na interpolação); nenhuma alteração foi intencionalmente feita à sintaxe binária, CLI, lógica matemática ou critérios de desempate. A comparação de saída cobre a suíte e as 37 imagens oficiais. O checkpoint mais recente de código e configuração é acb3c1bfa60224c51d90f5980574434edd540ab7, que inclui a simplificação do Makefile; a limpeza de comentários também foi concluída sem alterações nos 34 fontes C/H.

| Verificação | Evidência | Resultado | Classificação |
| --- | --- | --- | --- |
| Build estrito C11 | `make CFLAGS='-Wall -Wextra -Werror -pedantic -O2 -std=c11'` | compilou encoder, decoder, avaliador e testes sem avisos | Aprovado |
| Suítes C e Python | `make test` | 8 suítes C, 53.310 verificações; 24 testes Python | Aprovado |
| ASan/UBSan final | `BUILD_DIR=build/san`, `-fsanitize=address,undefined`, `ASAN_OPTIONS=detect_leaks=1:halt_on_error=1`, `UBSAN_OPTIONS=halt_on_error=1` | suíte inteira no build isolado; sem relatório de ASan, UBSan ou LSan | Aprovado para estes testes |
| Independência dos programas | Makefile liga `encoder`, `decoder`, `avaliador` separadamente; benchmark executa os três via arquivos | fluxo completo reproduzido | Aprovado |
| Corpus oficial | `dados/oficiais/` | 37 PGM | Aprovado |
| Benchmark e CSV | `make benchmark`; `cmp` do CSV | CSV reproduzido byte a byte; 37 linhas | Aprovado |
| Média PSNR | recomputada dos 37 registros | 36,6476588108 dB, arredondada a 36,647659 | Aprovado |
| Taxa física | bytes reais dos 37 `.bin` | total 1.163.264; máximo 1.000000 bpp; zero acima de 1 bpp | Aprovado |
| Hashes/artefatos | manifesto `resultados/categoria_b/artefatos.sha256` | 74/74 (37 bitstreams + 37 reconstruções) idênticos | Aprovado |
| Intensivo sintético independente | `python3 scripts/auditar_robustez.py --saida build/auditoria-robustez` | 17 casos completos, 8 PGMs inválidos rejeitados, orçamento/dimensões/maxval/SSE conferidos | Aprovado no escopo executado |
| Refatoração de PGM (`8c599fd`) | build/testes C e Python estritos; benchmark; `cmp` CSV; manifesto SHA-256 | 53.310 verificações C, 24 testes Python, 37/37 sob teto, CSV idêntico, 74/74 hashes | Aprovado no escopo executado |
| Refatoração de bitstream (`5718e2f`) | build/testes C e Python estritos; benchmark; `cmp` CSV; manifesto SHA-256 | 53.310 verificações C, 24 testes Python, 37/37 sob teto, CSV idêntico, 74/74 hashes | Aprovado no escopo executado |
| Refatoração de predição (`26d9730`) | build/testes C e Python estritos; benchmark; `cmp` CSV; manifesto SHA-256 | 53.310 verificações C, 24 testes Python, 37/37 sob teto, CSV idêntico, 74/74 hashes | Aprovado no escopo executado |
| Refatoração de residual (`f9137a7`) | build/testes C e Python estritos; benchmark; `cmp` CSV; manifesto SHA-256 | 53.310 verificações C, 24 testes Python, 37/37 sob teto, CSV idêntico, 74/74 hashes | Aprovado no escopo executado |
| Refatoração de misto (`dd2404b`) | build/testes C e Python estritos; benchmark; `cmp` CSV; manifesto SHA-256 | 53.310 verificações C, 24 testes Python, 37/37 sob teto, CSV idêntico, 74/74 hashes | Aprovado no escopo executado |
| Apresentação sem comentários no corpo | `make apresentacao`; teste no makefile gerado | 53.310 checks C + 24 Python passaram | Aprovado |
| 60 s por imagem no laboratório | precisa executar na máquina do laboratório | não medido aqui | Pendente de teste no laboratório |
| Confirmações sobre PGM, notebook, declaração de IA e revisão final | itens listados no README §15 | dependem de responsáveis humanos/professor | Pendente de verificação humana |

A média foi calculada sem substituir infinitos por valores finitos. Os 37 valores desta tabela são finitos. O harness compara SSE diretamente dos pixels; como o avaliador arredonda MSE a quatro casas, a validação auxiliar respeita a tolerância de arredondamento.

### Cobertura independente adicional

O harness gera P2 e P5, dimensões quadradas 128, 256, 512 e 1024, maxval reduzido 15, uniformes, rampa, bordas horizontal e diagonal, textura e sequência pseudoaleatória seed `20261214`. As 17 codificações completaram encoder→bitstream→decoder→PGM→avaliador; todas respeitaram `8 × bytes <= pixels`. Testou magic incorreto, PGM retangular, maxval 0 e 256, P2/P5 truncados, valor >maxval e dimensão não permitida. Testou recusa de destinos preexistentes sem alteração do conteúdo, reprodutibilidade do bitstream e recusa do decoder a truncamento e byte extra. Padding inválido, limites de orçamento e bitstream excedente também têm vetores na suíte unitária versionada.

**Limites:** campanha sintética finita, apenas uma seed aleatória explícita e sem prova formal de ausência de falhas; tempo local não certifica o laboratório. Nenhum defeito foi observado. Não foi alterada lógica do algoritmo.

## Limpeza de comentários nos fontes

A ferramenta versionada `ferramentas/remover_comentarios.c`, compilada como `build/remover_comentarios`, foi executada sobre todos os 34 arquivos `.c/.h` rastreados (`apps`, `ferramentas`, `include`, `src` e `tests`). A ferramenta preservou byte a byte os blocos iniciais de identificação. Uma segunda passagem gerou saídas idênticas às primeiras. As primeiras saídas também coincidiram byte a byte com os fontes versionados: não havia comentários no corpo a remover, então nenhum `.c/.h` foi regravado. Essa é uma verificação de estado, não uma alegação de que a limpeza alterou código.

Após essa auditoria: build C11 estrito sem warnings; 53.310 verificações C e 24 testes Python; ASan/UBSan com `detect_leaks=1` sem relatórios; benchmark integral nas 37 entradas; CSV igual por `cmp`; manifesto com 74/74 hashes; `git diff --check` sem erros. O benchmark manteve 1.163.264 bytes, média 36,647659 dB, bpp máximo 1,000000 e zero imagens acima do teto.

## Auditoria estrutural do notebook

`docs/estudo/notebook_estudos.ipynb` parseia como JSON nbformat 4.5, contém 31 células Markdown, zero células de código e zero outputs salvos. Foram encontrados 25 links locais e todos os destinos existem, incluindo `figuras/house_comparacao.png` e links aos módulos. A imagem foi inspecionada como arquivo estático; isso não valida sua renderização dentro do notebook.

Há fórmulas LaTeX em nove células (1, 2, 5, 6, 9, 11, 12, 25, 27), tabelas Markdown em sete (7, 9, 12, 17, 22, 25, 28) e um fluxograma textual com setas na célula 5. Esses elementos ainda precisam de inspeção visual em Jupyter e GitHub. O notebook tem só a figura local mencionada; não contém diagrama Mermaid/Graphviz. O resultado atual de `house.pgm` (32.768 bytes, MSE 16,1115, PSNR 36,059453) coincide com o CSV oficial; valores dos painéis históricos foram mantidos como históricos e não foram recalculados nesta auditoria.

O trecho de `ambtc.c` na célula 8 foi atualizado para os identificadores atuais (`indice`, `quantidade_baixa`, `soma_quadrados_baixos`, etc.). A validação estrutural não equivale a renderização visual aprovada.

## Matriz dos requisitos do enunciado

| Requisito | Procedimento/evidência | Estado | Necessita confirmação humana? |
| --- | --- | --- | --- |
| Três programas independentes | build separado e fluxo completo do benchmark/harness | Aprovado | Não |
| Entrada PGM P2/P5 | suítes, harness e round-trip encoder/decoder | Aprovado no escopo executado | Não |
| Dimensões quadradas 128/256/512/1024 | harness, além do corpus oficial | Aprovado | Não |
| maxval até 255 e maxval inferior | testes específicos + PGM maxval 15 | Aprovado no escopo executado | Não |
| Imagem surpresa sem identificação no encoder | harness sintético independente; CLI recebe somente PGM | Aprovado como simulação | Não |
| Categoria B <=1 bpp por arquivo físico | 37/37 e 17/17, bytes reais | Aprovado | Não |
| CSV conforme seção 3.3 | CSV oficial byte a byte; 37 linhas e oito campos | Aprovado | Não |
| PSNR/MSE; SSE=0 infinito | avaliador/testes; não houve PSNR infinito nas 37 linhas | Aprovado matematicamente/testado por suíte | Não |
| Reprodutibilidade do resultado | CSV e 74 SHA-256 | Aprovado | Não |
| Segurança de memória/overflow/OOB | ASan/UBSan + casos inválidos e testes C | Aprovado nos testes executados | Não; cobertura não exaustiva |
| Limite de 60 s no computador do laboratório | medir cada entrada na máquina real | Pendente de teste no laboratório | Sim, logística do laboratório |
| Política do maxval e LF P5 para surpresa | resposta do professor | Pendente de verificação humana | Sim, professor |
| Notebook renderizado no Jupyter/GitHub | inspeção visual ainda não registrada | Pendente de verificação humana | Sim |
| Declaração completa de ferramentas/versões de IA | README tem itens em aberto por integrante | Pendente de verificação humana | Sim, equipe |
| Versão do compilador do laboratório nos cabeçalhos | versão real não disponível; placeholders existentes | Pendente de teste no laboratório | Sim, equipe/lab |
| Defesa e entendimento de todos os módulos | material individual de estudo não prova defesa | Pendente de verificação humana | Sim, cada integrante/professor |
| Requisitos visuais e formais de entrega | revisão da apresentação física | Pendente de verificação humana | Sim |

## Pendências específicas do README

| Pendência no README/metadados | Requisito | Verificação necessária | Evidência atual | Resultado | Confirmação humana |
| --- | --- | --- | --- | --- | --- |
| Tempo <60 s em cada imagem no laboratório | §3.4: limite por imagem | cronometrar benchmark na máquina do laboratório e registrar compiler/build | tempo local medido; metadados reconhecem limite ainda pendente | Pendente | Sim, responsável pelo lab |
| Interpretação de maxval que não é atingido e LF único após raster P5 | §4 PGM/contrato de entrada | confirmar o comportamento permitido em imagem surpresa | parser aceita política documentada; suite e corpus comprovam comportamento, não a interpretação do professor | Pendente | Sim, professor |
| Renderização do notebook | exigência de apresentação/clareza | abrir notebook no Jupyter e GitHub, inspecionar fórmulas/tabelas/diagramas | notebook versionado; inspeção visual ausente | Pendente | Sim |
| Compilador no laboratório e placeholders nos cabeçalhos | rubrica de fontes/ambiente | compilar no lab, registrar `gcc --version`, atualizar cabeçalhos somente com valor comprovado | GCC local 15.3; metadados de execução anterior 13.3; fonte mantém `[CONFERIR NA ENTREGA]` | Pendente | Sim, equipe/lab |
| Versões exatas das IAs por participante | §5 | cada integrante confirma ferramenta/versão/prompts/contribuições | README lista ferramentas, declara que faltam versões por pessoa | Pendente | Sim, cada integrante |
| Revisão humana final | rubrica/entrega | revisão conjunta do código, PDF, apresentação e declaração | não há aceite humano nesta auditoria | Pendente | Sim |

Nenhuma pendência foi removida. Não é possível afirmar conformidade integral antes dos itens laboratoriais e humanos.

## Próximos passos

1. Bruno clona a branch e repete comandos do [CONTINUIDADE.md](CONTINUIDADE.md), anotando o HEAD e ferramentas.
2. Bruno executa tempo por imagem no laboratório, em particular 1024×1024, e reporta condições de máquina.
3. A equipe/professor resolve as pendências de PGM, notebook, declaração IA e placeholders.
4. Só então planejar refatoração incremental e medir hashes/CSV de regressão depois de cada módulo.
5. Publicação na `main` só depois de revisão e autorização explícita da Marcela. (Atualização: a `main` avançou por fast-forward até `d760878`.)
