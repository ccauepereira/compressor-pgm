# Vetores dourados SPEC 1.0

Hex é byte por byte, incluindo padding. Todos têm N=4, `N_BITS=8` e
`PATH_BITS=1`.

|Teste|Entrada|Caminho/modo|ID|Parâmetros|Payload|Lógico|Pad|Físico|Hex|
|---|---|---|---:|---:|---:|---:|---:|---:|---|
|T1|42 42 42 42|ADAPTIVE/CONST|2|8|0|19|5|24|04 25 40|
|T2|100 101 102 103|ADAPTIVE/AP|2|8|7|26|6|32|04 4C 88 80|
|T3|100 101 100 102|ADAPTIVE/DELTA|2|11|9|31|1|32|04 6C 89 18|
|T4|0 255 0 255|RAW/RAW|0|0|32|41|7|48|04 80 7F 80 7F 80|
|T5|10 200 10 50|RAW/RAW|0|0|32|41|7|48|04 85 64 05 19 00|
|T6|17 203 81 149|RAW/RAW|0|0|32|41|7|48|04 88 E5 A8 CA 80|
|T7|255 0 255 0|RAW/RAW|0|0|32|41|7|48|04 FF 80 7F 80 00|

O teste automático compara cada byte a estes vetores e faz encode/decode.
O teste básico MSB-first escreve 3 bits `101` e 5 bits `00101`, produzindo
`A5`; ele também atravessa uma fronteira de byte. Não há PAL nesta SPEC.
O harness também rejeita um AP codificado com N=1, offset AP inválido e arquivo
truncado.
