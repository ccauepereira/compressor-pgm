# Relatório Fase 0.7.4 - Framing e Seleção Experimental de Arquitetura

## 1. Estado Git
Branch base: `revisao-fase-0.7.3-codex`
Nova branch: `fase-0.7.4-framing-arquitetura`

## 2. Objetivo
A Fase 0.7.4 responde: *qual arquitetura continua competitiva quando o decoder precisa realmente entender o protocolo?*
Analisamos a viabilidade de metadados reais, medindo overhead de IDs, validando implementações sem structs (como PAL2/3) e verificando compressões via Holdout dataset.

## 3. Baseline 0.7.3
Na Fase 0.7.3, o custo avaliado foi intrínseco.
- B2: 1,069,683 bits
- B3: 860,978 bits
- B4: 779,657 bits
Estes formam o limite teórico que tentamos preservar.

## 4. Restrições acadêmicas
Foram estritamente obedecidas as regras do C restrito, banindo arrays, ponteiros, structs e floats. O Huffman prefix-free e manipulações de máscaras foram implementados usando empacotamento em `unsigned long long`.

## 5. PAL2 feasibility
A estratégia *restricted-growth string* para extração de padrões no caso `K=2` permitiu criar máscaras com apenas shifts e comparações. RANK é obtido em `mask - 1`. O decoder consulta os bits usando `(mask >> shift) & 1`.

## 6. PAL3 feasibility
A viabilidade de PAL3 foi confirmada tratando K=3 com if-else para desempacotar `rank` em casos `n=3` (sempre 0) e `n=4` (padrões AABC, ABAC, ABBC, ABCA, ABCB, ABCC). Não foi necessário array, ponteiro nem struct.

## 7. Resultados dos round-trips PAL
O roundtrip para PAL2 e PAL3 passa perfeitamente sobre todos os 65536 blocos de 4 símbolos com range `0..15`, ratificando `decodePAL(encodePAL(X)) = X`.

## 8. Limitações das palettes
O suporte na implementação sem arrays limitou a avaliação até `n=4`, onde a contagem combinatória ainda é tratável de modo ad-hoc. 

## 9. Elegibilidade operacional FoR/Delta
- **FoR**: O bloco constante (R=0) requer `k_F=0`, não suportado nos 3 bits do protocolo (`storedK = k_F - 1`). Portanto, CONST cobre `k_F=0`.
- **Delta**: O bloco constante `k_D=0` e degenerado `k_D=9` não são suportados.

## 10. Arquiteturas candidatas
1. FULL9: M=9
2. NO_RLE8: M=8
3. PAL7: M=7
4. SIMPLE6: M=6
5. CORE5: M=5
6. PAL6_NO_FOR: M=6
7. CORE4: M=4

## 11. Mode count e fixed-width ID
- M=9 exige 4 bits (FULL9)
- M=5..8 exigem 3 bits (NO_RLE8, PAL7, SIMPLE6, CORE5, PAL6_NO_FOR)
- M=4 exige 2 bits (CORE4)

## 12. Resultados fixed IDs B2
- FULL9 B2 FIXED: 1,405,683 (idêntico à sanity check 1,069,683 + 84,000*4)
- NO_RLE8 B2 FIXED: 1,321,683 (idêntico à sanity check 1,069,683 + 84,000*3)
- CORE4 B2 FIXED: 1,237,683 (2 bits)

## 13. Resultados fixed IDs B3
- FULL9 B3 FIXED: 1,084,978
- NO_RLE8 B3 FIXED: 1,028,978
- CORE4 B3 FIXED: 1,005,470

## 14. Resultados fixed IDs B4
- FULL9 B4 FIXED: 947,657 (idêntico à sanity 779,657 + 42,000*4)
- NO_RLE8 B4 FIXED: 905,657
- CORE4 B4 FIXED: 980,159

## 15. Prefix-code metodologia
Implementamos a geração da árvore de Huffman acoplada de modo iterativo, empacotando os 9 tamanhos de código em 36 bits num `unsigned long long`. 

## 16. Kraft-McMillan
A propriedade `sum(2^-h_i) <= 1` é validada por soma inteira: `(1 << (maxLen - h_i))`, certificando a decodificabilidade.

## 17. Huffman escalar
A busca por códigos sem arrays utiliza 9 variáveis locais para peso/máscara combinada e realiza merge simulado de Huffman estritamente em primitivas C sem malloc/node.

## 18. Limitação do Huffman no objetivo acoplado
Devido à função objetivo $J(h) = \sum \min[B_i + h_i]$ acoplar routing na seleção de comprimento, o Huffman padrão não é globalmente ótimo, sendo chamado estritamente de *candidato prefix iterativo*.

## 19. Iterações por arquitetura/B
A heurística convergiu rapidamente, geralmente estabilizando em 3 a 5 iterações sem atingir o ciclo de limite (16).

## 20. Codebooks estáticos encontrados
Os melhores foram impressos nos resultados brutos; destaca-se o uso de 1 a 2 bits para Delta e RAW em arquiteturas de alto desempenho. Modos ociosos receberam comprimentos longos compatíveis via frequências artificiais zeradas.

## 21. TRAIN resultados
- CORE4 PREFIX: 977,708
- PAL6_NO_FOR PREFIX: 893,022 (melhor de todas as candidatas em TRAIN)

## 22. HOLDOUT metodologia
Usou datasets em `i+137`, mais estado `lcg=91` persistente. Os comprimentos de prefixo avaliados foram estritamente mantidos os do TRAIN.

## 23. HOLDOUT resultados
- CORE4 PREFIX: 1,033,347
- PAL6_NO_FOR PREFIX: 950,987 (melhor de todas as candidatas em HOLDOUT)

## 24. Sensibilidade train/holdout
A discrepância (GeneralizationPenalty) gira em torno de 5.5% para B4 PREFIX, normal dado o overfit natural aos blocos constantes em TRAIN. Nenhuma falha cataclísmica de código estático ocorreu no Holdout.

## 25. Cenários de N
- **N_EXTERNAL**: 0 bits
- **N_U16**: 16 bits
- **N_U32**: 32 bits
- **N_ULEB128**: Para $N=12000 \to 16$ bits
- **N_GAMMA**: Para $N=12000 \to 27$ bits
Consideramos `L_N = 16` na lógica agregada de *Storage*.

## 26. B fixo
L_B = 0. Operacionalmente simples, streaming imediato.

## 27. B dinâmico
Custo L_B = 2. Para cada bloco $B=2,3,4$ é avaliado, obtendo ligeiros ganhos agregados em determinados datasets onde B=4 sofre desvantagem em relação a B=2.

## 28. Limitação operacional do B dinâmico
DYNAMIC B REQUIRES PREPASS/REPLAY. Não é streaming imediato. Apesar do benefício marginal de bits, complica brutalmente um encoder restrito.

## 29. Stream RAW bypass
Custa 1 bit (flag de protocolo). Mostrou-se absolutamente crítico para dados incompressíveis no dataset randômico LCG (dataset 13), revertendo expansões.

## 30. Padding
Realizado por dataset (stream independente). Alinha ao fim (mod 8), limitando o lixo entre 0 e 7 bits por payload lógico completo.

## 31. Logical bits
Soma do Adaptive/RAW Path de acordo com o `GLOBAL_BYPASS`.

## 32. Physical storage bits
Logical + Padding correspondente (múltiplo de 8).

## 33. Micro-corpus textual com overhead real
CAUE, AAAA, ABCD testados. Para B=4, AAAA obteve excelente compressão com PAL, porém o framing padronizado (L_N=16 + ID + Padding) amorteceu severamente os ganhos puramente intrínsecos de strings ultra-pequenas.

## 34. Comparação das sete arquiteturas
O overfit penalizou RLE que exigiu 1 bit no Fixed de FULL9 frente a NO_RLE8. PAL7 obteve os mesmos custos FIXED de NO_RLE8. PAL6_NO_FOR apresentou resultados incríveis no PREFIX. CORE4 provou-se formidável (2 bits FIXED).

## 35. Melhor fixed-width encontrado
`NO_RLE8 / PAL7` B=4 FIXED

## 36. Melhor prefix candidate encontrado
`PAL6_NO_FOR` B=4 PREFIX

## 37. Melhor arquitetura sem PAL
`NO_RLE8` (em PREFIX) e `CORE4` em FIXED.

## 38. Melhor arquitetura com PAL
`PAL6_NO_FOR`. Remover FoR facilitou IDs prefix curtos para o que interessa (Delta, RAW, PAL).

## 39. CORE4/simple baseline
Apesar da pouca variedade, `CORE4` (RAW, CONST, AP, DELTA) com FIXED usa apenas 2 bits e B=4 em Holdout atinge cerca de 1,042,912, o que é incrivelmente resistente e simples.

## 40. O que podemos concluir
- PAL é estritamente viável em C restrito e justifica seus bits matemáticos.
- IDs prefix são poderosos, mas acoplados, gerando overfit evidente.
- A exclusão deliberada de modelos pode beneficiar o protocolo agregando IDs menores.

## 41. O que NÃO podemos concluir
Ainda não temos encoder final. Ainda não temos decoder final completo. Não provamos ótimo global dos prefix IDs. O codebook Huffman foi treinado em corpus sintético. Holdout também é sintético. O input do professor continua desconhecido. Não sabemos ainda se N é externo. Não sabemos Nmax. Dynamic B pode exigir duas passagens. Storage assume bit packing real, não caracteres '0'/'1'. Não medimos throughput. Não congelamos a SPEC 1.0.

## 42. Riscos restantes
Sensibilidade do Huffman iterativo, caso a distribuição textual do professor seja diametralmente oposta aos geradores. O uso de `N_U16` pode falhar se $N_{max}$ for alto (exigindo ULEB128).

## 43. Recomendações para a Fase 0.8
- Sugerimos usar `NO_RLE8` ou `PAL6_NO_FOR` na final caso Huffman seja aprovado, ou abraçar `CORE4` para segurança absoluta de payload com `fixed 2 bits`.
- Padronizar bit-writer.
