# Revisão do notebook `docs/estudo/notebook_estudos.ipynb`

Data: 14/12/2026. Revisão feita lendo o arquivo (não foi aberto visualmente no Jupyter nem no GitHub).

## O que foi conferido

- **JSON válido:** sim. nbformat 4.5, 31 células, todas Markdown, sem células de código e sem saídas salvas. Todas as células têm `id`, sem repetição.
- **Links locais:** todos os destinos existem (código, testes, README, CSV).
- **Imagem:** a única figura, `figuras/house_comparacao.png`, existe e é citada com caminho relativo correto (célula 19).
- **Fórmulas:** delimitadores `$` e `$$` estão pareados em todas as células.
- **Números conferidos à mão:** Figura 3 (soma 1.580, tons 25 e 194, mapa `0xC711`, SSE 25.681; busca de corte com SSE 23.426, tons 42 e 224), `house.pgm` (32.768 bytes, MSE 16,1115, PSNR 36,059453 dB, igual ao CSV), exemplo do guloso (1.986,21 e 1.710,89 SSE/bit), orçamento 512×512 (225.264 bits), tabela de entropia cruzada e quadrante ternário (84 bits). Todos batem.

## Problemas encontrados

| Célula | Problema | Corrigido na cópia? |
| --- | --- | --- |
| 2 | Quatro fórmulas `$$...$$` no meio de uma frase. No Jupyter, `$$` vira bloco separado e quebra o parágrafo. | Sim: trocadas por `$...$` |
| 8 | O trecho "real" do `ambtc.c` tinha 2 comentários `//` que não existem mais no fonte (os fontes estão sem comentários no corpo). | Sim: removidos; o trecho agora é igual ao `ambtc.c` atual |
| 10 | O trecho "real" de `metricas.c` estava desatualizado (nomes antigos `i`, `quantidade`, `erro_quad`, `res`, comentários) e com indentação quebrada na primeira linha. | Sim: substituído pelo código atual de `src/avaliacao/metricas.c` |
| 28, 29, 30 | Frases "(disponível na branch trabalho-final)" sem link; na célula 30 a frase final estava incompleta. | Sim: viraram link para a branch `trabalho-final` |
| 29, 30 | Falam em "37 imagens válidas" e "37 imagens finitas comuns" para resultados históricos (V5/V6). "Finitas" pode ser lido como exclusão de PSNR infinito, que o professor proibiu. | **Não**: é dado histórico; a equipe deve decidir se reescreve para "37 imagens oficiais" |
| 28 | Cita "lote histórico com 39 PGMs", enquanto o resto do material usa 37. Está marcado como histórico, mas pode confundir na defesa. | Não (dado histórico) |
| 12, 13, ... | Alterna os nomes "AC/0" e "`0xAC`/0" para o mesmo formato. | Não (só estilo) |
| 28–30 | Seções sem número depois da seção 19 ("Roteiro de estudo"); a ordem fica estranha. | Não (só organização) |

## Arquivo corrigido

`notebook_estudos_corrigido.ipynb` (nesta pasta) tem só as correções marcadas como "Sim". Para usar, substitua `docs/estudo/notebook_estudos.ipynb` por ele.

## O que continua pendente

A **inspeção visual** no Jupyter e no GitHub (fórmulas LaTeX, tabelas e a figura) ainda precisa ser feita por alguém da equipe. A conferência acima é só estrutural.
