# Fase 0.7.4-RB corrigida

Esta é a evidência substituta para seleção experimental. O arquivo original
`resultados/fase-0.7.4-rb.txt` é preservado como histórico, mas não deve ser
usado para ranking.

## Correção

O terceiro argumento de `evalStream` era `arch`, mas as chamadas de
`reportConfig`, `reportDynamic`, treino e frequência forneciam `B`. A interface
agora recebe, sem ambiguidade, `ds, n, arch, B, p, prefix, hold, accumulate`.
O laço também passa a avançar por `B` e só lê os valores pertencentes ao bloco;
antes ele avançava sempre quatro posições.

`tests/testes_fase074rb.c` fixa as sete máscaras, registra os valores de
arquitetura/B efetivamente recebidos e testa CORE4/B2. Com os quatro IDs de
CORE4 de comprimento 2, FIXED e PREFIX produzem ambos `BLOCK_BITS=1250583`,
`LOGICAL=1201579`, `PADDING=53` e `STORAGE=1201632` no cenário testado.

## Reexecução

`resultados/fase-0.7.4-rb-corrigida.txt` contém 840 linhas `RESULT`, 3.920
linhas `DYNAMIC`, 135 `CODEBOOK` e 42 `MICRO`. A matriz cobre 7 arquiteturas,
B=2/3/4, FIXED/PREFIX, TRAIN/HOLDOUT, cinco formatos de N e os dois regimes de
bypass; o `DYNAMIC` seleciona um B por stream.

Os checks emitidos e/ou cobertos pelo executável de teste foram aprovados:
LCG seed 91, fingerprints SUM/WSUM iguais entre B para cada dataset, Kraft e
round-trip prefixado, PAL válido/inválido, elegibilidade FoR/Delta, cenários de
N, padding final, bypass e os sete micro-corpora. A saída mostra o LCG oficial
`24 145 22 183 68 77 34 211 48 201 238 175`.

## Ranking comparável

A métrica abaixo é HOLDOUT, `N_ULEB128`, `GLOBAL_BYPASS` e armazenamento
físico. O melhor valor é 945224 bits, empatado entre `NO_RLE8/B4/FIXED`,
`NO_RLE8/B4/PREFIX`, `PAL7/B4/FIXED` e `PAL7/B4/PREFIX`. Para CORE4, o melhor é
`B4`, 1013192 bits, novamente com FIXED e PREFIX idênticos. O ranking antigo,
que apontava CORE4/B2/PREFIX a 877736 bits, não é válido: suas linhas podiam
avaliar outra arquitetura.

## Reprodutibilidade

Execute `make rb-check` e depois `./fase074rb >
resultados/fase-0.7.4-rb-corrigida.txt`. A compilação usa C11 com `-Wall
-Wextra -pedantic` sem avisos. A fonte nova mantém apenas estado escalar, sem
arrays, estruturas, ponteiros de dados, alocação, ponto flutuante, ternário ou
recursão.
