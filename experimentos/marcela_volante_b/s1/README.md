# Sessão 07 — S1: seleção gulosa binária

S1 é uma experiência isolada sobre **V1 + M01**. Ela mantém a geração de candidatos, o corte original pela SSE detalhada, o envelope binário e o decoder; substitui somente a seleção lambda e os reparos posteriores por uma reserva uniforme e uma promoção por macrobloco. Não usa Pareto e não altera fontes oficiais.

## Conclusão sobre a hipótese

A hipótese foi confirmada para o filtro original, com prova sob o contrato de A2 e verificação nos candidatos reais. A2 procura os cortes entre valores distintos de cada quadrante 4×4 e calcula os dois tons com o mesmo arredondamento inteiro empregado na reconstrução. Para erro quadrático, um agrupamento ótimo em dois tons pode ser ordenado por intensidade; por isso os cortes examinados por A2 incluem uma solução tão boa quanto qualquer atribuição binária de dois tons. Aplicado separadamente aos quatro quadrantes, o melhor SSE detalhado é menor ou igual ao SSE de qualquer modo global de dois tons, ainda que o mapa global seja espacialmente interpolado e não siga o limiar local.

O filtro mantém interpolado e completo somente quando `SSE_modo <= SSE_detalhado`. Junto da desigualdade acima, isso força igualdade para toda opção global não uniforme elegível. Empates de arredondamento, múltiplos cortes ótimos e a normalização dos rótulos alto/baixo não mudam o SSE reconstruído. O limite uniforme também não cria uma exceção: A2 pode representar uma região constante com SSE zero. O escape de 11 bits para o uniforme 255 altera custo, não qualidade.

Na instrumentação das 39 imagens foram registrados 153.600 macroblocos e 614.400 linhas de candidato (quatro modos por bloco). As 598.964 opções estruturalmente válidas tiveram SSE recontada a partir da reconstrução de cada modo, sem divergências. O corte original excluiu 287.616 modos interpolados/completos estruturalmente válidos. Em cada um dos 153.600 blocos, todas as opções não uniformes que passaram pelo filtro original apresentaram um único SSE; a fronteira custo/SSE deixou no máximo uma promoção além da reserva uniforme. `contraexemplos_hipotese.csv` contém somente o cabeçalho porque não houve contraexemplo no corpus.

O CSV integral registra, por macrobloco e modo, custo total, SSE prevista/recontada, validade estrutural, elegibilidade e exclusão. Opções estruturalmente inválidas mantêm seus campos numéricos como zero e estão marcadas `false`; esses zeros não são métricas de candidato.

## Algoritmo e limites

Para cada macrobloco, S1 conserva o modo uniforme como reserva. Entre modos estruturalmente válidos que passaram pelo filtro e melhoram a SSE uniforme, escolhe o menor SSE; em empate, usa o menor custo total e depois o menor identificador de modo. Assim resta no máximo uma promoção. O custo marginal é `custo_total_promoção - custo_total_uniforme`, com o uniforme de 255 custando 11 bits quando se aplica o escape. O orçamento disponível já desconta o cabeçalho efetivo e todos os uniformes reservados.

As promoções positivas passam pelo `volente_selecionar_guloso` do V0. Esse helper ordena por razão ganho/custo usando produtos cruzados `uint64_t` de operandos limitados a `UINT32_MAX`, desempata por menor custo e índice raster, aceita apenas itens que cabem e continua após uma promoção que não caiba. A soma adicional é revalidada contra a folga. SSE por macrobloco fica abaixo de 4.161.600 para pixels de 8 bits; ganho, custo e produtos cabem nos limites conferidos pelo helper. O cabeçalho e a serialização final continuam sujeitos às verificações existentes de bits e bytes.

Essa ordenação é uma heurística para mochila 0–1, não uma solução exata. O oráculo enumerou 468 instâncias de 4 a 10 promoções extraídas dos candidatos oficiais; comparou o helper C real com enumeração exata. C e a referência gulosa concordaram em 468/468, mas a gulosa atingiu o ótimo em 462/468. Em seis instâncias perdeu qualidade; o maior gap foi 88.881 unidades de SSE de ganho (4,9422% do ótimo). O contraexemplo clássico com capacidade 10 — ganhos/custos `(12,6)`, `(9,5)`, `(9,5)` — também mostra a limitação: a gulosa escolhe 12, enquanto o ótimo soma 18.

Complexidade de seleção: `O(n log n)` tempo por imagem e `O(n)` memória temporária, dominada pela ordenação do helper V0. A análise de candidatos do V1 permanece fora dessa conta e não é simplificada.

## Comparação E1 / S1 nas 39 imagens

E1 é V1 + M01 com lambda viável, preenchimento guloso e reparos originais. S1 usa a mesma composição, mas executa somente o seletor binário acima. Os dois executáveis geram as próprias opções com `v1_analisar_macrobloco`; a instrumentação foi comparada com o CSV comum dos candidatos, produzido uma vez. O cálculo de SSE prevista lê os modos efetivamente serializados e soma as opções da matriz; o SSE real é recontado nos pixels decodificados.

| Medida | E1 | S1 |
|---|---:|---:|
| PSNR médio real | 31,896791506 dB | 31,956363716 dB |
| Diferença média S1 − E1 | — | +0,059572210 dB |
| Imagens com menor SSE / empate / maior SSE | — | 10 / 29 / 0 |
| Maior ganho individual | — | +2,319885250 dB em `ruler.512.pgm` |
| Maior perda individual | — | 0 dB |
| Violações de 1 bpp / falhas / divergências SSE previsto-real | — | 0 / 0 / 0 |

As três imagens prioritárias tiveram 5 repetições por versão; as outras 36 tiveram 3. Todas as 39 entradas conferiram com `experimentos/a0/entradas.sha256`. Os bitstreams foram determinísticos dentro de cada versão e todas as reconstruções validaram dimensão, `maxval` e orçamento.

`ruler.512.pgm` passou de SSE 30.496.792 / 27,473661251 dB para SSE 17.875.806 / 29,793546501 dB, com 1,000000 bpp nas duas versões e folga de 6 bits. A ponte `5.2.10.pgm` passou de SSE 42.288.690 para 42.274.078 (+0,001500876 dB), usando mais 4 bits úteis e deixando 12 bits de folga. `4.1.03.pgm` melhorou 36 unidades de SSE (+0,000132476 dB). A tabela integral por imagem está em `resultados/oficiais_mediana.csv`; cada repetição está em `resultados/oficiais_repeticoes.csv`.

No agregado, os totais de distribuição de modos foram idênticos: 81.461 uniformes, 245 interpolados, 2.984 completos e 68.910 detalhados. A contagem por imagem mudou em duas imagens, embora os totais globais coincidam. A diferença S1−E1 na folga foi −4 a +19 bits; mediana 0, com 1 imagem usando mais folga, 37 empatadas e 1 deixando mais bits ociosos.

Tempos medidos no computador local, com `clock()` dentro do encoder para CPU e relógio monotônico externo para o tempo total. Mediana entre as medianas por imagem:

| Trecho | E1 | S1 | Razão mediana por imagem S1/E1 |
|---|---:|---:|---:|
| Geração/análise de candidatos, CPU | 0,033484 s | 0,037046 s | 0,9614 |
| Seleção apenas, CPU | 0,004129 s | 0,000679 s | 0,1510 |
| Codificação total, wall | 0,043643 s | 0,042324 s | 0,8993 |

Os tempos incluem ruído de execução e não representam o laboratório. A diferença da geração/análise foi pequena e não permite afirmar uma redução robusta. A seleção foi menor nas medições locais; a mudança no tempo total foi mais moderada. Nenhum resultado autoriza integração automática; S1 é uma proposta experimental e ainda requer revisão humana e alinhamento da equipe.

## Artefatos e reprodução

- `patches/S1-guloso-binario.patch`: alterações isoladas aplicadas depois da composição V1 e M01.
- `src/formato_v1_s1.c/.h`: helper que escolhe uma promoção por macrobloco e chama o seletor V0.
- `tests/test_seletor_s1.c`: casos de folga zero/exata, ganho zero, empate, promoção cara seguida de barata, custos uniformes distintos, SSE empatada com custos diferentes e uniforme branco/escape.
- `inspecionar_candidatos_s1.c`: exporta as quatro opções e reconta o SSE por reconstrução direta.
- `resultados/candidatos_oficiais_39.csv`: matriz integral regenerável (84 MiB); omitida do Git.
- `resultados/analise_candidatos_por_imagem.csv`, `analise_candidatos.json` e `contraexemplos_hipotese.csv`: contagens e exceções à hipótese.
- `resultados/oficiais_mediana.csv`, `oficiais_repeticoes.csv` e `resumo.json`: métricas por imagem, amostras temporais e agregado.
- `resultados/oraculo/`: 468 instâncias pequenas, gaps exatos e contraexemplos da mochila.
- `referencias.sha256`: hashes dos arquivos obrigatórios versionados, verificáveis em checkout limpo.
- `referencias_imagens.sha256`: hashes das 39 imagens oficiais externas; o corpus não é versionado.
- `resultados/candidatos_oficiais_39.sha256`: hash da matriz regenerável, separado do manifesto do checkout.

O arquivo `patches/S1-guloso-binario.patch` é um diff unificado; `git diff --check` sobre o próprio artefato aponta espaços em linhas vazias e prefixos de recipe/tab que fazem parte do payload do patch. Eles preservam o Makefile resultante. O patch foi aplicado com sucesso na reprodução completa e `make check` passou nas cópias E1/S1. Esses avisos são inerentes ao conteúdo serializado do patch, não arquivos temporários ou fontes oficiais modificados.

Requisitos: Bash, Git, GNU patch, tar, GCC, Make e Python 3.14 ou compatível. As reconstruções e binários ficam no diretório de saída fora do repositório:

```bash
bash experimentos/marcela_volante_b/s1/reproduzir_s1.sh /tmp/volante-s1-repro
```

O diretório de saída deve ainda não existir. O script reconstrói E1 e S1 a partir do commit-base `6c2976f1de9597294c47ce92d45234bc66d8cb71`; não usa temporários de sessões anteriores. Ele gera `candidatos_oficiais_39.csv` com 614.400 registros e estas colunas: `imagem,bloco_x,bloco_y,modo,custo_total,sse_previsto,sse_recontado,estruturalmente_valido,elegivel_filtro_original,elegivel_seletor,excluido_pelo_filtro`. Para comparar o artefato regenerado com o hash registrado, copie o CSV para `experimentos/marcela_volante_b/s1/resultados/` e execute `sha256sum -c experimentos/marcela_volante_b/s1/resultados/candidatos_oficiais_39.sha256` na raiz. A matriz completa não é necessária para validar os demais resultados; análises resumidas e amostras prioritárias estão versionadas. Para conferir as entradas isoladamente, na raiz do repositório:

```bash
(cd dados/oficiais && sha256sum -c ../../experimentos/marcela_volante_b/s1/referencias_imagens.sha256)
sha256sum -c experimentos/marcela_volante_b/s1/referencias.sha256
```
