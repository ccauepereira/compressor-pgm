# Pesquisa de qualidade a 1 bpp

O trabalho parte de `ce5ec0c038eed9f1ded5371287e9a6ddf04fa543` em
`trabalho-final`, em um worktree separado na branch
`experimento/volante-40db`. O commit `08602f2` contém a referência
com M01, DIV-003 e PASSARINHO. O codec misto está em `0b885cf`,
com os testes e o lote arquivados nos commits seguintes. No V5 e no
V6, o PASSARINHO não é executado. Essas versões usam a fronteira
de candidatos do VOLANTE, λ e o preenchimento por ganho marginal.
O candidato AMBTC usa o corte ótimo A2 de 4×4 e convive com outros
modos. O AMBTC básico e a chamada padrão continuam disponíveis.

## Origem e diagnóstico

Os 39 arquivos PGM vieram de `212a19b4fa5217257eb840e091f89f88024caf40`
e correspondem, nome a nome e byte a byte, ao manifesto A0. As entradas
foram extraídas em pasta temporária e tiveram SHA-256 conferido antes
e depois dos lotes. Os exemplos com ruído existentes no checkout
servem a testes adicionais e ficaram fora da comparação oficial.
O PDF oficial e uma auditoria posterior do Agy sobre o V5 não estavam
disponíveis no checkout, em Downloads ou entre os documentos locais
identificados. O PDF de roteiro é um material de estudo da equipe.
O [resumo do enunciado](../../docs/desafio.md) identifica as regras
usadas, inclusive o pico 255, o teto físico individual e a máquina
do laboratório para o tempo. A regra sobre a participação obrigatória
do AMBTC em candidatos auxiliares e a classificação com infinito
precisam de resposta do professor.

A reprodução V4 com `--passarinho` e V5 com `--misto` usou os
encoders das referências e o decoder atualizado. Os 78 SHA-256 de
bitstreams e os 78 de reconstruções conferiram com o lote arquivado.
Recompilar o V5 no codec experimental e codificar as 39 também
produziu os mesmos bits. Repetiram-se **31,956403 dB nas 39 para V4**,
**31,089094 dB nas 38 finitas do V5 para V4** e **34,243172 dB
nas mesmas 38 para V5**.

O V5 soma 382.836.597 de SSE, distribuídos desigualmente. As texturas
de `4.2.03.pgm`, `5.1.10.pgm` e `5.2.10.pgm` ficaram na parte
baixa da distribuição. Os painéis e a tabela de regiões localizam
os macroblocos com maior contribuição de erro, seus modos e os bits
de cada bloco. Tons, mapas e prefixos foram contados por uma segunda
leitura do arquivo. O V5 estava a apenas **0,000396 dB** de seu
limite superior nessas 38 imagens. Essa é uma razão quantitativa
para dedicar trabalho a novos candidatos, em vez de concentrar
a rodada em mais trocas do PASSARINHO.

## Implementação e regras de formato

O V6 usa o mesmo cabeçalho geral do VOLANTE e acrescenta um byte de
recursos. Os bits 0 a 4 habilitam tons preditivos (T), borda (B),
mapas compactos (M), resíduo cosseno (R) e candidatos esparsos (E).
A combinação é o número passado em `--preditivo=N`.
O bit de E exige R. Os flags antigos até 7 preservam a gramática da
primeira rodada V6. A opção `--misto` continua gerando V5.
O mesmo decoder lê V4, V5 e V6 com a mesma CLI.

- **Tons**. As âncoras são as médias inteiras de regiões 32×32.
  Custam 8 bits cada antes do payload. Para o primeiro tom, o
  residual próximo custa 4 ou 7 bits e um literal custa 10.
  Em uma paleta ordenada, os demais podem usar deltas de 5 bits
  ou valores absolutos de 9 bits. Nas inclinações e no segundo
  tom de uma faixa, o preditor sem ordenação é 128. Nenhum
  valor é quantizado por essa etapa.
- **Bordas**. O modo binário calcula dois tons pela média dos pixels
  dentro e fora de uma faixa. O encoder testa oito direções por
  projeções inteiras e usa somas prefixadas para avaliar os
  intervalos. O decoder recebe 3 bits de direção, 5 para cada
  extremo e os dois tons. Uma faixa de um pixel em x=2 em
  direção horizontal pode codificar uma linha vertical sem
  transmitir 64 rótulos.
- **Mapas**. O bit de escolha indica mapa literal ou compacto.
  Mapas binários compactos codificam cada grupo de quatro bits
  com 2 bits se todos forem iguais ou 5 caso contrário.
  Nas paletas a previsão é o índice imediatamente à esquerda
  (zero no início da linha). Repetir custa 1 bit, mudar custa
  3. O mapa ternário mantém os 26 bits do V5.
- **Resíduo cosseno**. O centro é o tom único do VOLANTE. O encoder
  testa seis passos (`2^q`) e dez truncagens em ordem zigue-zague.
  O decoder usa uma tabela inteira 8×8 genérica, nenhum arquivo
  externo. O modo paga centro, 3 bits de passo, 6 de comprimento
  e um símbolo por coeficiente até o último. Zero custa 1 bit.
  Um não zero de magnitude (m) custa
  (3 + 2⌊log_2 m⌋) bits, incluindo o sinal. Quando B e R estão
  disponíveis, o modo 7 paga mais um bit para distingui-los.
- **Esparsidade**. A geração inclui as opções anteriores e procura
  duas alternativas que zeram magnitudes quantizadas ≤1 e ≤2 antes
  de calcular o erro. O arquivo carrega apenas os símbolos finais,
  da mesma forma que o resíduo anterior.

Os modos de macrobloco V6 têm 3 bits e os quadrantes preservam o
prefixo V5. Pelo tamanho físico do arquivo, o teto é a largura
ao quadrado dividida por 8. O cálculo inclui cabeçalho, âncoras,
sinalização, parâmetros, mapas e padding. O encoder confere os bits
serializados contra a previsão. O decoder valida os limites dos
campos, o padding, o orçamento e o fim de arquivo. Os testes de
orçamento incluem 16.384 bits exatos e a rejeição de 16.385.

A tabela cosseno tem escalas inteiras de 256 por eixo. O decoder
refaz a reconstrução a partir da soma inversa, arredondamento
e saturação em `maxval`. Os coeficientes do bitstream são limitados
e a acumulação interna usa 64 bits. A seleção trabalha com a
mesma reconstrução inteira para contabilizar o SSE por modo.

O limite dual é restrito aos candidatos realmente gerados, com
o teto de payload depois da reserva de cabeçalho e âncoras. A
demonstração está no [relatório do V5](../pesquisa_b/README.md#o-que-foi-demonstrado-pelo-oráculo).
Estão fora desse limite outras máscaras, outros preditores, maior
espaço de parâmetros, custos estimados por contexto e opções
residuais removidas acima do limite interno por candidato.

## Literatura

- [Fränti e Nevalainen, Block Truncation Coding with Entropy Coding](https://cs.uef.fi/sipu/pub/BTC-Entropy.pdf).
  Testam predição interbloco e intrabloco para os níveis, e codificação
  do mapa. Publicam para Lena 1,53 bpp e MSE 16,51 (aprox. 35,95 dB
  ao usar pico 255). Nossa âncora explícita mantém o custo de um
  candidato independente da escolha dos blocos vizinhos.
- [Yang et al., An Enhanced Adaptive Block Truncation Coding with Edge Quantization Scheme](https://www.mdpi.com/2076-3417/10/20/7340).
  Usam quantização de borda com três tons. A tabela 1 mostra em
  Lena 8×8 34,07 dB e razão de compressão 4,96 (aprox. 1,61 bpp
  contra uma entrada de 8 bits/pixel). Aqui a faixa é binária e seu
  custo é contado diretamente; são experimentos em dados diferentes.
- [ITU-T T.81, anexo A](https://www.w3.org/Graphics/JPEG/itu-t81.pdf#page=32).
  Referência para a ideia de quantizar coeficientes cosseno e ordenar
  em zigue-zague. O V6 usa uma representação própria de resíduo,
  com tabela inteira, seleção por macrobloco e decodificação C
  independente. T.81 é uma especificação e não fornece um resultado
  comparável direto neste conjunto.

## Resultados em arquivos reais

[CSV compatível com o avaliador](resultados.csv) · [Comparação por imagem e variante](comparacao.csv) ·
[Resumo JSON](resumo.json) · [Diagnóstico de pixels](diagnostico/auditoria_pixels.csv) ·
[Regiões de maior erro](diagnostico/regioes.csv) · [Histograma](diagnostico/histograma.png)

Todos os **702 arquivos** das 18 configurações, sem contar repetições
das referências, cumpriram 1 bpp. Cada linha do CSV comparativo
inclui SSE previsto e verificado por igualdade, MSE, PSNR, bytes,
modos, tempos, RSS máximo, limite inferior de SSE, bits por campo e
hashes. O valor `sse` é o medido nos pixels e foi igual ao previsto
em todos os casos. O avaliador C gerou as oito colunas do CSV de
entrega. A tabela usa a média dos PSNRs individuais nas **37 imagens
finitas em todas as configurações**.

| Configuração | Média comum (dB) | SSE nas 39 | Melhorou / empatou / piorou vs. V5 | Maior tempo (s) |
|---|---:|---:|---:|---:|
| V4 + PASSARINHO | 31,124109 | 595.536.318 | 0 / 0 / 39 | 0,173 |
| V5 misto | 34,123737 | 382.836.597 | 0 / 39 / 0 | 2,540 |
| 0 · só sintaxe V6 | 34,062458 | 386.125.812 | 2 / 1 / 36 | 2,866 |
| 1 · T | 34,076974 | 389.371.886 | 17 / 1 / 21 | 3,595 |
| 2 · B | 34,290766 | 364.560.246 | 36 / 1 / 2 | 4,987 |
| 3 · T+B | 34,282482 | 369.865.367 | 33 / 1 / 5 | 3,410 |
| 4 · M | 34,167328 | 380.205.078 | 19 / 1 / 19 | 3,056 |
| 5 · T+M | 34,204306 | 382.964.052 | 24 / 1 / 14 | 3,950 |
| 6 · B+M | 34,377417 | 359.652.549 | 37 / 1 / 1 | 3,974 |
| 7 · T+B+M | 34,385395 | 364.518.966 | 38 / 1 / 0 | 6,216 |
| 8 · R | 36,131447 | 263.394.736 | 38 / 1 / 0 | 4,957 |
| 10 · B+R | 36,148457 | 262.964.712 | 38 / 1 / 0 | 9,265 |
| 12 · M+R | 36,163359 | 262.817.619 | 38 / 1 / 0 | 4,345 |
| 14 · B+M+R | 36,172254 | 262.604.883 | 38 / 1 / 0 | 4,516 |
| 15 · T+B+M+R | 36,255536 | 259.741.944 | 38 / 1 / 0 | 4,306 |
| 24 · R+E | 36,135706 | 263.103.740 | 38 / 1 / 0 | 5,681 |
| 30 · B+M+R+E | 36,175515 | 262.412.663 | 38 / 1 / 0 | 5,549 |
| 31 · T+B+M+R+E | 36,258681 | 259.552.670 | 38 / 1 / 0 | 6,634 |

A nova sintaxe, sozinha, piorou 36 das 39 e perdeu 0,061279 dB
na média comum em relação ao V5. T isolado reduziu o custo de
tons de 4.753.960 para 4.464.396 bits ante o V6 literal e
pagou 76.800 bits em âncoras. Mesmo assim ficou abaixo do V5
nas 37 e piorou 21 imagens frente ao V5. B e M ajudam
isoladamente na média comum, e sua combinação é melhor. O salto
principal veio de R. A extensão E, com todos os outros recursos,
rendeu **+0,003145 dB** frente a 15, por ampliar as opções de
frequências sem exigir campo adicional por macrobloco. Esse ganho
é pequeno frente ao tempo extra de busca.

A configuração 31 produziu **1.189.293 bytes** no total, bpp
máximo **1,000000**, e ganhou **2,134943 dB** frente ao V5 na
interseção finita. Foram 38 melhoras, um empate e nenhuma piora.
Dos 153.600 macroblocos, **82.311** usam resíduo, **11.464** usam
quadrantes mistos e **9.646** usam bordas. Os mistos incluem
**12.876 quadrantes AMBTC 4×4**. Essa presença é uma contagem do
lote, sem garantia de que cada imagem use AMBTC.
A leitura de campos soma 1.741.269 bits de tons, 6.193.184 de
mapas e coeficientes, 635.946 de modos, 866.197 de geometria
e parâmetros espectrais, 76.800 de âncoras, 936 de cabeçalhos
e 12 de padding no lote. O RSS máximo medido do encoder foi
20.764 KiB (cerca de 20,3 MiB).

O menor PSNR nessa média é **26,704033 dB** em `4.2.03.pgm`,
seguido de 27,577067 em `5.1.10.pgm` e 28,882952 em `5.2.10.pgm`.
A maior melhora finita foi **+5,648165 dB** em `4.1.07.pgm`. A
menor foi **+0,741880 dB** em `7.2.01.pgm`. Mediana de
35,848338 dB, com 23 das 37 em pelo menos 35 dB e 7 em pelo
menos 40 dB. O PSNR calculado usando o **MSE agregado por pixels**
nas 39 é **33,914260 dB**. É uma métrica diferente da média
aritmética de PSNRs.

### Infinito e distância até 40 dB

A leitura independente com Pillow e o histograma de erros
confirmaram **zero pixels diferentes, SSE zero, MSE zero e erro
máximo zero** em `gray21.512.pgm` e `ruler.512.pgm` para a
configuração 31. Os arquivos físicos têm respectivamente
**5.820 e 20.209 bytes**. Em V5, `gray21.512.pgm` já era exata
com 8.720 bytes, e `ruler.512.pgm` tinha 38,662265 dB e
32.768 bytes. O relatório do V5 e os histogramas confirmam que
a reconstrução exata corresponde a pixels iguais, não a
um arredondamento de MSE. Com `strace`, a abertura de
arquivos de imagem pelo decoder em uma pasta isolada foi
somente para os dois bitstreams de entrada e a escrita dos
PGMs de saída. O teste não copiava os PGMs originais.

- Nas **39**, a média matemática estendida é `inf` para V5 e V6.
- Nas **38 do recorte do V5**, a média era 34,243172 dB. A
  mesma lista no V6 contém o infinito de `ruler.512.pgm`.
- Nas **37 comuns**, passa de **34,123737 para 36,258681**
  dB. Fica **1,258681 dB acima de 35** e **3,741319 dB
  abaixo de 40**. Com a mesma lista e pico, chegar a 40
  corresponderia a reduzir a média geométrica dos MSEs por
  um fator de aproximadamente **2,37**.

O limite dual sobre as 37 na configuração 31 é **36,258709 dB**.
A diferença de **0,000028 dB** não se aproxima da meta. Quinze
imagens alcançaram o limite de SSE e a maior folga certificada
foi de 28 em `5.2.09.pgm`. Isso só delimita a contribuição de
trocar o seletor com os mesmos candidatos e seus custos. Para
obter um salto, vale testar resíduo **após** AMBTC de dois tons
ou outro preditor local, transformadas em tamanho adaptativo
para texturas e codificação contextual de mapas e coeficientes.
Nenhuma dessas alternativas foi medida nesta rodada.

### Painéis espaciais

Cada painel usa escala compartilhada entre o V5 e a configuração
31 para erro absoluto por pixel e SSE de macrobloco.

- [4.2.03, alto erro em texturas](diagnostico/4.2.03.png)
- [5.1.10, erro distribuído no relevo](diagnostico/5.1.10.png)
- [5.2.10, detalhe difícil](diagnostico/5.2.10.png)
- [House, regiões graduais e contornos](diagnostico/house.png)
- [Ruler, reconstrução exata V6](diagnostico/ruler.512.png)
- [Gray21, reconstrução exata em ambos](diagnostico/gray21.512.png)

## Validação repetida

- O build padrão com avisos estritos e o build `-O2` compilaram o
  codec. `make check` passou 53.310 verificações C em cada build
  usado para testes. As suítes `test_predicao.py` e `test_misto.py`
  passaram cinco testes cada, incluindo vetores calculáveis à
  mão, execução determinística, flags inválidos, truncamento,
  `maxval` explícito, padding e teto físico.
- Também rodamos ambas as suítes e as oito suítes C sob
  `-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie`
  com `-Wall -Wextra -Werror -pedantic -std=c11`.
- O oráculo histórico do V5 foi recompilado com os objetos do codec
  atual. Reproduziu o contraexemplo SSE 288 vs. ótimo 282, 22.428
  ótimos de 30.000 instâncias abstratas e 1.015 de 1.084 recortes
  de pixels. O certificado por imagem para o V6 vem do limite dual,
  não de enumeração de todas as possibilidades em uma imagem.
- A repetição completa da variante 31 confirmou os 78 hashes.
  O tempo máximo nessa repetição foi **5,771 s**, em `5.3.02.pgm`.
  No lote comparativo, com outros lotes rodando em paralelo, o
  maior tempo para a melhor variante foi **6,634 s** em `7.2.01.pgm`.
  Ambos são resultados locais. Os tempos por imagem na repetição
  estão em [repeticao.csv](repeticao.csv). Recompilei o mesmo código
  sem `-O2` e conferi `7.2.01.pgm` (18,74 s) e `5.3.02.pgm`
  (18,82 s). Cada bitstream foi idêntico ao do build otimizado.

## Reprodução

A partir do worktree com o relatório. A bancada do lote usa Python 3 e GNU time. Pillow 10.2 ou posterior é usado apenas nos painéis e na leitura independente. Os painéis usam a fonte DejaVu Sans por padrão.

```bash
set -e
tmp=$(mktemp -d)
for arvore in v4 base atual dados; do mkdir "$tmp/$arvore"; done
git archive 08602f2 | tar -x -C "$tmp/v4"
git archive ce5ec0c | tar -x -C "$tmp/base"
git archive d3091fc | tar -x -C "$tmp/atual"
git archive 212a19b dados/oficiais | tar -x -C "$tmp/dados"
flags='-Wall -Wextra -Werror -pedantic -O2 -std=c11'
for arvore in v4 base atual; do
  make -C "$tmp/$arvore" -j4 all CFLAGS="$flags"
done
make -C "$tmp/atual" -j4 check CFLAGS="$flags"
(cd "$tmp/atual" && python3 tests/test_predicao.py -v && python3 tests/test_misto.py -v)
dados="$tmp/dados/dados/oficiais"
python3 experimentos/volante40/rodar.py "$tmp/base" "$tmp/v4" "$tmp/atual" "$dados" "$tmp/lote" \
  --variantes v4 misto v6_0 v6_1 v6_2 v6_3 v6_4 v6_5 v6_6 v6_7 v6_8 v6_10 v6_12 v6_14 v6_15 v6_24 v6_30 v6_31 \
  --verificar-base
python3 experimentos/volante40/consolidar.py "$tmp/consolidado" "$tmp/lote"
(cd "$tmp/lote" && sha256sum -c "$OLDPWD/experimentos/volante40/artefatos.sha256")
```

O medidor usa Python, `time.perf_counter()` e o GNU `/usr/bin/time`
para RSS máximo do encoder em KiB. O codec usa a biblioteca padrão C.
Os lotes foram executados em Linux x86_64 numa máquina Intel
i5-1035G1, GCC 13.3.0, com as flags acima e `-lm` no avaliador.
Os tempos são de parede, incluem abertura e encerramento do processo
e podem incluir concorrência entre lotes independentes. Para conferir
o critério de 60 s, executar no computador do laboratório.

Para recriar os painéis a partir do lote único acima:

```bash
python3 experimentos/volante40/diagnostico.py "$dados" "$tmp/lote" "$tmp/lote" v6_31   "$tmp/diagnostico" --painel "$tmp/insumos-paineis"
```

## Revisão e integração

O worktree está em `/tmp/volante40.qbk5cj/codigo`. A branch local
`experimento/volante-40db` mantém os commits mesmo se a cópia em
`/tmp` for removida. A equipe pode examinar
`git log --oneline ce5ec0c..experimento/volante-40db` e
`git diff --stat ce5ec0c..experimento/volante-40db`. Depois de
revisar e decidir pela integração, é possível criar uma branch de
avaliação a partir de `trabalho-final` e aplicar os commits da
pesquisa em ordem. A recomendação é usar a entrega que a equipe
já validou até confirmar com Daniel os modos, a média e o tempo.
Se aceitos, experimentar primeiro 15 para reduzir custo de execução
ou 31 para obter a melhor média medida. A vantagem de 31 sobre
15 foi de 0,003145 dB nas 37 comuns.

## Autoria e conformidade

A Codex fez a pesquisa, escreveu os novos candidatos e a serialização,
e verificou os arquivos. Foram reaproveitados o AMBTC A2 estudado pela
Marcela, M01 e a análise de Pareto, o VOLANTE e a lógica de taxa da
equipe, o módulo PGM de Bruno e a decodificação e avaliação da frente
de Fernandes/Ruan. A pesquisa não substitui a auditoria do Agy.
Revisar o código do resíduo, os limites dos inteiros, os prefixos e
custos físicos e os casos de PSNR infinito antes da integração.

Perguntas a Daniel:

1. Qual valor ou regra usar na média oficial se um ou mais PSNRs
   forem infinitos, mantendo o resultado individual exato?
2. É válido manter AMBTC na fronteira do VOLANTE e oferecer
   bordas, paletas e resíduo cosseno como outros modos? Há
   participação obrigatória do AMBTC na saída de cada imagem?
3. Quais flags e qual computador serão usados para medir 60 s?
