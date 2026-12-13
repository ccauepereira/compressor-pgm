# PASSARINHO | primeira comparação em arquivos reais

PASSARINHO é o apelido dado pela equipe à busca local por trocas aplicada às escolhas do VOLANTE.

## Referência e escopo

A medição de 13/12/2026 compara a branch **trabalho-final** a partir de
`9fc3d86137b45c0598c0746405657471a7f9f01e` com a implementação
`40b9b4c092678249a14b3f14463f39f8589d5b69`. O checkout inicial estava limpo.
Os guias da equipe, estudos da Marcela, experimentos passados e CSV oficial da
referência permanecem preservados. A cópia local do PDF oficial não foi encontrada
nesta sessão. As regras de orçamento e formato usadas aqui constam do
[resumo do enunciado](../../docs/desafio.md) e da
[auditoria da referência](../../docs/auditoria_v1_0.md).

O commit `3d69279` integrou a correção M01 de viabilidade da seleção lambda.
A [análise da Marcela](../marcela_volante_b/RELATORIO_TECNICO.md) separa DIV-001
(M01), DIV-002 (filtro de elegibilidade) e DIV-003 (preenchimento guloso). A condição
`novo_custo >= custo_atual` permanece na referência ativa e barra promoções
mais caras nesse estágio. Os ajustes posteriores já tentam melhorias individuais.
A seleção experimental S1 permanece em [s1/](../marcela_volante_b/s1/README.md).
O PASSARINHO recebe a seleção produzida por todo esse fluxo de referência.
O experimento não compara o PASSARINHO com S1 nem atribui a ele uma correção de DIV-003.

## Integração e orçamento

Em [volante.c](../../src/volante/volante.c), a chamada a `refinar_selecao`
ocorre depois da busca por lambda e dos dois ajustes atuais e antes da escrita
do cabeçalho. Ela reutiliza as quatro opções já analisadas pelo encoder,
com a elegibilidade original: um tom, mapa interpolado, mapa completo
e quatro quadrantes AMBTC 4×4. Para o modo detalhado, o encoder já computa
o SSE sobre a reconstrução dos quadrantes e soma um bit de sinalização
aos quatro custos de 16 ou 31 bits. O PASSARINHO recebe os custos absolutos
e inclui o escape de 11 bits para o tom 255. O módulo não reestima tons,
mapas ou SSE.

A seleção mede o cabeçalho de 16 ou 24 bits e a soma dos modos. O serializador
confronta bits previstos, bytes contabilizados pelo escritor e teto físico
da Categoria B. Como o teto é um número inteiro de bytes, a soma sem padding
pode ser comparada diretamente com oito vezes esse teto. O preenchimento com zeros
no último byte leva ao mesmo limite. O [formato](../../src/volante/formato_volante.c)
e o decoder são compartilhados.

O seletor experimental em [passarinho.c](../../src/volante/passarinho.c)
visita receptores em ordem de leitura. Tenta trocar um modo por outro de SSE
menor se houver folga. Se faltarem bits, procura um segundo bloco que possa
baratear sua opção. Aceita o par quando a perda de SSE no doador é menor que
o ganho no receptor. Entre propostas para um receptor, escolhe o maior ganho
líquido, depois o menor custo final, menos blocos alterados e o menor modo do
receptor. O doador é escolhido por faixa de bits liberados, perda de SSE,
índice e modo, em ordem definida no código.

Por exemplo, baratear um bloco de 43 para 11 bits pode aumentar seu SSE de
75 para 100. Melhorar outro de 11 para 43 bits pode baixar seu SSE de 100 para
40. Esses dois movimentos usam os mesmos 54 bits combinados e reduzem o SSE
total de 175 para 140. A troca deixa de caber se, com folga zero, a segunda
opção custar um bit a mais.

Cada rodada agrupa doadores por quantidade de bits liberados e ordena cada
faixa por perda. Para cada faixa basta consultar o melhor doador ainda
disponível e diferente do receptor. Cada bloco muda no máximo uma vez por
rodada. A ordenação e a busca por faixas evitam testar todos os pares de
blocos. A memória cresce linearmente com a quantidade de macroblocos.
Uma rodada sem mudanças encerra a busca. Se chegar ao limite de 32 rodadas
sem essa confirmação, o encoder mantém as melhorias feitas e reporta
`convergiu=0`. A busca considera um doador por receptor e não garante o
ótimo global.

## Verificações

- `make check-passarinho` e `make -j4 check` em cópia isolada. As oito suítes
  somaram 53.286 verificações sem falhas, das quais 50.735 na nova suíte.
- A mesma suíte passou com `-Werror -g -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie`
  além dos avisos e do padrão C11 usuais.
- Os testes dirigidos incluem folga, custo um bit acima do teto, empate de
  modo e de doador, limites de aritmética, AMBTC real de 125 bits com
  preenchimento para 16 bytes, escape de 255 e cabeçalho explícito de 180.
- O oráculo enumera as escolhas viáveis. Nas 512 instâncias de quatro blocos,
  PASSARINHO atingiu o ótimo em 489 casos. As 512 seleções finais passaram
  na enumeração independente das trocas de até dois blocos. A semente
  foi `0x50534731` e o gerador foi LCG32 `1664525*x + 1013904223`
  módulo `2^32`, usando os 16 bits altos para gerar opções e tetos.
  No contraexemplo dirigido, a busca para em SSE 45 e o oráculo encontra 42
  por uma troca que exige dois doadores.
- A campanha histórica informada pela equipe teve 50.000 instâncias
  abstratas, com 12 promoções por instância, 12.197 melhoras e 37.803
  empates sobre o guloso. As métricas abaixo provêm dos 39 PGMs e do codec real.

## Reprodução do lote

Use a raiz do repositório. O diretório de saída deve ser novo.

```bash
set -eu
rodada=$(mktemp -d)
mkdir -p "$rodada/base" "$rodada/novo" "$rodada/entradas"
git archive 9fc3d86 Makefile apps include src tests | tar -x -C "$rodada/base"
git archive 40b9b4c Makefile apps include src tests | tar -x -C "$rodada/novo"
git archive 212a19b dados/oficiais | tar -x -C "$rodada/entradas"
make -C "$rodada/base" -j4 check
make -C "$rodada/novo" -j4 check
python3 -B scripts/avaliar_passarinho.py "$rodada/base" "$rodada/novo" \
  "$rodada/entradas/dados/oficiais" "$rodada/lote"
```

Os PGMs vieram do commit local `212a19b4fa5217257eb840e091f89f88024caf40`.
O script conferiu o conjunto de nomes e os 39 SHA-256 contra
[entradas.sha256](../a0/entradas.sha256), antes e depois. Também conferiu os
78 SHA-256 dos bitstreams e reconstruções da referência, e que a CLI
instrumentada da versão nova gerava o mesmo bitstream da referência com a
busca desligada. Cada arquivo experimental foi lido pelo decoder do commit
base e pelo decoder novo. As reconstruções coincidiram byte a byte.

O script também comparou o SSE previsto pelo encoder com o SSE calculado
pixel a pixel e cruzou MSE, PSNR, bpp e bytes com o CSV do avaliador. O
avaliador imprime MSE com quatro casas, e bpp e PSNR com seis. A validação
usa essas precisões e o CSV comparativo guarda valores calculados a partir
do SSE inteiro e dos bytes físicos.

Compilação padrão com GCC 13.3.0 em Linux 7.0.0-44-generic x86_64, Intel
Core i5-1035G1. Flags `-Wall -Wextra -pedantic -std=c11`, e `-lm` para
o avaliador. Uma execução de cada encoder por imagem para o tempo externo
(`time.perf_counter()`), com uma execução extra da referência para
as estatísticas. O tempo de CPU da busca usa `clock()` do C. Essas
medições locais variam entre execuções e não substituem a medição no
computador do laboratório.

## Resultados

A [comparação por imagem](comparacao.csv) contém bytes, bpp, SSE, MSE, PSNR,
diferença de PSNR, tempos e trocas. O [CSV do avaliador](resultados.csv)
segue as oito colunas do enunciado. O [resumo em JSON](resumo.json)
inclui os extremos de tempo e de ganho.


| Métrica | Referência | PASSARINHO |
|---|---:|---:|
| PSNR médio das 39 imagens | 31.896791506 dB | 31.956403287 dB |
| SSE total | 608.176.079 | 595.536.318 |
| Bytes totais | 1.202.812 | 1.202.816 |
| Imagens com ≤ 1 bpp | 39/39 | 39/39 |
| bpp máximo | 1.000000 | 1.000000 |
| Maior tempo do encoder | 0.659420 s | 0.631713 s |

O PSNR médio aumentou **0.059611780 dB**. Foram 12 melhoras,
27 empates e 0 pioras por SSE. O maior ganho foi
**2.319885 dB** em **ruler.512.pgm**, com
32768 → 32768 bytes e SSE
30496792 → 17875806. A menor variação foi zero, nos
empates. O lote aceitou 0 trocas simples e
175 duplas, com 39 convergências de
vizinhança, no máximo 12 rodadas por imagem. O maior
tempo de CPU da busca foi **0.034189 s**
em **7.2.01.pgm**. Os máximos de encoder ocorreram
em **7.2.01.pgm** (referência) e
**7.2.01.pgm** (experimental).
A diferença entre os máximos de encoder deste lote não estabelece ganho de tempo.

## Auditoria pendente

A equipe deve revisar a regra de desempate, a condição de parada, a relação
entre custo calculado e gravado e os dados da comparação. Sugere-se que o Agy
reproduza o lote com os commits acima, confirme os 78 artefatos da referência
e tente casos em que a ordem dos receptores ou o teto de rodadas afete a saída.
A decisão de promover o modo experimental, revisar o preenchimento antigo
ou experimentar composição com S1 depende de revisão da equipe. A referência
continua como padrão da CLI.
