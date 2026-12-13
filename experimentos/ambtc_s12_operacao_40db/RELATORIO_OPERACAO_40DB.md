# Sessão 12 — Operação 40 dB: resultados e decisão experimental

## Escopo e integridade

Referência: commit `64490d00168398871bd371f3706a8495e252c09d` (`trabalho-final`), flags VOLANTE V6 `95`, preditivo, resíduo ajustado. Os experimentos foram feitos em cópias temporárias extraídas com `git archive`; não alterei fontes oficiais nem o decoder versionado. O patch H4A e os harnesses locais estão nesta pasta. Os resultados abaixo são locais e precisam de revisão humana antes de qualquer decisão de integração.

O corpus oficial contém 39 imagens. A reprodução H4A verificou 39/39 hashes do manifesto. Para os indicadores da referência, os 37 casos de SSE positivo foram reconciliados com 145.408 macroblocos, 82.578 macroblocos residuais e 4.610 quadrantes AMBTC. A soma dos campos de bits fecha exatamente em 9.306.112 bits físicos. O erro quadrático total por modo também fecha em 240.661.237.

## Auditoria dirigida S10/S11

A inconsistência foi localizada em uma imagem e em uma tentativa dirigida: `5.2.10.pgm`. O primeiro contraexemplo é o macrobloco 57, posição `(456,0)`: candidato S10 código interno 899, 56 bits, SSE 8.641. Seus quatro quadrantes são uniforme (5 bits, SSE 1.568), AMBTC-RD tipo 7 (32 bits, SSE 1.921, tons 80/132, mapa `0861`), uniforme (8 bits, SSE 3.200), uniforme (8 bits, SSE 1.952), mais o prefixo de modo de 3 bits.

A opção AMBTC-RD local está presente na fronteira H1T S11, mas a DP S11 combinava somente opções AMBTC entre si. Não formava a composição dessa opção nova com candidatos preexistentes de outros tipos de quadrante, como uniforme. S10 aceita a mistura completa. Assim, a fronteira agregada que sustentava o limite reportado S11 era incompleta em relação às soluções do encoder S10.

Com `λ=472.269`, o S10 fornece a solução viável:

`J = 4096 × 20.702.133 + 472.269 × 260.072 = 207.619.880.136`.

O relatório S11 indicava `Σ min J = 207.634.888.694`, maior que o objetivo de uma seleção viável. Isso viola a desigualdade esperada se os dois cálculos cobrissem a mesma família. A causa é a composição ausente descrita acima, não um arredondamento de SSE. O limite inferior S11 publicado de 20.705.798 não deve ser aplicado à fronteira mais ampla S10. O contraexemplo e a extração macrobloco/quadrante estão em `../ambtc_s12_mapa_espacial/auditoria_s10_s11.md` e nos três arquivos `resultados/s10_selecao_5.2.10_*`.

## Indicadores da referência e hipótese dominante

Na referência V6 95a, resíduo ocupa 5.425.158 bits (58,30% dos bits físicos), tons 1.464.338 (15,74%), mapas 979.350 (10,52%) e geometria 799.167 (8,59%). Atribuindo SSE pelas reconstruções reais dos macroblocos, modos residuais respondem por 163.770.117 de 240.661.237 SSE (68,05%), consumindo 58,30% dos bits. O modo uniforme responde por 22.498.103 SSE; interpolado 14.877.477; plano8 13.211.964; completo 10.312.084; borda 8.336.677; misto4 5.614.097; paleta64 1.809.659; paleta16 231.059. Isso aponta o resíduo como a maior oportunidade quantitativa, embora não prove que seus bits possam ser removidos sem custo de qualidade.

Reprodução: `resultados/indicadores_37.json`, `bits_por_campo_37.csv`, `sse_por_modo_37.csv`, `agregado_macroblocos_por_modo.csv` e `maiores_sse_macrobloco.csv`. O script de auditoria exige que contagens e somas de bits/SSE coincidam. As imagens, bitstreams e reconstruções em massa não foram adicionados a esta pasta.

## H4A — todos os 63 truncamentos do resíduo

H4A expõe todos os prefixos de truncamento 1…63, reutilizando os acumuladores de transformação e reconstrução existentes. O patch experimental não muda o formato: cada candidato continua usando o mesmo fluxo de símbolos de resíduo já entendido pelo decoder. O script compila a cópia com `make all check`, codifica e decodifica sete imagens reais e recalcula SSE diretamente nos pixels.

| Imagem | SSE referência | SSE H4A | Δ SSE | Δ PSNR | Bytes físicos | bpp físico |
|---|---:|---:|---:|---:|---:|---:|
| 4.2.03 | 32.445.567 | 32.365.301 | −80.266 | +0,01076 dB | 32.768 | 1,000 |
| 5.1.10 | 6.857.163 | 6.843.040 | −14.123 | +0,00895 dB | 8.192 | 1,000 |
| 5.2.10 | 20.705.804 | 20.633.891 | −71.913 | +0,01511 dB | 32.768 | 1,000 |
| 4.1.06 | 3.389.682 | 3.375.296 | −14.386 | +0,01847 dB | 8.192 | 1,000 |
| house | 4.345.543 | 4.323.610 | −21.933 | +0,02198 dB | 32.768 | 1,000 |
| ruler.512 | 0 | 0 | 0 | ∞→∞ | 20.209 | 0,6167 |
| gray21.512 | 0 | 0 | 0 | ∞→∞ | 5.820 | 0,1776 |

*Para a ponte, ΔPSNR é `10 log10(20.705.804 / 20.633.891) = 0,01511 dB`. Na medição pareada de sete imagens, cinco casos finitos melhoraram em SSE agregado por 202.621, nenhum regrediu, e dois casos sem perda permaneceram idênticos. A média de PSNR dos cinco casos finitos passou de 30,244772965 para 30,259826386 dB (+0,015053421 dB). O hash do bitstream e da reconstrução das imagens `ruler` e `gray21` permaneceu idêntico. Resultados por imagem, tempos, RSS, bytes e hashes estão em `h4a_comparacao_referencia.csv`.

O custo foi alto: soma de tempos do encoder nos sete casos passou de 6,406 s para 57,342 s (8,95×); o maior RSS H4A foi 7.864 KiB. É um piloto de sete imagens, não campanha do corpus completo. A melhoria pequena e o custo próximo de nove vezes não justificam integrar H4A como está.

## Curva de taxa — diagnóstico de seletor, não bitstreams

`curva_selecao.c` chama o seletor real em memória, sobre as listas originais de candidatos, com orçamento variado. É simulação de seleção: nas taxas diferentes de 1 bpp não há bitstream físico nem validação pelo decoder. Em 1 bpp, os SSEs simulados coincidem nos 39 casos com as métricas reais da referência. A média finita inclui 37 imagens e exclui dois casos SSE=0 (PSNR infinito).

| Teto mirado | Média PSNR finita | SSE agregado | Natureza |
|---:|---:|---:|---|
| 0,75 bpp | 34,755061864 dB | 347.824.702 | simulação |
| 1,00 bpp | 36,566664403 dB | 240.661.237 | seleção simulada, validada contra saída real em 39/39 |
| 1,25 bpp | 37,987385518 dB | 176.147.982 | simulação |
| 1,50 bpp | 39,179136261 dB | 132.858.549 | simulação |
| 2,00 bpp | 41,283960226 dB | 78.604.150 | simulação |

Interpolar linearmente as médias entre 1,5 e 2,0 bpp sugere cerca de 1,695 bpp para 40 dB. É apenas uma estimativa, e uma taxa acima de 1 bpp não satisfaz o limite físico atual. A tabela tampouco mostra que uma taxa maior seja permitida pela entrega. O resumo reproduzível está em `curva_resumo_39.csv`.

## H3 — resíduo sobre predição geométrica de borda

O protótipo local usou a predição geométrica existente e estimou custo para acrescentar um tipo de base ao sinal de resíduo. Isso exigiria sintaxe nova e mudança correspondente no decoder; portanto **não produziu bitstream válido** e os números não são resultados de encoder/decoder. Entre 14.336 macroblocos de cinco imagens finitas, 102 opções locais ficaram melhores sob teto local igual ou menor, somando redução estimada de 57.196 SSE. O ganho médio fica em torno de 0,004 dB. Em cinco linhas resumidas, os ganhos locais variam de 2.424 a 24.147 SSE por imagem. A soma por linha deve ser lida como seleção local protegida, não prova de que essas opções coexistam em uma seleção global nem de que o orçamento global feche.

O diagnóstico de resíduo DC teve média assinada −0,707 soma de pixels por macrobloco e média absoluta 11,62 (0,1815 por pixel), máximo absoluto 32 (0,5 por pixel). O pequeno deslocamento remanescente sugere que DC zero é uma aproximação, não identidade matemática. Arquivos: `h3_sob_teto_local.csv`, fronteira compactada e código de comparação. Recomendação: não implementar o sinal/decoder H3 antes de demonstrar que a vantagem global supera o custo de sintaxe e a complexidade adicional.

## H4B — códigos alternativos para símbolos residuais

A análise exata do parser dos bitstreams de referência cobriu 82.578 blocos residuais, 2.054.600 posições transmitidas, das quais 953.025 têm coeficiente zero, e 1.101.575 coeficientes não nulos. A magnitude quantizada mediana é 1, percentil 90 é 4 e máximo 133. O custo atual reconstruído pela gramática de sinais é 6.168.360 bits.

| Alternativa | Bits calculados | Δ ante atual | Blocos menores |
|---|---:|---:|---:|
| Atual | 6.168.360 | 0 | — |
| RLE gamma de zeros + magnitude atual | 6.403.937 | +235.577 | 6.919/82.578 |
| Rice fixo k=1 | 7.383.805 | +1.215.445 | 1.316/82.578 |

Todos os k Rice fixos 0…7 e variantes com k sinalizado por bloco também ficaram piores (detalhes em `h4b_codificadores_resumo.csv`). Não foi criado codificador/decoder experimental para métodos cuja contabilidade já perde no agregado. Esta análise mantém qualidade idêntica apenas porque compara uma recodificação hipotética dos mesmos símbolos; não afirma equivalência de uma implementação serializada real.

## Decisão e próximo passo

1. **Não integrar H4A como patch final:** ganho medido é de centésimos de dB, com custo de tempo ~8,95×; primeiro avaliar truncamentos intermediários, pruning com prova de equivalência e/ou vetorização em uma branch experimental separada, sem reduzir cobertura.
2. **Manter H3 como investigação de baixo custo antes de tocar no formato:** os ganhos locais estimados são pequenos e não validados pelo decoder. Uma versão útil precisa de comparação encoder/decoder real e orçamento global fechado, mantendo o bitstream atual ou especificando formalmente uma extensão antes.
3. **Rejeitar H4B RLE/Rice nas formas testadas:** todos aumentaram o total de bits; os casos localmente menores não compensaram os maiores.
4. **Para 40 dB sob teto de 1 bpp:** a curva mostra que 40 dB não decorre de pequenas melhorias locais; o modo residual consome a maior fração da taxa e produz a maior fração do erro, então uma hipótese de melhor representação/quantização do residual é a próxima prioridade experimental. Ainda não existe evidência de que isso atinja 40 dB sem mudar custo, formato ou decoder. Qualquer hipótese nova deve passar primeiro por uma avaliação de fronteira e amostra, e só depois por corpus inteiro.

## Reprodução

Com o ZIP oficial disponível, os scripts criam cópias isoladas e exigem diretório de saída novo:

```sh
experimentos/ambtc_s12_operacao_40db/reproduzir_certificado_s10.sh \
  ~/Downloads/imagens_pgm.zip /tmp/reproduzir-s10-cert
experimentos/ambtc_s12_operacao_40db/reproduzir_h4a.sh \
  ~/Downloads/imagens_pgm.zip /tmp/reproduzir-h4a
experimentos/ambtc_s12_operacao_40db/reproduzir_curva.sh \
  ~/Downloads/imagens_pgm.zip /tmp/reproduzir-curva
```

H3 e diagnóstico por macrobloco têm scripts equivalentes em `reproduzir_h3.sh` e `reproduzir_macroblocos.sh`. H4B é analisado diretamente em bitstreams V6 locais, com `analisar_residuos_h4b.py`. O corpus e bitstreams produzidos são entradas locais, não foram copiados para o repositório. Os tempos são desta máquina e não representam o laboratório.

## Estado do Git

Revisão humana e alinhamento com Cauê/Ruan continuam necessários antes de qualquer integração ao V1.
