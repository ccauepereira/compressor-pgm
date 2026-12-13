# Hipótese pré-teste — Sessão 10

**Referência fixada:** `64490d00168398871bd371f3706a8495e252c09d` (`trabalho-final`), também usada pela reprodução da variante histórica 95a. A cópia de trabalho será um `git archive` desta referência.

## Hipótese

O A2 escolhe tons que minimizam SSE para o mapa fixo, mas não necessariamente minimiza custo de bits. Na variante V6 preditiva, a taxa dos tons tem degraus: economizar quatro bits ao mudar um tom em uma unidade pode ser vantajoso quando o aumento de SSE é pequeno, especialmente se as demais famílias e o seletor VOLANTE continuam disponíveis. Isso ainda não implica melhora da codificação global, já que a alternativa pode alterar a fronteira, a escolha lambda e a folga preenchida.

## Previsão ainda não medida

Quadrante 4×4: oito pixels 100 e oito 116, mapa fixado para os 100 no grupo baixo e os 116 no alto; âncora 100; tons ordenados.

- `(100,116)` tem custo tonal de 4 bits para o primeiro tom (delta 0) mais 9 para o segundo (delta 16), SSE 0.
- `(100,115)` tem 4+5 bits, SSE 8.
- `(101,116)` tem 4+5 bits, SSE 8.
- As alternativas devem poupar quatro bits de tons e custo total face a `(100,116)` se o mapa e o prefixo ficarem constantes.

Não considerar essa previsão um resultado. O código, as APIs e os quadrantes oficiais ainda não foram executados/medidos nesta etapa.

## Critérios para continuar

1. Conferir a previsão por APIs reais de custo e SSE e por reconstrução independente.
2. Enumerar exaustivamente pares legais de tons para mapa fixo e verificar uma otimização por classes de custo contra o oráculo.
3. Amostrar quadrantes reais determinística e reproduzivelmente das quatro imagens prioritárias e `ruler.512.pgm`.
4. Implementar um patch experimental isolado somente se houver oportunidades frequentes e economia local relevante; não alterar mapa, outros modos, gramática, decoder ou seleção.

**Proveniência:** hipótese escrita antes dos comandos experimentais; sem dados de resultado neste arquivo.

## Errata pós-medição

A previsão acima errou a classe do primeiro tom: a API efetiva cobra 4 bits para delta de primeiro tom em `[-4,3]`, não 5. O teste dirigido confirmou 13 bits tonais e 24 bits totais para `(100,116)`; as duas alternativas custam 9 bits tonais e 20 bits totais. A economia de 4 bits e os SSE 0/8 previstos permaneceram corretos. Ver `resultados/oraculo_amostra.log` e o relatório de refutação.
