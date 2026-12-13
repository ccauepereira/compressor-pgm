# Continuidade — pesquisa AMBTC e Operação 40 dB

**Para:** Cauê e responsáveis pelo VOLANTE
**Estado:** pacote experimental local preparado para revisão; as fontes oficiais do V1 não foram alteradas.
**Referência comum dos experimentos:** commit `64490d00168398871bd371f3706a8495e252c09d`, branch `trabalho-final`, salvo indicação específica nos relatórios.
**Autoria da pesquisa:** Marcela. Codex auxiliou leitura de código, elaboração/revisão de harnesses e scripts, execução local e análise. Os dados ainda requerem revisão humana e validação pela equipe/laboratório.

## 1. Tarefas e objetivo

As contribuições de Marcela nesta sequência investigam se AMBTC pode servir como base preditiva e como suas alternativas de mapa/tons interagem com o resíduo e com o seletor VOLANTE. O objetivo de qualidade da Operação 40 dB é diagnóstico de taxa-distorção, sujeito ao teto físico da entrega e à compatibilidade do decoder. Os artefatos são protótipos e auditorias; não são alterações oficiais nem aprovação para integração.

## 2. Resumo executivo

- AMBTC básico/A2 foi demonstrado pelas APIs existentes. Para o exemplo Figura 3, A2 reduziu o SSE frente a A1 de 25.681 para 23.426.
- Ativar AMBTC como base residual (flags 95a→127a) regrediu as quatro imagens finitas do piloto de cinco imagens; `ruler.512` empatou com reconstrução sem perda. Não habilitar por padrão.
- A otimização S10 por classes taxa-distorção encontrou pequenos ganhos na amostra, mas também regressões reproduzíveis da heurística apesar de preservar candidatos antigos. Não integrar diretamente.
- Os números dual S11 registram o que seu harness compôs; a auditoria posterior provou que a DP não combinava todos os tipos antigos de quadrante com a opção AMBTC-RD. Portanto, os limites S11 não abrangem a família completa S10. Isso é limitação do harness de pesquisa, não evidência de defeito no encoder oficial. H1/H1T não foram refutadas em geral; H2/H2T não foram avaliadas.
- H4A, expondo todos os 63 truncamentos residuais, melhorou cinco casos finitos do piloto em média 0,0151 dB, com tempo de encoder 8,95× maior. É ganho pequeno ante custo computacional alto.
- H3 — base geométrica AMBTC com resíduo — é a prioridade experimental proposta, mas os resultados atuais são apenas locais/estimados e sem decoder. H4B (RLE/Rice simples) aumentou os bits examinados.
- A curva simulada estima média finita de 41,284 dB a 2 bpp e sugere aproximadamente 1,695 bpp para 40 dB por interpolação. Isso é **simulação fora do limite de 1 bpp**, não resultado elegível para a Categoria B. A taxa mínima para atingir 40 dB ainda deve ser determinada e validada.

## 3. AMBTC básico, A1 e A2

Para cada quadrante 4×4, AMBTC representa dois grupos por tons baixo/alto e um mapa de 16 bits. A1 parte da média do quadrante e separa os pixels em relação a esse valor. A2 testa cortes entre intensidades distintas, escolhe o que minimiza SSE e calcula médias arredondadas dos dois grupos. Com tons fixos, o SSE de um grupo é `E(t)=Q+n·t²−2tS`; a diferença consecutiva mostra que um inteiro mais próximo da média minimiza E. A2 melhora o exemplo Figura 3, mas seu objetivo é SSE local, não taxa-distorção global.

Na matriz sintética 8×8, base AMBTC mais resíduo teve resultados que variaram conforme forma e custo: houve casos em que a base residual foi dominada, casos em que economizou bits com mais erro e casos em que a alternativa interpolada foi melhor. O harness mede candidatos por macrobloco e não executa sozinho a seleção global lambda/fill. Detalhes e matrizes estão em [diagnóstico S09](ambtc_s09/diagnostico_residual.md), [CSV da matriz](ambtc_s09/matriz_8x8.csv) e [harness](ambtc_s09/matriz_8x8.c).

## 4. Resultados por sessão

### Sessão 09 — AMBTC básico e resíduo

Demonstrou A1/A2 pelas APIs reais e comparou as flags V6 95a e 127a em cinco imagens com encoder, decoder, orçamento e medição dos pixels. Nos quatro casos finitos, a média caiu de 30,057463 dB para 29,989668 dB; o SSE agregado aumentou em 893.122. Houve quatro regressões e um empate sem perda em `ruler.512`. Em conjunto com os testes sintéticos, isso refuta a ideia de ativar a base AMBTC residual indiscriminadamente, não a possibilidade de uma seleção condicional diferente.

Arquivos-chave: `ambtc_s09/README.md`, `diagnostico_residual.md`, `piloto_95a_127a.csv`, `piloto_95a_127a_resumo.json`, `figura3.c`, `matriz_8x8.c`, `reproduzir_piloto.sh`.

### Sessão 10 — tons AMBTC conscientes da taxa

Enumerou pares de tons, provou a redução por classe e comparou com oráculo exato. No piloto de quatro imagens finitas, a versão RD reduziu SSE agregado em 8.076 (≈0,0125%), sem aumentar bytes; a média finita de PSNR subiu somente 0,0004075 dB. A expansão apresentou regressões para o seletor: o exemplo sintético passou de SSE 56 para 57 ao adicionar alternativa não dominada, embora o ótimo exato fosse 56 nos dois casos. Uma busca delimitada em frontiers de pares reais encontrou 28 casos de regressão da heurística.

Resultado positivo limitado: novos candidatos melhoraram modestamente a solução medida e o oráculo, com gap dual pequeno. Resultado negativo: candidatos preservados não garantem decisão melhor pelo seletor. Não generalizar a amostra para todas as representações AMBTC.

Arquivos-chave: `ambtc_s10_taxa_distorcao/relatorio_refutacao.md`, `patch_misto_s10_rd.diff`, `refutar_selector.c`, `buscar_regressoes.py`, `resultados/comparacao_95a.csv`, `resultados/contraexemplo_real_4.2.03_849.json`, `resultados/limite_dual.csv`, `reproduzir.sh`.

### Sessão 11 — limiares e fronteira expandida

Comparou H0/A2, H1 (cortes por intensidade) e H1T (tons otimizados por classe) em oráculo local e cálculo dual. Os CSVs históricos registram que o harness daquela sessão não viu redução de `min J` nas combinações que construiu. **Retificação importante:** a conclusão ampla de rejeição de H1/H1T e a hipótese de cobertura integral S10 foram superadas pela auditoria da Sessão 12. A DP S11 não combinava a opção AMBTC-RD nova com todas as famílias preexistentes nos demais quadrantes. Os números históricos permanecem, mas seu escopo é limitado à família efetivamente composta.

H2/H2T — exploração de mapas 4×4 arbitrários — não foi implementada nem avaliada. Não deve ser descrita como refutada.

Arquivos-chave: `ambtc_s11_limiar_taxa/relatorio.md`, `hipotese.md`, `oraculo_cortes.c`, `limite_dual.c`, `resultados/cortes_amostra.csv`, `resultados/limite_dual.csv`, `reproduzir.sh`.

### Sessão 12 — auditoria metodológica S10/S11

Em `5.2.10.pgm`, macrobloco 57, posição `(456,0)`, a S10 escolheu uma composição de quadrantes de 56 bits e SSE 8.641. Um dos quadrantes é AMBTC-RD (32 bits, SSE 1.921, tons 80/132, mapa `0861`); os outros três são uniformes. A opção local AMBTC-RD estava em H1T, mas a DP S11 só combinava AMBTC entre si e omitia essa mistura.

Na imagem, a seleção S10 tem 260.072 bits de macroblocos e SSE 20.702.133. Em `λ=472.269`, `J_S10=207.619.880.136`, enquanto o `Σ min J` S11 publicado era 207.634.888.694. Um mínimo lagrangiano sobre a mesma família não pode ser maior que o objetivo de uma solução viável. A causa identificada é a **cobertura incompleta da DP experimental**. Não é evidência de defeito no encoder oficial. Consulte `ambtc_s12_mapa_espacial/auditoria_s10_s11.md` e o certificado extraído em `ambtc_s12_operacao_40db/resultados/s10_selecao_5.2.10_*`.

### Operação 40 dB

- **H4A:** truncamentos 1…63. Sete imagens com encoder e decoder reais; cinco casos finitos melhoraram (SSE agregado −202.621, PSNR médio +0,015053 dB), dois casos SSE=0 mantiveram bitstreams e reconstruções idênticos. Tempo total medido subiu de 6,406 s a 57,342 s (8,95×), com RSS máximo de 7.864 KiB. Ganho é modesto; o custo pode tornar a abordagem inviável sem otimização. Piloto não cobre as 39 imagens.
- **H3:** base geométrica de borda mais resíduo. Em 14.336 macroblocos, 102 opções locais foram melhores sob teto local igual ou menor, com 57.196 SSE estimados de ganho. Não foi bitstream codificado/decodificado: o formato atual não sinaliza esse tipo de base residual. Faltam custo completo da sinalização, serialização raster, seletor global e decoder.
- **H4B:** recodificações analisadas para os símbolos residuais existentes pioraram o custo agregado: RLE gamma +235.577 bits; Rice fixo k=1 +1.215.445 bits. Outros k testados também foram piores.
- **Curva:** médias finitas simuladas em 39 imagens: 36,5667 dB a 1 bpp e 41,2840 dB a 2 bpp. Apenas 1 bpp foi cruzado com os 39 SSEs reais. 2 bpp não possui bitstream/validação pelo decoder e não respeita o teto físico atual. Interpolação estima ~1,695 bpp para 40 dB, mas é só orientação. A taxa mínima simulada para a média de 40 dB precisa ser procurada com resolução definida e confirmada em codificação/decodificação reais se estiver dentro do teto.

Relatório central: `ambtc_s12_operacao_40db/RELATORIO_OPERACAO_40DB.md`. Dados: `resultados/h4a_comparacao_referencia.csv`, `h4a_piloto_real_7.csv`, `curva_resumo_39.csv`, `curva_selecao_simulada.csv`, `h3_sob_teto_local.csv`, `h4b_codificadores_resumo.csv`, `indicadores_37.json`, CSVs macrobloco/quadrante S10. Código e reproduções estão na mesma pasta.

## 5. Contraexemplos documentados para a heurística V6

1. **Flag 127a versus 95a (S09):** quatro perdas finitas e um empate em cinco imagens; a extensão adiciona base AMBTC residual e não melhora o piloto agregado.
2. **Candidato novo pode prejudicar a heurística (S10 sintético):** orçamento 2 bits; duas opções originais deixam SSE 56. Acrescentar (1 bit, SSE 28) a A faz o seletor entregar SSE 57, embora o oráculo continue em 56.
3. **Pares reais (S10):** busca delimitada identificou 28 regressões em pares/orçamentos examinados; exemplo 4.2.03 macroblocos 849–850 com SSE seletor referência 77.313 e fronteira expandida 77.489. O ótimo expandido era 74.017, melhor que o ótimo anterior 76.923, mas não foi encontrado pela heurística.
4. **Compatibilidade dual (S10/S11):** candidato viável S10 não representável na composição da DP S11, explicado acima. Isso refuta a alegação de que aquela implementação H1T compunha toda a família S10; não refuta os algoritmos oficiais.

## 6. Hipóteses e estado

| Hipótese | Estado | Justificativa |
|---|---|---|
| Ativar AMBTC residual (127a) indiscriminadamente | Rejeitada no piloto | Quatro regressões finitas, um empate, pior média de PSNR. |
| S10 RD por classes, como está | Não integrar; revisar seletor | Ganho agregado pequeno, mas regressões reais/sintéticas da heurística. |
| Rejeitar H1/H1T em geral com base nos limites S11 | Conclusão retirada | A DP de pesquisa não compunha a família completa; medir novamente só após equivalência de candidatos. |
| H2/H2T (mapas arbitrários e busca conjunta) | Inconclusiva/não avaliada | Sem implementação nem experimentos. |
| H4A todos truncamentos | Promissora só como experimento; não integrar sem otimizar | Ganho ≈0,015 dB no piloto e custo temporal ≈8,95×. |
| H3 base geométrica AMBTC + resíduo | Prioridade seguinte | Maior valor científico potencial entre as hipóteses não descartadas; ainda requer taxa completa e decoder. |
| H4B RLE/Rice avaliadas | Rejeitadas nas formas medidas | Custo agregado maior que o código atual. |

## 7. Continuidade proposta para Cauê

Priorize H3 numa branch/harness experimental isolado:

1. Definir sintaxe e custo efetivo de todos os campos, incluindo flag/base ID, parâmetros geométricos, tons, mapa, residual e alinhamento/padding. Não usar custo “por macrobloco” que omita campos fixos.
2. Construir reconstrução raster independente para o macrobloco e comparar pixel a pixel com a soma SSE prevista; tratar saturação, arredondamento e limites de maxval como no decoder.
3. Comparar candidatos H3 e referência sobre menus equivalentes e orçamento global real, executando encoder e decoder. Recalcular SSE a partir das imagens de saída e registrar bytes físicos, bpp, modos, tempo e memória.
4. Se a sintaxe requer mudança no decoder, manter um decoder experimental pareado; não afirmar compatibilidade V1 até validar os bitstreams.
5. Incluir casos regressivos, exatos e contraexemplos; não selecionar somente imagens favoráveis. Começar pelas sete imagens prioritárias e então avaliar 39 se o piloto justificar.
6. Separadamente, determinar a taxa mínima simulada para média finita de 40 dB por busca de orçamento em resolução explícita. Marcar esse valor como simulado e comparar com o limite de 1 bpp. Só se a taxa couber no limite, confirmar com serialização/decoder reais.

Não começar campanha de 100 mil instâncias nem implementar H2/H2T neste checkpoint. Antes de qualquer integração, alinhar sintaxe, custo e objetivo com Ruan e os responsáveis pelo decoder.

## 8. Comandos de reprodução

Todos os scripts usam o ZIP oficial em `~/Downloads/imagens_pgm.zip` e exigem caminho de saída novo. Eles constroem cópias temporárias do commit fixado e validam entradas quando aplicável.

```sh
# Sessão 09: demonstração, matrizes e piloto real
experimentos/ambtc_s09/reproduzir_figura3.sh
experimentos/ambtc_s09/reproduzir_matriz.sh
experimentos/ambtc_s09/reproduzir_piloto.sh \
  ~/Downloads/imagens_pgm.zip /tmp/ambtc-s09

# Sessão 10: enumeração, seletor, oráculo e piloto
experimentos/ambtc_s10_taxa_distorcao/reproduzir.sh \
  ~/Downloads/imagens_pgm.zip /tmp/ambtc-s10

# Sessão 11: cortes, classes, sanitizer e limite histórico
experimentos/ambtc_s11_limiar_taxa/reproduzir.sh \
  ~/Downloads/imagens_pgm.zip /tmp/ambtc-s11

# Auditoria S10/S11 e certificado/extração por bloco
experimentos/ambtc_s12_mapa_espacial/reproduzir_auditoria.sh \
  ~/Downloads/imagens_pgm.zip /tmp/ambtc-s12-dual
experimentos/ambtc_s12_operacao_40db/reproduzir_certificado_s10.sh \
  ~/Downloads/imagens_pgm.zip /tmp/ambtc-s12-cert

# Operação 40 dB
experimentos/ambtc_s12_operacao_40db/reproduzir_h4a.sh \
  ~/Downloads/imagens_pgm.zip /tmp/ambtc-h4a
experimentos/ambtc_s12_operacao_40db/reproduzir_curva.sh \
  ~/Downloads/imagens_pgm.zip /tmp/ambtc-curva
experimentos/ambtc_s12_operacao_40db/reproduzir_h3.sh \
  ~/Downloads/imagens_pgm.zip /tmp/ambtc-h3
```

H4B lê bitstreams reais da bancada; ver `analisar_residuos_h4b.py` para argumentos. Tempos são específicos desta máquina e não equivalem ao laboratório. Arquivos temporários, binários, reconstruções em massa e imagens oficiais não fazem parte dos commits.

## 9. Referências de artefatos

- AMBTC/A2 e resíduo: [`ambtc_s09/`](ambtc_s09/)
- Tons RD e contraexemplos do seletor: [`ambtc_s10_taxa_distorcao/`](ambtc_s10_taxa_distorcao/)
- Oráculos H0/H1/H1T e resultados históricos com escopo retificado: [`ambtc_s11_limiar_taxa/`](ambtc_s11_limiar_taxa/)
- Causa e certificado dirigido S10/S11: [`ambtc_s12_mapa_espacial/auditoria_s10_s11.md`](ambtc_s12_mapa_espacial/auditoria_s10_s11.md)
- Operação 40 dB, harnesses, patches e métricas: [`ambtc_s12_operacao_40db/`](ambtc_s12_operacao_40db/)

**Sem integração oficial:** esta continuidade orienta revisão e experimentos futuros. Não envia mensagem em nome de Marcela nem substitui alinhamento com Cauê/Ruan.
