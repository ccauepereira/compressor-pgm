# Mapa de testes SPEC 1.0

|Requisito/risco|Evidência|
|---|---|
|MSB-first|A5, larguras 1..8 e seis combinações cross-byte em `test_primitives`|
|Padding final zero|casos 8/9/10/15/16 bits e mutação de cada padding bit|
|ULEB128|N=1..4, boundaries até 16384, truncamento e overflow|
|IDs 00/01/10/11|round-trip físico dos quatro IDs|
|RAW/CONST/AP/DELTA|golden, CONST exaustivo, AP matemático exaustivo, ZigZag|
|Seletor e tie-break|oracle independente e 434832 casos deep|
|N=3 completo|16777216 casos em `check-xdeep`|
|STREAM_RAW != MODE_RAW|goldens RAW e stream adaptativo RAW manual|
|Golden byte-exact|T1..T7 contra HEX literal do Markdown|
|Decoder hostil|truncamentos, N inválido, AP/Delta inválidos, padding e trailing|
|Mutação sem checksum|280 flips: aceitos/rejeitados classificados, sem crash/hang|
|State reset|T1–T6–T1, válido–inválido–válido e repetição 100x|
|CLI|processo real, whitespace e entradas inválidas no `check-runtime`|
|UB|runtime, conformance, hostil e deep sob UBSan|
|Legado RB|`make check-all`|
