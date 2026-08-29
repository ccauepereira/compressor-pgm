# Correção da RB na Fase 0.8

Base: `216e4dd` (RB final). O bloqueio anterior está no commit `2c4eb92` da
branch de bloqueio; esta implementação parte diretamente da RB e preserva esse
histórico.

O defeito foi confirmado: `evalStream(ds, 12000, B, ...)` recebia B onde sua
terceira posição significava arquitetura. Assim, B=2/3/4 selecionava PAL7,
SIMPLE6/CORE5 em vez da arquitetura impressa. Além disso, o processamento
andava sempre por quatro itens, portanto B não representava realmente o bloco.

O commit de reparo torna `arch` e `B` argumentos separados, propaga ambos em
treino, frequência, `reportConfig`, `reportDynamic` e fingerprints, avança por
B e limita as leituras a B. A regressão fixa máscaras, observa os argumentos
recebidos e compara o frame inteiro FIXED/PREFIX para CORE4/B2. Os rankings RB
anteriores são inválidos para seleção; a evidência substituta é
`resultados/fase-0.7.4-rb-corrigida.txt`.
