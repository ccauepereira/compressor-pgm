# Relatório da Fase 1.0

## Base e protocolo

Base `b985090`, branch `fase-1.0-runtime-hardening`. A arquitetura anterior
concentrava writer, reader, seletor e os dois lados em `src/codec08.c`. A nova
árvore separa produção por direção e compartilha somente constantes/helpers
inteiros. CORE4, B4, IDs, ULEB128, framing, MSB-first, payloads e padding não
mudaram. T1..T7 preservaram tamanho, HEX e decode byte por byte.

## Source sets

`codificador` liga `src/runtime/codificador/main.c`, estado, seletor,
bit/ULEB writer, orquestrador, quatro `*_encode.c` e
`src/runtime/comum/inteiros.c`. `decodificador` liga seu main, estado,
bit/ULEB reader, orquestrador, quatro `*_decode.c` e o mesmo helper neutro.
Nenhum executável liga o outro lado ou código experimental.

## Primitivas e modos

O writer/reader passou A5, larguras 1..8, cross-byte, zero bits, padding e EOF.
ULEB passou N1..4 e boundaries 127/128/255/256/16383/16384, truncamento e
overflow. Todos os IDs e o MODE_RAW adaptativo foram decodificados. CONST fez
1024 casos válidos mais quase-constantes. AP fez 120150 progressões válidas e
rejeitou offset reservado. ZigZag cobriu -255..255; saltos k=9 são inelegíveis
e reconstruções Delta fora de 0..255 são rejeitadas.

## Seleção, deep e hostilidade

O oracle de testes recomputa custos/tie-break sem chamar o seletor. `check-deep`
passou N1=256, N2=65536, N3[0..31]=32768, N4[0..15]=65536,
edge N4=20736 e LCG N4=250000: 434832/434832. `check-xdeep` passou todos os
16777216 trios N3. O decoder rejeitou vazio, N0/N5/grande, ULEB truncado,
payloads truncados, AP/Delta inválidos, padding não-zero e trailing bytes.
Nas 280 mutações físicas dos goldens, 109 foram rejeitadas e 171 formaram
streams válidos; houve zero crash e zero hang, comportamento esperado sem
checksum.

## Estado, build e limites

T1–T6–T1, válido–inválido–válido, inválido–válido e 100 encodes repetidos
passaram. Compilação C11 `-Wall -Wextra -Wpedantic` teve zero warnings/errors;
UBSan não emitiu diagnóstico. A auditoria encontrou zero array, struct, union,
ponteiro de dados, alocação, ponto flutuante, ternário ou recursão em
`src/runtime`, `include/runtime` e `tests/runtime`. Todo `FILE*` é handle de I/O.

A SPEC não define se ULEB128 overlong deve ser rejeitado. O encoder sempre
emite forma mínima e o decoder aceita formas overlong matematicamente válidas;
nenhum bitstream canônico mudou. O profile continua honestamente limitado a
1<=N<=4. Com essas limitações registradas, o runtime está pronto para o teste
arbitrário N=4 e para pesquisa pós-1.0 separada.
