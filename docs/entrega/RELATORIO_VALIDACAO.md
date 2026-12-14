# Relatório de validação do bundle 12f6bae

Data: 14/12/2026. Worktree: `../compressor-pgm-entrega`, branch `entrega/main37-validacao`. Resultado limitado aos procedimentos abaixo; não declara conformidade integral enquanto houver testes humanos/laboratoriais pendentes.

## Referência e isolamento

- Bundle `~/Downloads/main37.bundle`: verificado; commit da referência `12f6bae3cf467e774f812b83ced8f24d69cf4dac`, ancestral de `origin/main` observado em `f10f9a8cfb75fe45e3b2992b0f8cbf6a8f9e7e66`; integração feita por fast-forward no worktree.
- Branch de validação publicada sem force push. `main` e `trabalho-final` não foram alteradas por este trabalho. Fontes oficiais permanecem exatamente os do bundle.
- O status do worktree deve ser conferido com `git status --short --branch`; arquivos de auditoria em `build/` são locais/ignorados.

## Reprodução e resultados

A validação foi repetida depois dos commits de nomenclatura `751203f` (AMBTC) e `5d7d782` (interpolação do mapa): testes estritos e ASan/UBSan passaram; o benchmark manteve o resultado de referência `12f6bae`, incluindo CSV idêntico e 74/74 hashes. As edições não alteraram fluxo algorítmico ou formato; a interpolação preservou a fórmula e ordem dos termos.

| Verificação | Evidência | Resultado | Classificação |
| --- | --- | --- | --- |
| Build estrito C11 | `make CFLAGS='-Wall -Wextra -Werror -pedantic -O2 -std=c11'` | compilou encoder, decoder, avaliador e testes sem avisos | Aprovado |
| Suítes C e Python | `make test` | 8 suítes C, 53.310 verificações; 24 testes Python | Aprovado |
| ASan/UBSan | build isolado com `-fsanitize=address,undefined`, `halt_on_error=1`, leak detection ativa | suítes acima passaram sem relatório de ASan/UBSan/LSan | Aprovado para estes testes |
| Independência dos programas | Makefile liga `encoder`, `decoder`, `avaliador` separadamente; benchmark executa os três via arquivos | fluxo completo reproduzido | Aprovado |
| Corpus oficial | `dados/oficiais/` | 37 PGM | Aprovado |
| Benchmark e CSV | `make benchmark`; `cmp` do CSV | CSV reproduzido byte a byte; 37 linhas | Aprovado |
| Média PSNR | recomputada dos 37 registros | 36,6476588108 dB, arredondada a 36,647659 | Aprovado |
| Taxa física | bytes reais dos 37 `.bin` | total 1.163.264; máximo 1.000000 bpp; zero acima de 1 bpp | Aprovado |
| Hashes/artefatos | manifesto `resultados/categoria_b/artefatos.sha256` | 74/74 (37 bitstreams + 37 reconstruções) idênticos | Aprovado |
| Intensivo sintético independente | `python3 scripts/auditar_robustez.py --saida build/auditoria-robustez` | 17 casos completos, 8 PGMs inválidos rejeitados, orçamento/dimensões/maxval/SSE conferidos | Aprovado no escopo executado |
| Apresentação sem comentários no corpo | `make apresentacao`; teste no makefile gerado | 53.310 checks C + 24 Python passaram | Aprovado |
| 60 s por imagem no laboratório | precisa executar na máquina do laboratório | não medido aqui | Pendente de teste no laboratório |
| Confirmações sobre PGM, notebook, declaração de IA e revisão final | itens listados no README §15 | dependem de responsáveis humanos/professor | Pendente de verificação humana |

A média foi calculada sem substituir infinitos por valores finitos. Os 37 valores desta tabela são finitos. O harness compara SSE diretamente dos pixels; como o avaliador arredonda MSE a quatro casas, a validação auxiliar respeita a tolerância de arredondamento.

### Cobertura independente adicional

O harness gera P2 e P5, dimensões quadradas 128, 256, 512 e 1024, maxval reduzido 15, uniformes, rampa, bordas horizontal e diagonal, textura e sequência pseudoaleatória seed `20261214`. As 17 codificações completaram encoder→bitstream→decoder→PGM→avaliador; todas respeitaram `8 × bytes <= pixels`. Testou magic incorreto, PGM retangular, maxval 0 e 256, P2/P5 truncados, valor >maxval e dimensão não permitida. Testou recusa de destinos preexistentes sem alteração do conteúdo, reprodutibilidade do bitstream e recusa do decoder a truncamento e byte extra. Padding inválido, limites de orçamento e bitstream excedente também têm vetores na suíte unitária versionada.

**Limites:** campanha sintética finita, apenas uma seed aleatória explícita e sem prova formal de ausência de falhas; tempo local não certifica o laboratório. Nenhum defeito foi observado. Não foi alterada lógica do algoritmo.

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
5. Publicação na `main` só depois de revisão e autorização explícita da Marcela.
