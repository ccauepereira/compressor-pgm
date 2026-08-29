# Decisões da Fase 0.8

## Seleção

A comparação é exploratória no mesmo HOLDOUT: armazenamento físico,
`N_ULEB128`, `GLOBAL_BYPASS`. O mínimo corrigido é 945224 bits em B4 (empate
NO_RLE8 e PAL7; FIXED/PREFIX). CORE4/B4 custa 1013192 bits, 67968 bits ou
6,6% acima do mínimo. A Fase 0.8 escolhe **CORE4/B4/FIXED**, pois reduz o
decoder a RAW, CONST, AP e DELTA, sem FoR, máscara, RLE ou PAL, e FIXED empata
com PREFIX para CORE4 (todos os quatro comprimentos são 2). Isso evita treino
e codebook runtime.

O melhor com PAL é PAL7/B4/FIXED=945224; o melhor sem PAL é
NO_RLE8/B4/FIXED=945224; o melhor PREFIX também é 945224; CORE4 é 1013192.
O melhor dynamic-B corrigido é FULL9/FIXED com 981272 bits de armazenamento
para o mesmo cenário, ainda mais complexo que CORE4. O ranking pré-correção
não é válido.

## Exclusões

FoR, RLE e MASK foram excluídos para não ampliar o primeiro decoder. PAL2 e
PAL3 foram excluídos porque exigem rankings estruturais e validações extras.
PREFIX foi excluído porque não economiza bits em CORE4. B dinâmico foi excluído
porque acrescenta prepass e dois bits por stream. B2/B3 perderam para B4 na
matriz corrigida.

## Framing real

N não é fornecido externamente, portanto a SPEC é self-contained e usa
ULEB128. No vertical slice N é limitado a 1..4 e ocupa exatamente um byte.
GLOBAL_BYPASS foi mantido: há um bit de caminho explícito no arquivo real.
Esse bit torna o framing decodificável independentemente; seu custo pequeno é
reportado nos vetores N4 e não é escondido pelo ranking experimental.
