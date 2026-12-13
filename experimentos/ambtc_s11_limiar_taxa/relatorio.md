# Sessão 11 — limiar AMBTC consciente da taxa

## Conclusão executiva

**Conclusão histórica do harness S11:** para as famílias combinadas por aquela implementação, no dual da lambda de referência nenhuma das expansões reduziu `Σ min(4096 × SSE + λ × bits)` nas cinco imagens. Os limites inferiores agregados e limites superiores reportados ficaram iguais para H0, H1 e H1T; a diferença do limite superior finito para a média de referência era **0,000003181 dB**, abaixo do critério exploratório de **0,01 dB**.

**Retificação após auditoria dirigida:** não se deve generalizar esse resultado como rejeição de H1/H1T nem afirmar cobertura completa da família de candidatos S10. A DP experimental não combinava a alternativa AMBTC-RD de um quadrante com todas as famílias preexistentes dos demais quadrantes (por exemplo, uniforme). Em `5.2.10.pgm`, macrobloco 57, uma solução S10 válida de 56 bits/SSE 8.641 não era representável na DP S11. A causa, composição ausente na bancada S11, e um certificado reproduzível estão em `../ambtc_s12_mapa_espacial/auditoria_s10_s11.md` e `../ambtc_s12_operacao_40db/resultados/s10_selecao_5.2.10_*`. Isso identifica uma limitação do harness experimental; não demonstra problema no encoder oficial.

Consequentemente, os valores históricos de limites S11 continuam sendo resultados da família que o harness efetivamente examinou, mas não provam que todas as opções da família S10 foram cobertas. H1/H1T não foram refutadas em geral. H2/H2T não foram executadas nem refutadas. Nenhuma alteração foi integrada ao encoder completo, e nenhum bitstream ou reconstrução anterior foi sobrescrito.

## Referência, estado e proveniência

- Referência exata: `64490d00168398871bd371f3706a8495e252c09d`, branch `trabalho-final`; `origin/trabalho-final` estava no mesmo commit após `git fetch --all --prune`.
- O fetch inicial foi bloqueado porque `.git/FETCH_HEAD` é somente leitura; repetido com autorização escalada e concluído com sucesso.
- `experimentos/ambtc_s09/` e `experimentos/ambtc_s10_taxa_distorcao/` foram preservados. A branch `experimento/marcela-volante-b` existe e permanece intacta; não há uma pasta de trabalho literal `experimento/marcela-volante-b` neste checkout. `estudos_marcela/` continua ignorada.
- Nenhum arquivo fonte oficial foi editado. Os harnesses S11 e resultados foram criados em `experimentos/ambtc_s11_limiar_taxa/`; o material individual está em `estudos_marcela/11_ambtc_limiar_taxa.md`.
- Codex foi usado para leitura, escrita dos harnesses e análise. Os resultados são locais, assistidos por IA e ainda precisam de revisão humana/equipe; não são validação do laboratório nem aprovação de integração.

## Fundamentação e definições

Ordene os 16 valores de um quadrante: `x₁ ≤ … ≤ x₁₆`. Um corte legal divide a sequência entre `xₖ` e `xₖ₊₁` somente quando `xₖ < xₖ₊₁`, usando `limiar=xₖ₊₁` e atribuindo bit alto aos pixels `p ≥ limiar`. Há 15 pares adjacentes possíveis, portanto no máximo 15 cortes; duplicatas reduzem esse número.

H0 é o candidato AMBTC A2 já produzido pelo código, que escolhe o menor SSE entre os limiares e preserva seus desempates. H1 avalia todos os cortes com a média arredondada de cada grupo. H1T mantém os mapas H1 e otimiza os tons por classes de custo; H0 é incluído explicitamente nas duas expansões. Nenhuma hipótese altera a gramática.

Para um grupo com quantidade `n`, soma `S`, soma de quadrados `Q` e tom inteiro `t`, o SSE é `Q+n t²−2tS`. A diferença `E(t+1)−E(t)=n(2t+1)−2S` mostra que o inteiro mais próximo da média minimiza o erro; em empate, os dois inteiros vizinhos minimizam e a implementação escolhe um pelo arredondamento para cima. Para mapa fixo, os dois grupos são separáveis. A2 é ótimo em SSE para a família de cortes, não em taxa-distorção.

H1T usa as seis classes exatas das APIs V6: primeiro delta em `[-4,3]`, `[-16,15]` fora da primeira faixa, ou fora de `[-16,15]`; segundo delta em `[0,15]` ou `≥16`. Para cada tom baixo admissível, escolhe-se o tom alto pela média arredondada limitada à faixa da classe. O oráculo confrontou a melhor SSE por classe com enumeração de todos os pares de tons `0≤low≤high≤255`.

## Mapa: custo previsto e escrito

`predicao_custo_mapa` usa quatro nibbles espaciais. Cada grupo uniforme (`0000` ou `1111`) custa 2 bits; os demais custam 5. A forma compacta inclui um bit de modo e só é escolhida se a soma dos grupos for menor que os 16 bits literais.

| Matriz | Mapa | Custo API | Bits efetivamente escritos | Resultado |
|---|---:|---:|---:|---|
| `0011` repetido em quatro linhas | `0x3333` | 17 | 17 | literal: 1 + 16 |
| duas linhas `0000`, duas `1111` | `0x00FF` | 9 | 9 | grupos uniformes: 1 + 4×2 |

Os dois custos coincidiram com `predicao_escrever_mapa` em `EscritorBits`. Para as alternativas dos cortes, o harness também escreveu o prefixo de 2 bits do quadrante AMBTC, os tons e o mapa, e conferiu o total medido contra os custos das APIs.

## Validação local H0/H1/H1T

Casos sintéticos: Figura 3; bloco uniforme; dois tons; rampa; borda horizontal; borda vertical; diagonal; textura determinística; intensidades próximas aos degraus de custo. Casos reais: 256 quadrantes estratificados determinísticos em cada uma de `5.2.10`, `4.2.03`, `5.1.10`, `house` e `ruler.512` (1.280 quadrantes no total). Os pixels reais têm `maxval=255`; a âncora é a média arredondada do bloco 32×32 do V6.

Para cada corte, o oráculo reconstrói o mapa na ordem espacial original, calcula médias e SSE pela soma dos grupos, confirma o mesmo SSE percorrendo os 16 pixels, calcula custos reais de tons/mapa/prefixo e armazena por custo a menor SSE. H1T compara as seis classes com enumeração exata de tons em **11.081 mapas** (todos os cortes sintéticos e da amostra real); qualquer divergência encerra a execução. Contagens e linhas detalhadas estão em `resultados/cortes_amostra.csv` e `resultados/oraculo.log`.

Na amostra real, 858/1.280 quadrantes tinham ao menos um ponto de fronteira H1 mais barato que A2, e 1.182/1.280 tinham ponto H1T mais barato. Nenhum corte teve SSE menor que A2. H1T frequentemente paga mais SSE para reduzir bits. No nível local `4096×SSE + λ×bits`, comparando isoladamente o quadrante com A2, houve ponto melhor em 399 quadrantes H1 e 569 H1T. Esses números são oportunidades locais; não demonstram ganho sob o orçamento do macrobloco.

| Imagem | Amostras | Quadrantes com alternativa local mais barata H1 / H1T | Quadrantes com `J` local menor H1 / H1T |
|---|---:|---:|---:|
| 5.2.10 | 256 | 196 / 252 | 98 / 170 |
| 4.2.03 | 256 | 233 / 255 | 156 / 195 |
| 5.1.10 | 256 | 206 / 256 | 83 / 130 |
| house | 256 | 223 / 249 | 62 / 74 |
| ruler.512 | 256 | 0 / 170 | 0 / 0 |

Para `ruler`, H1T pode criar mapas de custo menor mesmo com SSE exato do A2; ainda assim não há redução global no limite. A tabela ilustra por que economia local não deve ser somada como ganho realizável.

## Avaliação dual nas cinco imagens

O harness dual foi compilado contra uma cópia `git archive` da referência. Para cada macrobloco, gerou a lista real original por `gerar_bloco` com V6 `--preditivo=95 --residuo-ajustado`, flags 95 e âncora real. A mesma lista H0 é preservada em H1/H1T; os quatro quadrantes têm suas alternativas H1/H1T combinadas por programação dinâmica de custo, com prefixo AMBTC e custos de tons/mapa reais. Em seguida, a expansão é unida ao conjunto original de alternativas de macrobloco, incluindo as demais famílias. O DP guarda os mapas, limiares e tons escolhidos, não apenas SSE agregado.

Para cada imagem, reproduziu-se a lambda de referência pela busca binária C do VOLANTE. O orçamento `T` desconta cabeçalho, byte de flags e âncoras. Calculou-se `Σ min J` por macrobloco para H0/H1/H1T e o limite `ceil((Σ min J−λT)/4096)`. A fronteira era completa **dentro dos cortes e classes locais gerados**, mas a auditoria posterior provou que sua composição de macrobloco não cobria a mistura com todas as famílias antigas do encoder S10. A descrição abaixo permanece como resultado histórico do escopo efetivamente programado; não a interprete como bound sobre toda a fronteira do S10.

| Imagem | λ referência | SSE referência | LB H0 | LB H1 | LB H1T | Redução máx. SSE `SSEref−LB` H0/H1/H1T | PSNR superior H0/H1/H1T (dB) | Novos pontos de fronteira H1 / H1T | Macroblocos com `min J` menor H1 / H1T |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 5.2.10 | 472.269 | 20.705.804 | 20.705.798 | 20.705.798 | 20.705.798 | 6 / 6 / 6 | 29,155283 / 29,155283 / 29,155283 | 93 / 400 | 0 / 0 |
| 4.2.03 | 788.992 | 32.445.567 | 32.445.566 | 32.445.566 | 32.445.566 | 1 / 1 / 1 | 27,204649 / 27,204649 / 27,204649 | 306 / 735 | 0 / 0 |
| 5.1.10 | 685.261 | 6.857.163 | 6.857.153 | 6.857.153 | 6.857.153 | 10 / 10 / 10 | 27,934165 / 27,934165 / 27,934165 | 12 / 26 | 0 / 0 |
| house | 138.445 | 4.345.543 | 4.345.538 | 4.345.538 | 4.345.538 | 5 / 5 / 5 | 35,935767 / 35,935767 / 35,935767 | 437 / 553 | 0 / 0 |
| ruler.512 | 0 | 0 | 0 | 0 | 0 | 0 / 0 / 0 | ∞ / ∞ / ∞ | 0 / 0 | 0 / 0 |

Embora H1/H1T acrescentem 848/1.714 pontos não dominados à fronteira de macroblocos nas quatro entradas com erro, **nenhum** diminui o `min J` no lambda da referência. As somas `Σ min J` de H0, H1 e H1T coincidem exatamente por imagem. O arquivo `resultados/escolhas_macrobloco.csv` identifica, para cada imagem e variante, a combinação AMBTC de menor J entre as quatro fronteiras e sua diferença para a fronteira completa existente; o delta é positivo, pois outro candidato original tem J menor.

Sobre as mesmas quatro imagens finitas, a média PSNR medida da referência é 30,057462871 dB. A média dos limites superiores é 30,057466052 dB em H0, H1 e H1T, diferença de apenas **0,000003181 dB**. O limite superior não é uma previsão de PSNR alcançável; é um teto matemático válido para as fronteiras incluídas. A diferença entre esse teto e a referência medida é o gap dual já existente, não ganho novo dos limiares.

## Decisão condicional e H2

O critério exploratório de 0,01 dB não apareceu nos valores históricos da DP S11, mas a auditoria de cobertura impede usar isso como rejeição geral de H1/H1T em relação à família S10. Não houve refatoração do encoder, patch de integração, recodificação integral de 39 imagens nem alteração de reconstruções. O encoder e o decoder oficiais permanecem intactos. Preservam-se os pontos Pareto locais e os limites históricos com seu escopo restrito. **H2/H2T não foram avaliadas**; qualquer continuação exige primeiro corrigir a equivalência da composição candidata e validar a fronteira completa.

H2 fica como hipótese conceitual, não implementada: otimizar um mapa 4×4 arbitrário para tons fixos. Cada linha é um nibble e tem 16 máscaras. Para tons `low/high` fixos, uma máscara `m` tem SSE `Σ(p−tone(bit(m)))²` e custo de grupo 2 bits se `m=0000` ou `1111`, senão 5. Uma DP por quatro linhas pode guardar a menor SSE para cada soma de custo de grupos e reconstruir as quatro máscaras identificáveis. A codificação final compara a opção compacta (bit de modo + soma dos grupos, somente se menor que 16) com a literal (bit de modo + 16 bits), cujo custo total é 17. Portanto o componente de mapa, com tons fixos, é decomponível em quatro escolhas de 16 padrões mais uma comparação literal.

O limite de H2 é o acoplamento com os tons: alterar o mapa muda os grupos, as médias/tons, o custo tonal em relação à âncora e o SSE. Uma busca conjunta ingênua faria até 32.896 pares ordenados de tons por mapa de 4×4, com uma DP de linhas para cada par. Seria necessário estudar poda por limite inferior, reutilização de prefixos ou alternância com prova/medição antes de implementar. Nenhum ganho de H2 foi medido.

## Testes, reprodução e limitações

`reproduzir.sh` usa `git archive` do commit fixado, confere os 39 hashes, executa `make all check` com `-Werror`, testa `test_predicao.py` (7) e `test_misto.py` (5), compila os dois harnesses com avisos estritos e executa ASan/UBSan neles. ASan/UBSan passaram; LeakSanitizer foi desativado nos harnesses (`detect_leaks=0`). Nenhum teste ou compilação ocorreu dentro dos fontes da árvore oficial. Os logs e CSVs estão em `resultados/`.

Limitações: cinco imagens no dual e 256 quadrantes amostrados por imagem na análise local; sem encoder ponta a ponta para H1/H1T e sem campanha de 39 imagens porque o limite dual já ficou muito abaixo do critério. A âncora foi a V6 atual, `maxval=255`, flags 95. H2 é apenas uma análise matemática. Os tempos locais não foram usados como critério de ganho. O limiar de 0,01 dB é uma convenção experimental, não exigência do professor.
