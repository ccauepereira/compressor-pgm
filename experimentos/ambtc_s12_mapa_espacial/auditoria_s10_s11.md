# Sessão 12 — auditoria cruzada S10/S11

## Aditamento após certificado de viabilidade (Sessão 12 Operação 40 dB)

A auditoria dirigida localizou a causa: a fronteira H1T S11 combinava **somente quatro quadrantes AMBTC** (A2/cortes com tons por classe) entre si. Ela não combinava uma opção AMBTC-RD nova em um quadrante com as opções antigas de outros tipos de quadrante, como uniforme. O S10, em contraste, ampliava o menu de cada quadrante e chamava `combinar_quadrantes` sobre a família completa, permitindo misturas. Portanto, o H1T descrito como contendo toda a expansão S10 não continha a fronteira completa de macrobloco S10.

Primeiro contraexemplo em `5.2.10.pgm`, modo misto, macrobloco índice 57 na posição `(456,0)`: S10 seleciona código interno 899, **56 bits e SSE 8.641**. A composição é quadrante 0 uniforme (5 bits, SSE 1.568), quadrante 1 AMBTC-RD tipo 7 (mapa `0861`, tons 80/132, 32 bits, SSE 1.921), quadrante 2 uniforme (8 bits, SSE 3.200) e quadrante 3 uniforme (8 bits, SSE 1.952), mais prefixo de 3 bits. Os custos totalizam 56 bits e o SSE dos quadrantes soma 8.641.

O teste dirigido S11 confirmou que o quadrante AMBTC-RD local existe em H1T: custo 32, tons 80/132, mapa `0861`, SSE 1.921. A composição completa não existe na DP H1T, pois essa DP só admite as alternativas AMBTC em cada quadrante; ela não inclui o candidato uniforme de 5 bits/SSE 1.568 ao lado da opção RD. O candidato S10 sobrevive à poda da fronteira completa do S10, então é não dominado nesse menu.

Certificado agregado para a mesma imagem: a seleção S10 tem 260.072 bits de macroblocos e SSE 20.702.133; o teto adicional é 260.072 bits. A soma publicada S11 H1T é `Σ min J = 207.634.888.694` em `λ=472.269`, enquanto a seleção viável S10 nessa mesma escala tem `J=4096×20.702.133 + 472.269×260.072 = 207.619.880.136`. Como a soma dos mínimos deveria ser ≤ J de qualquer seleção dentro da família, a DP S11 deixou de fora opções viáveis da composição S10. O LB S11 de 20.705.798, 3.665 acima do SSE viável S10, não se aplica à fronteira S10. A discrepância de lambda final do encoder S10 (471.996) não é necessária para o certificado; usamos explicitamente o lambda S11 ao comparar ambos.

A saída macrobloco a macrobloco e o contraexemplo estão em `experimentos/ambtc_s12_operacao_40db/resultados/s10_selecao_5.2.10_*`. O teste da inserção isolada do mapa A2, que não mudou os limites, estava correto, mas insuficiente: não tinha ampliado a composição da DP para cobrir os tipos antigos de quadrante. Essa causa explica os números reportados sem corrigir silenciosamente S10/S11.

**Status atualizado:** causa da incompatibilidade identificada como cobertura incompleta da composição H1T. Os CSVs históricos S10 e S11 permanecem intactos; os limites S11 continuam válidos apenas para a família que a DP realmente examinou, não para a fronteira completa S10.

## Resultado e decisão de parada

**Conclusão do levantamento inicial, posteriormente superada pelo aditamento acima:** a incompatibilidade havia sido reproduzida, mas ainda não explicada; por isso H2/H2T foram suspensos naquele ponto da investigação. A tentativa de acrescentar isoladamente o mapa A2 não mudara o limite. A auditoria dirigida posterior encontrou a cobertura incompleta da composição H1T descrita no aditamento. Os registros históricos são preservados com esta errata; nenhuma fonte oficial foi alterada.

Na execução original desta auditoria, a branch local e a referência remota estavam em `64490d00168398871bd371f3706a8495e252c09d`. Essa anotação registra o estado daquele experimento; não é o estado de publicação atual.

## Evidência numérica reproduzida

Na entrada `5.2.10.pgm`, referência V6, flags 95, maxval 255 e resíduo ajustado:

| Medida | S10 | S11 |
|---|---:|---:|
| SSE da referência | 20.705.804 | 20.705.804 |
| SSE viável da variante RD-AMBTC | 20.702.133 | — |
| LB dual H0 | — | 20.705.798 |
| LB dual H1/H1T publicado | — | 20.705.798 |
| LB dual expandido publicado em S10 | 20.702.125 | — |

Reexecutei o harness S10 em `/tmp/s12-s10-reproduced`; `resultados/s10_reproduzido_95a.csv` preserva as métricas medidas nesta execução. O SSE da ponte voltou a 20.702.133, com 32.768 bytes e 1 bpp. O tempo local variou em relação ao registro histórico, sem mudança de SSE, hashes dos bitstreams ou bytes. Logo, se a fronteira S11 contivesse todas as opções do encoder S10 sob o mesmo orçamento, a desigualdade necessária seria `LB_expandido ≤ 20.702.133`. O valor publicado em S11 excede essa solução viável em 3.665 SSE. Isso é impossível para um limite inferior válido sobre o mesmo conjunto viável.

Os manifestos `manifest.sha256` de S10 e S11 foram verificados integralmente e todos os itens listados passaram. O CSV S10 identifica a mesma referência e entrada (`sha256 5357540b…` para `5.2.10.pgm`), e os SSEs originais coincidem por imagem. Ambos declaram flags 95/maxval 255; o baseline S10 e S11 tem os mesmos SSEs nas cinco imagens. Orçamento físico S10/S11: 1 bpp máximo, mesma dimensão; S10 teve 32.768 bytes para a ponte.

## Revisão do método

- O S11 gera os blocos com `versao6=true`, `flags=95`, `ajustar_residuo=true`, usa `calcular_ancoras` e obtém o teto após cabeçalho, byte de flags e âncoras, em acordo com `misto.c`.
- `ESCALA_LAMBDA=4096`; a busca binária de lambda e a fórmula `ceil((Σ min J − λT)/4096)` usam essa escala.
- A DP S11 combina as quatro alternativas de quadrante com prefixo de 3 bits e conserva menor SSE por número exato de bits. `CUSTO_MAXIMO` é o mesmo teto de custo local do seletor misto.
- S10 gera até seis opções de tons por classe sobre o mapa A2. O S11 H1T gera opções por classe para cada mapa de corte, mantendo A2 original. Uma revisão inicial sugeriu que a família S10 poderia estar ausente quando o mapa A2 não fosse um dos cortes enumerados.

## Teste metodológico inicial (diagnóstico incompleto, supersedido)

Em uma cópia temporária em `/tmp`, modifiquei o harness S11 para inserir explicitamente as seis classes de tons sobre o mapa A2 fixo, reproduzindo a família S10. Compilei com `-Wall -Wextra -Werror -pedantic -O2 -std=c11` contra a cópia `git archive` de `64490d0` e executei nas cinco entradas do corpus local. O CSV integral resultante é `resultados/limite_dual_h1t_com_a2.csv`.

O teste **não alterou** qualquer `Σ min J` ou LB S11. Naquele momento, isso excluiu apenas a hipótese estreita de ausência do mapa A2; não testou a composição da opção AMBTC-RD com as famílias antigas de quadrante. A conclusão contemporânea de que ainda restava localizar a causa foi posteriormente superada pelo certificado dirigido da abertura deste relatório. Preserva-se este resultado histórico sem mantê-lo como conclusão atual.

**Status histórico, supersedido pelo certificado dirigido acima:** o teste foi uma extensão pontual do gerador H1T em cópia isolada e não corrigiu a composição entre os tipos de quadrante. A tentativa inicial de atribuir a divergência apenas à ausência do mapa A2 foi incompleta. A auditoria subsequente identificou a omissão de combinações AMBTC-RD com quadrantes antigos. Os números H0/H1/H1T ainda descrevem a família de opções examinada, mas não podem sustentar rejeição geral de H1/H1T nem decisão sobre H2/H2T.

## Reprodução e integridade

Corpus local usado: `/tmp/marcela-s11.JgtuNX/dados/oficiais`, previamente extraído em cópia de trabalho. ZIP encontrado em `~/Downloads/imagens_pgm.zip` (SHA-256 `828767e2f021f5f3b71c500ad157169d215f89f67a1597e525cacec09755dcc4`). A entrada `/` do ZIP não foi usada. Reprodução adicional do S10 pode ser feita com:

```sh
experimentos/ambtc_s10_taxa_distorcao/reproduzir.sh \
  ~/Downloads/imagens_pgm.zip /tmp/s12-s10-repro
```

O destino precisa ser novo. Para o teste adicional de S11, `resultados/limite_dual_h1t_com_a2.csv` preserva a saída da compilação e execução temporária. A cópia de código corrigida ficou em `/tmp/limite_dual_s12_corrected.c`; nenhum arquivo das sessões anteriores foi editado.

## Conclusão operacional

S10 mediu uma solução válida melhor que a referência. O limite agregado S11 não se aplicava à família completa S10 porque a DP H1T não compunha opções AMBTC-RD novas com os tipos antigos de quadrante. A causa está identificada; não foram calculados limites H2/H2T nem feitos patches de encoder nesta investigação. Esta é uma limitação da bancada experimental, não evidência de defeito no encoder oficial.

Declaração: a inspeção, compilação auxiliar e análise foram assistidas por IA (Codex). Resultados locais; requerem revisão humana antes de uso em apresentação ou decisão de equipe.
