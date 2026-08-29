# Revisão Codex da Fase 0.7.1

## 1. Estado Git encontrado

No início da auditoria, o clone interno `sensor-data` estava na branch `fase-0.7.1-simulador-c`, com `HEAD` em `464761f`. O diretório tinha somente `simulador` e `rodar_testes` como artefatos compilados não rastreados. O repositório externo que contém a pasta estava em `master`; ele não foi usado como alvo da auditoria.

## 2. Commit/branch auditados

- Branch original: `fase-0.7.1-simulador-c`
- Commit auditado: `464761f` (`feat(benchmark): implement phase 0.7.1 C cost simulator`)
- Baseline: `c83ec5f` (`Initial commit`)
- Branch de correção: `revisao-fase-0.7.1-codex`, criada diretamente de `464761f`

O commit e os seis arquivos reportados existiam. `git show --stat 464761f` confirmou 499 linhas adicionadas.

## 3. Arquivos revisados

Foram lidos integralmente `Makefile`, `src/main.c`, `src/custos.c`, `src/custos.h`, `tests/testes.c`, `docs/relatorio-fase-0.7.1.md` e `README.md`. Também foi inspecionado o diff completo `c83ec5f..464761f`.

## 4. Compilação

A auditoria inicial executou `make clean && make`, as duas compilações manuais C11 requeridas e builds de revisão com sanitizadores.

- GCC C11, `-Wall -Wextra -Wpedantic`: 0 warnings, 0 errors.
- UBSan isolado: suíte e stream aprovados, sem diagnóstico.
- ASan/UBSan: compilou; a execução combinada não pôde usar LeakSanitizer porque o ambiente está sob `ptrace`. Essa é uma limitação ambiental, não uma falha atribuída ao programa.

Depois das correções, `make clean && make check` recompilou os três executáveis de teste sem warnings e aprovou todas as verificações.

## 5. Auditoria das restrições

### Estado original de `464761f`

- Arrays, matrizes e buffers: não encontrados após busca e inspeção semântica.
- Alocação dinâmica, `struct`, `union`, listas, pilhas, filas e árvores: não encontrados.
- Ponteiros de dados: **FAIL**. `src/main.c` declarava `const char *nome` e `tests/testes.c` declarava `const char *nomeTeste`.
- Subconjunto escalar: **FAIL**. `src/main.c` declarava duas variáveis `double`; `src/custos.c` e `tests/testes.c` usavam o operador ternário, ausente da lista de recursos permitidos.
- O uso de `&x` em `scanf` foi considerado permitido explicitamente pela missão.

### Estado corrigido

Arrays, matrizes, buffers, alocação dinâmica, `struct`, `union`, ponteiros declarados, árvores e ponto flutuante: **PASS**. Os testes adicionais também são exclusivamente escalares e não armazenam blocos.

## 6. Auditoria matemática por modelo

- `bitsUnsigned`: corresponde a `0` para zero e a `floor(log2(v))+1` para valores positivos, incluindo 255, 509 e 510.
- `bitsStates`: corresponde a `ceil(log2(S))` em todos os limites requeridos de 1 a 256. `bitsStates(0)` não é usado como entrada matemática válida.
- RAW: `8n`.
- CONST: 8 bits se e somente se todos os valores existentes são iguais; inclui `n=1`.
- AP-COND: verifica deltas iguais e usa o intervalo condicionado a `x0`; produz 15 bits nos exemplos de quatro símbolos e 16 bits para todo bloco válido com `n=2`.
- FoR: usa mínimo, amplitude e `11+n*k_F`; o caso constante de 11 bits é somente diagnóstico. O futuro framing precisa acomodar `k_F=1..8`, deixando `k_F=0` para CONST.
- Delta: ZigZag foi rederivado com `Z(-255)=509` e `Z(+255)=510`; `k_D=9` retorna `PERFIL_NAO_SUPORTADO`; `k_D=0` é degeneração diagnóstica.
- RLE: conta runs sem armazenamento e usa `R*(8+bitsStates(n))`.
- Change-Mask: conta mudanças e usa `8+(n-1)+8C`.
- `K`: comparações escalares cobrem as disposições `A A B C`, `A B A C`, `A B C A` e `A B C D`.
- PAL2: aplicável se e somente se `K=2`, com `16+bitsStates(2^(n-1)-1)`.
- PAL3E: aplicável se e somente se `K=3`, com a fórmula de Stirling especificada; 24 bits em `n=3` e 27 bits em `n=4`.

Nenhum defeito matemático foi encontrado.

## 7. Testes ouro

Os casos A a M foram rederivados independentemente. A suíte original exercitava 48 asserções e realmente contava/propagava falhas; todas passaram. As regressões acrescentaram os casos ouro e extremos que faltavam, incluindo AP crescente/decrescente, FoR/Delta em `1 2 4 8`, as duas ordens de diferença 255, RLE/MASK/PAL2 em `A A B B` e `A B B B`, e PAL3E com `n=3`.

## 8. Testes de bloco parcial

Foram testados `n=1`, `n=2`, `n=3` e `n=4`. Para `n=1`, `n=2` e `n=3`, todas as funções receberam valores absurdamente distintos nas posições inexistentes; nenhum resultado mudou. O stream `N=10` produziu `4,4,2`, com valores `0..9` consumidos exatamente uma vez. Os streams `N=1,2,3,4,5,7,8,9,10` produziram somas iguais a `N`.

## 9. Teste exaustivo

Um harness independente temporário comparou os nove modelos com oráculos escalares em 65536 blocos `x0..x3` no domínio `0..15`: 786639 verificações, 0 falhas. A regressão versionada percorre os mesmos 65536 blocos, verifica RAW, sentinelas, aplicabilidade de AP/PAL2/PAL3E, custos sempre válidos e seleção nunca pior que RAW, além de testar todos os 65536 pares para AP com `n=2`: 720966 verificações, 0 falhas. Nenhum bloco é armazenado.

## 10. Achados por severidade

### CRÍTICO — alta confiança — recursos proibidos

`src/main.c:4` e `tests/testes.c:8` no commit original declaravam ponteiros `const char *`. `src/main.c:113` e `src/main.c:119` declaravam `double`. A violação era diretamente observável e contrariava o subconjunto acadêmico obrigatório.

### CRÍTICO — alta confiança — operador fora do subconjunto

O commit original usava `?:` três vezes no ZigZag e uma vez no status da suíte. A lista fechada de estruturas de controle permitidas inclui `if/else` e não inclui o operador ternário.

### MÉDIO — alta confiança — status de entrada inválida

`scanf` falhando ao ler `N` retornava status 0. Reprodução inicial: `printf 'abc\n' | ./simulador` terminou com sucesso, embora nenhum stream válido tivesse sido processado.

### MÉDIO — alta confiança — relatório divergente

O relatório original afirmava ausência de ponteiros apesar de duas declarações e defendia `double` como permitido, em conflito direto com a missão. Também não registrava a nuance de framing de `k_F=0..8` e `k_D=0/9`.

Não houve achado ALTO ou BAIXO.

## 11. Correções realizadas

- Substituição de nomes recebidos por ponteiros por IDs inteiros e `switch` com literais.
- Substituição de ponto flutuante por porcentagem inteira em centésimos.
- Substituição de `?:` por `if/else`.
- Retorno de erro quando a leitura de `N` falha.
- Conversão do identificador textual dos testes originais em identificador inteiro, preservando as 48 asserções.
- Inclusão de `tests/testes_adicionais.c` e de `make check`.
- Correção do relatório anterior e documentação da nuance de framing.

## 12. Resultado depois das correções

- Build: PASS, 0 warnings, 0 errors.
- Testes originais: 48 executados, 48 passaram, 0 falharam.
- Testes adicionais: 720966 verificações, 0 falhas.
- Entrada inicial não numérica: status diferente de zero.
- UBSan: PASS.
- Restrições acadêmicas: PASS após inspeção semântica.

## 13. Divergências entre código e relatório anterior

As afirmações `sem ponteiros de dados` e de aceitabilidade de `double` eram falsas frente à especificação e ao código. O número `48/48` era verdadeiro, assim como `N=10 -> 4,4,2`, memória constante, ausência de arrays/alocação/estruturas e os vencedores documentados.

## 14. Riscos restantes

- Os custos FoR/Delta degenerados ainda são diagnósticos; não provam que um framing final representa simultaneamente todos os estados de `k`.
- PAL2/PAL3E continuam somente modelos de custo; não há ranking, unranking, encoder ou decoder.
- A execução de LeakSanitizer permanece não observada neste ambiente sob `ptrace`; UBSan e inspeção não revelaram comportamento indefinido.
- A API matemática pressupõe `1 <= n <= 4` e bytes válidos; essa pré-condição é garantida pelo `main` nesta fase.

## 15. Veredito

**APROVADO COM CORREÇÕES**

Não houve avanço para a Fase 0.7.2.
