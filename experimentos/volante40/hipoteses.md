# Hipóteses registradas antes do teste

Base `ce5ec0c`. A versão 5 já tem um limite superior certificado de
34,243569 dB nas 38 imagens comuns, cerca de 0,000396 dB acima da seleção
observada. A prioridade é melhorar o conjunto de candidatos e seus custos.
Uma troca a mais no PASSARINHO pode ser útil em instâncias específicas,
mas não explica a distância até 40 dB nesse espaço de soluções.

| Hipótese | Problema e relação com AMBTC | Custo e risco | Como refutar |
|---|---|---|---|
| T · Tons preditivos | Os tons dos blocos próximos são correlacionados. Codificar seus valores sem alteração evita gastar sempre 8 bits por tom. | Uma âncora de 8 bits por região 32×32. Para o primeiro tom, residual em 4 ou 7 bits e literal em 10. Para tons crescentes adicionais, delta em 5 ou 9 bits. Pode encarecer regiões de alto contraste. Custo baixo de execução e médio de implementação. | Medir SSE, bytes e custo de tons com os mesmos candidatos. Comparar T contra V5 e contra a mesma sintaxe V6 de tons literais. |
| B · Bordas e faixas | Um mapa binário livre de 64 bits pode ser caro para uma região com dois tons e um contorno aproximadamente reto. Propor máscaras geradas pela projeção sobre oito direções. | 3 bits de modo, 3 da direção, dois limites de 5 bits e dois tons. Total de 32 bits com literais. A máscara é um intervalo no eixo da projeção, permitindo faixa fina. Bordas curvas e texturas talvez não se beneficiem. Geração por somas prefixadas. | Usar blocos verificáveis à mão. Comparar V6 literal com e sem essa alternativa, observar uso do modo por imagem e comparar PSNR. |
| M · Mapas compactos | Sequências repetidas de rótulos no AMBTC podem carregar menos informação que a largura fixa. | 1 bit de escolha por mapa habilitado. Em mapas binários, grupos uniformes de 4 bits custam 2 e grupos gerais 5. Em paletas, usar o rótulo à esquerda como preditor, com 1 bit para repetição e 3 para mudança. Mapas sem compressão sempre podem usar o ramo literal. O custo extra pode piorar mesmo assim. | Comparar variantes ligando somente M e combinando T+B+M. Incluir arquivos com mapas de textura e verificar o tamanho real e SSE. |

A sintaxe experimental V6 usa 3 bits por modo de macrobloco e preserva
os prefixos dos quadrantes V5. Um byte depois do cabeçalho habilita os
recursos. Usa o orçamento físico inteiro de bytes. Continua expressando
os candidatos AMBTC, planos e paletas existentes, mas a aceitação de
outros modos e da predição espacial precisa ser confirmada com Daniel.

## R · Resíduo espectral local

Registrada depois do piloto T/B/M e antes de testar R. A borda de dois
tons ajudou várias imagens mas conservou erro importante em textura e
degradês. Acrescentar um candidato de centro tonal mais resíduo cosseno
8×8 pode gastar menos que mapas de todas as posições. A operação de
seleção permanece no VOLANTE, com AMBTC 4×4 e os demais candidatos na
mesma fronteira. Nesse candidato em particular, a base é o modo de
tom único do VOLANTE. Confirmar com Daniel se o candidato cabe no
regulamento antes de recomendar sua adoção.

Custo previsto: modo (3), subtipo se combinado com borda (1), centro
tonal (8 literal ou código preditivo), índice de passo (3), comprimento
espectral (6) e símbolos do resíduo. Zero custa 1 bit. Um valor não
nulo tem sinal e magnitude com comprimento variável. Comparar a mesma
bateria com e sem R. Risco de piorar texturas aleatórias ou bordas finas,
de introduzir artefatos de frequência e de aumentar tempo e complexidade.
A parte mais cara é testar passo e comprimento por macrobloco. O
seletor deve comparar o SSE da reconstrução inteira com saturação,
e a auditoria deve recalcular SSE a partir do arquivo. A hipótese
é rejeitada para uma configuração se a qualidade média comparável
não subir ou se o formato ultrapassar o teto.

## E · Resíduo esparso

Registrada depois de comprovar o resíduo no piloto e antes de testar E.
A truncagem em zigue-zague elimina todas as frequências depois de um
ponto. Dentro da faixa mantida, pode ainda custar caro registrar um
coeficiente pequeno. A extensão compara as opções originais com duas
variantes que zeram magnitudes quantizadas até 1 ou 2. O decoder já
sabe ler zeros, portanto não recebe um campo por bloco para o limiar.
O bit de configuração do experimento ocupa o byte de flags existente.
Essa busca pode economizar bits em texturas, mas o seletor pode
combinar os candidatos de forma pior e o tempo pode subir. Comparar
isoladamente contra a mesma combinação sem E, com os mesmos PGMs e
os mesmos parâmetros físicos.
