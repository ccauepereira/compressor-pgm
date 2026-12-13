# Hipóteses registradas antes dos testes

Base de código `a29953d`, após os testes de argumento, estado e
DIV-002. Base de comparação experimental é a V6 corrigida, com
`--preditivo=31`. A V5 e a V6 de origem também serão comparadas
diretamente. O limite dual observado é apertado para os candidatos
gerados; uma busca adicional no seletor não tem potencial de
explicar a distância à meta dentro da mesma fronteira.

| Hipótese | Por que testar | Custo físico e relação com AMBTC | Refutação |
|---|---|---|---|
| A · Resíduo sobre AMBTC de dois tons | Uma borda ou textura com duas regiões pode deixar de consumir coeficientes só para desenhar o contorno. Testa a base 8×8 de dois tons com mapa 4×4 interpolado. | Um bit para escolher o tipo de base no modo residual. A opção AMBTC paga os dois tons e o mapa reduzido, exatamente como na representação interpolada, além do resíduo. Pode ser cara para texturas finas, bordas não alinhadas e blocos suaves. | Testar reconstrução com base mista e coeficiente conhecido. Comparar a flag A ao V6 corrigido no piloto e no conjunto oficial. Registrar quantas vezes a opção é escolhida. |
| Q · Mais dois passos de quantização | Os passos 8, 16 e 32 deixam intervalos grandes na relação taxa/erro. Usar 12 e 24 permite distribuir a precisão com mais granularidade. | Usa dois valores livres do campo de três bits do resíduo. Um bit de recurso no byte de flags existente. Volante ainda compara com AMBTC e os modos anteriores. Pode ser irrelevante se o orçamento favorecer outros passos. | Testar código de passo novo e comparar Q isolado. |
| C · Compactar comprimento e presença dos coeficientes | O último coeficiente costuma estar cedo. Grupos inteiros de zeros pagam quatro bits na sintaxe original. | Um bit por bloco residual para escolher a sintaxe. A nova codificação encurta o índice de fim e emprega grupo de presença: 1 bit para grupo vazio, caso contrário 1 bit mais mapa de até 4 posições. Coeficientes presentes conservam a magnitude e o sinal sem perda. | Construir vetores independentes, medir C isolado e mostrar custo dos mapas e resíduos. Pode perder em blocos sem grupos vazios. |

Se o modo é habilitado por flag, todo prefixo adicional é cobrado,
inclusive no ramo que conserva a sintaxe antiga. Nenhuma opção usa
dados consultados por nome de imagem. As combinações serão examinadas
depois das variantes isoladas.

## D · Escolha de amplitude considerando o custo

Registrada após o piloto A/Q/C e antes de testar D. A quantização
nearest de cada coeficiente pode cair logo acima de um degrau de
custo do código. Um valor um pouco menor pode ocupar menos bits
com pequeno aumento no erro. Acrescentar opções quantizadas segundo
`erro_quadrático + λ_local × tamanho_do_símbolo`, com vários λ
escalados pelo passo do bloco. O erro no domínio do coeficiente
só gera alternativas. A reconstrução pixel a pixel decide o SSE
usado pelo VOLANTE. Os símbolos são os mesmos e nenhum indicador
adicional é necessário no bitstream. Comparar com e sem D sob
as mesmas flags, incluindo a divisão de tempo e a possibilidade
de resultados piores pela aproximação escalar.
