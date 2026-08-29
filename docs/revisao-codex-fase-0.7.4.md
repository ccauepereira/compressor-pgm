# Revisão Codex — Fase 0.7.4

## 1. Estado Git

A implementação foi encontrada na branch `fase-0.7.4-framing-arquitetura`. A revisão foi iniciada com duas alterações locais preexistentes e não pertencentes a esta auditoria: `src/pal_experimental.c` modificado e `fix_ternary.patch` não rastreado. Elas foram preservadas, não foram usadas como evidência de correção do commit auditado e não devem entrar no commit deste relatório.

## 2. Commit auditado

- Base: `7ff4379828c8acb20d61b977578806ec431ab6c0` (`revisao-fase-0.7.3-codex`).
- Fase 0.7.4: `7f48b6a4d818a0f84e984d7222b875899ce6fd61`.
- Branch de revisão: `revisao-fase-0.7.4-codex`, criada diretamente do commit da fase.

## 3. Diff

O intervalo base..0.7.4 contém 45 arquivos, 2.717 inserções e 34 remoções. Além das fontes e resultados, inclui executáveis compilados, arquivos `.patch`, scripts de reparo, Python e um `.orig`; isso prejudica a auditabilidade. `src/custos.c` e `src/custos.h` não mudaram no intervalo.

## 4. Build

`make check-all` passou (48/48, 720.966 verificações e as suítes anteriores). O executável completo foi recompilado com C11, `-Wall -Wextra -Wpedantic`; houve um warning de parâmetro `arch` não usado em `src/benchmark_eval.c:15`, sem erro. `testes_pal`, `testes_huffman` e `testes_framing` imprimiram PASS. O teste de framing, porém, sempre retorna zero no `main`, mesmo se seu helper detectar falha.

Duas execuções independentes do benchmark recompilado foram idênticas byte a byte entre si e a `resultados/fase-0.7.4.txt`. A execução integral com UBSan terminou sem diagnóstico.

## 5. Restrições

FAIL. O código permanente novo usa arrays, ponteiros e `struct` extensivamente. Há ternários em `src/framing_benchmark.c`, `src/report_arch.c`, `src/report_dynamic.c`, `src/report_micro.c`, `src/run_all.c` e nos testes PAL. Exemplos diretos incluem `freq[9]`, `history[16]`, `struct EvalResult` e parâmetros `*bestLengthsOut`/`*r`. Não foi encontrado `malloc`, ponto flutuante ou uma estrutura de árvore explícita. O `#endif` de `framing_benchmark.h` ainda aparece antes de várias declarações e da definição de `struct EvalResult`.

Essas violações são CRÍTICAS e pervasivas. Corrigi-las exige redesenhar representação, assinaturas e testes; portanto não são uma correção mínima segura da etapa B.

## 6. Integridade do núcleo

PASS quanto ao congelamento: o diff não altera `src/custos.c` nem `src/custos.h`. A auditoria não modificou esses arquivos.

## 7. PAL2

O round-trip válido para `n=2`, `n=3` e `n=4`, no domínio exaustivo usado pelo teste (valores 0..15), passou. A representação canônica de `n=4` produz os sete ranks válidos 0..6. A API de decode, contudo, não valida rank antes de decodificar.

## 8. PAL3

O round-trip válido para `n=3` e `n=4`, no mesmo domínio exaustivo, passou e as seis formas canônicas de `n=4` são representadas. A API também falha em validar o rank de maneira global.

## 9. PAL exhaustive

PASS apenas para entradas suportadas: `tests/testes_pal.c` cobre exaustivamente o domínio 0..15 em `n=2/3/4` e o executável passou. O teste não contém casos negativos de rank inválido.

## 10. Invalid ranks

FAIL. Um harness independente mostrou que PAL2 aceita `n=4, rank=7` e devolve `A` nas quatro posições. PAL3 com `n=4, rank=6` devolve `A` na posição 0 e `-1` nas demais. Portanto a validade do mesmo rank depende da posição solicitada. O decoder precisa rejeitar o rank inteiro antes de produzir qualquer símbolo.

Resposta obrigatória 1: PAL2/PAL3 fazem round-trip para todos os casos válidos testados, mas o protocolo PAL não é completamente operacional porque ranks inválidos não são rejeitados corretamente.

## 11. Elegibilidade FoR

PASS. FoR com `k=0` é inelegível e não pode ganhar; FoR com `k=8` permanece elegível. A inspeção do roteamento e os testes confirmam esse comportamento.

## 12. Elegibilidade Delta

PASS. Delta com `k=0` ou `k=9` é inelegível e não pode ganhar. Assim, a resposta obrigatória 2 é sim para os casos degenerados especificados.

## 13. Arquiteturas

PASS no código. Os sete masks correspondem a FULL9, NO_RLE8, PAL7, SIMPLE6, CORE5, PAL6_NO_FOR e CORE4 conforme a especificação. Resposta obrigatória 3: sim.

NO_RLE8 contém PAL2 e PAL3. Sua classificação como “sem PAL” ocorre no texto do relatório, não no mask do código. Resposta obrigatória 4: erro textual apenas.

## 14. Fixed IDs

PASS. As larguras observadas são 4/3/3/3/3/3/2 bits para as sete arquiteturas, respectivamente.

## 15. Fixed resultados

PASS no recorte fixed-B/U16/global-bypass: os 21 casos (7 arquiteturas × 3 valores de B) foram executados para TRAIN e HOLDOUT. Resposta obrigatória 5: sim. Isso não sana a ausência dos demais cenários de framing.

## 16. Prefix methodology

O treinamento começa nas larguras fixed, roteia somente TRAIN, recompõe comprimentos Huffman e reavalia, com no máximo 16 iterações. Modos ativos de frequência zero são preservados. O codebook selecionado é reutilizado no HOLDOUT. A metodologia implementada é coerente dentro do recorte, mas não há decoder de IDs.

## 17. Huffman escalar

FAIL frente às restrições: o algoritmo não materializa uma árvore, porém usa quatro arrays e recebe `freq[9]`. “Sem árvore” não equivale a “C escalar restrito”.

## 18. Kraft

PASS. Uma verificação independente das 21 linhas de codebook agrupadas por arquitetura/B encontrou zero violação de Kraft. Resposta obrigatória 6: sim para todos os codebooks publicados.

## 19. Canonical codes

PASS para os pares `(LEN,CODE)` publicados. Uma reconstrução independente ordenada por `(comprimento, modo)` validou os 21 codebooks sem divergência. Os modos ativos com frequência zero continuam presentes.

## 20. Prefix roundtrip

FAIL. Não existe função de decode de ID prefixado nem teste encode→bitstream→decode para todos os modos. Kraft e ausência de colisão não substituem o round-trip operacional. Resposta obrigatória 7: a decodificabilidade matemática é indicada pelos códigos canônicos, mas não foi demonstrada por um decoder real; logo o requisito é FAIL.

## 21. Iterative routing

O roteamento iterativo usa custo intrínseco mais comprimento corrente do ID, exclusivamente sobre os 14 streams TRAIN. Empates ficam com o primeiro modo enumerado, de forma determinística.

## 22. Convergência

O código detecta estabilidade e ciclo de dois, limita a 16 iterações e mantém o melhor candidato visitado por block bits, comprimento máximo e ordem lexicográfica de comprimentos. Não publica um trace machine-readable de todas as iterações; publica apenas mensagens de convergência.

## 23. Codebooks encontrados

Foram publicados 21 codebooks (7 × 3), totalizando 135 entradas de modo. Todos passaram Kraft e reconstrução canônica. Sua operacionalidade no bitstream permanece não demonstrada pela ausência do decoder.

## 24. TRAIN

PASS para geração e roteamento do recorte implementado: 14 streams × 12.000 bytes, total de 168.000 bytes.

## 25. HOLDOUT

PASS para geração e avaliação do recorte implementado: outros 14 streams × 12.000 bytes, total de 168.000 bytes.

## 26. Fairness

PASS por inspeção: as avaliações B2/B3/B4 regeneram os mesmos streams determinísticos, e o codebook de cada configuração é ajustado apenas no TRAIN. Não foi encontrado uso dos resultados HOLDOUT na seleção do codebook ou da arquitetura publicada.

Resposta obrigatória 8: nenhum codebook foi treinado no HOLDOUT. Holdout leakage: NO.

## 27. LCG reset

PASS. Cada avaliação reinicializa a geração, e a sequência independente recalculada com seed 91 começa em `158 29 150 198 188 211 133 212 206 19 173 120`, consistente entre B2/B3/B4. Resposta obrigatória 9: sim.

## 28. Generalization penalty

Definição usada neste parecer para uma configuração fixa:

`Penalty_abs = HOLDOUT_BLOCK_BITS - TRAIN_BLOCK_BITS`

`Penalty_bpb = Penalty_abs / TRAIN_BYTES`

`Penalty_rel = Penalty_abs / TRAIN_BLOCK_BITS × 100%`

Para PAL6_NO_FOR/B4/PREFIX: `950987 - 893022 = 57965 bits`, ou `0,345029762 bit/byte` e `6,490881524%`. A alegação textual de aproximadamente 5,5% é incompatível com essa definição e não especifica outra. Resposta obrigatória 20: esses são os valores sob definição matemática explícita; não devem ser chamados de “overfit normal”.

## 29. N scenarios

FAIL. N_EXTERNAL, N_U16, N_ULEB128 e N_GAMMA são listados no relatório, mas só `L_N=16` foi codificado e medido. Não há resultados para os quatro cenários. Resposta obrigatória 13: foram apenas listados, não avaliados.

## 30. B fixo

PASS apenas sob U16/global-bypass. B2/B3/B4 foram executados para as sete arquiteturas e os dois esquemas de ID nos dois corpora.

## 31. B dinâmico

O código escolhe um único B por stream após comparar o custo total daquele stream sob B2/B3/B4. Não escolhe B por bloco. Resposta obrigatória 10: PER STREAM.

## 32. Dynamic-B correctness

PASS dentro do cenário implementado. Os 2 bits de B são cobrados uma vez no caminho adaptativo, após a flag global, e não são cobrados no STREAM_RAW. Respostas obrigatórias 11 e 12: sim. O relatório descreve incorretamente a escolha como “para cada bloco”; o código implementa por stream.

## 33. RAW bypass

PASS para GLOBAL_BYPASS: por stream, compara `L_N + 1 + 8N` contra o caminho adaptativo, cuja flag também é cobrada.

## 34. BLOCK_ONLY

FAIL. O cenário obrigatório não foi implementado nem medido. Resposta obrigatória 14: GLOBAL_BYPASS foi avaliado; BLOCK_ONLY não.

## 35. Padding

PASS no código existente. `ceil(bits/8)` é aplicado separadamente a cada stream depois da escolha raw/adaptativa, não por bloco nem apenas após agregar streams. Resposta obrigatória 15: sim.

## 36. Storage

Os valores STORAGE do recorte U16/global-bypass são coerentes com soma do padding por stream. Não podem sustentar uma decisão geral de framing porque três cenários N e BLOCK_ONLY estão ausentes.

## 37. Micro-corpus

PASS quanto à contagem: as sete entradas obrigatórias foram executadas, gerando 294 linhas (7 arquiteturas × 3 B × 2 IDs × 7 entradas). Resposta obrigatória 16: sim. O relatório cita somente CAUE, AAAA e ABCD e, portanto, documenta o experimento de modo incompleto.

## 38. Melhor fixed

Sob HOLDOUT STORAGE, U16 e global-bypass, o melhor fixed é um empate entre NO_RLE8/B4/FIXED e PAL7/B4/FIXED: 945.272 bits. Esse empate é esperado porque RLE não ganha nesse corpus e as duas arquiteturas têm a mesma largura fixed.

## 39. Melhor prefix

Sob a mesma métrica, PAL6_NO_FOR/B4/PREFIX é o melhor resultado publicado: 933.432 bits. Resposta obrigatória 17: sim, entre os candidatos efetivamente medidos e sob HOLDOUT STORAGE.

## 40. Melhor sem PAL

SIMPLE6/B4/PREFIX, 973.472 bits de HOLDOUT STORAGE. CORE5 e CORE4 ficam acima disso. Resposta obrigatória 18: SIMPLE6/B4/PREFIX no recorte medido.

## 41. Melhor com PAL

PAL6_NO_FOR/B4/PREFIX, 933.432 bits de HOLDOUT STORAGE. Resposta obrigatória 19: PAL6_NO_FOR/B4/PREFIX no recorte medido.

## 42. CORE4

CORE4/B4 obtém 1.013.232 bits fixed e 1.018.656 bits prefix no HOLDOUT STORAGE. Portanto prefix piora CORE4 nesse caso e CORE4 não é o melhor candidato sem PAL.

## 43. Auditoria do relatório Gemini

- “Limite teórico” para 0.7.3: linguagem superestimada; é baseline experimental, não limite provado.
- “Sem arrays/ponteiros/struct”: falso.
- “Huffman sem arrays”: falso.
- “LCG persistente”: ambíguo; o estado é reiniciado por avaliação, como exigido.
- GeneralizationPenalty de ~5,5%: indefinido e não reproduzível pela definição acima.
- Cenários N: listados, mas não medidos.
- Dynamic B “por bloco”: texto falso; o código usa um B por stream.
- Micro-corpus: relatório menciona só 3 dos 7 executados.
- NO_RLE8 como “sem PAL”: falso apenas no texto.
- “Overfit penalizou RLE”: conclusão sem suporte; o empate fixed NO_RLE8/PAL7 decorre de RLE não ganhar e das larguras iguais.

## 44. Achados

CRÍTICOS:

1. Violação pervasiva do C restrito: arrays, ponteiros, `struct` e ternários.
2. Ranks PAL inválidos são aceitos ou rejeitados apenas parcialmente.
3. IDs prefixados não têm decoder/round-trip operacional.

ALTOS:

1. O header fecha o include guard antes de declarações e da `struct`.
2. O executável de teste de framing não propaga falhas pelo exit status.

MÉDIOS:

1. Três cenários N obrigatórios não foram medidos.
2. BLOCK_ONLY não foi medido.
3. Relatório contém classificações, terminologia e conclusões incorretas.
4. Ausência de trace machine-readable da iteração Huffman.

BAIXOS:

1. Warning de parâmetro não usado.
2. Artefatos compilados, patches, `.orig` e scripts de reparo versionados no diff.

## 45. Correções

Nenhuma correção de produção foi aplicada. Os defeitos críticos estruturais não admitem reparo mínimo sem redesenhar interfaces, representação do Huffman, avaliação e testes, o que é proibido por esta missão. As alterações locais preexistentes foram preservadas e excluídas do commit do parecer. Este relatório corrige a interpretação dos resultados e registra o bloqueio técnico.

## 46. Resultados pós-correção

Não aplicável: não houve correção de produção. O resultado original foi reproduzido exatamente duas vezes e o UBSan permaneceu limpo, mas isso não altera os FAILs de protocolo, completude e restrições.

## 47. Riscos restantes

Mesmo que os números U16/global-bypass estejam internamente reproduzíveis, uma arquitetura congelada agora pode mudar quando os demais headers N e BLOCK_ONLY forem incluídos. Além disso, não há evidência executável de que o decoder possa consumir os IDs prefixados, e ranks PAL reservados não são rejeitados de forma atômica. A implementação não pode ser entregue no subconjunto acadêmico de C exigido.

Resposta à pergunta principal: sim. Há erros de protocolo e experimentos obrigatórios ausentes que tornam prematuro usar a Fase 0.7.4 para congelar uma arquitetura na Fase 0.8. Não foi detectado leakage de HOLDOUT nem cobrança grátis de B no caminho dinâmico implementado, mas isso não compensa as falhas críticas.

## 48. Veredito

REPROVADO — FASE 0.7.4 NÃO É CONFIÁVEL

Não iniciar a Fase 0.8.
