# VOLANTE após a auditoria da V6

A investigação usa o worktree durável `sensor-data-volante-revisao`,
na branch `experimento/volante-pos-auditoria`, criada de
`95ceb89c2d4eec90ec51e954997045f9d6c5f7a6`. Esse histórico inclui
a V5 `ce5ec0c` e toda a V6, com os relatórios e painéis da
[rodada anterior](../volante40/README.md). Ele está no mesmo
repositório Git da equipe. O worktree antigo em `/tmp` pode
desaparecer sem perder os commits. A base do checkout `trabalho-final`
era `ce5ec0c`, com `src/formato_interno.h` não rastreado.
A `main` era `212a19b`. Essas árvores e o arquivo local foram
preservados.

## Enunciado, proveniência e reprodução

O PDF original `trabalho_final.pdf` não foi localizado nos arquivos
locais, anexos acessíveis, histórico Git ou na busca no Google Drive.
O PDF `roteiro_trabalho_final.pdf` é o roteiro da equipe. Usei
o [registro local do enunciado](../../docs/desafio.md) e a descrição
fornecida no pedido. Esse registro associa o AMBTC básico à §2.1,
as métricas e o pico 255 à §2.2, o resultado e as categorias às
§§3.1–3.3, o decoder independente e o limite por imagem à §3.4.
Essas referências de seção vêm do registro local. A implementação
preserva o AMBTC básico no módulo, com testes da Figura 3, e mantém
o AMBTC 4×4 com corte A2 como opção do VOLANTE. Os executáveis usam
a biblioteca padrão C.

As 39 imagens vieram de `212a19b4fa5217257eb840e091f89f88024caf40`,
em uma extração isolada que corresponde aos 39 nomes e SHA-256
do [manifesto histórico](entradas.sha256). O script verificou
os originais antes e depois das rodadas. Na reprodução, o encoder
de cada referência produziu arquivos reais e o decoder reproduziu
o raster. Os 39 bitstreams e 39 reconstruções da V6 reproduziram
os 78 hashes publicados. O mesmo ocorreu com a V5. Os SSEs
recalculados no Python e as métricas produzidas pelo avaliador C
conferiram em todos os arquivos. Os resultados brutos das duas
referências estão em [comparacao.csv](comparacao.csv).

## Auditoria Agy e correções isoladas

Foram localizados o lote V5, os testes em
`scratch/auditoria_misto` e o lote V6 em
`scratch/auditoria_v6` do Agy. O relatório de execução V6
registra 702 de 702 comparações, 78 de 78 hashes e 39 de 39
linhas do avaliador consistentes com a rodada anterior. Os testes
de biblioteca do Agy também reproduziram DIV-002 e aceitação
de argumentos inválidos em leitores. Compilei e executei o
`audit_v6_c_edge.c` original contra os objetos de `95ceb89`.
A [transcrição](agy-v6-origem.txt) é da execução local atual do
teste, sem modificar o original.

| Achado | Reprodução e ação |
|---|---|
| DIV-002 | Em V5 e V6, o gerador comum marcava mapas inválidos quando seu SSE excedia o detalhado, antes de conhecer os custos de cada formato. No [losango do Agy](teste_div002.c), o mapa tem SSE 1.568 contra 1.468 do detalhado. No V6 literal, em até 35 bits, a fronteira foi de SSE 477.456 antes para 1.568 depois. No V6 com os recursos ativos, o próprio teste do Agy confirmou custo de 37 bits para o mapa e SSE 321.552 para o melhor que restou. Agora V5/V6 recebem os candidatos válidos e podam só pela fronteira de custo e SSE. O experimento V4 histórico mantém sua política. |
| Validação de leitores | As funções públicas V5/V6 e as auxiliares de borda e resíduo aceitavam chamadas com `maxval` inválido ou passo pequeno. Validação entra antes da leitura e escrita. A leitura direta do payload também verifica o cabeçalho antes de alocar a imagem. O [teste de biblioteca](teste_argumentos.c) cobre argumentos e destino preservado. |
| Inicialização prévia | O mapa ternário podia acumular o valor trazido pelo chamador. Com o campo inicial 1, o teste produzia mapa 51.324.936, acima de (3^{16}-1), mesmo com SSE zero em parte da reconstrução. A criação inicializa os mapas. A fronteira também zera a quantidade e o ponteiro antes do primeiro uso, em vez de depender de `calloc`. [Teste dirigido](teste_estado.c). |
| Decodificação V4 acima de 1 bpp | O vetor do Agy de 4.002 bytes em 128×128 continua legível na sintaxe V4. É uma diferença de política do leitor legado. O encoder V4 aplica o limite da categoria. V5 e V6 aplicam o teto físico no encoder e no decoder. Os lotes não usaram nenhum arquivo V4 fora do teto. |
| Limites do resíduo | O decoder valida a largura dos campos, a magnitude e o comprimento, o coeficiente final não nulo e o tamanho físico. A acumulação inversa usa 64 bits e o pixel é limitado a `maxval`. Os novos vetores cobrem a base AMBTC, passos novos, máscara de presença e EOF. |

A correção de robustez de leitores e mapas é `b64d927`.
DIV-002 é `a29953d` e os leitores auxiliares e a fronteira
foram tratados em `72ec365`. A comparação das correções usou
`a29953d`, antes dos novos candidatos. Nas mesmas 37 finitas,
V5 passa de **34,123737 dB para 34,216462 dB** e a V6 de
**36,258681 dB para 36,313606 dB**. No conjunto de 39, a V5
corrigida tem 38 melhoras, um empate e nenhuma piora contra a
V5 original. A V6 corrigida tem 37 melhoras, dois empates
e nenhuma piora contra a V6 original. O tamanho total em bytes
é igual dentro de cada par. São ganhos da correção, antes
das hipóteses de pesquisa.

No `diamond128`, o mesmo bloco do Agy é repetido em toda a imagem.
O V6 completo foi de **17,815048 para 35,556924 dB** com a
correção. O tamanho físico foi de 2.048 para 2.041 bytes.
Esse caso dirigido mostra a consequência do filtro. Não é uma
previsão do ganho nas imagens oficiais. [CSV do losango](diamond128.csv).

## Modos e limites

A V6 já permite reconstruir um bloco com a média mais os coeficientes
do resíduo cosseno 8×8. A base, o passo da quantização, os
coeficientes em zigue-zague e o custo real de sinalização entram
no cálculo. No novo candidato A, o resíduo vem da diferença
entre o original e o mapa interpolado AMBTC de dois tons, em
vez da diferença para um único tom. A bitstream paga pelos tons
e pelo mapa. Q ocupa dois índices antes livres do passo. C
sinaliza por bloco se o comprimento e os grupos de presença
substituem a sintaxe original. D busca também amplitudes que
diminuem o custo dos símbolos, sem introduzir campo extra.
As [hipóteses](hipoteses.md) foram registradas antes dos respectivos
testes.

Para D, por passo de quantização, o erro quadrático no
coeficiente somado ao custo ponderado do símbolo gera alternativas.
Em cada classe de comprimento basta considerar a magnitude mais
perto do original. A reconstrução inteira continua sendo refeita
com arredondamento e saturação para medir SSE em pixels. O
[oráculo escalar](teste_taxa_residuo.c) comparou o objetivo com
enumeração de amplitudes em 11.720 instâncias, cada uma nos dois
sinais. Essa prova é da geração escalar. Ela não prova que o
bloco reconstruído seja ótimo.

O VOLANTE seleciona candidatos por λ e preenche a folga por ganho
marginal. O PASSARINHO está na V4 opcional, não no seletor V5/V6.
O limite dual é calculado com custos inteiros e o teto depois de
reservar cabeçalho e âncoras. Em cada λ, equivale à soma dos
mínimos por bloco menos o custo do orçamento naquele λ. Por isso
é válido para qualquer escolha dentro da fronteira **gerada**.
Antes da correção, ele cobria somente os candidatos que
sobreviveram à remoção prematura. Depois, ainda depende das
famílias avaliadas, dos passos, das truncagens, dos mapas gerados
e do teto por candidato. Novos candidatos ou outra codificação
podem mudar o limite.

## Pesquisa técnica

- [Fränti e Nevalainen, Block Truncation Coding with Entropy Coding](https://cs.uef.fi/sipu/pub/BTC-Entropy.pdf#page=1)
  estudam a economia sem perdas sobre tons e mapa de BTC.
  O artigo informa 1,53 bpp e MSE de 16,51 para Lena. Nosso
  agrupamento de significância é mais simples e foi medido
  separadamente, sob o teto de 1 bpp.
- [ITU-T T.81, anexos A e F](https://www.w3.org/Graphics/JPEG/itu-t81.pdf)
  descreve a organização de coeficientes quantizados e a codificação
  de sequências de coeficientes nulos. A V6 usa gramática própria,
  parâmetros pagos no arquivo e comparação pelo VOLANTE.
- [Yang et al., Adaptive Block Truncation Coding with Edge Quantization](https://www.mdpi.com/2076-3417/10/20/7340)
  estudam adaptar a representação a bordas e usar diferença de tons.
  O trabalho ajuda a explicar por que testar uma base de dois tons
  mais resíduo. As condições de imagem e taxa não são as nossas.

## Reprodução

A partir do worktree durável:

```bash
set -e
t=$(mktemp -d)
for pasta in v5 v6 corrigido ajuste dados; do mkdir "$t/$pasta"; done
git archive ce5ec0c | tar -x -C "$t/v5"
git archive 95ceb89 | tar -x -C "$t/v6"
git archive a29953d | tar -x -C "$t/corrigido"
git archive d757a3a | tar -x -C "$t/ajuste"
git archive 212a19b dados/oficiais | tar -x -C "$t/dados"
flags='-Wall -Wextra -Werror -pedantic -O2 -std=c11'
for pasta in v5 v6 corrigido ajuste; do
  make -C "$t/$pasta" -j4 all check CFLAGS="$flags"
done
(cd "$t/ajuste" && python3 tests/test_predicao.py -v && python3 tests/test_misto.py -v)
dados="$t/dados/dados/oficiais"
python3 experimentos/volante40/rodar.py "$t/v5" "$t/v5" "$t/v6" "$dados" "$t/base" \
  --variantes misto v6_31
python3 experimentos/volante40/rodar.py "$t/v5" "$t/v5" "$t/corrigido" "$dados" "$t/correcao" \
  --variantes misto misto_corrigido v6_corrigido
python3 experimentos/volante40/rodar.py "$t/v5" "$t/v5" "$t/ajuste" "$dados" "$t/novas" \
  --variantes misto v6_corrigido v6_63 v6_95 v6_159 v6_255 v6_31a v6_95a v6_223a
python3 experimentos/volante_pos_auditoria/consolidar.py "$t/consolidado" "$t/base" "$t/correcao" "$t/novas"
```

O sufixo `a` ativa `--residuo-ajustado`. Em todas as medições
principais usei GCC 13.3 e `-O2` com os avisos acima, Linux
x86_64 e Intel Core i5-1035G1. O relógio local foi
`time.perf_counter()` e o pico de RSS veio de `/usr/bin/time`.
As rodadas principais podem ter sofrido concorrência de outras
execuções. O relatório guarda os tempos por imagem, sem extrapolar
o limite para a máquina do laboratório.

Para reproduzir o diagnóstico visual com o novo lote consolidado,
use Pillow 10.2 ou posterior e a fonte DejaVu Sans:

```bash
python3 experimentos/volante40/diagnostico.py "$dados" "$t/base" "$t/novas" v6_95a   "$t/diagnostico" --referencia v6_31 --painel "$t/insumos-paineis"
```

## Testes e preservação

- Build com `-Werror` e `make -j4 all check`, **53.310 verificações C**
  sem falhas. Suítes `test_predicao.py` (7) e `test_misto.py` (5)
  passaram em cópia isolada. Os 4 testes C da auditoria local
  cobrem argumentos, estado, DIV-002 e enumeração escalar de D.
- As oito suítes C e as duas suítes Python também passaram
  com `-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie`
  e avisos estritos. Os vetores de argumentos e estado também
  passaram nesse build. A previsão de SSE, o replay de pixels
  e o tamanho físico foram checados para todos os 429 arquivos.
- A nova variante foi repetida nas **39 imagens**. Os **78
  hashes** dos bitstreams e das reconstruções coincidiram.
  O pico de tempo local foi **5,974 s** em `5.3.01.pgm`
  na [repetição](repeticao.csv). Na comparação inicial foi
  **6,195 s**, com pico de 22.816 KiB (aprox. 22,3 MiB).
  Nenhuma dessas medidas substitui a execução no laboratório.
- A pasta irmã `sensor-data-volante-resultados-pos-auditoria`
  preserva os 117 arquivos comprimidos e os 117 PGMs
  reconstruídos das três configurações principais. Os 234
  SHA-256 foram verificados no destino. Ela não contém os
  PGMs originais. Os relatórios, manifestos e comandos estão
  nos commits do worktree. Em caso de perda da cópia dos
  binários, os arquivos podem ser regenerados e conferidos
  com `sha256sum -c artefatos.sha256`.

## Para revisão

O Agy deve receber o diff desde `95ceb89`, a matriz de resultados e
o script de reprodução. Conferir o losango em V5 e V6, as guardas dos
leitores, a contabilidade das flags, os valores 12 e 24 do passo,
a regra escalar de D, o SSE dos mapas/resíduos e o limite do seletor.
A equipe deve confirmar com Daniel como registrar o PSNR infinito
na planilha e quais representações auxiliares a interpretação
da atividade aceita. O tempo de 60 s precisa ser medido no laboratório.
As ideias de AMBTC, VOLANTE e a evidência da auditoria pertencem
às respectivas frentes da equipe. Nesta rodada, a Codex reproduziu
as medições, adaptou os testes do Agy, implementou as correções e
as hipóteses e documentou a comparação.
