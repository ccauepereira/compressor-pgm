# Diagnóstico experimental do resíduo sobre AMBTC

## Figura 3

`figura3.c` chama A1/A2, decodificador e cálculo SSE da API. A1 reproduz soma 1580, média 98,75, grupo alto 7/soma 1357, baixo 9/soma 223, tons 194/25, mapa `0xC711`, reconstrução e SSE 25.681. A2 produz 224/42, mapa `0x0711` e SSE 23.426. MSE e PSNR com pico 255: A1 1605,0625 / 16,075884 dB; A2 1464,125 / 16,475022 dB.

A2 minimiza SSE entre cortes de intensidade. Em cada corte, pixels abaixo/igual ao limiar ficam no grupo baixo e os demais no alto; médias inteiras arredondadas geram tons. A2 preserva a estrutura de dois tons e mapa de 16 posições, mas pode alterar a cardinalidade dos grupos e os bits do mapa. A melhora medida aqui é de 2.255 unidades de SSE; não significa ganho garantido em outras imagens.

## Teste de mesa 8×8

`matriz_8x8.c` cria seis padrões definidos no próprio código e chama a geração real dos modos, a interpolação/recuperação da base e `residual_transformar`/`residual_analisar`. Flags fixas correspondem ao subconjunto `127` usado pelo piloto (ajuste por limiar separado do byte de flags); âncora fixa 128, maxval 255. Limite local por candidato foi 311 bits (o teto de custo do gerador Misto desta referência). O CSV registra sinalização, tons, mapa, resíduo, total, SSE da base e SSE final.

No resíduo, `residual_analisar` usa a mesma transformação inversa, arredondamento e saturação da rotina do decoder para estimar SSE. O teste é uma comparação de candidatos a macrobloco com gramática e taxas do código; não executa a seleção global de lambda/preeenchimento e não é um bitstream completo de imagem. O melhor SSE sob o limite é selecionado apenas para resumir a alternativa de cada família.

| Padrão | Uniforme→resíduo (bits; SSE) | Interpolado→resíduo (bits; SSE) | Fronteira entre quatro famílias |
|---|---:|---:|---|
| Uniforme | 13; 0 | — | Uniforme sem resíduo, não dominada; base interpolada inválida |
| Borda vertical | 106; 64, dominada | Base já exata, 39 bits, não dominada | AMBTC simples domina uniforme residual |
| Borda diagonal | 308; 342, não dominada | 307; 3.590, não dominada | Contraexemplo: base AMBTC residual custa 1 bit menos mas tem erro muito maior |
| Rampa suave | 85; 16, não dominada | 128; 0, não dominada | AMBTC+resíduo ganha erro zero ao custo de 43 bits adicionais |
| Duas regiões | 133; 64, dominada | 103; 0, não dominada | A base de dois tons dá melhor custo e SSE final |
| Textura | 283; 783, não dominada | 305; 881, dominada | Contraexemplo: uniforme residual tem menor erro e custa 22 bits menos |

As taxas são calculadas pelos mesmos helpers de custo da gramática. Para os dois candidatos residuais, a sinalização contabiliza os 3 bits do modo, 1 bit de seletor de base e 1 bit do seletor borda/resíduo; tons e mapa usam funções públicas de custo; resíduo vem de `CandidatoResidual.bits`. O candidato “AMBTC sem resíduo” inclui tons/mapa mas não o seletor usado somente no modo residual. A coluna de fronteira marca um ponto como dominado se outro entre as quatro famílias tem custo e SSE menores/iguais, com uma desigualdade estrita. Números são do teste de mesa, não do corpus oficial.

## Histórico 31 × 63

Recontagem direta das 39 linhas de `experimentos/volante_pos_auditoria/comparacao.csv`: a média PSNR finita (37 imagens; duas infinitas separadas) é 36,31360573325599 dB na flag 31 e 36,27378185607738 dB na flag 63. SSE total 254.809.602 versus 257.446.470. `63` comparado a `31`: 2 melhoras, 2 empates e 35 regressões. A diferença não isola a contribuição A: flag 63 adiciona recursos diversos (inclui base AMBTC) e muda a fronteira de candidatos e a seleção; por isso não atribuo causalidade à qualidade da base sem experimento controlado.

Base AMBTC residual tem ao menos 1 bit de seletor adicional no ramo residual com flag 32, inclusive na alternativa de base uniforme (`misto.c:421,726–734`). A base binária também paga tons e mapa. Esses custos devem ser separados do erro da base, da mudança do resíduo quantizado e das alterações na fronteira/seleção. O dado agregado histórico não decompõe esses efeitos.

## Piloto 95a × 127a

Cinco entradas verificadas pelo SHA-256 histórico, encoder/decoder/avaliador compilados do mesmo commit, mesma CLI e orçamento. `127a = 95a + VOLANTE_PRED_BASE_AMBTC (32)`, conforme `predicao.h:21–29`; ambos passam em `predicao_flags_validas`, pois residual (8) está ativo. O script valida que decoder reconstitui dimensões/maxval, o SSE bate com medição independente e bytes/bits estão sob o teto.

| Imagem | 95a PSNR / SSE | 127a PSNR / SSE | Delta PSNR (127a−95a) | Bytes em ambas |
|---|---:|---:|---:|---:|
| 4.2.03.pgm | 27,204649 / 32.445.567 | 27,149120 / 32.863.081 | −0,055529 dB | 32.768 |
| 5.1.10.pgm | 27,934158 / 6.857.163 | 27,851983 / 6.988.147 | −0,082176 dB | 8.192 |
| 5.2.10.pgm | 29,155282 / 20.705.804 | 29,099888 / 20.971.595 | −0,055394 dB | 32.768 |
| house.pgm | 35,935762 / 4.345.543 | 35,857683 / 4.424.376 | −0,078080 dB | 32.768 |
| ruler.512.pgm | ∞ / 0 | ∞ / 0 | empate | 20.209 |

Nas quatro imagens finitas, média 95a = 30,0574628710 dB; 127a = 29,9896683518 dB; queda média = 0,0677945193 dB e SSE agregado cresce 893.122. Quatro regressões, um empate (ruler); nenhuma melhora. Bytes físicos iguais em cada par. bpp máximo por imagem = 1,00. O encoder 127a foi mais lento nos cinco casos: máximos 7,723 s versus 3,722 s e RSS máximo 7.288 versus 7.220 KiB. Tempos são locais. Há diferença de distribuição: residual_ambtc foi escolhido em 33, 5, 69 e 24 macroblocos nos quatro casos finitos (131 no total), mas esses usos não compensaram a regressão agregada. Ruler não teve residual e manteve bitstream de 20.209 bytes, 0,616730 bpp. Ver `piloto_95a_127a.csv` para bits por campo, modos, hashes e tempos.

## Conclusão e próximo teste

Não há evidência para ativar a flag 32 por padrão: no piloto a média caiu e as quatro entradas finitas regrediram, enquanto o caso exato empatou. O teste sintético mostra ganhos e regressões conforme a geometria. Recomendação: manter a hipótese experimental e investigar conjuntamente como escolher tons/mapa e resíduos por custo total do candidato; primeiro instrumentar uma comparação por bloco que preserve a seleção atual e atribua SSE e bits por opção. Não alterar formato nem heurística nesta sessão.

Limitações: piloto com cinco imagens não conclui sobre 39; não há garantia de comportamento na máquina do laboratório. A matriz sintética fixa a âncora e um limite por macrobloco, não inclui adaptação espacial nem seleção lambda/fill global. As rotinas `residual_analisar` e decoder compartilham a lógica de reconstrução; os testes Python e lotes reais cobrem serialização/decodificação separadamente. Enunciado original identificado em `~/Downloads/trabalho_final.pdf`; o PDF interno é `docs/equipe/roteiro_trabalho_final.pdf` e não foi confundido com ele.
