# Resultados reais do codec N4

|Teste|Modo|Caminho|Original|Header|ID|Parâmetros|Payload|Lógico|Pad|Físico|Bytes|Redução física|Decode|
|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
|T1|CONST|ADAPTIVE|32|9|2|8|0|19|5|24|3|25.00%|PASS|
|T2|AP|ADAPTIVE|32|9|2|8|7|26|6|32|4|0.00%|PASS|
|T3|DELTA|ADAPTIVE|32|9|2|11|9|31|1|32|4|0.00%|PASS|
|T4|RAW|STREAM_RAW|32|9|0|0|32|41|7|48|6|EXPANSÃO 50.00%|PASS|
|T5|RAW|STREAM_RAW|32|9|0|0|32|41|7|48|6|EXPANSÃO 50.00%|PASS|
|T6|RAW|STREAM_RAW|32|9|0|0|32|41|7|48|6|EXPANSÃO 50.00%|PASS|
|T7|RAW|STREAM_RAW|32|9|0|0|32|41|7|48|6|EXPANSÃO 50.00%|PASS|

T2 mede o resultado físico real da SPEC, 0.00%, não uma taxa intrínseca do
modelo. T6 mede expansão de 50.00%; o requisito lossless é satisfeito sem
prometer compressão para quatro bytes arbitrários.
