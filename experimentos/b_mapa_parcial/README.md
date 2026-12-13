# Candidatos 4×4 na bancada do VOLANTE V0

Rodada de 8 de dezembro de 2026, na branch `experimento/mapa-parcial`, sobre o commit `dc02a2a`. A bancada prévia e os executáveis oficiais foram preservados. A inspeção encontrou a análise V0 em `src/formato_v0.c`, o AMBTC A2 em `src/ambtc.c` e o seletor de uma promoção por macrobloco em `src/volente_btv.c`. Os mapas parciais constavam como hipóteses na seção 9 de `docs/equipe/ideias_volante_btv.md`. Os quatro candidatos novos e o seletor com várias alternativas foram implementados nesta rodada em `modelo.c`, para uso pela bancada.

## Organização e custos previstos

A unidade de decisão é o macrobloco 8×8. Sua ordem no raster é da esquerda para a direita e de cima para baixo. Cada macrobloco subdividido tem quatro quadrantes 4×4 nesta ordem, superior esquerdo, superior direito, inferior esquerdo e inferior direito. Cada quadrante reconstrói a partir de seus próprios campos.

| Alternativa 8×8 | V0 real (A) | Modelo experimental (B–F) |
|---|---|---|
| Seguro, um tom de 8 bits | Flag `0`, total 9 bits | Prefixo `0`, total 9 bits |
| Detalhado, quatro quadrantes A2 no corpo A1 | Flag `1`, total 65–125 bits | Prefixo `10`, total 66–126 bits |
| Misto, modo por quadrante | — | Prefixo `11`, mais quatro IDs e quatro corpos da tabela abaixo |

O modelo cobra um cabeçalho com o mesmo comprimento do envelope V0, 16 bits para assinatura e controle, mais 8 bits quando `maxval` é explícito. B–F adicionam 8 bits por imagem para informar as famílias habilitadas, usando quatro posições para binário, interpolado, híbrido e quatro níveis, com as demais reservadas. O identificador de versão caberia no campo de controle já contado no envelope assumido. Cada ID de quadrante misto teria largura fixa para o conjunto habilitado. A2 tem ID 0 e as famílias habilitadas recebem os IDs seguintes na ordem acima. Um candidato novo custa 1 bit de ID por quadrante. Dois ou três custam 2 bits de ID. Quatro custam 3. Os IDs sobressalentes ficam reservados.

| Corpo 4×4 | Campos | Bits antes do ID |
|---|---|---:|
| A2 | Corpo A1, com dois tons de 8 bits e 15 bits de mapa apenas quando os tons são distintos | 16 ou 31 |
| Parcial binário | Dois tons de 8 bits e oito bits de mapa | 24 |
| Parcial interpolado | Dois tons de 8 bits e oito bits de mapa | 24 |
| Parcial híbrido | Dois tons de 8 bits e oito bits de mapa | 24 |
| Quatro níveis | Quatro tons de 8 bits e 16 índices de 2 bits | 64 |

O custo misto completo é `2 + 4 × largura_do_ID + soma_dos_corpos`. Por exemplo, em um ensaio individual, um mapa parcial com três A2 uniformes custa 78 bits, quatro mapas parciais custam 102 bits e quatro quadrantes de quatro níveis custam 262 bits. Nos ensaios em dupla, esses custos sobem para 82, 106 e 266 bits conforme as famílias habilitadas. O maior custo que o modelo suporta é 270 bits com as quatro famílias habilitadas.

A e B–F têm o mesmo teto por imagem, `floor(largura × altura / 8)` bytes. O orçamento reserva o cabeçalho e 9 bits por macrobloco antes da seleção. Os campos simulados formam um fluxo contínuo, com 0 a 7 bits de preenchimento zero só no final. O teto é convertido para bits inteiros de bytes completos. Assim, impor `bits_previstos ≤ 8 × limite_bytes` equivale a impor `ceil(bits_previstos / 8) ≤ limite_bytes`.

### Reconstrução dos candidatos novos

- As âncoras são as oito posições com linha + coluna par, visitadas em ordem raster. Os tons baixo e alto vêm do A2 do quadrante. A geração avalia o mapa vazio e os mapas obtidos classificando as âncoras por cada limiar presente entre seus valores. Escolhe o menor SSE reconstruído e, em empate, o menor valor de mapa na representação interna, com a primeira âncora no bit menos significativo.
- As posições omitidas usam as âncoras ortogonais disponíveis no próprio quadrante, sem acesso ao original. O binário usa maioria e atribui empate ao tom baixo. O interpolado faz a média dos tons das âncoras e arredonda para o inteiro mais próximo, com meios para cima. O híbrido usa maioria quando há maioria estrita e interpola em empate, sem bit de decisão por posição.
- Quatro níveis ordena as 16 intensidades e calcula por programação dinâmica até quatro intervalos de tons contíguos, com cortes entre valores distintos. Cada tom é a média inteira arredondada do intervalo. O candidato repete o último tom nos campos ociosos e usa os índices em ordem raster, pagando sempre os 64 bits. A busca é exata para essa quantização de um quadrante. Os mapas parciais usam tons fixos e um conjunto limitado de máscaras.

### Seleção e referência

Em B–F a geração inclui as duas representações da referência, seguro e detalhado A2. Os pixels reconstruídos a partir dessas representações coincidem com os do V0. O detalhado paga o bit adicional do prefixo experimental, e a imagem paga o byte de configuração. A taxa original do V0 é medida no cenário A. A bancada não aplica um fallback por imagem que esconda regressões de B–F.

A montagem enumera as combinações permitidas de quadrantes, conserva o menor SSE para cada custo total e retira opções com SSE igual ou pior que uma mais barata. Em mesmo custo e SSE, conserva primeiro a referência; entre mistos empatados conserva a primeira tupla na ordem dos IDs. A seleção parte dos macroblocos seguros e compara promoções em razão exata de ganho de SSE por bit adicional. Empates favorecem menor custo adicional, depois menor índice raster. A fila guarda a melhor promoção de cada macrobloco. Após uma promoção, recalcula as alternativas do macrobloco a partir da nova escolha. Se uma entrada da fila já não couber, recalcula a melhor opção que ainda cabe. Cada aceite reduz a folga global e só pode mudar um macrobloco para uma única opção de maior custo e menor SSE.

A enumeração exata de escolhas em pequenas instâncias encontrou o ótimo em 692 de 1.000 instâncias geradas por custos e SSE, e em 35 de 40 instâncias geradas a partir de pixels. As maiores lacunas absolutas de SSE foram 78 e 17.270, respectivamente. Um caso dirigido preserva exatamente as opções de referência e adiciona uma promoção. Sob 5 bytes, a heurística passa de SSE 24 para 29, enquanto o oráculo mantém 24. Mais candidatos podem mudar as decisões anteriores da heurística, mesmo sem alterar os custos das opções existentes.

## Resultados

Os [39 PGMs oficiais](oficiais.csv) foram extraídos de `~/Downloads/imagens_pgm.zip` e conferidos com o [manifesto SHA-256](../a0/entradas.sha256) antes e depois do lote. Os [três cascalhos](cascalho.csv) de 128, 256 e 512 e os [dois PGMs extras](extras.csv), `mosaico_1024.pgm` e `pgm1024.pgm`, vieram da pasta Downloads. Os cinco exemplos com ruído de `images.zip` não estavam disponíveis nesta rodada. Nenhum extra entra na tabela oficial.

| Cenário | PSNR médio comparável, dB | Δ PSNR, dB | Δ SSE total | SSE menor / igual / maior que A |
|---|---:|---:|---:|---:|
| A · VOLANTE V0 | 31,12394 | — | — | 0 / 39 / 0 |
| B · Binário | 31,31824 | +0,19430 | −172.983.632 | 36 / 2 / 1 |
| C · Interpolado | 31,39338 | +0,26944 | −22.260.845 | 37 / 1 / 1 |
| D · Híbrido | 31,38988 | +0,26594 | −78.268.540 | 38 / 1 / 0 |
| E · Quatro níveis | 32,50686 | +1,38292 | −31.157.691 | 29 / 0 / 10 |
| F1 · Híbrido + quatro níveis | 32,76330 | +1,63936 | −65.711.281 | 38 / 0 / 1 |
| F2 · Binário + quatro níveis | 32,73374 | +1,60979 | −170.479.041 | 39 / 0 / 0 |
| F3 · Binário + híbrido | 31,34900 | +0,22506 | −132.410.332 | 37 / 1 / 1 |

As médias de PSNR usam as mesmas 37 imagens para todos os cenários. `ruler.512.pgm` tem SSE zero em B, e `gray21.512.pgm` tem SSE zero em E, F1 e F2. Os CSVs mantêm `inf` nesses casos e o SSE somado e as contagens usam as 39 imagens. A média de A sobre as 39 é 31,72260 dB. O SSE total de A é 723.382.859. F1 e F2 foram escolhidos para verificar se os mapas parciais compensariam o custo de quatro níveis. F3 mede se dois preditores de mapa justificam um ID a mais por quadrante.

Nos cascalhos, D obteve o maior ganho médio, +0,39630 dB, e melhorou nas três resoluções. E perdeu nas três, com −0,03085 dB em média. Nos dois extras, D ganhou +0,42658 dB em média e F1 ganhou +1,36296 dB. As contagens de SSE e o ganho médio por grupo caracterizam a amostra local.

**Recomendação:** integrar primeiro o híbrido (D) em uma etapa de protótipo de escrita e leitura. Foi o único candidato individual com SSE menor ou igual nas 39 oficiais e teve o maior ganho médio no cascalho, com 24 bits de corpo e regra de reconstrução determinística. Binário + quatro níveis (F2) é a combinação mais promissora para uma etapa posterior. Teve SSE menor em todas as 39 oficiais e ganho médio de +1,60979 dB nas 37 comparáveis, mas usa dois candidatos e teve ganho menor que D nos cascalhos.

## Evidência e reprodução

Os CSVs registram dimensões, `maxval`, SHA-256, cenário, SSE e PSNR com o pico 255 do avaliador. `bits_previstos` inclui cabeçalho e payload antes do preenchimento, `bits_padding` completa o último byte e `bytes_previstos` inclui esse arredondamento. Todos os 352 pares cenário/imagem respeitaram o teto físico simulado. As colunas `macro_*` e `quad_*` são frequências absolutas. Os seguros não geram quatro contagens de quadrante. Em A, a bancada grava um V0 real em arquivo temporário, mede seus bytes e verifica a reconstrução pixel a pixel com o decoder atual. As 39 medidas de bytes e PSNR de A também coincidiram com o [registro anterior](../b2_maratona/oficiais-resultados-volente.csv). Em B–F os bytes são exclusivamente previstos, sem um bitstream experimental para validar.

`tempo_cpu_s` mede preparação de candidatos, seleção, reconstrução em memória e cálculo de métricas, sem leitura de PGM ou E/S da verificação física de A. A medição foi uma execução por cenário e imagem, com GCC 13.3.0 e flags padrão do Makefile, em Linux x86-64 com AMD Ryzen 7 5700X. O maior tempo local ficou abaixo de meio segundo. A medição não inclui serialização dos modos novos, portabilidade ou execução no computador do laboratório.

A partir da raiz do repositório, com os PGMs oficiais em `dados/oficiais`:

```bash
make bancada-mapa-parcial check-mapa-parcial
make check
python3 -m unittest discover -s tests -p 'test_avaliar_lote.py'
python3 tests/test_volente_integracao.py

rodar=experimentos/b_mapa_parcial/rodar.py
cenarios=(--cenario A=A --cenario B=B --cenario C=I --cenario D=H --cenario E=Q
          --cenario F1=HQ --cenario F2=BQ --cenario F3=BH)
python3 "$rodar" oficiais dados/oficiais --manifesto experimentos/a0/entradas.sha256 "${cenarios[@]}"
python3 "$rodar" cascalho ~/Downloads/cascalho_{128,256,512}.pgm "${cenarios[@]}"
python3 "$rodar" extras ~/Downloads/{mosaico_1024,pgm1024}.pgm "${cenarios[@]}"
```

Passaram as suítes C, os 37 testes de avaliação em lote e a integração oficial do VOLANTE nas duas sintéticas. A bancada também passou com avisos estritos e ASan/UBSan. Os testes dirigidos conferem custos com sinalização, cabeçalho e arredondamento, orçamento inviável, empates, reconstrução, retenção da referência e o caso em que a heurística perde para o oráculo.
