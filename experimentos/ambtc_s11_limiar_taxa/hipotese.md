# Sessão 11 — hipótese pré-experimento: limiar conjunto taxa-distorção

**Referência fixada antes dos testes:** `64490d00168398871bd371f3706a8495e252c09d`, branch `trabalho-final`. Execução experimental em harness separado; nenhuma alteração aos fontes oficiais planejada nesta etapa.

## Hipótese H1

O A2 escolhe um corte de intensidade que minimiza SSE entre os cortes binários por limiar. Na V6, o custo também depende dos tons em relação à âncora, da diferença entre tons, do mapa produzido e da codificação compactada dos grupos de quatro bits. Assim, um corte diferente pode aumentar um pouco o SSE local e diminuir a taxa, ou revelar uma combinação taxa-distorção útil que o corte A2 não oferece.

**H1** avalia todos os cortes entre intensidades distintas, mantendo os tons como médias arredondadas dos grupos. **H1T** avalia os mesmos mapas e otimiza os tons por classe de custo, usando o oráculo de tons da Sessão 10. H0 é o A2 original e será preservado como candidato explícito.

## Previsões que serão refutadas se os dados discordarem

1. Há no máximo 15 cortes, pois um bloco 4×4 contém 16 valores ordenados e cada corte admissível fica entre posições adjacentes com intensidades distintas.
2. Alguns cortes H1/H1T podem ter custo total (prefixo + tons + mapa) menor que H0, mas custo isoladamente menor não implica melhora global sob orçamento.
3. H1T pode melhorar a fronteira de um mesmo mapa em relação a H1; isso não implica que a fronteira do macrobloco ou o resultado do encoder melhore.
4. A expansão só merece integração experimental ponta a ponta se o limite dual por macrobloco e imagem mostrar margem suficiente; o critério inicial é **0,01 dB** na média finita comum, conforme definido para esta pesquisa.

## Escopo e controles

- Mapas são produzidos por cortes de intensidade, em ordem espacial, com bit 1 para `pixel >= limiar`.
- H1 usa médias arredondadas; H1T mantém o mapa e procura o menor SSE por custo tonal/classe.
- Prefixo AMBTC, mapa compactado e custos de tons vêm das APIs V6 existentes.
- H0/A2, parâmetros, âncora e demais famílias permanecem disponíveis e inalterados.
- A etapa inicial é um oráculo e o limite dual. Não alterarei o encoder completo se a margem ficar abaixo do critério.

## Nota de proveniência

Esta hipótese foi escrita antes de executar os casos dirigidos, medir os custos dos dois mapas, enumerar os cortes em imagens, ou calcular os limites dual H1/H1T. Registrei a hipótese com auxílio de IA (Codex); os experimentos são locais e requerem revisão humana e da equipe.
