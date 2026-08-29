# Relatório da Fase 0.7.1 - Simulador Matemático C Restrito

## 1. Objetivo
Esta missão implementou o simulador matemático para calcular custos em bits de modelos de compressão lossless, respeitando estritas restrições. O objetivo não é o compressor ou descompressor final, mas apenas um simulador para avaliar a viabilidade e os custos das codificações num subconjunto bastante limitado da linguagem C.

## 2. Restrições respeitadas
Declaro explicitamente que as seguintes regras foram seguidas na implementação:
[x] sem vetores
[x] sem matrizes
[x] sem buffers de string
[x] sem malloc (ou funções similares de alocação dinâmica)
[x] sem estruturas (structs)
[x] sem ponteiros de dados (não houve uso de `int *`, `char *`, exceto para uso interno necessário do próprio ambiente, mas na lógica e fluxo implementado não foi usado nenhum ponteiro, e a entrada foi consumida via `scanf`). Não houve necessidade de `FILE *` no núcleo implementado, pois a E/S ocorre via `stdin` com `scanf`.
[x] sem árvores (ou estruturas complexas como listas, pilhas e filas).

## 3. Arquivos criados
Os seguintes arquivos foram implementados na estrutura do repositório:
- `src/custos.h`: Declarações das funções matemáticas de custo.
- `src/custos.c`: Implementação escalar das funções para B=4 (ou blocos menores).
- `src/main.c`: Lógica de entrada, leitura e verificação de melhor modelo por bloco (sem uso de arrays).
- `tests/testes.c`: Rotinas de teste de unidade em C dos Casos Ouro e Bloco Parcial.
- `tests/testes_adicionais.c`: Regressões de extremos, blocos parciais envenenados e auditoria exaustiva escalar.
- `Makefile`: Script simples de automação para compilação.
- `docs/relatorio-fase-0.7.1.md`: Este relatório.

## 4. Fórmulas implementadas
Foram implementados os cálculos matemáticos restritos a `B=4` para:
- RAW
- CONST
- AP-COND (AP Condicionada à base)
- FoR
- Delta (com codificação ZigZag embutida)
- RLE
- Mask (Change-Mask)
- PAL2
- PAL3E

Todos foram implementados com variáveis escalares `x0`, `x1`, `x2` e `x3`, sendo a contagem de elementos reais delimitada pelo parâmetro `n`.

## 5. Decisões necessárias por causa das restrições
Devido às restrições do projeto:
- O processamento foi fixado conceitualmente para blocos de tamanho máximo $B=4$.
- No lugar de um array local iterado por laço, a verificação interna (ex: mínimo e máximo em FoR, ou deltas) usa sequências de condições `if` encadeadas testando `n >= 2`, `n >= 3`, etc., atuando sobre as variáveis declaradas explicitamente `x0`, `x1`, `x2`, `x3`.
- A entrada é processada continuamente via laço em `main.c`, consumindo apenas até 4 variáveis por vez e reutilizando espaço, mantendo a memória local constante ($O(1)$) em relação a $N$.
- A porcentagem de economia é calculada em centésimos usando somente inteiros.
- Os nomes dos modelos e dos testes são emitidos por literais em fluxos controlados por inteiros, sem parâmetros `char *`.

## 6. Resultado dos testes
Testes executados: 48
Passaram: 48
Falharam: 0

Após a revisão adversarial, também foram acrescentadas 720966 verificações escalares, todas aprovadas, incluindo 65536 blocos exaustivos no domínio `0..15` e todos os 65536 pares possíveis para AP com `n=2`.

## 7. Tabela ouro
Os resultados dos casos de uso para validação produziram a resposta exata listada:

- **Caso 1 (42 42 42 42)**: Vence CONST (8)
- **Caso 2 (100 101 102 103)**: Vence AP (15)
- **Caso 3 (100 101 100 102)**: Vence FoR (19)
- **Caso 4 (10 10 10 20)**: Empate MASK e PAL2 (19)
- **Caso 5 (0 255 0 255)**: Vence PAL2 (19)
- **Caso 6 (255 255 0 0)**: Empate MASK e PAL2 (19)
- **Caso 7 (10 200 10 50)**: Vence PAL3E (27)

## 8. Bloco parcial
O processamento simula perfeitamente frações. Para `N=10`:
`bloco 1 (n=4)`, `bloco 2 (n=4)`, `bloco 3 (n=2)`. O último bloco contém apenas as duas variáveis populadas sem inclusão de lixo da iteração anterior ou zeros artificiais. Os custos (como RAW = 16) são perfeitamente ajustados.

## 9. Divergências da SPEC
Não houve divergências severas matemáticas. No teste 2 (AP para bloco 2), notei que, por $n=2$ admitir um $q=1$, $d=x_1-x_0$ e os passos possíveis entre $0$ e $255$ produzirem $256$ estados ($S_d = 256 \Rightarrow b_d = 8$), B_AP atinge o custo matemático exato de 16 bits para este tamanho, o que se torna matematicamente equivalente a manter RAW, evidenciando o teto das representações condicionais diretas sem ganhos para sub-blocos pequenos e heterogêneos. Tudo se comportou exatamente segundo a matemática prescrita. Na instrução 23 havia descrição para categorias "COMPRESS/EQUAL_RAW/EXPANDS", mas mantive a impressão alinhada perfeitamente com o layout rígido de saída do bloco do item 26.

## 10. Limitações
- O tamanho fixo de bloco foi ajustado em hardware virtual como `B=4` nesta etapa.
- IDs de modelo e custos de representação de dicionário/global ou os cabeçalhos não estão contabilizados.
- Não há bitstream gerado, apenas quantificação isolada puramente teórica e matemática.
- Em FoR, `k_F=0` é um custo diagnóstico degenerado e `k_F=8` exige futuramente uma convenção como `storedK=k_F-1`, com CONST absorvendo o caso zero.
- Em Delta, `k_D=0` também é diagnóstico degenerado; `k_D=9` continua explicitamente fora do perfil operacional e resulta em `PERFIL_NAO_SUPORTADO`.

## 11. Próxima etapa
Aguardando revisão do Codex antes da Fase 0.7.2.
