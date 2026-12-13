# M2 — bancada comum e oráculo exato

Esta pasta contém uma bancada experimental para comparar seletores de opções por macrobloco e medir a distância ao ótimo exato. Não altera fontes oficiais do V1, geração oficial de candidatos, filtro oficial, decoder nem formato binário.

## Contrato

`bancada_m2.h` representa cada opção por macrobloco, modo, custo total em bits e SSE. Uma instância contém o custo do cabeçalho, o orçamento em bits, o número de macroblocos e a lista de opções por bloco. Os resultados retêm uma opção escolhida por bloco e são reavaliados por `m2_validar`, que recalcula SSE, bits úteis, padding, bytes previstos, bits ociosos, bpp previsto e viabilidade. A validação não confia nos contadores do seletor.

O custo físico previsto é `ceil(bits_úteis / 8)`. O orçamento já inclui cabeçalho e payload permitido; o padding final não ultrapassa o teto se os bits úteis respeitarem o orçamento em bytes. Bpp é previsto pelo modelo, não medido em arquivo.

## Seletores e oráculo

- Grupo A tem exatamente duas opções por macrobloco: guloso VOLENTE V0, guloso multiopção existente, helper `v1_selecionar_lambda_viavel` da composição M01 e oráculo exato.
- Grupo B tem múltiplas opções: guloso multiopção, helper lambda M01 e oráculo exato. O conjunto original de opções e a variante Pareto são rodados sobre cada mesma instância, mantendo custos, SSE e orçamento iguais entre as duas vistas.
- A saída do helper lambda não é resultado do encoder V1 completo. `lambda_m01_reparos` é uma simulação identificada separadamente do preenchimento e das três rodadas de trocas locais descritas pelo V1+M01.
- `m2_oraculo_exato` enumera recursivamente uma opção de cada macrobloco, poda ramos cujo custo excede o orçamento e conserva a menor soma de SSE. Desempates são determinísticos. O limite é 20 milhões de visitas recursivas; acima dele a instância é reportada como excedendo o limite, sem alegar ótimo.
- O teste implementa uma segunda enumeração pequena independente e compara o resultado com o oráculo da bancada.

O filtro original reproduz a elegibilidade registrada na composição V1: seguro e detalhado são mantidos; interpolado e completo só entram se seu SSE não for pior que o detalhado. O filtro experimental Pareto retém alternativas não dominadas por custo e SSE (com regra determinística para duplicatas). Como o seletor multiopção existente exige opções em ordem de custo e SSE não crescente, o adaptador ordena a fronteira, sem trocar custos nem SSE.

## Reproduzir

Requisitos: Bash, Git, `patch`, `tar`, GCC, Make e Python 3. Use um diretório de saída ainda inexistente:

```bash
bash experimentos/marcela_volante_b/m2/rodar_piloto.sh /tmp/volante-m2-repro-nova
```

O script chama a reprodução autocontida de M01, que materializa o V1 de referência e os patches em `/tmp`, compila a bancada e seus seletores reais, roda os testes dirigidos, executa o piloto e gera um resumo JSON. Os objetos e executáveis ficam no diretório escolhido, fora do repositório. Os CSV/JSON versionáveis fornecidos nesta pasta são a rodada reportada; a coluna de tempo é de CPU e pode variar entre execuções.

## Piloto registrado

`piloto_m2.c` usa seed `20261213`, 1.000 instâncias: 500 de duas opções e 500 de quatro opções por macrobloco, em cinco perfis (apertado, intermediário, abundante, custos/ganhos heterogêneos e empates; 100 por combinação grupo/perfil). Cada instância é comparada sob vista original e Pareto. `resultados/piloto_m2.csv` contém 9.000 linhas de medições de seletores e oráculo. `resumir_piloto.py` valida esquema, viabilidade, determinismo e gaps, e produz `resultados/piloto_m2_resumo.json`.

O SSE e PSNR são abstratos: cada bloco equivale a 64 pixels e a métrica é calculada do SSE gerado, sem raster de entrada ou reconstrução. Bytes, bpp e orçamento são previstos pelo modelo; não há bitstreams M2 escritos. O tempo cobre seleção em CPU via `clock()`. Memória não foi medida. Não extrapolar o piloto para imagens ou para o encoder completo.

Na rodada registrada, os 500 casos por grupo/vista/seletor ficaram dentro do orçamento e foram determinísticos. No Grupo B, para as heurísticas, a vista Pareto piorou SSE em 12/500 casos no multiopção, 53/500 no helper e 137/500 após reparos; o gap ao ótimo aumentou em 112, 178 e 238 casos, respectivamente. O máximo aumento de SSE foi 31.920, 72.231 e 154.887. O oráculo nunca piorou: o ótimo ficou igual em 253 casos e melhorou em 247. Isso refuta a ideia de que ampliar a elegibilidade necessariamente melhora o resultado de uma heurística específica.

## Campanha definitiva de 100 mil instâncias

campanha_100k.c e rodar_campanha_100k.sh executam 100.000 IDs determinísticos distintos: 50.000 do Grupo A (duas opções) e 50.000 do Grupo B (até quatro opções), divididos igualmente entre cinco perfis. Cada ID é injectivamente codificado no SSE seguro do primeiro macrobloco (20000 + ID), evitando contar repetição de seletor como nova instância. Seed 20261213; LCG de 32 bits state = state*1664525 + 1013904223, usando state >> 8. São 4–6 macroblocos por instância.

Cada instância é avaliada sob duas vistas de elegibilidade: original e Pareto. Em cada vista, uma única fronteira canônica estritamente não dominada (custo total e SSE) é materializada antes de chamar qualquer seletor ou o oráculo; assim todos recebem a mesma lista, os mesmos custos, SSEs e orçamento. A comparação entre vistas mantém constante a instância e o orçamento. As 100.000 identidades são geradas uma vez; as 200.000 execuções do oráculo são avaliações pareadas das duas vistas, não 200.000 instâncias independentes.

O relatório compacto por perfil/vista/seletor registra taxa de ótimo, médias e máximos dos gaps absolutos, faixas de distribuição absoluta/relativa, gaps relativos infinitos quando o SSE ótimo é zero, bits ociosos, bytes/bpp previstos, tempo de CPU, modos, falhas e violações. campanha_100k_pareto_vs_original.csv separa melhora/empate/regressão por seletor; campanha_100k_etapas.csv decompõe helper lambda, preenchimento e rodadas locais; campanha_100k_contraexemplos.csv guarda até 40 casos mais regressivos por método com opções completas. A memória não foi medida. Tempo é clock() de uma seleção abstrata em C na máquina local; não é tempo de encoder nem estimativa da máquina de laboratório.

Para reproduzir, use um diretório temporário ainda inexistente. A campanha grava os CSVs no subdiretório `resultados/` dele, sem substituir a rodada versionada:

    bash experimentos/marcela_volante_b/m2/rodar_campanha_100k.sh /tmp/volante-m2-100k-repro
    python3 experimentos/marcela_volante_b/m2/resumir_campanha_100k.py /tmp/volante-m2-100k-repro/resultados

A primeira rodada limpa recompõe M01 em /tmp, roda a regressão da bancada (55 verificações nesta versão) e executa a campanha. A enumeração exata concluiu 200.000/200.000 avaliações de vistas; nenhuma instância ficou sem resultado do oráculo. A etapa do oráculo é uma enumeração recursiva com poda por orçamento e teto de 20 milhões de chamadas; para 4–6 blocos com no máximo quatro opções, o teto não foi alcançado.

O adaptador m2_selecionar_multi exige uma cadeia custo crescente/SSE estritamente decrescente e antes descartava internamente opções dominadas, enquanto o helper via a lista integral. Na campanha, a fronteira comum resolve essa diferença de entrada; o código do seletor ainda pode ordenar a lista durante a execução. O adaptador para V0 usa exatamente duas opções no Grupo A. O helper M01 chama a função C real v1_selecionar_lambda_viavel, com valores abstratos gerados pela bancada.

O simulador lambda_reparos_simulado reproduz a ordenação de promoções, o preenchimento de sobras e as três rodadas de trocas locais do V1+M01 sobre opções abstratas; ele não executa v1_codificar nem reconstrói blocos. Não valida a qualidade de candidatos reais, tamanhos físicos observados em arquivos ou tempo total do encoder. O resultado deve ser lido como teste adversarial do seletor e das regras de troca, separado da validação nas 39 imagens.

## Corpus oficial e versões E0–E3

`reproduzir_oficiais.sh` confere o manifesto, recompõe versões isoladas, aplica `../patches/M02-pareto-eligibility.patch` apenas em cópia temporária, roda primeiro as onze imagens prioritárias e depois as 39 oficiais. O PGM original não é copiado ao Git. Reconstruções, bitstreams, painéis, CSVs e JSONs são gravados no diretório temporário indicado, sem substituir resultados históricos versionados.

- E0: composição V1 original do commit-base.
- E1: mesma cópia com M01.
- E2: E1 mais uma fronteira de Pareto estrita por custo e SSE em cada macrobloco. O patch experimental remove o corte de SSE contra o detalhado em dois pontos e aplica a dominância por custo/SSE; geração, decoder e formato permanecem iguais.
- E3: proteção **externa**: depois de codificar/decodificar E1 e E2 em separado, seleciona e copia o bitstream viável de menor SSE. E3 não implementa um seletor protegido dentro do encoder.

O lote conferido teve 39/39 entradas P5, `maxval=255`; 14 imagens 256×256, 22 de 512×512 e 3 de 1024×1024. Todos os hashes bateram com `experimentos/a0/entradas.sha256`. E0/E1 foram idênticos byte a byte em 39/39. E2 teve 37 regressões, 2 empates e nenhuma melhora de SSE; sua média de PSNR real ficou 2,723934 dB abaixo de E1. Todas as quatro saídas decodificaram, preservaram dimensão/maxval e respeitaram 1 bpp. PSNR médio não teve infinitos (SSE zero: nenhum caso). Uma auditoria independente da repetição Sessão 08 recalculou SSE/PSNR, bits, padding, bpp e hashes dos bitstreams, sem divergências.

E3 escolheu E1 nas 39 imagens, conservando exatamente o SSE e os bitstreams E1, sem capturar ganho de E2. É uma comparação externa útil como limite superior de proteção por imagem; não comprova proteção local dentro de uma codificação.

Para reproduzir e também gerar o resumo:

```bash
bash experimentos/marcela_volante_b/m2/reproduzir_oficiais.sh /tmp/volante-oficiais-nova
```

O experimento completo e os valores por imagem estão em `resultados/oficiais_comparacao.csv` e `resultados/oficiais_resumo.json`; o primeiro lote de prioridade está em `resultados/oficiais_prioritarias.csv`. A imagem da ponte é `5.2.10.pgm`. Os painéis e reconstruções desta rodada foram preservados fora do Git em `/tmp/volante-oficiais-final-validacao-completa-20261212/`.

O resultado oficial reforça a recomendação de não integrar E2 aos seletores atuais. Os tempos médios locais vêm de uma única execução por imagem; não representam a máquina do laboratório.

## Estado das imagens e escopo

Os CSVs históricos diretos de Base B versus VOLENTE V0 não registram quedas: 39 oficiais e cinco exemplos. As perdas nos resultados de `b_mapa_parcial` comparam cenários experimentais B–F a A (V0), não comparam a mudança Pareto da M2. O corpus PGM oficial foi obtido e conferido; a ponte está identificada como `5.2.10.pgm`. Os experimentos E0–E3 estão concluídos e suas reconstruções estão preservadas fora do Git nos diretórios de saída documentados.

Consulte `RELATORIO_TECNICO.md` na pasta pai para a auditoria cumulativa, os números históricos de PSNR, os casos adversariais e a recomendação. A M2 não autoriza integração: a proposta de filtragem Pareto deve ser rejeitada ou revista para os seletores atuais até que uma solução impeça as regressões e passe por validação em imagens reais e revisão da equipe.

Para auditar independentemente uma nova saída, informe o CSV, o diretório de artefatos e as entradas: python3 experimentos/marcela_volante_b/m2/auditar_oficiais.py experimentos/marcela_volante_b/m2/resultados/oficiais_comparacao.csv /tmp/volante-oficiais-nova/corpus_39 dados/oficiais
