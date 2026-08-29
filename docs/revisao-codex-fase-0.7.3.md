# Revisão Codex — Fase 0.7.3

## 1. Estado Git

A implementação foi localizada localmente em `fase-0.7.3-benchmark-intrinseco`. A revisão criou `revisao-fase-0.7.3-codex`; nenhum merge ou push foi realizado.

## 2. Commit auditado

O commit original é `7ff4379`, com pai `ce3d910` (correções da 0.7.1). A base solicitada `revisao-fase-0.7.1-codex` existe e aponta para a mesma correção lógica.

## 3. Diff em relação à base

O diff original adicionava `src/benchmark.c`, `tests/testes_benchmark.c`, o relatório, os resultados e alvos Make. `src/custos.c` e `src/custos.h` não foram alterados.

## 4. Build

`make check-all`, as compilações C11 manuais e UBSan passaram com 0 warnings e 0 errors no código do projeto. ASan/LeakSanitizer não pôde concluir sob `ptrace`; UBSan não detectou comportamento indefinido.

## 5. Restrições acadêmicas

No commit original havia ponteiros de dados em `contabilizar_status` e um array em `tests/testes_benchmark.c`; ambos violavam a restrição. Foram removidos. A revisão semântica final não encontrou arrays, matrizes, ponteiros declarados, alocação dinâmica, `struct`, `double`, `float`, ternário ou árvores em `src/` e `tests/`.

## 6. Integridade do núcleo matemático

`custos.c` e `custos.h` estão inalterados desde a base corrigida. A fase apenas consome RAW, CONST, AP, FoR, DELTA, RLE, MASK, PAL2 e PAL3E.

## 7. Auditoria dos 14 datasets

Um harness independente rederivou os 14 geradores e conferiu seus custos por dataset em B=2, B=3 e B=4. Todos os valores de referência foram reproduzidos.

## 8. Fairness B=2/3/4

PASS. Cada gerador foi reinicializado e os três B reproduziram os mesmos fingerprints; apenas a segmentação mudou.

## 9. Fingerprints dos datasets

PASS. SUM e WSUM dos 14 datasets coincidiram com os oráculos fornecidos, incluindo LCG `1529168` e `9175037280`.

## 10. Oráculo intrínseco

A seleção independente ignorou sentinelas negativas, manteve RAW elegível e confirmou `best <= RAW` para todos os blocos auditados.

## 11. Resultados por dataset

Todos os 42 custos intrínsecos por dataset/B coincidiram com a tabela de referência; cada dataset tem 96000 bits originais.

## 12. Totais por B

| B | Blocos | Original | Intrínseco | Saved |
| - | -----: | -------: | ---------: | ----: |
| 2 | 84000 | 1344000 | 1069683 | 274317 |
| 3 | 56000 | 1344000 | 860978 | 483022 |
| 4 | 42000 | 1344000 | 779657 | 564343 |

As reduções truncadas são 20.41%, 35.93% e 41.98%.

## 13. Wins exclusivos

As contagens por B coincidiram com os valores de referência, inclusive DELTA=20798 em B2, PAL2=4000 em B3 e RAW/CONST/AP/FoR/DELTA/PAL2/PAL3 = 5754/6581/7439/4867/6141/3000/3010 em B4.

## 14. Tie participation

As participações e os blocos empatados coincidiram: B2=41593, B3=23410 e B4=5208. RLE tem participação zero no corpus principal.

## 15. Marginais

Foram reproduzidas as marginais esperadas. RLE=0 e MASK=0 nos três B; AP=0 e PAL2=0 em B2; PAL3=0 em B3. As marginais não são componentes aditivos de Saved.

## 16. Palette potential

PASS: B2=0, B3=24000 e B4=54050. O valor mede apenas a diferença dentro do oráculo sem palettes, antes de framing e codec.

## 17. Gap analysis

PASS: máximos B2=2, B3=6 e B4=13. Em B3, Gap 0 (23410) é o maior bucket geral; Gap 2 (22665) só pode ser descrito como frequente entre vitórias estritas.

## 18. Diagnóstico exaustivo

PASS para 65536 pares B2, 32768 triplas B3 e 65536 blocos B4. Em B4, DELTA teve 51033 vitórias exclusivas; esse domínio `0..15` favorece deltas pequenos e não representa universalidade.

## 19. Micro-corpus textual

PASS. Os sete exemplos reproduziram os custos de referência, incluindo 24 bits para `AAAAAAAAAA` em B4. Isso é redução intrínseca, não tamanho final de arquivo.

## 20. Reprodutibilidade

Duas execuções novas foram idênticas entre si e ao arquivo `resultados/fase-0.7.3.txt`.

## 21. Auditoria do relatório Gemini

Os números publicados estavam corretos. Foram corrigidas as afirmações sobre RLE, crescimento de CONST, predominância absoluta de Gap 2, garantia de sobrevivência ao overhead, recompensa final de palettes, universalidade, “teto teórico” e continuação automática para framing.

## 22. Achados por severidade

- CRÍTICO, alta confiança: ponteiros de dados em `src/benchmark.c` e array em `tests/testes_benchmark.c`.
- ALTO, alta confiança: o benchmark original não falhava por suas próprias invariantes; a suíte só cobria a soma de status RAW, não os nove modelos.
- MÉDIO, alta confiança: conclusões textuais superestimadas ou contraditórias com os próprios agregados.
- BAIXO: nenhum.

## 23. Correções

Ponteiros e array foram substituídos por lógica escalar; invariantes de custo, status, wins e gaps agora interrompem o benchmark com status não zero; foi adicionado `tests/auditoria_fase_0_7_3.c`; resultados brutos permaneceram idênticos; o relatório foi corrigido.

## 24. Resultados pós-correção

`make check-all` passou: 48 testes legados, 720966 verificações da 0.7.1 e 65548 verificações independentes da 0.7.3, sem falhas. UBSan passou e a saída do benchmark permaneceu exatamente igual ao resultado versionado.

## 25. Riscos restantes

Validade interna é alta para este corpus sintético. Validade externa é limitada: 41.98% não prevê a entrada desconhecida do professor, os pesos do corpus são artificiais e ainda faltam IDs, framing, ranking/unranking, encoder e decoder de palettes.

## 26. Veredito

**APROVADO COM CORREÇÕES**

Os resultados podem ser usados como entrada para a próxima decisão experimental, mediante autorização explícita do usuário.
