# Módulo AMBTC 4×4 (`include/ambtc.h` e `src/ambtc.c`)

Este documento descreve o núcleo do algoritmo **AMBTC (Absolute Moment Block Truncation Coding)** para um único bloco `4×4` em memória, implementado na branch `trabalho-final` conforme a Seção 2.1 do enunciado oficial (`trabalho_final.pdf`).

---

## 1. Como o AMBTC 4×4 funciona (exemplo da Figura 3)

No AMBTC básico, um bloco `4×4` contém 16 pixels de 8 bits (`0` a `255`), percorridos linha por linha da esquerda para a direita e de cima para baixo (`indice = linha * 4 + coluna`, de `0` a `15`).

Usando a matriz exata da **Figura 3** do enunciado:

```text
121  114   56   47
 37  200  247  255
 16    0   12  169
 43    5    7  251
```

1. **Soma e média do bloco:**
   - Soma dos 16 pixels: `121 + 114 + 56 + 47 + 37 + 200 + 247 + 255 + 16 + 0 + 12 + 169 + 43 + 5 + 7 + 251 = 1580`.
   - Média exata: `1580 / 16 = 98,75`.
2. **Classificação em dois grupos (`pixel >= média`):**
   - Grupo alto (`bit 1`, pixels `>= 98,75`): `121, 114, 200, 247, 255, 169, 251` (7 pixels, soma `1357`).
   - Grupo baixo (`bit 0`, pixels `< 98,75`): `56, 47, 37, 16, 0, 12, 43, 5, 7` (9 pixels, soma `223`).
3. **Cálculo dos tons representativos (`a` e `b`):**
   - Tom alto `a = round(1357 / 7) = round(193,857...) = 194`.
   - Tom baixo `b = round(223 / 9) = round(24,777...) = 25`.
4. **Mapa de 16 bits `P`:**
   ```text
   1 1 0 0  -> 0xC
   0 1 1 1  -> 0x7
   0 0 0 1  -> 0x1
   0 0 0 1  -> 0x1
   ```
   Com o primeiro pixel no bit 15 e o último no bit 0, o mapa é `0xC711`.
5. **Bloco reconstruído (usando apenas `a = 194`, `b = 25` e `mapa = 0xC711`):**
   ```text
   194  194   25   25
    25  194  194  194
    25   25   25  194
    25   25   25  194
   ```

---

## 2. Cálculo inteiro da média, dos grupos e dos tons

Para evitar imprecisão ou dependência de ponto flutuante:

- **Classificação sem arredondar a média:** a condição `pixel >= soma / 16` é matematicamente equivalente a:
  ```c
  16 * pixel >= soma
  ```
  Como o maior pixel vale `255`, a soma máxima é `16 * 255 = 4080` e o produto máximo é `16 * 255 = 4080`. Ambos cabem com folga em `uint32_t`, sem risco de overflow.
- **Arredondamento dos tons ao inteiro mais próximo:** para um grupo não vazio com soma `S` e quantidade `q`, o código calcula:
  ```c
  (uint8_t)((S + (q / 2U)) / q)
  ```
  - Quando a parte fracionária é menor que `0,5`, o resultado arredonda para baixo.
  - Quando é maior que `0,5`, arredonda para cima.
  - Em **empate exato em `0,5`** (resto `r == q / 2` com `q` par), o resultado **arredonda para cima**.
  - Como `S <= 255 * q`, o quociente nunca ultrapassa `255` e `S + q / 2 <= 4088`, sem overflow.
- **Invariante dos tons:** em blocos não uniformes, todo pixel do grupo alto é maior que todo pixel do grupo baixo, garantindo `tom_alto >= tom_baixo` (e na prática `tom_alto > tom_baixo`). Em blocos uniformes, `tom_alto == tom_baixo`.

---

## 3. Correspondência entre cada posição do mapa e os pixels

O mapa é armazenado como 16 bits reais em um `uint16_t`, manipulados pelos operadores bit a bit da linguagem C (`<<`, `>>`, `&`, `|`):

- O pixel de índice `i` (`0` a `15`, onde `i = linha * 4 + coluna`) corresponde ao bit `15 - i` do campo `mapa`.
- Índice `0` (linha 0, coluna 0) → bit `15` (máscara `0x8000`).
- Índice `15` (linha 3, coluna 3) → bit `0` (máscara `0x0001`).

Na Figura 3:

| Linha | Índices | Pixels | Comparação (`16 * p >= 1580`) | Bits | Posições no `uint16_t` | Nibble hex |
|---|---|---|---|---|---|---|
| 0 | `0..3` | `121, 114, 56, 47` | `V, V, F, F` | `1100` | bits `15..12` | `0xC` |
| 1 | `4..7` | `37, 200, 247, 255` | `F, V, V, V` | `0111` | bits `11..8` | `0x7` |
| 2 | `8..11` | `16, 0, 12, 169` | `F, F, F, V` | `0001` | bits `7..4` | `0x1` |
| 3 | `12..15` | `43, 5, 7, 251` | `F, F, F, V` | `0001` | bits `3..0` | `0x1` |

Combinando os quatro nibbles em ordem: **`0xC711`**.

---

## 4. Por que o caso uniforme não causa divisão por zero

Em um bloco totalmente uniforme com valor constante `v`:

- `soma = 16 * v`, logo todos os 16 pixels satisfazem `16 * v >= 16 * v`.
- Todos os pixels recebem bit `1` (`mapa = 0xFFFF`), resultando em `quantidade_altos = 16` e `quantidade_baixos = 0`.
- Antes de calcular as médias dos grupos, `ambtc_codificar_bloco_4x4` verifica `if (quantidade_baixos == 0U)`: nesse ramo, atribui diretamente `tom_alto = pixels[0]` e `tom_baixo = pixels[0]`, sem jamais dividir por `quantidade_baixos`.
- Pela propriedade da média aritmética, em qualquer bloco não vazio ao menos um pixel é `>= média`, de modo que `quantidade_altos` é sempre pelo menos `1` e nunca ocorre divisão por zero no grupo alto.

---

## 5. Reconstrução do bloco e interface do módulo

### Tipos e funções (`include/ambtc.h`)

```c
#define AMBTC_LADO_BLOCO_4X4 4U
#define AMBTC_PIXELS_BLOCO_4X4 16U

typedef enum {
    AMBTC_OK = 0,
    AMBTC_ERR_ARGUMENTO,
    AMBTC_ERR_INDICE
} AmbtcErro;

typedef struct {
    uint8_t tom_alto;
    uint8_t tom_baixo;
    uint16_t mapa;
} BlocoAMBTC4x4;
```

| Função | Responsabilidade |
|---|---|
| `ambtc_codificar_bloco_4x4(pixels, &bloco)` | Codifica 16 pixels `uint8_t` pelo corte clássico pela média (A0/A1) em `BlocoAMBTC4x4` (`tom_alto`, `tom_baixo`, `mapa`). Rejeita ponteiros nulos com `AMBTC_ERR_ARGUMENTO`. |
| `ambtc_codificar_bloco_4x4_otimo(pixels, &bloco)` | Codifica 16 pixels `uint8_t` pela estratégia **A2** (corte ótimo de menor erro SSE inteiro), mantendo representação canônica compatível com o formato A1. |
| `ambtc_calcular_sse_bloco_4x4(pixels, &bloco, &sse)` | Calcula o SSE inteiro (`uint32_t`) entre os 16 pixels originais e a reconstrução do `BlocoAMBTC4x4`. |
| `ambtc_decodificar_bloco_4x4(&bloco, pixels_saida)` | Percorre os índices `0..15`, lê o bit `15 - i` do `mapa` via `>>` e `&` e grava `bloco->tom_alto` se o bit for `1` ou `bloco->tom_baixo` se for `0`. |
| `ambtc_obter_bit_mapa_4x4(mapa, indice, &bit)` | Extrai o bit (`0` ou `1`) do pixel `indice` (`0..15`). Retorna `AMBTC_ERR_ARGUMENTO` se `bit == NULL` ou `AMBTC_ERR_INDICE` se `indice >= 16`. |
| `ambtc_mensagem_erro(erro)` | Devolve a descrição textual em português do código `AmbtcErro`. |

---

## 5.1 Estratégia A2 — Corte ótimo de menor erro (Fase 4.1)

A estratégia **A2** (`ambtc_codificar_bloco_4x4_otimo`) altera apenas a escolha de tons e mapa no **encoder**; o formato binário gravado em disco continua sendo o **A1 (versão 2)** e o **mesmo `decoder`** reconstrói arquivos A1 e A2 sem opção externa.

- **Bloco uniforme:** detecta diretamente que os 16 pixels são iguais, retorna `tom_alto = tom_baixo = pixels[0]`, `mapa = 0xFFFF`, `SSE = 0` e serialização A1 de `16` bits.
- **Bloco não uniforme:**
  1. Inicializa o melhor candidato com `ambtc_codificar_bloco_4x4` (corte clássico pela média) e seu `SSE` inteiro real.
  2. Ordena uma cópia local dos 16 pixels sem perder a ordem espacial original.
  3. Percorre os cortes `k = 1..15` avaliando somente divisões entre intensidades distintas (`ordenado[k - 1] < ordenado[k]`).
  4. Calcula os tons inteiros de cada grupo com a mesma regra do núcleo (`(soma + quantidade / 2) / quantidade`, empate `.5` para cima) e o SSE exato em `uint32_t`:
     ```c
     SSE_grupo = (Q + n * c * c) - (2 * c * S)
     ```
     onde `Q + n * c * c <= 2.080.800` e `Q + n * c * c >= 2 * c * S` sempre, evitando overflow e subtração negativa em inteiros sem sinal.
  5. **Política de desempate (melhoria estrita `<`):** substitui o melhor candidato apenas quando `SSE_candidato < melhor_SSE`. Empate com A1 preserva o candidato A1; empates entre cortes melhores que A1 preservam o menor `k` avaliado.
  6. **Mapa espacial:** quando um corte `k` vence, reconstrói o mapa na ordem espacial original marcando bit `1` (posição `15 - indice`) para `pixels[indice] >= ordenado[k]` e bit `0` caso contrário.
- **Precondição de `maxval`:** a API de bloco não recebe `maxval`; a validação `0 <= pixels[i] <= maxval` cabe à camada de imagem (`a1_codificar_imagem_corte_otimo`). Como os tons são médias arredondadas de subconjuntos não vazios de `pixels`, eles sempre permanecem em `[min(pixels), max(pixels)] <= maxval`.
- **Igualdade de tamanho A1 × A2 (sob este contrato):** blocos originais uniformes geram `16` bits e blocos originais não uniformes garantem `tom_baixo <= ordenado[k - 1] < ordenado[k] <= tom_alto` (`31` bits canônicos) em ambos os métodos; logo `bytes_A2 == bytes_A1` para a mesma imagem válida, embora os bytes do conteúdo mudem. Essa propriedade vale especificamente para este contrato A1+A2 e não deve ser generalizada para modos futuros.
- **Exemplo da Figura 3:** A1 obtém `a = 194`, `b = 25`, `mapa = 0xC711`, `SSE = 25.681`; A2 escolhe `k = 11` (`a = 224`, `b = 42`, `mapa = 0x0711`, `SSE = 23.426`, payload A1 isolado `2A E0 0E 22` com 1 bit zero de padding).

**Propriedade dos dados e precondições:** o módulo não usa variáveis globais nem alocação dinâmica; todos os vetores e structs pertencem ao chamador. Em C, parâmetros de vetor decaem para ponteiro: as funções validam `NULL`, mas é precondição do chamador fornecer buffers com ao menos `16` bytes válidos (`AMBTC_PIXELS_BLOCO_4X4`). Em chamadas com argumentos inválidos, os dados existentes não são corrompidos.

**Taxa teórica por bloco:** cada bloco `4×4` básico gera `8 + 8 + 16 = 32` bits, ou seja, `2,0` bpp **antes do cabeçalho**. Como as categorias da competição avaliam o tamanho integral do arquivo comprimido por imagem, o cabeçalho faz o AMBTC básico puro ultrapassar ligeiramente o teto de `2,0` bpp da Categoria A.

---

## 6. Compilação, testes e resultados reais

Ambiente testado: Linux com `gcc (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0`.

| Comando | O que executa | Resultado observado |
|---|---|---|
| `make check-ambtc` | Compilação separada (`build/ambtc.o`, `build/test_ambtc.o`), linkedição (`build/test_ambtc`) com `-Wall -Wextra -pedantic -std=c11` e execução de `tests/test_ambtc.c`. | `TESTE;MODULO=AMBTC;VERIFICACOES=119;FALHAS=0` (0 avisos) |
| `make -B check` | Recompilação limpa e regressão completa das suítes `bitstream`, `pgm` e `ambtc`. | `BITSTREAM: 202/0`, `PGM: 87/0`, `AMBTC: 119/0` (0 avisos) |
| `gcc -Wall -Wextra -pedantic -std=c11 -Wconversion -Wsign-conversion -Wshadow -Werror -Iinclude -c src/ambtc.c ...` | Compilação separada estrita contra conversões implícitas, sinais e sombreamento. | `TESTE;MODULO=AMBTC;VERIFICACOES=119;FALHAS=0` (0 avisos) |
| `gcc -Wall -Wextra -pedantic -std=c11 -Wconversion -Wsign-conversion -Wshadow -Werror -g -fsanitize=address,undefined -Iinclude src/ambtc.c tests/test_ambtc.c -o build/test_ambtc_san && ./build/test_ambtc_san` | Execução com AddressSanitizer e UndefinedBehaviorSanitizer. | `TESTE;MODULO=AMBTC;VERIFICACOES=119;FALHAS=0` (0 avisos, 0 erros) |

Casos determinísticos verificados em [`tests/test_ambtc.c`](../tests/test_ambtc.c):
1. Figura 3 completa (soma `1580`, grupos de 7 e 9 pixels, `a = 194`, `b = 25`, correspondência independente dos 16 bits com `0xC711`, checagem bit a bit e decodificação independente a partir de struct manual).
2. Blocos uniformes (`0`, `42`, `128`, `255`): tons iguais ao valor constante, `mapa = 0xFFFF`, sem divisão por zero e reconstrução exata.
3. Bloco com exatamente dois tons (`200` e `40`): `mapa = 0xA5C3` e reconstrução sem perdas.
4. Pixels exatamente iguais à média (`20` numa matriz de média `20`): atribuídos ao grupo alto (`bit 1`).
5. Bloco com apenas 1 pixel no grupo alto (`0x0001`, provando ausência de truncamento da média `10,0625`) e bloco com apenas 1 pixel no grupo baixo (`0x7FFF`).
6. Arredondamento: empates exatos em `0,5` (divisores 2, 8 e 14 arredondando para cima) e vizinhos abaixo/acima de `0,5` (`0,375`, `0,428`, `0,444`, `0,555`, `0,571`, `0,625`).
7. Valores extremos com `0` e `255` (incluindo soma `4079` em `15×255 + 254` e produto `4080`), confirmando ausência de overflow.
8. Argumentos inválidos (`NULL`, índices `16` e `99`, preservação dos buffers de saída em erro e mensagens de erro).
9. Independência ao codificar e decodificar blocos diferentes em sequência e fora de ordem.

---

## 7. Escopo futuro e preparo para a apresentação

- **Fora do escopo desta etapa:** cabeçalho e serialização do arquivo comprimido da imagem completa, particionamento de imagens inteiras, executáveis (`encoder`, `decoder`, `avaliador`), métricas (`MSE`, `PSNR`, `bpp`, `resultados.csv`) e melhorias futuras (limiar de menor erro, quantização de tons, blocos adaptativos e filtro aprendido por imagem). Nenhum ganho de PSNR ou bpp dessas melhorias deve ser assumido sem medições reais após a implementação completa.
- **Cabeçalhos e apresentação (§6 do PDF):** os arquivos `include/ambtc.h`, `src/ambtc.c` e `tests/test_ambtc.c` trazem os nomes da equipe com `Matricula: [PREENCHER]` e comentários de desenvolvimento em português. Antes da apresentação (`main`), preencher todas as matrículas e remover os comentários do corpo mantendo apenas o cabeçalho de identificação obrigatório.
