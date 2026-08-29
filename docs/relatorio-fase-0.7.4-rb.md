# Relatório Fase 0.7.4-RB

## 1. Estado Git

Reconstrução feita em worktree isolado, sem incorporar alterações do worktree da revisão antiga.

## 2. Por que a 0.7.4 foi reconstruída

A implementação anterior violava C restrito e tinha lacunas de protocolo; seus números foram usados apenas como referência histórica.

## 3. Base confiável

Base: `revisao-fase-0.7.3-codex` (`7ff4379`). A implementação antiga não foi copiada.

## 4. Restrições acadêmicas

Os novos arquivos RB não contêm arrays, matrizes, ponteiros de dados, `struct`, `union`, alocação, float/double, ternário ou árvore.

## 5. Investigação do LCG

O gerador antigo usa seed 37 para TRAIN (sequência `26 107 232 33 102 199 20 221 114 227 0 89`). O RB separa TRAIN e HOLDOUT.

## 6. Sequência correta seed 91

Com `estado=(109*estado+89)%256`, emitindo o novo estado, seed 91 produz `24 145 22 183 68 77 34 211 48 201 238 175`.

## 7. Impacto sobre resultados antigos

A sequência `158 29 150...` não é produzida pela recorrência oficial nem pelo código legado versionado consultado; é tratada como artefato externo/stale (causa C). Resultados HOLDOUT antigos não são expected tests.

## 8. PAL2

Rank/unrank escalar para n=2,3,4, com validação anterior à consulta de posição.

## 9. PAL3

Rank/unrank escalar para ABC e as seis formas n=4 exigidas.

## 10. Invalid ranks

PAL2 rejeita ranks 1/3/7 nos cenários inválidos; PAL3 rejeita ranks 1/6/7.

## 11. PAL exhaustive

Teste escalar exaustivo no domínio 0..15 passou.

## 12. Prefix ID

Comprimentos em `unsigned long long`, máscara ativa em `unsigned int`, sem tabela ou árvore.

## 13. Kraft

Verificação inteira por escala comum; casos válido e inválido são cobertos.

## 14. Canonical codes

Código canônico é calculado por loops de comprimento e modo.

## 15. Real prefix decoder

`prefixDecode` compara código e comprimento exatos; códigos truncados ou inexistentes retornam -1.

## 16. Prefix roundtrip

Todos os modos ativos do conjunto de teste fazem encode/decode para o mesmo modo.

## 17. Huffman escalar

Merge de nove slots escalares, com membros em bitmask e tie-break pelo slot.

## 18. Zero-frequency modes

Modos ativos permanecem folhas mesmo quando a frequência é zero; modos inativos têm comprimento zero.

## 19. Iterative heuristic

Routing usa `intrinsic cost + h_i`, apenas TRAIN, com empate na ordem RAW, CONST, AP, FoR, Delta, RLE, MASK, PAL2, PAL3.

## 20. Iteration traces

O arquivo de resultados contém 56 linhas `ITER`, com packed lengths, custo TRAIN e status.

## 21. Operational FoR

FoR k=1..8 é operacional; k=0 é inelegível e nunca roteado.

## 22. Operational Delta

Delta k=1..8 é operacional; k=0 e k=9 são inelegíveis.

## 23. Sete arquiteturas

FULL9, NO_RLE8, PAL7, SIMPLE6, CORE5, PAL6_NO_FOR e CORE4 usam exatamente os masks pedidos.

## 24. Fixed IDs

Larguras: 4/3/3/3/3/3/2 bits.

## 25. Prefix IDs

Codebooks separados por arquitetura e B, publicados em 135 linhas `CODEBOOK`.

## 26. TRAIN

14 datasets aprovados, N=12000, total de 168000 bytes. Sanity intrínseco 0.7.3 foi preservado como referência.

## 27. HOLDOUT

Datasets não-LCG usam fórmula TRAIN(i+137); dataset LCG usa seed 91 independente.

## 28. Fairness

84 combinações base foram avaliadas nos mesmos streams; fingerprints SUM/WSUM são iguais entre B2/B3/B4.

## 29. Generalization metrics

Definição: `Penalty_bits=HoldoutBlockBits-TrainBlockBits`, `Penalty_bpb=Penalty_bits/168000`, e basis points inteiros conforme a especificação.

## 30. N_EXTERNAL

Medido com header de 0 bits.

## 31. N_U16

Medido com header de 16 bits para N=12000.

## 32. N_U32

Medido com header de 32 bits.

## 33. N_ULEB128

Medido com 16 bits para N=12000.

## 34. N_GAMMA

Medido com 27 bits para N=12000.

## 35. Fixed B

B2, B3 e B4 são protocolos distintos; B fixo não recebe metadata B.

## 36. Dynamic B

Escolha entre B2/B3/B4 com custo adicional de 2 bits.

## 37. Dynamic-B prepass

O resultado registra a exigência de prepass/replay: a escolha ocorre depois de avaliar o stream inteiro.

## 38. BLOCK_ONLY

Medido sem fallback STREAM_RAW; inclui header N e os 2 bits de B quando dinâmico.

## 39. GLOBAL_BYPASS

Medido com flag 0=STREAM_RAW e 1=BLOCK_ADAPTIVE.

## 40. Stream RAW

O caminho raw cobra `L_N+1+8N` e não cobra B nem IDs por bloco.

## 41. Logical bits

Logical é soma por stream do caminho escolhido, antes de padding.

## 42. Padding

Padding é aplicado uma vez no final de cada stream.

## 43. Physical storage

Storage é byte-aligned por stream e satisfaz `0<=padding<=7`.

## 44. Micro-corpus 7/7

CAUE, AAAA, ABCD, AAAACCCDDB, AAAAAAAAAA, ABABABABAB e ABCABCABC foram cobertos; 42 linhas-resumo `MICRO` confirmam 7 entradas para cada protocolo.

## 45. Melhor fixed observado

No HOLDOUT/N_U16/GLOBAL_BYPASS, há empate em 945224 bits entre várias arquiteturas B2/FIXED; a comparação deve ser lida junto ao protocolo completo.

## 46. Melhor prefix observado

CORE4/B2/PREFIX: 877736 bits de STORAGE no HOLDOUT/N_U16/GLOBAL_BYPASS.

## 47. Melhor com PAL

PAL6_NO_FOR/B2/PREFIX: 927808 bits na mesma métrica.

## 48. Melhor sem PAL

SIMPLE6/B2/PREFIX e CORE5/B2/PREFIX empatam em 911840 bits.

## 49. CORE4

CORE4/B2/PREFIX é o melhor observado nessa métrica; seu conjunto é RAW, CONST, AP e DELTA, sem FoR.

## 50. Dynamic B results

Foram geradas 3920 linhas `DYNAMIC` (14 datasets × 5 N × 2 bypass × 7 arquiteturas × 2 schemes), com B escolhido por stream.

## 51. Comparação com resultados antigos

Os números diferem dos antigos porque o LCG HOLDOUT foi corrigido e a matriz de framing agora inclui headers, BLOCK_ONLY e todos os N scenarios.

## 52. Divergências explicadas

Diferenças são esperadas e não foram forçadas: o novo protocolo cobra metadata explicitamente e usa a seed 91 oficial.

## 53. Restrições finais

Auditoria textual dos novos C/testes: zero arrays declarados, zero matrizes, zero ponteiros de dados, zero `struct`/`union`, zero malloc, float/double, ternário e árvores.

## 54. Build

`make check-all` na base: PASS. `make rb-check` no RB: PASS, com C11, `-Wall -Wextra -Wpedantic` e zero warnings.

## 55. UBSan

Build e execução com `-fsanitize=undefined` passam sem diagnóstico.

## 56. Reprodutibilidade

Duas execuções do binário RB foram comparadas com `diff` e produziram zero diferenças.

## 57. O que podemos concluir

O protocolo experimental escalar agora tem PAL validado, prefix decoder, Huffman determinístico, framing completo e evidência reproduzível dentro dos cenários implementados.

## 58. O que NÃO podemos concluir

Não se deve congelar uma arquitetura como SPEC 1.0 nem iniciar a Fase 0.8; os resultados continuam sendo candidatos experimentais e não prova sobre entradas reais desconhecidas.

## 59. Riscos restantes

O benchmark é infraestrutura, não codificador/decodificador final. A seleção por HOLDOUT é exploratória; nenhum ranking observado substitui validação futura independente.

## 60. Recomendação para 0.8

Não iniciar a Fase 0.8 nesta missão. Primeiro revisar este artefato, selecionar um protocolo experimental e construir separadamente os dois executáveis finais.

### Viabilidade solicitada

- Informação suficiente para congelar SPEC 1.0 e codec N=4: **NÃO**.
- Compatibilidade, em princípio, com exatamente `codificador` e `decodificador`: **SIM**, desde que o codebook e todos os campos do framing sejam incorporados ao protocolo; nenhum programa auxiliar é exigido pelo desenho RB.

## Veredito

FASE 0.7.4-RB CONCLUÍDA — PRONTA PARA ACEITE E DISCUSSÃO DA 0.8

Esta frase descreve a entrega técnica; a recomendação operacional acima continua sendo não iniciar a 0.8 até o aceite formal.
