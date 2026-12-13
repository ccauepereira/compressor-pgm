# Correções do VOLANTE e do PASSARINHO

## Procedência

O checkout **trabalho-final** começou limpo em `93aca172a47ced592020b99c1b0ad642232077f0`,
dois commits à frente da referência remota local. A medição usou fontes C de três commits:

- Referência `93aca17`, com PASSARINHO desligado.
- DIV-003 `f7951a1617b428bfce91be66372e932ab541163e`, com PASSARINHO desligado.
- Combinado `f7f66fa646d771d5eb572128c688fd6363b4e668`, com `--passarinho`.

Li o [resumo do desafio](../../docs/desafio.md), os guias da equipe, os
registros de [M01](../../docs/auditoria_v1_0.md), o [estudo da Marcela](../marcela_volante_b/RELATORIO_TECNICO.md)
e o [lote anterior](../passarinho/README.md). O PDF original do enunciado
não foi encontrado no checkout ou nos anexos locais desta rodada.

As propostas do Agy estavam nas cópias `/tmp/auditoria_passarinho/fix_fill/`
e `/tmp/auditoria_passarinho/passarinho_proposto/`. Comparei os fontes
dessas cópias e os casos da sua suíte com o checkout. Também reli as saídas
C preservadas em `bench_4v/` para confrontar o lote novo. Os diretórios de
auditoria e os relatórios anteriores ficaram preservados.

## O que mudou

- **DIV-003.** Em [volante.c](../../src/volante/volante.c),
  `volante_preencher_folga` usa custo absoluto e SSE do modo selecionado.
  O estágio antigo ordenava contra o modo de um tom e rejeitava opções
  com `novo_custo >= custo_atual`. Adaptei do patch do Agy a fila por
  ganho marginal, com uma proposta por bloco e desempates inteiros. Antes
  de montar a fila, `melhor_sem_gastar` aplica alternativas de SSE menor
  ou de mesmo SSE e menor custo. Na fila entram somente gastos positivos.
  Assim, a folga só diminui e um candidato fora do orçamento não volta a
  caber sem mudar o modo do próprio bloco. Ao aceitar uma promoção, só é
  preciso atualizar o bloco alterado. Se uma proposta ficar inviável, a
  melhor alternativa viável do mesmo bloco volta à fila. Em empate, vence
  maior ganho, menor custo adicional, menor índice e menor modo.
- **B1 e B2.** Em [passarinho.c](../../src/volante/passarinho.c),
  `aplicar_economias` usa a ideia de pré passagem do Agy antes de **cada**
  reconstrução da lista de doadores. Considera modos de custo estritamente
  menor e SSE igual ou menor. Prefere menor SSE, menor custo e, em empate,
  menor identificador do modo. A operação pode liberar bits para um receptor
  anterior na ordem raster. A contagem `economias` é parte de `trocas_simples`.
  Cada economia reduz o par (SSE, bits) em ordem lexicográfica. As demais
  trocas reduzem estritamente o SSE.
- **Integração.** O AMBTC e a elegibilidade das opções permanecem no
  encoder. A M01 e os ajustes locais anteriores foram preservados.
  A serialização ainda usa a versão binária 4. O orçamento soma o
  cabeçalho de 16/24 bits, os custos dos modos com sinalização e escape e,
  no arquivo final, o padding. O decoder existente lê as duas variantes.

## Verificações

- `make -j4 check`: 8 suítes passaram, com 53.310 verificações. A suíte
  da seleção lambda/preenchimento passou com 1.369 verificações e a do
  PASSARINHO com 50.749. O teste de prioridade inclui uma promoção que
  passa de 40/10 a 20/15 após mudar de modo. Uma proposta concorrente de
  30/15 então ganha a folga restante. Também há um teto um bit abaixo do
  necessário, uma alternativa menor que volta à fila e empate por índice.
- ASan e UBSan: `make -j4 check CFLAGS='-Wall -Wextra -Werror -pedantic -std=c11 -g -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie'`
  em cópia isolada, sem falhas.
- B1 reaproveita o caso do Agy com SSE inicial 110 e uma economia de
  10 bits sem alterar o erro. Isso torna viável a dupla que termina em SSE 70.
  B2 termina em SSE 65 já na primeira rodada e evita a dupla com perda que
  levava a SSE 95 na mesma rodada do algoritmo anterior. Os resultados finais
  dos casos B1/B2 são conferidos pelo oráculo exato. Ambos preservam o teto.
- As 512 instâncias do oráculo enumerativo usam o LCG32
  `1664525*x + 1013904223` (módulo 2³², semente `0x50534731`, 16 bits altos).
  A busca acerta o ótimo em 489 casos. O contraexemplo de dois doadores
  exige SSE 42 no ótimo, contra 45 da busca atual.
- Na cascata sintética do Agy, cabe uma única promoção entre 36 blocos.
  A ordem raster desloca a promoção em um bloco por rodada, parando na
  rodada 32 com SSE 35.670 e `convergiu=0`. Continuar a partir desse estado
  chega a 35.640 em mais três trocas e uma rodada de verificação. A CLI
  indica `limite_atingido=1` quando a busca é acionada e termina sem a
  rodada estável.
- Os testes anteriores de quadrantes AMBTC, escape, maxval explícito,
  padding e leitura do decoder passaram. O notebook segue como guia
  Markdown, com comandos e modos atualizados e figuras históricas mantidas.

## Reprodução

```bash
set -eu
rodada=$(mktemp -d)
mkdir -p "$rodada/ref" "$rodada/div" "$rodada/final" "$rodada/entradas"
git archive 93aca17 Makefile apps src include tests | tar -x -C "$rodada/ref"
git archive f7951a1 Makefile apps src include tests | tar -x -C "$rodada/div"
git archive f7f66fa Makefile apps src include tests | tar -x -C "$rodada/final"
git archive 212a19b dados/oficiais | tar -x -C "$rodada/entradas"
make -C "$rodada/ref" -j4 all
make -C "$rodada/div" -j4 all
make -C "$rodada/final" -j4 check
python3 -B scripts/avaliar_correcoes_volante.py "$rodada/ref" "$rodada/div" "$rodada/final" \
  "$rodada/entradas/dados/oficiais" "$rodada/lote"
```

Para comparar as saídas da auditoria local, acrescente
`--agy /tmp/auditoria_passarinho/bench_4v`. Essa opção recalcula os
quatro lotes da auditoria a partir dos arquivos físicos e dos PGMs
reconstruídos. Os executáveis da auditoria não são necessários.

Os 39 PGMs foram extraídos de `212a19b` em diretório temporário e verificados
por SHA-256 contra [o manifesto](../a0/entradas.sha256) antes e depois.
A referência reproduziu os 78 hashes do lote da entrega. O CSV grava o SSE
recalculado pixel a pixel e o SSE previsto para cada execução. O decoder
do commit base leu 117 arquivos, e o atual produziu os mesmos PGMs.
O avaliador C gerou as oito colunas oficiais, conferidas nas precisões
do CSV. Uma cópia instrumentada da referência contou as mudanças nos dois
laços legados e reproduziu os 39 bitstreams da referência, byte a byte.
Repeti o combinado sem a opção de estatísticas e obtive os mesmos 39
bitstreams do combinado instrumentado.

O lote executou uma vez cada variante por imagem para o tempo externo
(`time.perf_counter()`). A contagem da referência sai de uma execução
separada. A busca mede CPU com `clock()`. Máquina local Intel Core i5-1035G1
x86_64, Linux 7.0.0-44-generic, GCC 13.3.0,
`-Wall -Wextra -pedantic -std=c11` e `-lm` no avaliador.
A ordem das execuções e a carga da máquina podem afetar esses tempos.
O limite de 60 s precisa ser confirmado no laboratório.

## 39 imagens oficiais

[Comparação por imagem e por variante](comparacao.csv) ·
[CSV do combinado](resultados.csv) · [Resumo completo](resumo.json)

| Medida | Referência | DIV-003 | DIV-003 + PASSARINHO |
|---|---:|---:|---:|
| PSNR médio, dB | 31,896792 | 31,956364 | 31,956403 |
| SSE total | 608.176.079 | 595.537.060 | 595.536.318 |
| Bytes totais | 1.202.812 | 1.202.810 | 1.202.816 |
| Arquivos com ≤ 1 bpp | 39/39 | 39/39 | 39/39 |
| Melhoras / empates / pioras vs. referência | — | 10 / 29 / 0 | 12 / 27 / 0 |
| Mudanças no preenchimento | 42 | 1.756 | 1.756 |
| Trocas simples / duplas no PASSARINHO | — | — | 0 / 6 |
| Maior tempo de encoder, s | 0,701249 | 0,556479 | 0,558161 |

Os máximos de encoder ocorreram em `7.2.01.pgm`. O PASSARINHO levou até
0,005676 s de CPU em `5.3.01.pgm`. As 39 buscas combinadas observaram
uma rodada estável e usaram no máximo seis rodadas. A referência fez
1.714 mudanças no laço raster antigo, registradas à parte.

Versus referência, o maior ganho foi +2,319885 dB em `ruler.512.pgm`
(32.768 bytes antes e depois). A menor diferença foi zero. Sobre DIV-003,
o PASSARINHO melhorou `4.1.02.pgm` em +0,001536 dB (5 duplas, 8.188 →
8.192 bytes) e `7.1.04.pgm` em +0,000007 dB (1 dupla, 32.764 → 32.766
bytes), com 37 empates. B1/B2 não acionaram nesse lote após o preenchimento.
Seu efeito está demonstrado pelos casos sintéticos.

A auditoria recalculada registrou 31,896792, 31,956364, 31,956403 e
31,956403 dB para referência, DIV-003, PASSARINHO isolado e combinado.
Nos três cenários recompilados aqui, **117/117 bitstreams** coincidiram
com os correspondentes da auditoria. O PASSARINHO isolado é um resultado
histórico recalculado dos artefatos, em separado dos três builds atuais.

## Revisão humana e IA

O Agy identificou DIV-003, B1/B2 e a dependência da ordem raster,
com protótipos e casos dirigidos. O Codex adaptou a implementação,
a instrumentação e o roteiro de reprodução a partir do pedido de
corrigir ganho marginal e aceitar economias antes das trocas.
Para a revisão independente, conferir a invariância da fila quando
a folga cai, a prioridade depois de mudar um modo, os casos B1/B2,
a cascata e os hashes dos arquivos. Dedicar uma rodada à medição no
laboratório antes de atualizar a referência da entrega.

[Plano experimental até 32 dB](meta_32db.md)
