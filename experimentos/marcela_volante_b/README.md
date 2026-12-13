# VOLANTE na Categoria B — orçamento e função objetivo

Sessão 01 · Ana Marcela Lucena Pontes · `experimento/marcela-volante-b`

Código de referência `da4f81386f9fbdc92e41eb064ed14e94f7239f6a` (`origin/experimento/mapa-parcial`). O notebook foi consultado em `origin/trabalho-final` (`6c2976f1de9597294c47ce92d45234bc66d8cb71`). Esta sessão formaliza os contratos existentes e a medição das próximas rodadas.

## A. Função objetivo

Considere uma imagem de largura $W$ e altura $H$, dividida em $N=(W/8)(H/8)$ macroblocos de 8×8 para as dimensões suportadas. Para o macrobloco $i$, cada representação $j$ tem custo total $c_{ij}$ em bits e erro `eᵢⱼ = Σ_p (I_p − reconstruído_p)²`, somado sobre os pixels $p$ do macrobloco. Com $x_{ij}$ binário, cabeçalho de $h$ bits e teto de $T$ bits, o problema é

$$
\begin{aligned}
\min_x \quad & \mathrm{SSE}(x)=\sum_{i=1}^{N}\sum_j e_{ij} x_{ij}\\
\text{sujeito a}\quad & \sum_j x_{ij}=1 \quad \text{para cada }i,\\
&h+\sum_{i=1}^{N}\sum_j c_{ij}x_{ij}\le T,\\
&x_{ij}\in\{0,1\}.
\end{aligned}
$$

Os macroblocos cobrem conjuntos disjuntos de pixels, então seus erros somam diretamente. Para uma mesma imagem de `W × H` pixels, `MSE = SSE / (W × H)`. Com MSE positivo, o avaliador calcula `PSNR = 10 × log10(255² / MSE)` em dB, com pico fixo de 255 mesmo quando `maxval` é explícito. SSE zero produz PSNR infinito. Para a mesma imagem, minimizar SSE também minimiza MSE e maximiza PSNR. Uma média de PSNR sobre imagens é uma agregação distinta, pois depende das dimensões, do logaritmo e de eventuais valores infinitos. [Cálculo no avaliador](../../src/metricas.c)

### Seletores e oráculos

- **Guloso do V0, usado no encoder.** Reserve o modo seguro $j=0$ em todo macrobloco. A variável `zᵢ ∈ {0, 1}` decide se o macrobloco é promovido ao detalhado. A folga é `F = T − h − 9N`, cada item custa `dᵢ = cᵢ₁ − 9` e dá ganho `gᵢ = eᵢ₀ − eᵢ₁`. Minimizar `SSE_base − Σᵢ gᵢzᵢ` equivale a maximizar `Σᵢ gᵢzᵢ` com `Σᵢ dᵢzᵢ ≤ F`, uma mochila 0–1. O código ordena ganhos positivos por `gᵢ/dᵢ` com produtos cruzados em `uint64_t`. Empata por menor custo, menor índice raster e, para índices repetidos, posição original. Aceita o que cabe e continua depois de um item caro. [Seletor V0](../../src/volente_btv.c)
- **Multiopção da bancada.** Na mochila de múltipla escolha, cada macrobloco é um grupo e a escolha final é exatamente uma opção do grupo, incluindo o seguro. `montar_lista` conserva o menor SSE por custo e elimina as opções que não melhoram sobre uma mais barata. `selecionar` reserva as opções iniciais e usa uma fila de prioridade com a melhor promoção que cabe para cada macrobloco. A razão usa o ganho e o custo **marginais** em relação à opção corrente. Depois de uma promoção, recalcula as alternativas daquele macrobloco. Também recalcula uma entrada cuja promoção tenha deixado de caber. Ambos os seletores são heurísticas determinísticas. Uma razão local maior pode levar a um SSE final maior. [Modelo multiopção](../b_mapa_parcial/modelo.c)
- **Oráculos exatos dos testes.** `oraculo_exato` enumera subconjuntos de promoções por máscaras e maximiza ganho dentro da folga. `oraculo` enumera recursivamente uma opção de cada lista, inclui o cabeçalho na contagem, poda ao exceder o teto e retorna o menor SSE viável. O custo da enumeração cresce combinatoriamente. O ótimo vale para as opções e o orçamento da instância fornecida. O teste de integração Python também faz verificações independentes em casos dirigidos. [Oráculo 0–1](../../tests/test_volente_btv.c) · [Oráculo multiopção](../b_mapa_parcial/testes.c) · [Integração](../../tests/test_volente_integracao.py)

## B. Orçamento físico

O teto da Categoria B é `B_max = floor(W × H / 8)` bytes e `T = 8B_max` bits. Defina `R₀ = h + 9N` como a reserva inicial e `F = T − R₀` como a folga para promoções. Uma reserva acima do teto inviabiliza a instância. No V0, o cabeçalho real tem 8 bits de assinatura e 8 de controle. O controle inclui o bit que indica se há um terceiro byte para o `maxval`. `maxval=255` usa 16 bits e `maxval` explícito de 1 a 254 usa 24. `v0_calcular_orcamento` consulta `formato_bits_cabecalho` neste checkpoint, com um valor explícito válido como representante para medir os 24 bits. Em `origin/trabalho-final`, a rotina conta os bits gravando o cabeçalho em um fluxo temporário. O tamanho do cabeçalho coincide nas duas referências. [Envelope e serialização](../../src/formato_a1.c) · [Contrato V0](../../docs/arquitetura.md#37-formato-v0-e-base-b)

| Representação de 8×8 | V0 real e cenário A | Modelo B–F |
|---|---|---|
| Seguro | Flag `0` e tom de 8 bits. Total de 9 bits. | Prefixo `0` e tom de 8 bits. Total de 9 bits. |
| Detalhado | Flag `1` e quatro corpos A1 de quadrantes A2. Total de 65 a 125 bits. | Prefixo `10` e os mesmos corpos. Total previsto de 66 a 126 bits. |
| Misto | — | Prefixo `11`, quatro IDs de modo e quatro corpos. Custo total previsto de `2 + 4k + Σ_q c_q`. |

Um quadrante A2 custa 16 bits quando uniforme e 31 quando tem dois tons, pois apenas o segundo caso inclui 15 bits de mapa. Com $u$ quadrantes uniformes, o detalhado real custa `125 − 15u` bits, e promove por `116 − 15u` bits adicionais. No detalhado B–F, ambos os valores aumentam em 1 bit. No misto, $k$ é a largura do ID de quadrante. Vale 1 com uma família nova habilitada, 2 com duas ou três e 3 com quatro. Os corpos de mapa parcial binário, interpolado e híbrido custam 24 bits cada. O corpo de quatro níveis custa 64 bits. Por exemplo, quatro mapas parciais com uma família nova habilitada custam `2 + 4 + 4 × 24 = 102` bits, incluindo sinalização. O maior custo modelado é `2 + 4 × 3 + 4 × 64 = 270` bits. B–F reservam ainda 8 bits por imagem para sinalizar as famílias, além do envelope V0. [Custos e montagem das opções](../b_mapa_parcial/modelo.c) · [Cabeçalho da bancada](../b_mapa_parcial/bancada.c)

| Lado | Teto (bytes) | Teto (bits) | Macroblocos | Seguros (bits) | Formato ou modelo | `maxval` | Cabeçalho (bits) | Reserva (bits) | Folga (bits) |
|---:|---:|---:|---:|---:|---|---|---:|---:|---:|
| 128 | 2.048 | 16.384 | 256 | 2.304 | V0/A | implícito | 16 | 2.320 | 14.064 |
| 128 | 2.048 | 16.384 | 256 | 2.304 | V0/A | explícito | 24 | 2.328 | 14.056 |
| 128 | 2.048 | 16.384 | 256 | 2.304 | B–F | implícito | 24 | 2.328 | 14.056 |
| 128 | 2.048 | 16.384 | 256 | 2.304 | B–F | explícito | 32 | 2.336 | 14.048 |
| 256 | 8.192 | 65.536 | 1.024 | 9.216 | V0/A | implícito | 16 | 9.232 | 56.304 |
| 256 | 8.192 | 65.536 | 1.024 | 9.216 | V0/A | explícito | 24 | 9.240 | 56.296 |
| 256 | 8.192 | 65.536 | 1.024 | 9.216 | B–F | implícito | 24 | 9.240 | 56.296 |
| 256 | 8.192 | 65.536 | 1.024 | 9.216 | B–F | explícito | 32 | 9.248 | 56.288 |
| 512 | 32.768 | 262.144 | 4.096 | 36.864 | V0/A | implícito | 16 | 36.880 | 225.264 |
| 512 | 32.768 | 262.144 | 4.096 | 36.864 | V0/A | explícito | 24 | 36.888 | 225.256 |
| 512 | 32.768 | 262.144 | 4.096 | 36.864 | B–F | implícito | 24 | 36.888 | 225.256 |
| 512 | 32.768 | 262.144 | 4.096 | 36.864 | B–F | explícito | 32 | 36.896 | 225.248 |
| 1024 | 131.072 | 1.048.576 | 16.384 | 147.456 | V0/A | implícito | 16 | 147.472 | 901.104 |
| 1024 | 131.072 | 1.048.576 | 16.384 | 147.456 | V0/A | explícito | 24 | 147.480 | 901.096 |
| 1024 | 131.072 | 1.048.576 | 16.384 | 147.456 | B–F | implícito | 24 | 147.480 | 901.096 |
| 1024 | 131.072 | 1.048.576 | 16.384 | 147.456 | B–F | explícito | 32 | 147.488 | 901.088 |

O fluxo é contínuo. Dados `R = h + Σᵢ c(i, jᵢ)` bits antes do preenchimento, o escritor acrescenta `P = (8 − (R mod 8)) mod 8` zeros apenas ao último byte. O tamanho é `B = (R + P)/8 = ceil(R/8)`. As condições `R ≤ 8B_max` e `B ≤ B_max` são equivalentes porque o teto é um número inteiro de bytes. A taxa física é `8B / (W × H)`. O encoder V0 confere $R$ e $B$ com os contadores do escritor. O cenário A da bancada ainda gera um arquivo V0 temporário, compara seu tamanho com a estimativa e valida a reconstrução com o decoder. Em B–F, o modelo calcula $R$, $P$ e $B$ por simulação, com reconstrução em memória. [Escritor de bits](../../src/bitstream.c) · [Encoder V0](../../src/formato_v0.c) · [Bancada](../b_mapa_parcial/bancada.c)

## C. Contratos das estruturas

| Estrutura | Campos reais | Uso |
|---|---|---|
| `VolenteCandidato` | `size_t indice`, `int64_t ganho_sse`, `uint32_t bits_adicionais` | Índice raster usado no desempate, redução de SSE em relação ao seguro e custo **adicional**. O seletor rejeita ganho negativo ou acima de `UINT32_MAX`, bem como ganho positivo de custo zero. Ganho zero fica no seguro. A saída booleana se alinha à posição no vetor de entrada. |
| `Opcao` | `uint32_t sse`, `unsigned int bits`, `enum Modo8 modo`, `uint8_t quadrantes[4]` | Erro e custo **totais** de uma representação de 8×8. `modo` vale `SEGURO`, `DETALHADO` ou `MISTO`. Os quatro IDs identificam os modos em ordem superior esquerdo, superior direito, inferior esquerdo, inferior direito quando há quadrantes. O detalhado usa A2 em todos, cujo ID é zero. Os parâmetros para reconstruir estão em `Analise`. |
| `Lista` | `const Opcao *opcoes`, `size_t quantidade` | Vista das opções de um macrobloco, com o seguro primeiro, custos estritamente crescentes e SSE estritamente decrescente, conforme montagem da bancada. O chamador mantém o vetor válido durante a seleção. `escolhas[i]` é o índice local na lista $i$. |
| `V0Orcamento` | Todos `uint64_t`: `limite_bytes`, `limite_bits`, `bits_cabecalho`, `quantidade_macroblocos`, `bits_base`, `folga_bits` | Resumo por imagem do V0. Guarda `B_max`, $T$, $h$, $N$, `R₀` e $F$, nessa ordem. A bancada usa esses dados como ponto de partida e recalcula a reserva com seu cabeçalho e a opção inicial de cada lista. |

Duas opções totais (seguro e detalhado) podem formar um `VolenteCandidato` por subtração. No sentido inverso, o delta sozinho perde os valores absolutos, o modo e os dados de quadrantes. O `indice` do V0 identifica o macrobloco para desempate. Em `Lista`, a posição da lista identifica o macrobloco e a posição dentro dela identifica a opção. Somar `Opcao.bits` à reserva do seguro cobraria o seguro duas vezes. [API V0](../../include/formato_v0.h) · [API do guloso](../../include/volente_btv.h) · [API da bancada](../b_mapa_parcial/modelo.h)

## D. Casos dirigidos verificáveis

### Mochila 0–1 do V0

Instância abstrata de `testar_oraculos` com SSE inicial de **576.000**, cabeçalho de 16 bits, quatro seguros de 9 bits e folga de **204 bits**. Os valores abaixo são agregados ou deltas, como no teste.

| Macrobloco | Custo adicional (bits) | Ganho em SSE | Ganho por bit |
|---|---:|---:|---:|
| 0 | 116 | 230.400 | 1.986,21 |
| 1 | 101 | 172.800 | 1.710,89 |
| 2 | 101 | 172.800 | 1.710,89 |
| 3 | 56 | 0 | 0 |

| Seleção | Promoções | Bits adicionais | Folga restante (bits) | Ganho em SSE | SSE final | Bits antes do padding | Padding (bits) | Bytes pelo modelo |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| Guloso | 0 | 116 | 88 | 230.400 | 345.600 | 168 | 0 | 21 |
| Oráculo | 1 e 2 | 202 | 2 | 345.600 | 230.400 | 254 | 2 | 32 |

O teto didático é 256 bits, pois `16 + 4 × 9 + 204 = 256`. Após escolher 0, as duas promoções de 101 bits ficam de fora. Combinar 0 com 1 ou 2 custaria 217 bits adicionais. A dupla 1 e 2 cabe e tem ganho maior. O item 3 tem ganho zero e consumiria folga. A diferença de SSE é **115.200**. Os bytes da tabela vêm das contas da instância. [Vetor original](../../tests/test_volente_btv.c#L55)

### Mochila multiopção com 5 bytes

Em `testes_dirigidos`, o cabeçalho ocupa 14 bits, os dois seguros ocupam 18, e sobram **8 bits** dos 40. O SSE inicial é 40. Os 14 bits são um parâmetro do teste unitário.

Neste caso abstrato, **A₁** e **A₂** rotulam alternativas do macrobloco A, e **B₁** rotula uma alternativa do macrobloco B. Os índices numeram as alternativas dentro de cada macrobloco. No compressor, V0 e A1 identificam formatos, e A2 identifica uma estratégia de codificação.

| Macrobloco e opção | Bits totais | SSE | Bits a mais que o seguro | Ganho | Ganho por bit |
|---|---:|---:|---:|---:|---:|
| A seguro | 9 | 20 | 0 | 0 | — |
| A₁ | 13 | 12 | 4 | 8 | 2 |
| A₂ | 14 | 9 | 5 | 11 | 2,2 |
| B seguro | 9 | 20 | 0 | 0 | — |
| B₁ | 13 | 12 | 4 | 8 | 2 |

Com todas as opções, o guloso escolhe A₂ e mantém B seguro. Gasta 5 bits adicionais, sobra 3, e termina com **SSE 29**, 37 bits previstos e 3 bits de padding. O oráculo escolhe A₁ e B₁. Gasta os 8 bits de folga e termina com **SSE 24**, 40 bits previstos e padding zero. Ambos correspondem a 5 bytes previstos. Sem a opção A₂, a mesma heurística escolhe A₁ e B₁. Acrescentar uma opção pode piorar o resultado da heurística, enquanto o ótimo da mesma instância pode melhorar ou permanecer igual. [Caso dirigido](../b_mapa_parcial/testes.c#L47)

## E. Resultados de referência

No checkpoint `da4f813`, a Sessão 00 compilou `encoder`, `decoder`, `avaliador` e a bancada. `make check` passou em nove suítes C, com 52.896 verificações e 0 falhas. `make check-mapa-parcial` e a integração Python também passaram. A integração usou duas sintéticas de 128×128. O V0 com VOLANTE mediu 2.038 bytes e SSE 2.653.803 com `maxval=255`, e 2.039 bytes e SSE 2.222.336 com `maxval=180`. O teto era 2.048 bytes por imagem.

| Casos do oráculo multiopção | Ótimas | Subótimas | Maior gap absoluto de SSE |
|---|---:|---:|---:|
| 1.000 instâncias geradas por custos e SSE | 692 (69,2%) | 308 | 78 |
| 40 instâncias geradas a partir de pixels sintéticos | 35 (87,5%) | 5 | 17.270 |

Na Sessão 01, os alvos `check-v0` (51.118 verificações), `check-volente` (446), `bancada-mapa-parcial` e `check-mapa-parcial` passaram em build isolado com as flags C11 do Makefile. Foram reproduzidas as contagens e lacunas acima. A integração Python foi repetida e confirmou os mesmos tamanhos e SSE nas duas sintéticas.

As 39 imagens oficiais seguem indisponíveis neste ambiente. Os CSVs e medições de lotes da equipe são evidência histórica. O cenário A desse histórico mediu arquivos V0 reais. As taxas de B–F vieram do modelo da bancada. [Rodada histórica e CSVs](../b_mapa_parcial/README.md) · [Maratona V0](../b2_maratona/resumo.md)

## F. Métricas das próximas rodadas

| Métrica | Definição e registro |
|---|---|
| Percentual de soluções ótimas | `100 × n_ótimas / n_comparáveis`. Contar instâncias viáveis com oráculo exato concluído e SSE igual ao ótimo. Publicar numerador, denominador e contagem de casos fora desse denominador, por grupo de testes. |
| Gap absoluto de SSE | `Δ = SSE_heur − SSE_ótimo` para soluções viáveis com as mesmas opções, cabeçalho e teto. Reportar distribuição e máximo. Um valor negativo indica erro de medição, de modelo ou na referência. |
| Gap relativo | `100 × Δ / SSE_ótimo` quando o ótimo é positivo. Com ótimo zero, registrar 0% se a heurística também obtiver zero, e `+inf` se o erro da heurística for positivo. Informar a frequência dos ótimos zero e dos infinitos. Calcular resumos finitos com denominador explícito. |
| Bits ociosos e bytes não utilizados | Bits antes do padding disponíveis `T − R`. Bytes livres `B_max − ceil(R/8)`. Vale `T − R = 8 × bytes_livres + P`. Registrar $P$ à parte. |
| Tempo | Reportar fases e unidade. Medir análise de candidatos e seleção separadamente, e também tempo de parede do encoder de ponta a ponta quando houver serialização. Registrar mediana das repetições, dispersão, máquina e flags. `tempo_cpu_s` atual da bancada usa `clock()` e cobre análise, seleção, reconstrução e métricas, sem a E/S da conferência de A. |
| Memória | Medir pico de memória residente do processo em KiB, com ferramenta e unidade registradas. Quando houver instrumentação, medir também o pico de bytes alocados para candidatos, listas e fila de seleção. Identificar separadamente o custo do oráculo. |
| Violações de orçamento | Contar casos em que `R > T` ou o tamanho correspondente excede `B_max`. Em arquivo real, comparar previsão com tamanho medido e registrar divergência mesmo quando ambos cabem. Em simulação, registrar tamanho previsto. Registrar falhas e instâncias inviáveis à parte. |
| Reprodutibilidade e desempates | Fixar sementes, entradas e hashes, checkpoint, ordem raster, famílias habilitadas, compilador e flags. Repetir a execução e comparar escolhas, bits e SSE, além do hash do bitstream quando houver arquivo. Exercitar empates de razão e de custo, e conferir desempates do gerador e do seletor. |

## Declaração de uso de IA

- **ChatGPT (GPT-6.2)** auxiliou no planejamento das tarefas, na elaboração dos prompts, na fundamentação matemática, na orientação didática e na revisão técnica independente assistida por IA.
- **Codex** inspecionou o repositório local, elaborou a documentação, conferiu as fórmulas e executou os testes.

### Exemplos abreviados de prompts

- **Formalização.** «Formule a minimização do SSE global com uma representação por macrobloco e uma restrição global de bits. Relacione o problema às mochilas 0–1 e de múltipla escolha.»
- **Conferência dos custos.** «Verifique o código antes de aceitar os valores de custo. Confira separadamente os casos de `maxval` implícito e explícito, incluindo cabeçalho, sinalização e padding.»
- **Auditoria pré-commit.** «Mostre o README técnico e os diffs completos. Confira o staging e a exclusão do material individual do Git. Preserve os arquivos durante a auditoria.»

Os arquivos afetados na Sessão 01 foram `README.md` na raiz, `experimentos/marcela_volante_b/README.md`, `.gitignore` e a aula local `estudos_marcela/01_orcamento_e_funcao_objetivo.md`. A verificação confrontou cabeçalhos, constantes e fluxos no código C, recalculou as tabelas e enumerou independentemente os casos dirigidos. Os testes focados em build isolado foram `check-v0`, `check-volente`, `bancada-mapa-parcial`, `check-mapa-parcial` e `python3 tests/test_volente_integracao.py`, com os resultados registrados na seção E. A auditoria pré-commit conferiu os diffs e o `git diff --check`, encontrou o staging vazio e confirmou a exclusão da aula local do Git.

A revisão técnica independente assistida pelo ChatGPT (GPT-6.2) foi realizada sobre o código de `da4f813` e conferiu as fórmulas, os contraexemplos e os contratos das estruturas. A revisão humana aguarda confirmação. A validação nas 39 imagens oficiais permanece pendente. [Declaração do projeto](../../README.md#declaração-de-uso-de-ia)
