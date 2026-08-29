# RELATÓRIO DA FASE 0.7.3 — BENCHMARK INTRÍNSECO, ABLATION E CARACTERIZAÇÃO DOS MODELOS

## 1. Estado Git e base utilizada
A Fase 0.7.3 foi implementada sobre a branch `fase-0.7.3-benchmark-intrinseco`, ramificada a partir da versão que inclui as correções derivadas da revisão adversarial independente conduzida pelo Codex na Fase 0.7.1. Todos os testes rigorosos originais (48/48) e o diagnóstico exaustivo anterior (720966 testes parciais + 65536 testes globais) passam perfeitamente.

## 2. Objetivo da Fase 0.7.3
A Fase 0.7.3 tem como principal objetivo estabelecer o comportamento intrínseco e empírico dos vários modelos sobre datasets de diferentes classes e avaliar qual a sua real eficácia (contribuição marginal e wins), isolados de framing ou custos de ID (que são mantidos como $h_i = 0$ nesta análise). O bloco ideal ainda não é decidido.

## 3. Restrições acadêmicas
Todas as restrições acadêmicas da linguagem C foram estritamente cumpridas: ausência total de vetores, matrizes, alocações dinâmicas, ponteiros, structs e tipos de ponto flutuante. O processamento sequencial ocorre através de fluxo escalar no modelo puramente $O(1)$ de memória para métricas.

## 4. Núcleo matemático reutilizado
Nenhuma parte do núcleo avaliador `custos.c` e `custos.h` foi alterada. Os modelos `RAW`, `CONST`, `AP`, `FoR`, `DELTA`, `RLE`, `MASK`, `PAL2` e `PAL3E` são consumidos estritamente segundo as fórmulas convalidadas.

## 5. Metodologia
Cada experimento instanciou um dataset sintético que reproduz classes e variações (suavidade, saltos, repetitividade, outliers, estrita faixa, ciclos arbitrários) em uma extensão invariante de $N = 12000$ bytes para impedir distorções com blocos parciais no fim do conjunto de amostras principal, já que $12000$ é divisível por 2, 3 e 4. Em seguida o algoritmo agregou os valores de custo intrínseco, determinou vitórias exclusivas e participação em empates, contabilizando a Contribuição Marginal de cada modo (isto é, a diferença global caso aquele modo fosse retirado do algoritmo).

## 6. Catálogo dos 14 datasets
O corpus estruturado conteve os 14 conjuntos obrigatórios:
1. CONST_SEGMENTADO
2. AP_EXATA
3. QUASE_AP
4. FAIXA_ESTREITA
5. DELTA_SUAVE_TRIANGULAR
6. SENSOR_COM_PICOS
7. RUNS_CURTOS
8. RUNS_LONGOS
9. PAL2_ALTERNADO_AMPLA
10. PAL2_AGRUPADO_ESTREITA
11. PAL3_CICLICA_AMPLA
12. ADVERSARIAL_4_DISTINTOS
13. MISTURA_LCG_256
14. ASCII_ESTRUTURADO

## 7. Métricas
O relatório avalia custos intrínsecos do oráculo de modelos candidatos, não tamanhos finais de um codec: Oracle Intrinsic Bits, Bits Saved, Reduction, Bits Per Byte e Compression Ratio. Também estipula métricas de utilidade: vitórias exclusivas, Tie Participation, contribuição marginal e Palette Potential (ablation das paletas).

## 8. Resultados B=2
- **Blocks**: 84000
- **Original Bits**: 1344000
- **Oracle Intrinsic Bits**: 1069683
- **Reduction**: 20.41 %
- **Bits Per Byte**: 6.367
- **Compression Ratio**: 1.256

## 9. Resultados B=3
- **Blocks**: 56000
- **Original Bits**: 1344000
- **Oracle Intrinsic Bits**: 860978
- **Reduction**: 35.93 %
- **Bits Per Byte**: 5.124
- **Compression Ratio**: 1.561

## 10. Resultados B=4
- **Blocks**: 42000
- **Original Bits**: 1344000
- **Oracle Intrinsic Bits**: 779657
- **Reduction**: 41.98 %
- **Bits Per Byte**: 4.640
- **Compression Ratio**: 1.723

## 11. Comparação intrínseca entre B
| B | BLOCKS | ORIGINAL | ORACLE_INTRINSIC | SAVED | REDUCTION | BPB |
|---|---|---|---|---|---|---|
| 2 | 84000 | 1344000 | 1069683 | 274317 | 20.41 % | 6.367 |
| 3 | 56000 | 1344000 | 860978 | 483022 | 35.93 % | 5.124 |
| 4 | 42000 | 1344000 | 779657 | 564343 | 41.98 % | 4.640 |

**OBSERVAÇÃO**: Esta comparação não inclui IDs de modo nem framing. O menor custo intrínseco não implica tamanho de bloco final.

## 12. Vitórias e empates
A presença do RAW como fallback gerou imensos empates nas condições em que nenhum modelo consegue economizar.
A avaliação dos empates revela:
* RLE não possui vitórias exclusivas nem participação em empates pelo mínimo no agregado deste corpus. Isso não é uma afirmação sobre todos os corpora possíveis.
* MASK e PAL2 dividem as atenções fortemente em B=3 e B=4 quando o contexto possui restrições alfabéticas de baixo $K$. Em B=4, há uma grande pulverização onde múltiplos algoritmos conquistam vitórias exclusivas (RAW inclusive ganha 5754 blocos de modo isolado onde nenhum outro consegue o empatar).

## 13. Contribuição marginal por modelo
* **RAW**: N/A
* **CONST**: Possui marginal de 21609 em B=2, 28182 em B=3 e 13162 em B=4. Portanto cresce de B=2 para B=3, mas cai em B=4; sua utilidade depende da segmentação.
* **AP**: Marginal = 0 em B=2 (Invariante validada); marginaliza muito forte em B=3 e gigantesca em B=4 (27343).
* **FoR**: Bastante humilde em B=3 (1634), mas com relevância em B=4 (6734).
* **DELTA**: Forte motor do core: Marginal 23966 em B=2, 17109 em B=3, mas cai a 8691 em B=4 por perder algumas cadeias estendidas onde AP e For absorvem melhor o bloco.
* **RLE**: Marginal 0. Empiricamente redundante neste corpus.
* **MASK**: Marginal 0 em todo o corpus e para todos os $B$. Empiricamente redundante quando as Paletas estão ativas.
* **PAL2**: Marginal 0 em B=2 (Invariante); 24000 em B=3, e 39000 em B=4. 
* **PAL3**: Marginal 0 em B=3 (Invariante); 15050 em B=4.

## 14. Distribuição dos gaps
A distribuição revela robustez nas distâncias, embora em B=4 o número de empates baixe (5208) em contraponto aos saltos amplos. A categoria de "Gap 5+" assume peso de 8505 blocos no B=4, o que indica maior robustez potencial a diferenças de custos de roteamento; não garante sobrevivência ao framing futuro.
- B=2: Maioria Tie ou Gap=1. Maior gap = 2.
- B=3: Gap 0 é o maior bucket geral (23410); entre os blocos com vencedor estrito, Gap 2 é uma classe particularmente frequente (22665). Maior gap = 6.
- B=4: Alta variabilidade com Gap 2 (15110) e Gap 5+ (8505). Maior gap = 13.

## 15. Ablation sem PAL2/PAL3
Ao suprimir temporalmente os modelos PAL do oráculo, obtém-se o Palette Potential:
- **B=2**: 0 bits
- **B=3**: 24000 bits
- **B=4**: 54050 bits

A ausência das paletas aumenta o custo candidato intrínseco em 54050 bits no corpus B=4. Isso mede potencial dentro do oráculo atual, antes de IDs, framing, ranking, unranking, encoder, decoder e complexidade de implementação; não mede economia final. Sem PAL2, MASK pode tornar-se vencedor exclusivo em blocos como `10 10 20 20`, embora o melhor custo desse exemplo permaneça 19.

## 16. Micro-corpus textual
A passagem do simulador por pequenos exemplos textuais demonstra que os modelos operam sobre bytes ASCII e exploram estruturas nessas sequências. Em B=4 (N=10), `AAAAAAAAAA` tem redução intrínseca de 70.00%; isso não demonstra universalidade experimental do pipeline.

## 17. Diagnóstico exaustivo
O diagnóstico reproduziu, em B=4, 51033 vitórias exclusivas para DELTA no domínio restrito $0..15^4$. Esse domínio de faixa estreita favorece deltas pequenos e não demonstra superioridade universal. Validaram-se RLE e MASK com marginal zero no conjunto completo atual; a redundância de MASK depende da presença das palettes.

## 18. Invariantes verificadas
- **RLE Marginal == 0**: Verificado rigorosamente.
- **MASK Marginal == 0**: Verificado rigorosamente.
- **AP B=2 Marginal == 0**: Verificado rigorosamente.
- **PAL2 B=2 Marginal == 0**: Verificado rigorosamente.
- **PAL3 B=3 Marginal == 0**: Verificado rigorosamente.

## 19. Anomalias encontradas
Nenhuma anomalia matemática que contrarie a especificação foi registada. Os invariantes previstos suportaram a prova.

## 20. Limitações
O corpus de validação baseia-se num espectro de $12000$ bytes para assegurar paridade de divisão por $B \in \{2, 3, 4\}$. Trata-se de dados predominantemente sintéticos para caracterizar os modelos em condições controladas. As performances registradas são um oráculo intrínseco dentro do conjunto de modelos candidatos, ignorando overhead de roteamento e framing; não são teto teórico de Shannon nem previsão para entradas desconhecidas.

## 21. O que podemos concluir
Podemos concluir que RLE é redundante na presença da totalidade dos candidatos. MASK partilha desta condição enquanto PAL2/PAL3 forem suportados. DELTA, AP e Paletas constituem os pesos pesados de bits economizados nos blocos B=3 e B=4.
B=4 apresentou o menor custo intrínseco, com mais de 41% de redução sobre o corpus (ante 35% de B=3 e 20% de B=2).

## 22. O que NÃO podemos concluir
* Ainda não conhecemos o melhor B final.
* Ainda não contabilizamos mode IDs.
* Ainda não contabilizamos header de N/B.
* Ainda não contabilizamos padding.
* Ainda não há bitstream final.
* PAL2/PAL3 ainda não possuem encoder/decoder.
* O corpus sintético não representa todas as possíveis entradas.
* Marginal zero no corpus não é prova geral de inutilidade, exceto quando acompanhada por demonstração matemática independente.
* Não foi medido throughput.

## 23. Próxima etapa
Resultados disponíveis para a próxima decisão experimental, mediante autorização explícita do usuário.
