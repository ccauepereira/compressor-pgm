# Sessão 10 — tentativa de refutação da hipótese RD-AMBTC

## Decisão

**Não recomendar a integração da variante atual.** O conjunto limitado de alternativas por classes de custo produz uma melhora agregada pequena no piloto, mas há regressões da heurística reproduzíveis com candidatos reais e sintéticos. No conjunto de cinco imagens, a fronteira expandida deixa pouca folga dual para ganho adicional: os quatro casos com SSE finito ficam a 52 unidades de SSE do limite dual agregado (aprox. 0,000081% do SSE total). Isso rejeita a implementação experimental atual como melhoria global convincente. Não prova que todas as representações ou mapas AMBTC possíveis sejam inúteis.

As medidas abaixo são experimentais, feitas localmente, com `64490d00168398871bd371f3706a8495e252c09d`, V6, flags 95 e resíduo ajustado. Não são validação no laboratório nem aprovação de integração. `comparacao_95a.csv` guarda as linhas completas de métricas de entrada, saída, codificador e campos de bits para os dois lados. Os tempos dependem desta máquina.

## Evidências contrárias primeiro

### R1 — economia local pode introduzir erro e não assegurar benefício global

O teste dirigido usa mapa fixo `0x00FF`, âncora 100 e oito pixels de cada tom. O custo efetivo é calculado pelas APIs de V1: `(100,116)` custa 13 bits de tons e tem SSE 0; `(100,115)` e `(101,116)` custam 9 bits de tons e têm SSE 8. Com prefixo de 2 bits e mapa de 9 bits, os custos totais são 24 e 20. O erro de previsão anterior sobre o primeiro tom (5 bits) está corrigido em `hipotese.md`.

Na amostra estratificada de 1.194 quadrantes não uniformes, 1.125 tinham alguma alternativa não dominada mais barata que A2. Porém, apenas 26 apresentaram economia de pelo menos 4 bits com acréscimo de SSE de até 16. Esse limiar é uma triagem local deliberadamente explícita; não é critério suficiente para promoção no macrobloco. O arquivo de amostras contém cada fronteira por custo e SSE.

O tom baixo A2 ficou na classe de 4 bits em 131 quadrantes, na classe de 7 bits em 240 e na classe de 10 bits em 823; a distância absoluta média low–âncora foi 64,85 (mediana 33,5; p90 224; máximo 242). Para high−low, 277 estavam em 0–15 e 917 em 16 ou mais. No A2, 171 primeiros deltas ficaram a até uma unidade de um degrau de custo e 77 segundos deltas ficaram a até uma unidade do degrau 15/16. Embora 1.028 quadrantes oferecessem pelo menos 4 bits de economia potencial, a mediana do maior salvamento era 10 bits e só 26 satisfizeram também o limite SSE ≤16. Isso mostra que degraus de custo são frequentes, mas não quantifica ganho macrobloco. Resumo em `resultados/relevancia_amostra.csv`.

No piloto integral de cinco imagens, o seletor escolheu 35 alternativas RD, economizando localmente 110 bits e pagando 4.631 unidades de SSE em relação ao A2 dos quadrantes correspondentes. Outras escolhas e o preenchimento compensaram isso no total observado, mas essas parcelas locais não garantem que o seletor faça a troca global correta.

### R2 — a nova fronteira pode piorar a heurística

O harness `refutar_selector.c` inclui o `misto.c` experimental e chama a função C estática `selecionar()`. Com o orçamento adicional de 2 bits solicitado, obteve:

| Caso | SSE do seletor | SSE do oráculo exato | bits |
|---|---:|---:|---:|
| Referência | 56 | 56 | 2 |
| A acrescenta (1 bit, SSE 28) | 57 | 56 | 2 |

Logo, o seletor C reproduz o contraexemplo: conservar os candidatos anteriores não impede a seleção heurística de piorar.

Também exportamos as frontiers reais de cada macrobloco antes da seleção, para as cinco entradas, com a mesma versão e parâmetros. A busca determinística testou pares de macroblocos adjacentes quando A tinha alternativas RD, conservou todos os candidatos anteriores, varreu os orçamentos do menor custo conjunto até 96 bits acima dele, reproduziu a busca binária por lambda e o preenchimento guloso, e calculou o ótimo do par por programação dinâmica exata. Encontrou 28 localizações de regressão entre os pares/orçamentos examinados: 17 em `4.2.03`, 7 em `5.2.10` e 4 em `house`; nenhuma em `5.1.10` ou `ruler.512`. Isto é uma busca delimitada, não uma contagem de todas as combinações globais.

Exemplo preservado em `resultados/contraexemplo_real_4.2.03_849.json`: para os macroblocos 849–850 e orçamento adicional 95, referência = 77.313 SSE; fronteira expandida = 77.489 SSE (+176). Os ótimos exatos são 76.923 e 74.017, respectivamente. Portanto, o novo candidato melhora o ótimo possível da fronteira em 2.906, mas o seletor expandido entrega SSE 3.472 acima desse novo ótimo e pior que sua própria referência. É um contraexemplo direto à hipótese de que apenas conservar A2 e incluir uma opção não dominada assegure ganho heurístico.

### R5 — limite dual na lambda da referência

Para cada macrobloco, avaliamos `min(4096 × SSE + lambda × bits)` na lambda obtida pela referência. O limite é `ceil((Σ min J − lambda × teto)/4096)`, com o teto em bits adicionais após campos fixos. A tabela compara o limite dual da referência, o limite da fronteira expandida na mesma lambda e SSE efetivamente codificado:

| Imagem | lambda ref. | SSE ref. | limite dual ref. | limite expandido na lambda ref. | SSE expandido | folga expandido |
|---|---:|---:|---:|---:|---:|---:|
| 4.2.03 | 788.992 | 32.445.567 | 32.445.566 | 32.441.574 | 32.441.605 | 31 |
| 5.1.10 | 685.261 | 6.857.163 | 6.857.153 | 6.856.845 | 6.856.854 | 9 |
| 5.2.10 | 472.269 | 20.705.804 | 20.705.798 | 20.702.125 | 20.702.133 | 8 |
| house | 138.445 | 4.345.543 | 4.345.538 | 4.345.405 | 4.345.409 | 4 |

Agregado finito: SSE da referência 64.354.077, limite expandido 64.345.949 e SSE experimental 64.346.001. A fronteira expandida permite uma queda ótima de até 8.128 em relação ao resultado de referência medido; o encoder obteve 8.076. Restam 52 unidades até esse limite. O gap dual já era pequeno na referência (22 unidades agregadas). Isso deixa pouca margem para ganhos adicionais nesta expansão específica, embora o ganho obtido exista e não deva ser omitido. O argumento vale apenas para os candidatos gerados neste patch e para estas entradas.

## Evidências favoráveis, com escopo

### Piloto de cinco imagens

| Imagem | SSE ref. → RD | Δ SSE | PSNR ref. → RD (dB) | bytes ref. → RD | quad. AMBTC ref. → RD |
|---|---:|---:|---:|---:|---:|
| 4.2.03 | 32.445.567 → 32.441.605 | −3.962 | 27,204649 → 27,205180 | 32.768 → 32.768 | 18 → 21 |
| 5.1.10 | 6.857.163 → 6.856.854 | −309 | 27,934158 → 27,934354 | 8.192 → 8.192 | 0 → 1 |
| 5.2.10 | 20.705.804 → 20.702.133 | −3.671 | 29,155282 → 29,156052 | 32.768 → 32.768 | 51 → 62 |
| house | 4.345.543 → 4.345.409 | −134 | 35,935762 → 35,935896 | 32.768 → 32.768 | 23 → 23 |
| ruler.512 | 0 → 0 | 0 | ∞ → ∞ | 20.209 → 20.209 | 0 → 0 |

As quatro imagens com PSNR finito melhoraram; `ruler.512` empatou com reconstrução exata. A média aritmética nas quatro PSNR finitas subiu de 30,057462871 para 30,057870379 dB (+0,000407508 dB). SSE total caiu 8.076 (aprox. 0,0125%). Todos os bitstreams mantiveram o mesmo número de bytes da referência; o máximo foi 1 bpp. Não houve mudança do formato nem do decoder.

Apesar do SSE agregado menor, comparar os pixels reconstruídos em blocos 8×8 revelou 30 blocos com SSE pior e 18 com SSE melhor nas quatro imagens finitas (4.2.03: 10/5; 5.1.10: 2/2; 5.2.10: 15/9; house: 3/2). Logo, a melhoria total não é monotônica localmente. Os mapas de erro e bitstreams em massa não são versionados; os hashes e métricas estão no CSV de reprodução.

### Instrumentação de relevância e custo

| Imagem | quadrantes avaliados pelo gerador | opções de classe geradas | macroblocos com RD na fronteira | combinações de fronteira com RD | selecionadas AMBTC total / destas RD | geração RD (s CPU) |
|---|---:|---:|---:|---:|---:|---:|
| 4.2.03 | 16.384 | 98.304 | 730 | 3.277 | 21 / 11 | 0,101352 |
| 5.1.10 | 4.096 | 24.576 | 68 | 220 | 1 / 1 | 0,030722 |
| 5.2.10 | 16.384 | 97.980 | 664 | 3.136 | 62 / 21 | 0,117568 |
| house | 16.384 | 98.274 | 1.160 | 4.461 | 23 / 2 | 0,134000 |
| ruler.512 | 11.128 | 39.588 | 3 | 3 | 0 / 0 | 0,054354 |

“Quadrantes avaliados” conta chamadas ao gerador RD, que opera apenas nos macroblocos não uniformes; não é o número de todos os quadrantes da imagem. `ruler` teve chamadas de geração em macroblocos não uniformes, mas nenhum quadrante AMBTC escolhido. As combinações são alternativas de macrobloco retidas na fronteira, não combinações globais.

O tempo de geração medido somou aproximadamente 0,384 s nas quatro imagens finitas e 0,438 s incluindo ruler, em relógio CPU local. Na reprodução integral mais recente, o tempo total do encoder foi: 4.2.03 4,323→5,173 s; 5.1.10 1,339→1,136 s; 5.2.10 3,190→3,284 s; house 3,547→4,780 s; ruler 2,800→2,437 s. O RSS máximo por imagem foi 7.216 KiB na referência e 9.208 KiB no patch. O tempo de geração e os tempos totais vêm de medições distintas; são uma execução local, não benchmark estável. A variação entre execuções confirma que o custo deve ser medido repetidamente numa máquina controlada.

## R3 — prova da média arredondada e redução por classes

Para um grupo de `n` pixels inteiros `x_i`, a soma de quadrados do erro ao tom inteiro `t` é `E(t)=Σ(x_i−t)²=Q+n t²−2tS`, com `S=Σx_i`. A diferença consecutiva é `E(t+1)−E(t)=n(2t+1)−2S`. Assim, `E` decresce enquanto `t+1/2 < S/n` e cresce depois; um inteiro mais próximo da média minimiza E. Em empate entre inteiros adjacentes, ambos minimizam. O arredondamento inteiro usado pela bancada escolhe um dos minimizadores. Para dois grupos e mapa fixo, a soma SSE separa-se; otimizar cada tom independentemente minimiza o SSE do par.

O custo tonal divide `low−âncora` em três classes e `high−low` em duas (`0..15` ou `16..`, no maxval atual): seis classes combinadas. Em cada `low` admissível, o melhor `high` é a média arredondada do grupo alto, limitada ao intervalo da classe. A bancada compara por custo a menor SSE, retira os pares dominados e confere cada ponto de fronteira recalculando SSE pela API raster de AMBTC.

Nos 1.194 quadrantes amostrados com dois grupos, a enumeração exata avaliou 39.277.824 pares; a busca por classes avaliou 592.224 combinações de `low` (66,3× menos). As fronteiras por custo foram idênticas; na reprodução integral mais recente, os tempos CPU foram 0,218362 s e 0,005565 s (39,2× nesta amostra/execução). Pares de mesmo custo e SSE maior não entram na fronteira. A conclusão foi conferida em todas as fronteiras exportadas para a amostra.

## R6 — complexidade estrutural e formato

O patch é interno à geração/seleção de candidatos. Mantém prefixo, ordem de tons, mapa, serializador efetivo e decoder V1. O leitor do formato permanece limitado aos seis tipos que já são serializados; as seis variantes RD compartilham a gramática AMBTC de dois tons e mapa. Os identificadores internos passaram a usar 4 bits por quadrante para selecionar slots locais adicionais, mas esses identificadores não são emitidos. Testes de decodificação e igualdade do número de bytes passaram.

Na compilação observada, `sizeof(BlocoMisto)` foi de 960 para 1.272 bytes (+312 bytes/bloco), ou +1.277.952 bytes para 4.096 macroblocos. RSS máximo do piloto foi 7.220 KiB na referência e 9.144 KiB no patch; essa diferença de 1.924 KiB também inclui alocação/runtime e não é estimativa isolada causal. No limite, geram-se até seis alternativas de classe por quadrante e 24 por macrobloco antes das podas. Na imagem 512², o teto combinatório bruto de 6⁴ para 12⁴ combinações seria 16×; o construtor de fronteira remove a maioria, restando no máximo 4.461 opções com RD na mesma entrada. A poda ocorre no macrobloco depois de gerar os representantes de classe; a redução matemática por classe evita enumerar todos os pares de tons.

## Reprodução, limitações e decisão

`reproduzir.sh` cria uma cópia limpa do commit de referência em `/tmp`, confere os hashes de entrada do manifesto e executa o oráculo de tons, testes do seletor, build/testes e piloto. Não instala nem modifica o V1 oficial. `patch_misto_s10_rd.diff` é o delta experimental isolado de `misto.c`. Os arquivos de saída completos dos frontiers são grandes e temporários; para os 28 casos, o resumo da busca, um contraexemplo real completo, o harness sintético, as sementes determinísticas e o CSV amostrado foram preservados.

Limitações: piloto com cinco imagens e flags 95, uma configuração de âncora/mapa e um subconjunto de candidatos por classes; busca real limitada a pares adjacentes e orçamentos locais; não mede toda combinação global nem todos os pares/mapas AMBTC. Tempos são locais. A igualdade de bytes refere-se à quantidade física de bytes, não igualdade binária entre codificadores diferentes; os hashes dos binários no CSV servem para identificação. Nenhuma validação oficial nem revisão/aprovação de equipe foi solicitada ou presumida.

**Recomendação:** rejeitar a integração direta desta variante e preservar o patch e os resultados, inclusive os negativos. Se a pesquisa continuar, reformular o problema em torno da interação com o seletor e avaliar o ganho ótimo global antes de adicionar mais alternativas. Não esconder regressões nem proteger resultados por substituição posterior de bitstreams.
