# Bit budget SPEC 1.0

|Teste|PATH|BLOCK_MODE|N|Flag|ID|Parâmetros|Payload|Lógico|Pad|Físico|Efeito lógico|Efeito físico|
|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---|---|
|T1|ADAPTIVE|CONST|8|1|2|8|0|19|5|24|redução 40.625%|redução 25%|
|T2|ADAPTIVE|AP|8|1|2|8|7|26|6|32|redução 18.75%|0%|
|T3|ADAPTIVE|DELTA|8|1|2|11|9|31|1|32|redução 3.125%|0%|
|T4|STREAM_RAW|N/A|8|1|0|0|32|41|7|48|expansão 28.125%|expansão 50%|
|T5|STREAM_RAW|N/A|8|1|0|0|32|41|7|48|expansão 28.125%|expansão 50%|
|T6|STREAM_RAW|N/A|8|1|0|0|32|41|7|48|expansão 28.125%|expansão 50%|
|T7|STREAM_RAW|N/A|8|1|0|0|32|41|7|48|expansão 28.125%|expansão 50%|

Para T2, 26 bits lógicos viram quatro bytes por seis zeros finais. Para T6,
o framing self-contained custa 9 bits sobre os 32 bits literais; o arredondamento
produz 48 bits. Nenhuma otimização desses casos pertence à Fase 1.0.
