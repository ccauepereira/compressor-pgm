# SPEC 1.0 — codec lossless CORE4/N4

Esta especificação é a autoridade do codec. Ela é self-contained e não requer
codebook, treino ou qualquer arquivo externo. O perfil implementado aceita
`1 <= N <= 4`; B é a constante 4 e não é transmitido.

## Ordem e gramática

Todos os campos são MSB-first. `N` é um ULEB128 byte-alinhado; no perfil N4
ele é o único byte com valor 1, 2, 3 ou 4. Em seguida:

```
STREAM = N(8) PATH(1) BODY PADDING(0..7 zeros)
PATH   = 0 BLOCK_ADAPTIVE | 1 STREAM_RAW
STREAM_RAW = byte[0] ... byte[N-1]
BLOCK_ADAPTIVE = MODE(2) PAYLOAD
```

O padding é inserido uma vez, ao final: `(8 - logical_bits mod 8) mod 8` zeros.
Depois de reconstruir N bytes o decoder exige apenas esses zeros e EOF; bytes
extras, padding não-zero ou bits faltantes invalidam o stream.

## IDs fixos CORE4

`00 RAW`, `01 CONST`, `10 AP`, `11 DELTA`. O espaço de dois bits é totalmente
ocupado, logo não há ID reservado neste perfil. O desempate é RAW, CONST, AP,
DELTA; candidatos só substituem o melhor com custo estritamente menor. Entre
STREAM_RAW e adaptativo vence RAW em empate.

## Payloads

RAW transmite N bytes literais. CONST transmite um valor de 8 bits e só é
válido se todos os N valores forem iguais. AP só é válido para N>=2: `q=N-1`,
`dMin=-floor(x0/q)`, `dMax=floor((255-x0)/q)`,
`states=dMax-dMin+1`, `bitsD=ceil(log2(states))`, e transmite `x0(8)` seguido
de `offset=d-dMin(bitsD)`. O decoder rejeita `offset >= states`.

DELTA só é válido para N>=2 e `1 <= k <= 8`. Transmite `x0(8)`,
`storedK=k-1(3)` e N-1 valores ZigZag de k bits. ZigZag é `2*d` para d>=0 e
`-2*d-1` para d<0; a inversa é `z/2` se z é par e `-(z+1)/2` se ímpar. Cada
valor reconstruído deve ficar em 0..255.

O seletor calcula payload real de RAW, CONST, AP e DELTA; em caminho adaptativo
acrescenta MODE(2). O caminho RAW custa PATH(1)+8N depois de N. Falha de I/O,
N fora de 1..4, payload inválido, truncamento ou trailing data fazem o decoder
falhar com status diferente de zero antes de informar `DECODE OK`.

Embora todos os quatro IDs estejam ocupados, um ID semanticamente impossível
também é rejeitado: AP e DELTA não são válidos para N=1.
