# Próximos experimentos para alcançar 32 dB

A referência para os próximos testes é a versão combinada medida em
`f7f66fa`: **31,956403 dB** de média nas 39 imagens e teto físico
respeitado em todas. Faltam cerca de **0,043597 dB na média**, ou
**1,700272 dB somados** nas 39 imagens sem perdas em outras. Se o ganho
fosse uniforme, corresponderia a cerca de 1,0% de redução do SSE de cada
imagem. Nenhuma hipótese abaixo foi medida. [CSV de partida](comparacao.csv)

O lote combinado deixou mediana de 44 bits úteis de folga por imagem.
A soma das folgas não é um orçamento compartilhado. Por exemplo,
`ruler.512.pgm` deixou 6 bits, mesmo com ganho de 2,319885 dB sobre a
referência antiga, enquanto `5.1.13.pgm` deixou 10.984. A busca de taxa
deve observar as duas situações.

## 1. Combinar um receptor com dois doadores

**Limitação.** Duas opções baratas podem liberar juntas os bits para um
modo melhor, apesar de nenhuma liberar o suficiente sozinha. O caso
SSE 45 versus 42 na suíte já demonstra a lacuna. A cascata de 36 blocos
também motiva experimentar a ordem dos receptores.

**Implementação e custo.** Em `passarinho.c`, gerar pares de doadores
com índices distintos dentro de uma lista curta por faixa de bits
liberados. Guardar o par de menor perda por faixa, excluindo o receptor.
Somar as duas economias e comparar a perda dos doadores ao ganho do
receptor. O formato versão 4, o decoder e os candidatos AMBTC permanecem
compatíveis. O custo é a soma dos três modos absolutos, cabeçalho
incluído no orçamento global e padding ao final. É uma mudança média.
Limitar, por exemplo, a quatro doadores por faixa em um piloto, com
oráculo independente para medir os casos perdidos pelo corte. O tempo
vai depender do tamanho dessa lista, portanto medir o maior tempo por
imagem antes de ampliar o limite de busca.

**Piloto.** Recuperar SSE 42 no contraexemplo e conferir a ordem invertida
na cascata. Testar depois `4.1.02.pgm`, `7.1.04.pgm`, `ruler.512.pgm`
e `5.2.10.pgm`, que oferecem pouca folga ou já responderam à troca dupla.
Usar o resultado atual como incumbente. Se uma ordem nova gastar folga
que teria gerado um ganho melhor por outro caminho, manter a seleção atual
e registrar o caso. Comparar SSE e bytes reais antes de rodar as 39.

## 2. Melhorar o corte ou o mapa com o mesmo custo

**Limitação.** `mapa_completo_por_media` e `mapa_reduzido_do_bloco`
partem da média. No 8×8 com dois tons, outros cortes podem reduzir SSE
pelo mesmo número de bits. A geração atual fornece só uma opção de
cada tipo à seleção.

**Implementação e custo.** Em `volante_analisar_macrobloco`, experimentar
um histograma de 256 intensidades para escolher o corte de menor erro no
mapa completo, reaproveitando a ideia de corte AMBTC 4×4. Para o mapa
interpolado, testar poucos limiares fixos derivados da média e comparar
o SSE após a interpolação inteira. Conservar a mesma regra de
reconstrução e os modos de 91 e 43 bits, com cabeçalho e padding já
definidos. Codec e decoder mantêm a versão 4. É uma mudança pequena a
média, com custo extra na geração dos candidatos, especialmente no
mapa interpolado. Fixar a quantidade de tentativas antes de medir.

**Piloto.** Conferir blocos uniformes, bordas nítidas, assimetrias de
tonalidade e ruído. Medir `5.1.10.pgm` (23,376 dB no lote), `4.2.03.pgm`
(24,676 dB), `5.1.13.pgm` (folga grande) e `ruler.512.pgm` (folga baixa).
Recontar o SSE do candidato e do PGM final. A distribuição de promoções
pode mudar mesmo quando o SSE local cai. Reter a versão anterior como
comparador de imagem e contar as regressões antes de alterar a
elegibilidade, preservando a lição de DIV-002 da Marcela.

## 3. Representação intermediária de 59 ou 60 bits

**Limitação.** Um mapa interpolado de 43 bits pode perder detalhes em
bordas finas. O mapa completo custa 91 bits, e o detalhado AMBTC usa
65 a 125 bits. Falta um custo intermediário com resolução mais alta
em um eixo.

**Implementação e custo.** Testar um mapa 8×4 de 32 bits, expandido
apenas em um eixo, com os dois tons de estilo AMBTC. O protótipo
custaria 11 bits de prefixo e submodo, 16 de tons e 32 de mapa
(**59 bits**). Uma opção 4×8 com orientação gravada custaria **60 bits**.
Cada arquivo ainda paga cabeçalho de 16/24 bits e padding. O submodo
de escape 3 é recusado pelo leitor atual. Usá-lo exige uma versão nova
e alteração em `formato_volante.c` e no decoder, com leitura explícita
da versão 4 preservada. Também exige ampliar a geração e a lista de
modos da seleção. É a proposta de maior custo de implementação.
Medir o tempo adicional de reconstrução de candidatos e leitura no
decoder, incluindo caso de maxval explícito.

**Piloto.** Simular a reconstrução em memória antes de mexer no formato,
usando barras horizontais/verticais, diagonais, um tabuleiro e
quadrantes com tons diferentes. Encontrar blocos para os quais a opção
de 59/60 bits fica na fronteira de custo versus SSE. Testar as amostras
de `ruler.512.pgm`, `house.pgm` e `5.1.13.pgm`. Bordas orientadas podem
se beneficiar. Textura isotrópica e blocos uniformes podem continuar
melhores com as opções existentes. Só implementar o submodo se a
simulação com orçamento comum indicar ganho realizável. Depois conferir
vetores de bits exatos e truncamento antes do lote de 39.

## Critério de decisão

Começar pela otimização de corte com formato existente e pelo teste
local de dois doadores. Em todas as etapas, usar as mesmas entradas e
manifesto, decoder real, bytes físicos, SSE pixel a pixel, PSNR por
imagem, média aritmética e tempo máximo. Manter a referência combinada
e medir cada ideia isoladamente. Um conjunto candidato a 32 dB precisa
demonstrar a média no lote completo, com 39/39 arquivos elegíveis e
medição separada no computador do laboratório.
