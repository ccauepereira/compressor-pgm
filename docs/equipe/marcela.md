# Marcela — AMBTC e encoder

> Antes de começar qualquer tarefa ou abrir uma sessão com IA, leia o [SKILL.md](SKILL.md). Depois, consulte o documento do desafio e os arquivos relacionados à tarefa.

Enunciado resumido no [documento do desafio](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/desafio.md). Consulte também a [arquitetura](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/arquitetura.md) (contratos A0 em §3.1 e A1 em §3.2), a [documentação técnica do núcleo AMBTC](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/ambtc.md), a [documentação do bitstream](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/bitstream.md), a [documentação do PGM](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/pgm.md), o [guia do Cauê](caue.md) (inclui a [proposta do volante](caue.md#proposta-de-cauê-ambtc-com-volante-de-taxadistorção)), o [guia do Bruno](bruno.md) e o [README](../../README.md).

Minha frente é **AMBTC e encoder**: entender, testar e conseguir explicar como cada bloco 4×4 vira tons e mapa, como esses dados são gravados nos formatos **A0** (referência) e **A1** ("bit fantasma") e como o [`encoder`](../../apps/encoder.c) escolhe o formato e grava o arquivo. O código já existe em [`include/ambtc.h`](../../include/ambtc/ambtc.h) / [`src/ambtc.c`](../../src/ambtc/ambtc.c), [`include/formato_a0.h`](https://github.com/ccauepereira/sensor-data/blob/bc5fce0/include/formato_a0.h) / [`src/formato_a0.c`](https://github.com/ccauepereira/sensor-data/blob/bc5fce0/src/formato_a0.c), [`include/formato_a1.h`](https://github.com/ccauepereira/sensor-data/blob/bc5fce0/include/formato_a1.h) / [`src/formato_a1.c`](https://github.com/ccauepereira/sensor-data/blob/bc5fce0/src/formato_a1.c) e [`apps/encoder.c`](../../apps/encoder.c), com as suítes [`tests/test_ambtc.c`](../../tests/test_ambtc.c), [`tests/test_a0.c`](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/experimentos/testes_legados/test_a0.c) e [`tests/test_a1.c`](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/experimentos/testes_legados/test_a1.c). Este guia não altera código: ele explica o que está lá e registra o que eu verifiquei.

> Os números de linha abaixo foram conferidos no commit `a14377b` (branch `trabalho-final`). Se o código mudar, confira de novo com `grep -n`.

## 1. O AMBTC (A0), o formato binário e o bit fantasma (A1)

### Passo a passo matemático de um bloco 4×4

O bloco tem `m = 16` pixels `x₀ … x₁₅`, lidos em ordem de linhas (`i = 4 × linha + coluna`).

1. **Média:** `x̄ = (x₀ + … + x₁₅) / 16`. O código não divide: guarda a soma `S` (máximo `16 × 255 = 4080`, cabe em `uint32_t`).
2. **Mapa de bits `P`:** `Pᵢ = 1` se `xᵢ ≥ x̄`, senão `Pᵢ = 0`. Em inteiros: `16 × xᵢ ≥ S`. O pixel igual à média vai para o grupo **1**.
3. **Contagens:** `q` = quantidade de bits 1; `m − q` = quantidade de bits 0.
4. **Tons:** `a` = média dos pixels com bit 1 (tom alto) e `b` = média dos pixels com bit 0 (tom baixo), arredondadas ao inteiro mais próximo. Em inteiros: `(soma + q/2) / q`. O empate exato em `0,5` sobe (ex.: `21/2 = 10,5 → (21 + 1)/2 = 11`).
5. **Caso uniforme (`q = m`):** se todos os pixels são iguais, todos satisfazem `16 × x ≥ S` com igualdade. Então `q = 16`, `m − q = 0` e não há média do grupo 0 para calcular. O código testa `quantidade_baixos == 0` e usa `a = b = x₀`, com `P = 0xFFFF`, **sem dividir por zero**. O grupo 1 nunca fica vazio, porque o maior pixel é sempre `≥` média.
6. **Reconstrução:** para cada `i`, o decoder grava `a` se `Pᵢ = 1` e `b` se `Pᵢ = 0`.

### Exemplo 4×4 do enunciado (Figura 3), conferido à mão

```text
121  114   56   47
 37  200  247  255
 16    0   12  169
 43    5    7  251
```

| Passo | Conta | Resultado |
|---|---|---|
| Soma | `338 + 739 + 197 + 306` (somas das linhas) | `S = 1580` |
| Média | `1580 / 16` | `98,75` |
| Grupo 1 (`16x ≥ 1580`) | `121, 114, 200, 247, 255, 169, 251` | `q = 7`, soma `1357` |
| Grupo 0 | `56, 47, 37, 16, 0, 12, 43, 5, 7` | `m − q = 9`, soma `223` |
| Tom alto | `(1357 + 3) / 7 = 1360 / 7` | `a = 194` (`0xC2`) |
| Tom baixo | `(223 + 4) / 9 = 227 / 9` | `b = 25` (`0x19`) |
| Mapa | linhas `1100 0111 0001 0001` | `P = 0xC711` |

**Em A0** o bloco ocupa 4 bytes, MSB primeiro: `a`, `b`, byte alto do mapa, byte baixo do mapa → **`C2 19 C7 11`** (32 bits).

**Em A1** o mesmo bloco fica assim:

1. O pixel 0 tem bit 1 no mapa A0, então ele usa `a`. O primeiro tom gravado é `t0 = a = 194` e o segundo é `t1 = b = 25`.
2. Sobram os 15 bits dos pixels 1..15: `100 0111 0001 0001`. Em A1, bit 0 escolhe `t0` e bit 1 escolhe `t1`. Como `t0 = a`, os bits precisam ser **invertidos**: `011 1000 1110 1110` = `map15 = 0x38EE`.
3. Grava `C2`, `19` e os 15 bits: `C2 19 0111 0001 1101 110` → **31 bits**. Isolado, o bloco recebe 1 bit zero de preenchimento e vira **`C2 19 71 DC`** (o `C` final de `DC` é `110` + o `0` do padding).

O decoder faz o caminho inverso e reconstrói **os mesmos 16 pixels** da Figura 3(c). A1 muda só a forma de gravar; os tons e o mapa vêm do mesmo núcleo AMBTC.

### Regra do bit fantasma

| Tipo de bloco | O que A1 grava | Bits | A0 |
|---|---|---:|---:|
| Um tom (`a == b`) | `t0 = a`, `t1 = b`, **sem mapa** | 16 | 32 |
| Dois tons (`a != b`) | `t0` = tom do pixel 0, `t1` = o outro, `map15` dos pixels 1..15 | 31 | 32 |

- **Por que dá para economizar 1 bit:** trocar `a` com `b` e inverter o mapa reconstrói a mesma imagem. A1 fixa uma convenção — o primeiro tom gravado é sempre o do pixel 0 —, então o bit do pixel 0 não precisa ser gravado. Por isso `t0 < t1` também é válido em A1.
- **Como o decoder sabe qual caso é:** se `t0 == t1`, não lê mapa (16 bits); se forem diferentes, lê mais 15 bits.
- **Regra canônica:** com `t0 != t1`, `map15 = 0` é rejeitado (o `t1` não seria usado; o bloco deveria ser o de 16 bits). `map15 = 0x7FFF` é válido.
- **Sem alinhamento entre blocos:** os blocos são escritos em sequência contínua de bits. Só o último byte do arquivo recebe de 0 a 7 bits zero.

### Por que A0 estoura 2,0 bpp e o que A1 muda

`bpp = 8 × bytes_do_arquivo / (L × L)`. Em A0, cada bloco de 16 pixels ocupa 32 bits, ou seja, **2,0 bpp só de blocos**. O cabeçalho soma 2 bytes (3 se `maxval ≠ 255`), e qualquer byte extra já passa do teto de 2,0 bpp da categoria A. Contas do formato:

| Lado | Blocos `(L/4)²` | A0 (B) | Teto A `L²/4` (B) | A1 pior caso: todos de 2 tons (B) | A1 melhor caso: todos de 1 tom (B) | Teto B `L²/8` (B) |
|---:|---:|---:|---:|---:|---:|---:|
| 128 | 1.024 | 4.098 | 4.096 | 2 + ⌈31.744/8⌉ = 3.970 | 2 + 2.048 = 2.050 | 2.048 |
| 256 | 4.096 | 16.386 | 16.384 | 2 + 15.872 = 15.874 | 2 + 8.192 = 8.194 | 8.192 |
| 512 | 16.384 | 65.538 | 65.536 | 2 + 63.488 = 63.490 | 2 + 32.768 = 32.770 | 32.768 |
| 1024 | 65.536 | 262.146 | 262.144 | 2 + 253.952 = 253.954 | 2 + 131.072 = 131.074 | 131.072 |

Leitura (calculada à mão, **ainda não medida nas 39 imagens**):

- A0 sempre passa do teto A pelos bytes do cabeçalho. A linha de base registrada em [`experimentos/a0/resumo.txt`](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/experimentos/a0/resumo.txt) confirma `0/39` em A e B, com bpp máximo `2,000244` nas 256×256.
- A1 fica **abaixo do teto A em qualquer imagem de lado válido**, mesmo no pior caso (≈ `1,9375` bpp mais o cabeçalho; com `maxval` explícito, soma 1 byte e continua abaixo).
- A1 **nunca** entra na categoria B: mesmo se todos os blocos forem de um tom, gasta exatamente `1,0` bpp nos blocos, mais o cabeçalho.
- Como A1 reconstrói os mesmos pixels de A0, o MSE e o PSNR devem ser **iguais** aos de A0 imagem por imagem. Isso é o que o lote precisa confirmar.

### Validação de dimensões no encoder

O encoder só aceita imagens **quadradas** de lado **128, 256, 512 ou 1024**. Quem decide é `pgm_dimensoes_trabalho` ([`src/pgm.c`, linha 324](../../src/imagem/pgm.c#L324-L330)), módulo do Bruno, chamada pelo [`encoder`](../../apps/encoder.c#L81-L88) logo depois de ler o PGM:

```text
Erro: dimensoes 256x512 fora do padrao do trabalho (apenas quadradas 128, 256, 512 ou 1024).
```

A lista é fechada porque o cabeçalho guarda o lado em **2 bits** (`lado_para_codigo`, [`formato_a0.c`, linha 23](https://github.com/ccauepereira/sensor-data/blob/bc5fce0/src/formato_a0.c#L23-L40)). Por isso `64×64` e `2048×2048` também são recusados, mesmo sendo potências de 2. O núcleo AMBTC em si só conhece blocos 4×4; ele não valida a imagem.

## 2. Como o código da minha frente funciona hoje

### Structs e códigos de erro

| Tipo | Onde | Campos / valores |
|---|---|---|
| `BlocoAMBTC4x4` | [`ambtc.h`, 51–55](../../include/ambtc/ambtc.h#L51-L55) | `uint8_t tom_alto` (`a`), `uint8_t tom_baixo` (`b`), `uint16_t mapa` (pixel 0 no bit 15) |
| `AmbtcErro` | [`ambtc.h`, 45–49](../../include/ambtc/ambtc.h#L45-L49) | `AMBTC_OK`, `AMBTC_ERR_ARGUMENTO`, `AMBTC_ERR_INDICE` |
| `CabecalhoA0` | [`formato_a0.h`, 70–75](https://github.com/ccauepereira/sensor-data/blob/bc5fce0/include/formato_a0.h#L70-L75) | `lado_imagem`, `lado_bloco`, `maxval`, `maxval_explicito` |
| `A0Erro` | [`formato_a0.h`, 52–68](https://github.com/ccauepereira/sensor-data/blob/bc5fce0/include/formato_a0.h#L52-L68) | `A0_OK`, `ARGUMENTO`, `ASSINATURA`, `VERSAO`, `BLOCO_NAO_SUPORTADO`, `MAXVAL`, `DIMENSOES`, `CABECALHO_TRUNCADO`, `PAYLOAD_TRUNCADO`, `TOM_FORA_FAIXA`, `ORDEM_TONS`, `MAPA_NAO_CANONICO`, `BYTES_EXTRAS`, `IO`, `MEMORIA` (todos com prefixo `A0_ERR_`) |
| `CabecalhoA1` | [`formato_a1.h`, 83–89](https://github.com/ccauepereira/sensor-data/blob/bc5fce0/include/formato_a1.h#L83-L89) | `versao`, `lado_imagem`, `lado_bloco`, `maxval`, `maxval_explicito` |
| `BlocoA1` | [`formato_a1.h`, 91–95](https://github.com/ccauepereira/sensor-data/blob/bc5fce0/include/formato_a1.h#L91-L95) | `tom_inicial` (`t0`), `tom_secundario` (`t1`), `mapa_15` |
| `A1Erro` | [`formato_a1.h`, 64–81](https://github.com/ccauepereira/sensor-data/blob/bc5fce0/include/formato_a1.h#L64-L81) | os mesmos de A0 com prefixo `A1_ERR_`, mais `A1_ERR_PADDING` (bit 1 no preenchimento final) |

Constantes úteis: `AMBTC_PIXELS_BLOCO_4X4 = 16` ([`ambtc.h`, 23](../../include/ambtc/ambtc.h#L22-L23)); `A0_ASSINATURA = 0xAB`, `A0_VERSAO = 1`, `A0_BYTES_POR_BLOCO = 4` ([`formato_a0.h`, 27–32](https://github.com/ccauepereira/sensor-data/blob/bc5fce0/include/formato_a0.h#L27-L32)); `A1_VERSAO = 2`, `A1_BITS_MAPA = 15`, `A1_BITS_BLOCO_UNIFORME = 16`, `A1_BITS_BLOCO_DOIS_TONS = 31` ([`formato_a1.h`, 29–37](https://github.com/ccauepereira/sensor-data/blob/bc5fce0/include/formato_a1.h#L29-L37)).

### Núcleo AMBTC, função por função ([`src/ambtc.c`](../../src/ambtc/ambtc.c))

| Função (linha) | O que faz |
|---|---|
| `somar_pixels_bloco_4x4` (18) | Soma os 16 pixels em `uint32_t`. |
| `arredondar_media_inteira` (34) | `(soma + quantidade/2) / quantidade`: arredonda ao mais próximo, empate sobe. |
| `mascara_bit_posicao_4x4` (39) | Converte o índice `0..15` na máscara `1 << (15 − i)`. |
| `ambtc_codificar_bloco_4x4` (44) | Valida `NULL`, soma, classifica com `pixel * 16 >= soma` (linha 65), monta o mapa com `\|` e trata o bloco uniforme (linhas 76–78) antes de qualquer divisão. |
| `ambtc_obter_bit_mapa_4x4` (90) | Devolve o bit `(mapa >> (15 − i)) & 1`; `AMBTC_ERR_INDICE` se `i ≥ 16`. |
| `ambtc_decodificar_bloco_4x4` (109) | Para cada `i`, grava `tom_alto` se o bit é 1 e `tom_baixo` se é 0. |
| `ambtc_mensagem_erro` (126) | Texto de cada `AmbtcErro`. |

O núcleo não usa `FILE *`, não aloca memória e não tem variáveis globais. Os buffers de 16 pixels pertencem a quem chama.

### Formato A0, função por função ([`src/formato_a0.c`](https://github.com/ccauepereira/sensor-data/blob/bc5fce0/src/formato_a0.c))

| Função (linha) | O que faz | Erros principais |
|---|---|---|
| `lado_para_codigo` / `codigo_para_lado` (23 / 42) | Tabela `128↔0`, `256↔1`, `512↔2`, `1024↔3`. | — |
| `extrair_bloco_4x4` / `gravar_bloco_4x4` (87 / 102) | Copiam 16 pixels entre a imagem (passo = largura) e o vetor do bloco. | — |
| `a0_quantidade_blocos` (117) | `(L/4)²` em `size_t` (1024×1024 tem 65.536 blocos, mais que `UINT16_MAX`). | devolve 0 se o lado é inválido |
| `a0_escrever_cabecalho` (133) | Grava `AB` e o byte de controle `versão(3) lado(2) bloco(2) flag(1)` (linhas 162–178); grava `maxval` se `maxval ≠ 255`. | `DIMENSOES`, `BLOCO_NAO_SUPORTADO`, `MAXVAL` |
| `a0_ler_cabecalho` (190) | Lê assinatura, confere a versão **antes** dos outros campos, lê lado, bloco e `maxval`. | `ASSINATURA`, `VERSAO`, `CABECALHO_TRUNCADO` |
| `a0_validar_bloco` (262) | `0 ≤ b ≤ a ≤ maxval`; `a == b` exige `mapa == 0xFFFF`; `a > b` proíbe `0x0000` e `0xFFFF` (linhas 277–285). | `TOM_FORA_FAIXA`, `ORDEM_TONS`, `MAPA_NAO_CANONICO` |
| `a0_escrever_bloco` (290) | Valida e grava `a`, `b` e 16 bits de mapa (linhas 305–317). | os de validação, `IO` |
| `a0_ler_bloco` (322) | Lê 4 bytes e valida. | `PAYLOAD_TRUNCADO` |
| `a0_codificar_imagem` (360) | Confere dimensões e amostras, grava o cabeçalho e percorre os blocos (laço nas linhas 405–420) chamando o núcleo e `a0_escrever_bloco`; fecha com `finalizar_escritor`. | `DIMENSOES`, `TOM_FORA_FAIXA` |
| `a0_decodificar_imagem` (430) | Lê tudo em memória nova e exige fim de arquivo logo após o último bloco (linhas 488–493). | `BYTES_EXTRAS`, `MEMORIA` |
| `a0_caminhos_textualmente_iguais` (499) | `strcmp` entre entrada e saída. | — |
| `a0_abrir_temporario` (506) | Cria `<destino>.<sufixo>_<n>` com `fopen(..., "wbx")`, até 1000 tentativas (`A0_MAX_TENTATIVAS_TEMP`, linha 21). | `IO`, `MEMORIA` |
| `a0_publicar_temporario` (560) | Reserva o destino com `"wbx"` (falha se ele já existe) e faz `rename` do temporário; em erro, remove os dois. | `IO` |
| `a0_mensagem_erro` (583) | Texto de cada `A0Erro`. | — |

### Formato A1, função por função ([`src/formato_a1.c`](https://github.com/ccauepereira/sensor-data/blob/bc5fce0/src/formato_a1.c))

| Função (linha) | O que faz |
|---|---|
| `mapear_erro_a0` (86) | Traduz `A0Erro` em `A1Erro` (usado quando A1 reaproveita funções de A0). |
| `ler_cabecalho_interno` (153) | Igual ao de A0, mas aceita versão 2 e, se `aceitar_a0`, também a versão 1 (linha 182). |
| `a1_escrever_cabecalho` (228) | Grava `AB` e o byte de controle com versão `010`. |
| `a1_ler_cabecalho` / `a1_ler_cabecalho_auto` (288 / 292) | Só A1 / A0 ou A1. |
| `a1_validar_bloco` (296) | Tons `≤ maxval`; `map15 ≤ 0x7FFF`; `t0 == t1` exige `map15 == 0`; `t0 != t1` proíbe `map15 == 0`. |
| `a1_converter_de_ambtc` (327) | Valida a origem com `a0_validar_bloco` (linha 339). Tons iguais → 16 bits (345–351). Senão olha o bit 15: se 1, `t0 = a`, `t1 = b` e `map15 = (mapa ^ 0x7FFF) & 0x7FFF`; se 0, `t0 = b`, `t1 = a` e `map15 = mapa & 0x7FFF` (353–366). |
| `a1_converter_para_ambtc` (376) | Caminho inverso: se `t0 > t1`, `mapa = 0x8000 \| (map15 ^ 0x7FFF)`; se `t0 < t1`, `mapa = map15`. Assim o decoder reutiliza `ambtc_decodificar_bloco_4x4`. |
| `a1_escrever_bloco` (418) | Converte e grava `t0`, `t1` e, só se forem diferentes, os 15 bits (443–449). |
| `a1_ler_bloco` (454) | Lê `t0`, `t1`, confere `maxval` (478–481), lê 15 bits se diferentes e converte. |
| `a1_codificar_imagem` (502) | Mesmas validações de A0, cabeçalho versão 2 e laço dos blocos em fluxo contínuo (comentário na linha 548). |
| `decodificar_imagem_interna` (574) | Despacho por versão: `a0_ler_bloco` (v1) ou `a1_ler_bloco` (v2), linhas 623–627; no fim, `finalizar_leitor(..., true)` exige padding zero e EOF (642–647). |
| `a1_decodificar_imagem` / `a1_decodificar_imagem_auto` (656 / 660) | Só A1 / A0 ou A1 (é a que o `decoder` usa). |
| `a1_mensagem_erro` (666) | Texto de cada `A1Erro`. |

`lado_para_codigo`, `extrair_bloco_4x4` e `gravar_bloco_4x4` são cópias `static` das de A0 (linhas 19, 123 e 138), para não alterar o módulo A0.

### Como o cabeçalho diferencia A0 e A1

| Lado | A0 (versão 1) | A1 (versão 2) | A1 com `maxval = 180` |
|---|---|---|---|
| 128 | `AB 20` | `AB 40` | `AB 41 B4` |
| 256 | `AB 28` | `AB 48` | `AB 49 B4` |
| 512 | `AB 30` | `AB 50` | `AB 51 B4` |
| 1024 | `AB 38` | `AB 58` | `AB 59 B4` |

Exemplo: 512×512 em A1 = `010 10 00 0` = `0101 0000` = `0x50`.

### `apps/encoder.c`, passo a passo ([`apps/encoder.c`](../../apps/encoder.c))

| Linhas | O que acontece |
|---|---|
| 24 | `imprimir_uso`: `Uso: ./encoder <entrada.pgm> <saida.bin> [--formato a0\|a1]`. |
| 39–42 | Aceita só 3 ou 5 argumentos. |
| 47–62 | `--formato a0` (padrão) ou `--formato a1`; qualquer outro valor é erro. |
| 64–71 | Recusa caminhos vazios e entrada igual à saída (`a0_caminhos_textualmente_iguais`). |
| 74–79 | `pgm_ler` valida a entrada inteira **antes** de criar qualquer arquivo. |
| 81–88 | `pgm_dimensoes_trabalho`: recusa lados fora de 128/256/512/1024. |
| 91–100 | `a0_abrir_temporario` com sufixo `a1_enc_tmp` ou `a0_enc_tmp`. |
| 102–112 | Chama `a1_codificar_imagem` ou `a0_codificar_imagem`. |
| 115–125 | Fecha o temporário; em qualquer erro, remove o temporário e sai com código 1. |
| 127–133 | `a0_publicar_temporario`: só publica se o destino ainda não existe. |

### Detalhes para saber explicar na apresentação

1. **Ordem dos bits MSB → LSB.** No mapa, o pixel 0 é o bit 15 (`0x8000`) e o pixel 15 é o bit 0 (`0x0001`). No arquivo, o [bitstream](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/bitstream.md) escreve cada campo do bit mais significativo para o menos significativo (`escrever_bits`, [`bitstream.c`, linha 76](../../src/formato/bitstream.c#L76)). Por isso a primeira linha do bloco (`1100`) vira o primeiro nibble (`C`).
2. **Divisão por zero.** O grupo 1 nunca está vazio. O grupo 0 só fica vazio no bloco uniforme, e o código desvia antes de dividir ([`ambtc.c`, linhas 76–78](../../src/ambtc/ambtc.c#L76-L78)).
3. **Arredondamento só com inteiros.** `(soma_do_grupo + q/2) / q` evita `double` e define o empate (sobe). Como `soma_do_grupo ≤ 255 × q`, o resultado cabe em `uint8_t`.
4. **Escrita via temporário.** O encoder grava em `<saida>.a0_enc_tmp_0` (ou `a1_enc_tmp_0`) com `"wbx"` (cria só se não existir). Se der erro no meio, o temporário é apagado e nenhum arquivo pela metade fica com o nome final.
5. **Proteção contra sobrescrita.** A publicação reserva o destino com `"wbx"`: se `saida.bin` já existe — inclusive se for outro caminho para a própria entrada —, a publicação falha e nada é sobrescrito. Para repetir, é preciso apagar o arquivo antigo ou usar outro nome.
6. **A1 não muda o AMBTC.** O encoder A1 chama o **mesmo** `ambtc_codificar_bloco_4x4` e só depois converte para `BlocoA1`. A qualidade é a mesma; muda só o número de bits.
7. **Um decoder para os dois.** O `decoder` lê a versão no cabeçalho e escolhe sozinho entre A0 e A1. Não há opção na linha de comando para isso.

## 3. Meu primeiro trabalho: A0 vs A1 nas 39 imagens oficiais

### Objetivo

Rodar `encoder → decoder → avaliador` nas 39 imagens oficiais em A1 e comparar com a linha de base A0 já salva em [`experimentos/a0/`](https://github.com/ccauepereira/sensor-data/tree/trabalho-final/experimentos/a0), **sem alterar** esses arquivos. Confirmar:

- **Pixels:** a reconstrução A1 é **idêntica** à A0 em todas as 39 imagens (mesmo MSE e mesmo PSNR em cada linha do CSV).
- **Taxa:** `bytes ≤ L²/4` em cada imagem (teto A em inteiros, sem arredondar bpp).
- **`ruler.512.pgm`:** a previsão de `45.142` bytes (`9.786 × 16 + 6.598 × 31 = 361.114` bits úteis → `45.140` bytes de blocos + 2 de cabeçalho) confere com o arquivo real. Até agora é **só previsão**.
- **Originais intactos:** SHA-256 dos 39 PGMs igual ao manifesto [`experimentos/a0/entradas.sha256`](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/experimentos/a0/entradas.sha256) antes e depois.

### Passo a passo

1. Extrair os 39 PGMs em `dados/oficiais/` (hoje a pasta está vazia nesta máquina; veja abaixo), como no [README](../../README.md#dados-de-entrada-e-reprodução-dos-testes):

   ```sh
   unzip -j ~/Downloads/imagens_pgm.zip '*.pgm' -d dados/oficiais
   (cd dados/oficiais && sha256sum -c ../../experimentos/a0/entradas.sha256)
   ```

2. Validar o ambiente antes do lote: `make check` e `python3 -B tests/test_avaliar_lote.py -v`. Para ASan/UBSan sem sujar `build/`, compilar numa cópia temporária (`git archive HEAD | tar -x -C "$tmp"`) com `make -C "$tmp" -B check CFLAGS="-Wall -Wextra -pedantic -std=c11 -Wconversion -Wsign-conversion -Wshadow -Werror -g -fsanitize=address,undefined"`.
3. **Pendência no script do lote.** [`scripts/avaliar_lote.py`](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/scripts/avaliar_lote.py) (feito pelo Cauê) ainda é fixo em A0: chama o encoder sem `--formato` (linha 305), nomeia os binários como `<nome>.a0.bin` (linhas 138 e 302) e usa `referencia=A0;...` como `--parametros` padrão (linha 206). Antes de rodar A1, combinar com a equipe uma mudança pequena (opção `--formato a0|a1`, A0 como padrão) com teste em [`tests/test_avaliar_lote.py`](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/experimentos/testes_legados/test_avaliar_lote.py).
4. Compilar em **build isolado** e rodar o lote numa pasta nova, seguindo a receita da [arquitetura §2.7](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/arquitetura.md#reprodução-do-lote) (`mktemp -d`, `git archive`, `build.log`, `--manifesto experimentos/a0/entradas.sha256`, `--saida "$rodada/lote-a1"`).
5. Comparar com A0:
   - mesma lista de imagens e mesmos `mse` e `psnr` linha a linha entre `experimentos/a0/resultados.csv` e o novo CSV (as colunas `bytes`, `bpp` e `parametros` mudam de propósito, então não use `cmp` no arquivo inteiro);
   - reconstruções idênticas: `cmp` entre o PGM de A0 e o de A1 de cada imagem (os dois são gravados pelo mesmo escritor P5). Atenção: `experimentos/a0/` guarda só os CSVs, não as reconstruções; para o `cmp`, é preciso rodar também A0 numa outra pasta nova, com o mesmo build isolado;
   - `bytes` de cada imagem `≤ L²/4`, e o resumo do script dizendo `Categoria A ... SIM (0/39 excedem)`;
   - `ruler.512.pgm` com `45142` bytes.
6. Conferir os originais no fim: `(cd dados/oficiais && sha256sum -c ../../experimentos/a0/entradas.sha256)`.
7. Só depois de revisar com a equipe, guardar os artefatos leves em `experimentos/a1/` (sem caminhos pessoais), sem tocar em `experimentos/a0/`.

### Testes pequenos que dá para conferir à mão

| Entrada | Esperado | Por quê | Onde já está coberto |
|---|---|---|---|
| Bloco da Figura 3 | `a = 194`, `b = 25`, `P = 0xC711`; A0 `C2 19 C7 11`; A1 `C2 19 71 DC` | seção 1 | [`test_ambtc.c`, 55](../../tests/test_ambtc.c#L55); [`test_a0.c`, 218](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/experimentos/testes_legados/test_a0.c#L218); [`test_a1.c`, 296](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/experimentos/testes_legados/test_a1.c#L296) |
| 16 pixels `165` (`0xA5`) | `a = b = 165`, `P = 0xFFFF`; A0 `A5 A5 FF FF`; A1 `A5 A5` (16 bits) | caso uniforme, `q = m` | uniformes `0, 42, 128, 255` em [`test_ambtc.c`, 139](../../tests/test_ambtc.c#L139); `A5 A5` em sequência A1 em [`test_a1.c`, 381–424](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/experimentos/testes_legados/test_a1.c#L381-L424). Os 4 bytes A0 de `165` são conta à mão. |
| Troca de tons em A1: `a = 194`, `b = 25`, `P = 0x38EE` (pixel 0 baixo) | `t0 = 25`, `t1 = 194`, `map15 = 0x38EE` → `19 C2 71 DC` | o pixel 0 usa `b`, então `t0 < t1` e o mapa não é invertido | [`test_a1.c`, 282 e 339](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/experimentos/testes_legados/test_a1.c#L282) |
| Pixel igual à média: 6×`10`, 4×`20`, 6×`30` | soma `320`, média `20`; os `20` vão para o grupo 1; `a = 260/10 = 26`, `b = 60/6 = 10`, `P = 0x6DB5` | `16 × 20 = 320 ≥ 320` | [`test_ambtc.c`, 200](../../tests/test_ambtc.c#L200) |
| Empate em `0,5`: `10, 11` e 7×`100`, 7×`101` | soma `1428`; `b = (21 + 1)/2 = 11`; `a = (1407 + 7)/14 = 101`; `P = 0x3FFF` | `10,5 → 11` e `100,5 → 101` | [`test_ambtc.c`, 295](../../tests/test_ambtc.c#L295) |
| PGM 4×4 e PGM 128×256 no `./encoder` | código de saída ≠ 0 e nenhum `.bin` criado | fora da lista ou não quadrada | [`test_a0.c`, 908–935](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/experimentos/testes_legados/test_a0.c#L908-L935) |
| Lados `0`, `64`, `300`, `2048` | `pgm_dimensoes_trabalho = 0` | fora da lista 128/256/512/1024 | [`test_pgm.c`, 375](../../tests/test_pgm.c#L375) (frente do Bruno) |

Um caso novo que proponho, simples de conferir à mão: uma imagem 128×128 **toda uniforme** em A1 deve ter exatamente `2 + 1.024 × 2 = 2.050` bytes (`AB 40` seguido de 1.024 pares de tons, sem padding). Isso confere a conta do "melhor caso" da tabela da seção 1 com um arquivo real.

### O que eu executei nesta máquina (07/12/2026)

| Comando | Resultado real |
|---|---|
| `git branch --show-current` | `trabalho-final` |
| `git status` | `No ramo trabalho-final`, `Your branch is up to date with 'origin/trabalho-final'.`, `nothing to commit, working tree clean` (antes de criar este guia) |
| `git log -n 3 --oneline` | `a14377b docs: apenas a documentação`, `4491c21 feat: adiciona formato A1 e preserva baseline A0`, `69c0e4f feat: implementa referência A0 (encoder, decoder) e avaliador de métricas` |
| `gcc --version` | `gcc (Ubuntu 15.3.0-4ubuntu1) 15.3.0` |
| `make --version` | `GNU Make 4.4.1` |
| `ls dados/oficiais dados/exemplos` | as duas pastas aparecem **vazias** (só o `.gitkeep`, que é oculto) |

**Pendente:** extrair os ZIPs em `dados/oficiais/` e `dados/exemplos/`, rodar `make check`, a versão com ASan/UBSan e `tests/test_avaliar_lote.py`, e então o lote. Até lá, **nenhum teste é declarado aqui como "passou" nesta máquina**. Observação: a linha de base A0 foi compilada com GCC 13.3.0 ([`experimentos/a0/build.log`](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/experimentos/a0/build.log)); esta máquina tem GCC 15.3.0, então o `build.log` da rodada A1 precisa registrar isso.

## 4. Perguntas que dependem de mim e o que falar na apresentação

### Perguntas para a equipe e o professor Daniel

1. **PSNR infinito em `ruler.512.pgm`.** A0 reconstrói essa imagem sem erro (MSE 0), e A1 deve fazer o mesmo. Com isso, a média aritmética das 39 fica infinita. **Pergunta ao professor:** como registrar `inf` na planilha e como fica a média? (Já listada na [arquitetura §2.7](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/arquitetura.md#questões-para-o-professor-daniel); aqui fica com a responsável pela frente.)
2. **A1 vira o padrão?** Pelas contas, A1 fica abaixo de 2,0 bpp em todas as imagens de lado válido e tem o mesmo PSNR de A0. **Pergunta à equipe:** depois do lote confirmar, trocamos o padrão do `encoder` para A1 (hoje é A0)? Isso muda `apps/encoder.c` e os testes, então precisa de acordo antes.
3. **Corte de menor erro (A2).** Proposta para discutir antes de implementar:
   - candidatos: a média e os cortes entre intensidades distintas do bloco;
   - erro medido com os tons **depois** de arredondados, como o decoder vai reconstruir;
   - desempate determinístico (por exemplo, preferir o corte da média);
   - mesmo formato de arquivo A1 — o decoder não muda, só o encoder escolhe outro mapa.
   **Perguntas:** a referência pela média continua sendo a do PDF (A0) e A2 entra como melhoria registrada no README? O tempo de 60 s por imagem no Lab comporta testar todos os cortes em 1024×1024? Precisamos medir.
4. **Volante (A3).** A [proposta do Cauê](caue.md#proposta-de-cauê-ambtc-com-volante-de-taxadistorção) precisa de modos por bloco com identificador no arquivo. **Perguntas à equipe:** isso vira uma versão 3 do cabeçalho? Quem cuida do encoder do volante e quem cuida do decoder? A1 já deixa uma folga de pelo menos ≈ `0,06` bpp até o teto A (no pior caso) que o volante poderia gastar em blocos difíceis.
5. **Categoria B.** A1 nunca chega a 1,0 bpp com cabeçalho. **Pergunta à equipe:** vamos disputar a B? Se sim, ela precisa de outra representação (por exemplo, blocos 8×8), fora da minha frente atual.
6. **Linha do compilador nos cabeçalhos.** Os fontes dizem `gcc versao 13.3.0 [CONFERIR NA ENTREGA]`; esta máquina tem 15.3.0. **Pergunta:** qual versão registrar — a do Lab?
7. **Script do lote.** O `avaliar_lote.py` é do Cauê. **Pergunta ao Cauê:** posso propor a opção `--formato` nele, ou ele prefere fazer?

### Roteiro de fala (≈1 minuto)

1. "O AMBTC divide a imagem em blocos 4×4. Para cada bloco, calculamos a média e marcamos com 1 os pixels maiores ou iguais a ela." (mostrar a Figura 3: média 98,75)
2. "Para não usar ponto flutuante, comparamos `16 × pixel` com a soma: 1580."
3. "O tom alto é a média arredondada do grupo 1, 194; o baixo é a do grupo 0, 25. Em bloco uniforme, os dois são o próprio pixel, e o código desvia antes de dividir por zero."
4. "Na referência A0, cada bloco ocupa 32 bits: `C2 19 C7 11`. Isso já é 2,0 bpp, e o cabeçalho de 2 bytes faz passar do limite."
5. "No A1, o primeiro tom gravado é sempre o do pixel 0, então esse bit não precisa ir para o arquivo: 31 bits. Se os tons são iguais, não gravamos mapa: 16 bits. A imagem reconstruída é a mesma."
6. "O mesmo decoder lê a versão no cabeçalho — `AB 30` é A0, `AB 50` é A1 em 512×512."
7. "O encoder só aceita imagens quadradas de 128, 256, 512 ou 1024, grava num arquivo temporário e só publica num nome novo, para nunca sobrescrever nada."

Para demonstrar ao vivo: `make check-ambtc check-a1` e `./encoder dados/oficiais/house.pgm /tmp/house-a1.bin --formato a1` seguido de `od -An -tx1 -N2 /tmp/house-a1.bin` (deve mostrar `ab 50`).

## Prompts pessoais

**Entender uma função do AMBTC ou do encoder**

> Leia primeiro o SKILL.md e depois o documento do desafio. Explique só a função `<nome>` de `<src/ambtc.c | src/formato_a0.c | src/formato_a1.c | apps/encoder.c>`: entradas, saídas, quem a chama, cada código de erro que ela pode devolver e o número da linha onde está. Dê um bloco 4×4 (ou um arquivo de poucos bytes) que exercite cada caminho e o resultado esperado, calculado à mão, em decimal e em hexadecimal. Não altere código.

**Rodar o lote A0 vs A1 nas 39 imagens**

> Leia primeiro o SKILL.md e depois o documento do desafio. Confira branch, git status e commits. Sem alterar `experimentos/a0/` nem os PGMs originais, compile em build isolado (`git archive` numa pasta de `mktemp -d`), rode `make check` e `tests/test_avaliar_lote.py` e execute `scripts/avaliar_lote.py` em A1 numa pasta de saída nova, com `--manifesto experimentos/a0/entradas.sha256`. Compare com `experimentos/a0/resultados.csv` linha a linha (MSE e PSNR iguais), compare as reconstruções com `cmp`, verifique `bytes ≤ L²/4` em cada imagem e o tamanho de `ruler.512.pgm` contra a previsão de 45.142 bytes, e confira o SHA-256 dos originais antes e depois. Mostre os comandos e os resultados reais; não declare nada como aprovado sem ter executado.

**Propor e testar o corte de menor erro (A2)**

> Leia primeiro o SKILL.md e depois o documento do desafio. Mude só a escolha do limiar de um bloco 4×4, comparando o corte pela média com o de menor erro quadrático no mesmo formato A1, com os tons arredondados como o decoder reconstrói e desempate determinístico. Não altere `ambtc_codificar_bloco_4x4` da referência A0 nem o decoder. Antes de implementar, mostre um bloco 4×4 pequeno em que o corte de menor erro reduz o SSE, com a conta à mão. Depois compile com `-Wall -Wextra -pedantic -std=c11` e ASan/UBSan, rode `make check`, meça PSNR, bytes e tempo do encoder nas 39 imagens numa pasta nova e mostre como explicar a diferença na apresentação.
