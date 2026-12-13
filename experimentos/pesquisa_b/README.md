# Pesquisa de taxa e erro no VOLANTE

O lote parte de `08602f2cdcc7bdc3c33e842d4783726160aa1781`, com M01,
preenchimento DIV-003 e PASSARINHO B1/B2. A chamada de referência é
`./encoder entrada.pgm saida.bin --passarinho --estatisticas`.
O codec experimental está em `0b885cfd0458fea4f621d4349f7bc58d5bac08a6`.
Os resultados de entrega anteriores ficam nos diretórios originais.

## Hipóteses e implementações

- **Mesmo custo e mesmo formato.** `--mapas` testa todo corte entre tons
  distintos para o mapa binário 8×8 completo. Para o mapa reduzido, tenta
  uma semente nos nós da interpolação e faz até duas passagens de inversões
  de um bit. Cada tentativa reajusta os tons e calcula o SSE do mapa
  efetivamente reconstruído. O mapa reduzido permanece uma busca local.
  O V4 já dedica grande parte do orçamento aos quadrantes detalhados.
  Os mapas 8×8 quase não alteraram a média e ficaram como experimento opcional.
- **Quadrantes de custos diferentes.** Na [bancada de mapa parcial](../b_mapa_parcial/README.md),
  o híbrido e a combinação com quatro tons foram promissores em memória
  contra o V0. O V5 desta rodada integra escrita e leitura reais. Preserva
  o corte AMBTC A2 de dois tons como candidato e permite que cada quadrante
  tenha sua própria representação. O híbrido guarda os oito bits pares do
  tabuleiro. Nas demais posições usa maioria dos vizinhos ortogonais e a
  média dos tons em empate. Os candidatos de três e quatro tons minimizam,
  por programação dinâmica, o SSE sobre partições contíguas dos valores
  ordenados. O encoder retém a melhor opção de mesmo custo e só elimina
  alternativas dominadas em custo e SSE, a partir da análise de Pareto
  [da Marcela](../marcela_volante_b/RELATORIO_TECNICO.md).
- **Planos e paletas.** Um plano aproximado em 4×4 ou 8×8 usa três bytes
  (centro e duas inclinações) para reduzir o custo de representar rampas.
  Exemplo à mão: centro 35, inclinação horizontal 136 e vertical 128
  representam a linha `28 30 32 34 36 38 40 42` em 8×8. Para
  bordas e texturas, a paleta de quatro tons em 8×8 compartilha os tons
  entre os pixels. A grade reduzida usa interpolação bilinear dos tons
  amostrados nos nós. A comparação mede uma variante sem planos e outra
  sem paletas. A versão sem planos também desativa as paletas, para
  medir o efeito dos planos sobre os mesmos candidatos de quadrante.
- **Seleção.** A busca de λ mantém a garantia de viabilidade da M01.
  Aplica o princípio de DIV-003 com uma fila de ganho por bit calculado a
  partir do candidato atual. Em ganho por bit igual, prefere o bloco mais
  cedo no raster. Dentro do mesmo bloco, conserva o primeiro custo
  visitado. V5 usa seu seletor de fronteiras. PASSARINHO continua disponível
  para V4. Duas ou mais trocas simultâneas, predição entre blocos e
  codificação de entropia ficaram como hipóteses. A folga do limite dual
  orienta a escolha entre melhorar o seletor e ampliar os candidatos.

## Formato V5 e orçamento

A versão usa os mesmos campos de cabeçalho do V4 (16 bits, ou 24 com
`maxval` explícito). A versão de três bits informa ao decoder qual
gramática usar. Em V5, cada macrobloco começa com:

| Prefixo | Representação 8×8 | Total em bits |
|---|---|---:|
| `00` | Corpo do V4 uniforme ou escape para mapa interpolado/completo | 10 / 12 / 44 / 92 |
| `010` | 4 tons, 16 índices de 2 bits e interpolação | 67 |
| `011` | 4 tons, 64 índices de 2 bits | 163 |
| `10` | Quatro quadrantes 4×4 independentes em raster | 2 + custos dos quadrantes |
| `11` | Plano de centro e duas inclinações | 26 |

| Prefixo no quadrante | Corpo | Total em bits |
|---|---|---:|
| `0` | Um tom | 9 |
| `10` | Dois tons e 16 bits de mapa AMBTC | 34 |
| `110` | Dois tons e 8 bits do mapa híbrido | 27 |
| `1110` | Quatro tons e 32 bits de índices | 68 |
| `11110` | Plano | 29 |
| `11111` | Três tons e 26 bits de base 3 | 55 |

Os tons ocupam 8 bits cada. Para o plano, com lado `L` e coordenadas
`x, y` de zero até `L−1`, o decoder calcula
`centro + ((2x+1−L)×(sx−128) + (2y+1−L)×(sy−128))/8`,
arredonda e limita o resultado a `0..maxval`. O encoder ajusta os
coeficientes por mínimos quadrados, quantiza e testa vizinhos de uma
unidade para reduzir o erro. A paleta reduzida mapeia os nós de
coordenadas `0, 7/3, 14/3, 7` nos dois eixos e interpola com pesos
inteiros cuja soma é 49. O mapa ternário converte os 16 índices, em
raster, em um inteiro menor que `3^16 = 43.046.721`. Um macrobloco com
três quadrantes uniformes e um ternário custa `2 + 3×9 + 55 = 84 bits`.
Os outros blocos continuam pagando seus prefixos. O escritor confere
`ceil(bits/8)` e o limite físico. O leitor do V5 valida campos, truncamento,
o teto e os 0 a 7 zeros de preenchimento. O decoder atual lê V4 e V5 com a
mesma CLI e aplica a gramática indicada no arquivo. O decoder anterior
lê V4, inclusive arquivos de `--mapas`. Para V5, use o decoder atual.

## O que foi demonstrado pelo oráculo

Para cada λ inteiro não negativo, calculamos exatamente o menor valor
por bloco de `4096 × SSE + λ × bits`. Se `P` é a soma desses mínimos,
para toda seleção que caiba no teto de payload `B` vale
`4096 × SSE ≥ P − λ × B`. O código arredonda esse limite para cima e
conserva o melhor limite das sondagens. Quando ele coincide com o SSE
medido, a solução é ótima para aquela lista gerada e aquele teto.
Convertê-lo em PSNR dá um limite superior no mesmo conjunto restrito.
A fronteira considera apenas os candidatos enumerados. Por exemplo, os
tons do híbrido vêm do AMBTC, as sementes de interpolação são limitadas,
o plano tem três parâmetros, e os modos são independentes entre blocos.

- Na [bancada C](oraculo.c), o orçamento de 40 bits dá SSE 288 com o
  seletor e 282 na enumeração, com limite dual 281. Ao passar para 41
  bits, o caso usa exatamente 41 e produz SSE 279.
- Em 30.000 instâncias de quatro blocos e quatro escolhas, o seletor
  atingiu o ótimo enumerado em **22.428** casos, certificou **4.081**
  pelo limite dual e teve lacuna máxima de **117** em SSE. LCG32 com
  multiplicador 1664525, incremento 1013904223, semente `0x4D495354`,
  usando os 16 bits superiores. Cada fronteira inicia em 10 bits e SSE
  400, com acréscimos de 1 a 16 bits, reduções de 1 a 95 no SSE e tetos
  de 40 a 140 bits por instância. O gerador usa restos inteiros.
- Em **1.084** recortes de três macroblocos reais de teste, o oráculo
  confirmou **1.015** ótimos, com lacuna máxima de **23.912** em SSE.
  Os seis padrões são constante, dois e três tons, linha fina, plano e
  textura. Os quatro recortes consecutivos usam tetos de 30 a 300 bits.
  Esses números descrevem os testes, em separado do lote oficial.

## Reprodução

Usa C11 sem dependências extras no codec. A bancada usa Python 3.
A geração dos painéis requer Pillow 10.2 ou posterior, sem participação no encoder ou
decoder. Comandos a partir da raiz do repositório após a instalação das
ferramentas:

```bash
set -e
tmp=$(mktemp -d)
mkdir "$tmp/ref" "$tmp/atual" "$tmp/dados"
git archive 08602f2 | tar -x -C "$tmp/ref"
git archive 0b885cf | tar -x -C "$tmp/atual"
git archive 212a19b dados/oficiais | tar -x -C "$tmp/dados"
make -C "$tmp/ref" -j4
make -C "$tmp/atual" -j4 all check
(cd "$tmp/atual" && python3 tests/test_misto.py -v)
gcc -std=c11 -Wall -Wextra -pedantic -Werror -Iinclude \
  experimentos/pesquisa_b/oraculo.c \
  "$tmp/atual"/build/{formato_volante,volante,passarinho,interpolacao_mapa,ambtc,pgm,bitstream}.o \
  -o "$tmp/oraculo"
"$tmp/oraculo"

dados="$tmp/dados/dados/oficiais"
(cd "$dados" && sha256sum -c "$tmp/ref/experimentos/a0/entradas.sha256")
python3 experimentos/pesquisa_b/rodar.py "$tmp/ref" "$tmp/atual" "$dados" "$tmp/lote"
python3 experimentos/pesquisa_b/paineis.py "$dados" "$tmp/lote" "$tmp/paineis" \
  ruler.512.pgm house.pgm 5.2.10.pgm 4.2.03.pgm gray21.512.pgm
(cd "$tmp/lote" && sha256sum -c "$OLDPWD/experimentos/pesquisa_b/artefatos.sha256")
```

O lote confere os 39 SHA-256 contra o manifesto A0 antes e depois da
execução. Os PGMs vêm do commit `212a19b4fa5217257eb840e091f89f88024caf40`
e correspondem aos nomes e hashes históricos. O ZIP original não estava
disponível para uma nova comparação. O avaliador C gera o CSV de oito
colunas. A rotina também calcula SSE, MSE, PSNR e bpp separadamente a
partir dos pixels, lê os prefixos de modo por uma segunda implementação
e cruza os bits úteis com os bytes em disco. Os binários medidos usam
GCC 13.3.0 em Linux x86_64, Intel i5-1035G1,
`-Wall -Wextra -pedantic -std=c11` e `-lm` no avaliador.
Os tempos de parede de cada encoder usam `time.perf_counter()`, uma
execução por configuração e imagem. A carga do computador pode alterar
esses tempos. A medição de 60 s precisa ser feita no laboratório.

## Resultado nas imagens oficiais

[Avaliação por imagem e configuração](comparacao.csv) · [CSV do avaliador para V5](resultados.csv) ·
[Resumo JSON](resumo.json) · [Manifesto dos originais](entradas.sha256) ·
[Hashes de bitstreams e reconstruções](artefatos.sha256) · [Build e hashes dos executáveis](build.txt)

O CSV comparativo foi arquivado com fim de linha LF. O CSV de oito
colunas está intacto. Todos os cenários usaram os mesmos 39 PGMs (9.830.400 pixels e 153.600
macroblocos). Todos os 195 arquivos cumpriram 1 bpp incluindo cabeçalho,
sinalização e padding. Todos os SSEs previstos coincidiram com o erro
dos PGMs decodificados. O cabeçalho, custos de cada modo e preenchimento
foram conferidos por uma segunda leitura. Os decoders novo e de
referência reconstruíram os mesmos pixels para os 78 arquivos V4.
Repetir cinco imagens V5 sem o argumento de estatísticas reproduziu
cada bitstream byte a byte.

| Configuração | PSNR médio nas 39 | Média nas mesmas 38, dB | SSE nas 39 | Bytes nas 39 | Melhor / igual / pior vs. ref. | Tempo máx. local |
|---|---:|---:|---:|---:|---:|---:|
| V4 + PASSARINHO | 31,956403 dB | 31,089094 | 595.536.318 | 1.202.816 | 0 / 39 / 0 | 0,727 s |
| V4 + PASSARINHO + mapas | 31,956414 dB | 31,089105 | 595.535.645 | 1.202.831 | 7 / 32 / 0 | 3,361 s |
| V5 misto sem planos e paletas | `inf` | 33,588055 | 444.004.494 | 1.204.752 | 39 / 0 / 0 | 6,848 s |
| V5 misto com planos e sem paletas | `inf` | 34,005472 | 409.667.434 | 1.204.752 | 39 / 0 / 0 | 7,479 s |
| V5 misto completo | `inf` | **34,243172** | **382.836.597** | 1.204.752 | **39 / 0 / 0** | 9,538 s |

`gray21.512.pgm` teve SSE zero com as três variantes V5. No V5 completo,
a reconstrução exata usou **8.720 bytes**. A média aritmética estendida
sobre as 39 é `inf`. A comparação finita usa as mesmas 38 imagens em
todas as linhas. Nessa métrica, o ganho foi **+3,154078 dB**, com
**2,243172 dB** acima da meta de 32 e **0,756828 dB** abaixo de 35.
A política do ranking para `inf` precisa ser confirmada com Daniel.

O maior ganho finito foi **+14,153326 dB** em `5.1.13.pgm`, de
27,804419 para 41,957745 dB. O menor foi **+0,747833 dB** em
`7.2.01.pgm`, que também teve o maior tempo de encoder no V5 completo.
Em `ruler.512.pgm`, o V5 passou de 29,793547 para 38,662265 dB com os
mesmos 32.768 bytes. Os novos modos reduziram o SSE global em cerca de
35,7%. As contagens no V5 completo incluem 50.343 macroblocos mistos,
23.824 planos 8×8 e 27.506 paletas 8×8. Entre os quadrantes usados,
40.435 são AMBTC, 31.446 híbridos, 20.896 planos, 13.711 de quatro tons,
10.251 de três tons e 84.633 uniformes.

Nos candidatos do V5 completo, o limite superior da média nas mesmas
38 é **34,243569 dB**, diferença de **0,000396 dB** para a seleção
executada. Quatro imagens atingiram o limite de SSE. A maior lacuna
absoluta de SSE foi **7.021** em `ruler.512.pgm`. Com os candidatos
fixos, trocar o seletor por um oráculo exato não pode fechar a distância
até 35 dB nessa métrica. O limite cobre somente a busca atual no
conjunto de representações geradas. Outros candidatos, contextos e
formas de sinalizar os blocos mudariam a fronteira.

### Painéis

Os painéis usam resolução nativa para o original, a reconstrução e o
erro absoluto. O SSE é somado em blocos 8×8. Os mapas de erro e de SSE
compartilham a escala indicada entre as duas versões de cada imagem.

- [Ruler, bordas finas e marcas](paineis/ruler.512.png)
- [House, planos suaves e contornos](paineis/house.png)
- [5.2.10, textura e detalhe](paineis/5.2.10.png)
- [4.2.03, textura com ganho menor](paineis/4.2.03.png)
- [Gray21, reconstrução exata no V5](paineis/gray21.512.png)

### Testes

- `make -j4 all check` em cópia isolada, 53.310 verificações C, zero falhas.
- `python3 tests/test_misto.py -v`, cinco testes e 12 casos sintéticos do
  encoder com `maxval` 100 e 255. Os vetores independentes incluem cabeçalho,
  escape de 255, orçamento de exatamente 16.384 bits e rejeição com
  16.385 bits, padding, truncamento, índices ternários inválidos,
  planos, paletas e preservação do destino em erro.
- As duas suítes também passaram sob GCC com `-Werror -g
  -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie`.
- `make validar-imagens` com as 39 entradas em cópia isolada, 148
  verificações PGM e 624 de maxval, todas sem falhas. A suíte Python
  histórica do lote passou 37 testes após ser copiada para `tests/` na
  cópia isolada, onde seu caminho relativo encontra `scripts/avaliar_lote.py`.
- A enumeração do oráculo, o lote e a verificação SHA-256 passaram.
  A árvore rastreada estava limpa antes da rodada. O arquivo local
  `src/formato_interno.h`, vazio e não rastreado, foi preservado.

## Literatura

| Fonte primária | Método e resultado publicado | Escopo |
|---|---|---|
| [Lema, dissertação de AMBTC, Purdue](https://docs.lib.purdue.edu/dissertations/AAI8500400/) | Quantização por momentos absolutos. O resumo relata casos de vídeo abaixo de 1 bpp e descreve quando a quantização coincide com o mínimo MSE. | O resumo disponível não fornece a tabela de PSNR ou os nomes do conjunto de vídeo. |
| [Somasundaram e Vimala, 2012, tabela I](https://arxiv.org/pdf/1204.1704) | Quatro níveis, remoção de posições do mapa e quantização dos tons. Em cinco imagens, 33,62 dB a 2 bpp no AMBTC de referência e 34,83 dB a 1,75 bpp com a variante final. | Cameraman, Bridge, Boats, Lena e Baboon, Matlab 7. Taxas acima de 1 bpp. |
| [Esquema híbrido por representação ternária, 2021, tabela 3](https://www.mdpi.com/2076-3417/11/2/619) | Classifica blocos de acordo com sua variação, aproxima mapas por agrupamento e ajusta tons. Para blocos 8×8 e 128 grupos, 31,86 dB e 1,28 bpp em média. | Oito imagens do artigo e outro orçamento. Representação ternária nele classifica blocos. No V5 deste projeto são três índices por pixel. |

As taxas e PSNR dos artigos descrevem seus próprios conjuntos e condições.

## Revisão e IA

Não foi possível reler o PDF oficial nesta rodada. O
[resumo local do enunciado](../../docs/desafio.md) foi usado junto aos
requisitos do pedido. O PDF `roteiro_trabalho_final.pdf` é um guia de
estudo da equipe. Confirmar com Daniel o uso das representações
intermediárias, o tratamento de `inf` no ranking, as regras de apresentação
e o tempo na máquina do laboratório.

A Codex pesquisou as fontes, implementou os candidatos e o formato,
preparou a auditoria e mediu as saídas. Aproveitou do trabalho da Marcela
a seleção viável M01 e a análise de Pareto e da bancada do mapa parcial
as âncoras híbridas e a quantização de quatro níveis. Cabe ao Agy revisar
independentemente prefixos V5, custo de cada campo, cobertura do
`maxval`, a prova do limite dual, as lacunas de seleção, os hashes e a
política de PSNR. A equipe deve validar o código para a apresentação.
