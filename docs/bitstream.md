# Módulo de Bitstream (`include/bitstream.h` e `src/bitstream.c`)

Após a limpeza, os caminhos do legado citados abaixo se referem ao commit `cdb55d4`, na branch `fase-1.0-runtime-hardening`. Os resultados legados da tabela registram execuções anteriores.

Este documento descreve o módulo de leitura e escrita de bits adaptado da base legada de sensores para o compressor AMBTC de imagens PGM na branch `trabalho-final`.

---

## 1. O que veio do legado e o que foi adaptado

A implementação toma como referência direta o par de primitivas do runtime 1.0 em `legacy/src/runtime/codificador/bit_writer.c` (`writer.h`) e `legacy/src/runtime/decodificador/bit_reader.c` (`reader.h`), além da estratégia de verificação de `legacy/tests/runtime/unit/test_primitives.c` e `legacy/tests/runtime/negative/test_hostile.c`.

| Aspecto | Legado (`legacy/src/runtime/...`) | Novo módulo (`include/bitstream.h`, `src/bitstream.c`) |
|---|---|---|
| Estado | Variáveis globais compartilhadas (`encArquivo`, `encWriter*`, `decArquivo`, `decReader*`, `decError`). Só permitia operar um fluxo por vez. | Contextos explícitos (`EscritorBits` e `LeitorBits`) passados por ponteiro. Dois ou mais arquivos podem ser operados de forma intercalada sem interferência. |
| Tipos e largura máxima | `int` com largura de `0` a `16` bits. | `uint32_t` / `uint8_t` / `uint64_t` com largura de `0` a `32` bits (`BITSTREAM_MAX_BITS = 32U`). |
| Validação de valor | Rejeitava apenas valor negativo; bits altos que excediam a largura eram descartados silenciosamente. | Rejeita explicitamente qualquer valor que não caiba em `quantidade_bits` (`BITSTREAM_ERR_VALOR_INVALIDO`), inclusive valor não zero em `0` bits, antes de alterar o acumulador. |
| Erros de E/S vs. EOF | `fgetc == EOF` virava sempre `CODEC_ERR_EOF`, sem consultar `ferror`; `encWriterBytes++` incrementava mesmo se `fputc` falhasse. | Consulta `ferror(arquivo)` para distinguir `BITSTREAM_ERR_IO` de `BITSTREAM_ERR_EOF`; só incrementa `bytes_escritos` após escrita bem-sucedida; chama `fflush` na finalização da escrita. |
| Padding e bytes extras | `readerFinalizar` sempre exigia EOF e um byte extra podia sobrescrever `CODEC_ERR_PADDING` com `CODEC_ERR_TRAILING`. | `finalizar_leitor(leitor, exigir_fim_arquivo)` valida o padding **antes** de verificar bytes extras (não sobrescreve erro de padding) e permite optar por exigir ou não EOF. Há também alinhamento explícito (`alinhar_escritor_byte` e `alinhar_leitor_byte`). |
| Dependências e estilo | Acoplado ao protocolo de sensores (`estado.h`, `spec_1_0.h`, ULEB128) e código compactado em poucas linhas. | Módulo independente em C11 padrão (`<stdbool.h>`, `<stdint.h>`, `<stdio.h>`), nomes claros em português, uma responsabilidade por função e compilação separada. |

O que foi **preservado** do legado:
- Acumulador de 1 byte na escrita e buffer de 1 byte na leitura.
- Ordem **MSB-first** (bit mais significativo primeiro).
- Preenchimento do último byte parcial com bits `0` à direita (bits menos significativos).
- Propriedade do `FILE *` sob responsabilidade do chamador (quem abre e fecha o arquivo é quem chama o módulo).
- Erro persistente no contexto (uma falha anterior impede que a finalização reporte sucesso).

---

## 2. Como funciona cada struct de contexto

### `EscritorBits`

```c
typedef struct {
    FILE *arquivo;
    uint8_t byte_atual;
    unsigned int bits_usados;
    uint64_t bits_escritos;
    uint64_t bytes_escritos;
    uint64_t bits_padding;
    bool finalizado;
    BitstreamErro ultimo_erro;
} EscritorBits;
```

- `arquivo`: ponteiro `FILE *` aberto pelo chamador em modo binário de escrita (`"wb"`).
- `byte_atual`: acumulador que guarda os bits pendentes até completar 8 bits.
- `bits_usados`: quantidade de bits atualmente ocupados em `byte_atual` (`0` a `7` fora do laço).
- `bits_escritos`: total de bits lógicos gravados por `escrever_bits` / `escrever_byte`.
- `bytes_escritos`: total de bytes físicos efetivamente gravados com sucesso no `arquivo`.
- `bits_padding`: total de bits `0` adicionados por `alinhar_escritor_byte` e `finalizar_escritor`.
- `finalizado`: marca que o fluxo foi encerrado; bloqueia escritas posteriores.
- `ultimo_erro`: primeiro erro registrado no contexto (`BITSTREAM_OK` enquanto íntegro).

Invariante após qualquer alinhamento ou finalização bem-sucedida:

```text
bits_escritos + bits_padding == bytes_escritos * 8
```

### `LeitorBits`

```c
typedef struct {
    FILE *arquivo;
    uint8_t byte_atual;
    unsigned int bits_restantes;
    uint64_t bits_lidos;
    uint64_t bytes_lidos;
    uint64_t bits_padding_lidos;
    bool finalizado;
    BitstreamErro ultimo_erro;
} LeitorBits;
```

- `arquivo`: ponteiro `FILE *` aberto pelo chamador em modo binário de leitura (`"rb"`).
- `byte_atual`: último byte lido do `arquivo`.
- `bits_restantes`: quantos bits de `byte_atual` ainda não foram consumidos (`0` a `7` entre chamadas).
- `bits_lidos`: total de bits lógicos entregues por `ler_bits` / `ler_byte`.
- `bytes_lidos`: total de bytes físicos lidos do `arquivo`.
- `bits_padding_lidos`: total de bits de preenchimento validados por `alinhar_leitor_byte` e `finalizar_leitor`.
- `finalizado`: indica se o leitor já foi encerrado.
- `ultimo_erro`: primeiro erro registrado no contexto.

Invariante após alinhamento ou finalização bem-sucedida:

```text
bits_lidos + bits_padding_lidos == bytes_lidos * 8
```

---

## 3. Ordem dos bits e regra de preenchimento

- **Ordem MSB-first:** ao gravar um valor de `k` bits, o bit na posição `k - 1` (mais significativo) sai primeiro e o bit na posição `0` (menos significativo) sai por último. Em cada byte gravado no arquivo, o primeiro bit inserido ocupa a posição mais significativa (bit 7, peso `128`).
- **Preenchimento (padding):** ao alinhar ou finalizar a escrita com `bits_usados > 0`, o acumulador é deslocado à esquerda por `8 - bits_usados`, preenchendo os bits menos significativos restantes com `0`. Se `bits_usados == 0`, nenhum byte extra é gravado.
- **Exemplo calculado à mão:** gravar `101` (`5` em 3 bits) e `11` (`3` em 2 bits) produz os 5 bits `10111`. Ao finalizar, entram `3` zeros à direita: `10111000` em binário = `128 + 32 + 16 + 8 = 184 = 0xB8`.

---

## 4. Contrato das funções

Todas as funções retornam um código do tipo `BitstreamErro`:

| Código | Significado |
|---|---|
| `BITSTREAM_OK` | Operação concluída sem erros. |
| `BITSTREAM_ERR_ARGUMENTO` | Ponteiro nulo (`escritor`, `leitor`, `arquivo` ou ponteiro de saída). |
| `BITSTREAM_ERR_ESTADO` | Contexto não inicializado (`arquivo == NULL`) ou já finalizado. |
| `BITSTREAM_ERR_LARGURA_INVALIDA` | `quantidade_bits > 32` (`BITSTREAM_MAX_BITS`). |
| `BITSTREAM_ERR_VALOR_INVALIDO` | `valor` não cabe em `quantidade_bits` (ex.: `8` em 3 bits ou `1` em 0 bits). |
| `BITSTREAM_ERR_IO` | Falha real de leitura/escrita no `FILE *` (`fputc == EOF`, `fflush == EOF` ou `ferror != 0`). |
| `BITSTREAM_ERR_EOF` | Fim de arquivo atingido antes de completar os bits solicitados na leitura. |
| `BITSTREAM_ERR_PADDING` | Algum bit de preenchimento restante no byte atual é diferente de `0`. |
| `BITSTREAM_ERR_BYTES_EXTRAS` | Existe ao menos um byte extra após o fim esperado quando `exigir_fim_arquivo == true`. |

### Resumo das funções

- `iniciar_escritor(EscritorBits *escritor, FILE *arquivo)`: zera os campos e vincula o fluxo de saída.
- `escrever_bits(EscritorBits *escritor, uint32_t valor, unsigned int quantidade_bits)`: valida largura (`0..32`) e faixa de `valor` (`0` para `0` bits; `< 2^k` para `1..31` bits; qualquer `uint32_t` para `32` bits) e grava em ordem MSB-first.
- `escrever_byte(EscritorBits *escritor, uint8_t byte)`: atalho equivalente a `escrever_bits(escritor, byte, 8U)`.
- `alinhar_escritor_byte(EscritorBits *escritor)`: completa o byte parcial atual com zeros e grava no arquivo, caso `bits_usados > 0`.
- `finalizar_escritor(EscritorBits *escritor)`: alinha o último byte parcial, executa `fflush` + verificação de `ferror` e marca o contexto como finalizado. O chamador continua responsável por chamar `fclose` e checar seu retorno.
- `iniciar_leitor(LeitorBits *leitor, FILE *arquivo)`: zera os campos e vincula o fluxo de entrada.
- `ler_bits(LeitorBits *leitor, unsigned int quantidade_bits, uint32_t *valor_saida)`: lê `0..32` bits em ordem MSB-first. Em qualquer erro, grava `0` em `*valor_saida`.
- `ler_byte(LeitorBits *leitor, uint8_t *byte_saida)`: atalho equivalente a ler 8 bits em um `uint8_t`.
- `alinhar_leitor_byte(LeitorBits *leitor)`: descarta os bits restantes do byte atual exigindo que todos sejam `0`; retorna `BITSTREAM_ERR_PADDING` se algum for `1`.
- `finalizar_leitor(LeitorBits *leitor, bool exigir_fim_arquivo)`: valida o padding restante via `alinhar_leitor_byte`. Se `exigir_fim_arquivo == true`, tenta ler mais um byte e exige EOF limpo (`BITSTREAM_ERR_BYTES_EXTRAS` se houver sobra, `BITSTREAM_ERR_IO` se `ferror != 0`). Se `exigir_fim_arquivo == false`, não consome bytes seguintes do `FILE *`.
- `bitstream_mensagem_erro(BitstreamErro erro)`: devolve descrição textual em português do código de erro.

**Regra de erro persistente:** após o primeiro erro em um contexto, `ultimo_erro` é mantido e chamadas subsequentes nesse mesmo contexto retornam esse erro até que o chamador o reinicialize com `iniciar_escritor` ou `iniciar_leitor`.

---

## 5. Verificações executadas e resultados

Ambiente: Linux, `gcc (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0`.

| Comando | O que verifica | Resultado observado |
|---|---|---|
| `make check-bitstream` | Compilação separada (`build/bitstream.o`, `build/test_bitstream.o`), linkedição (`build/test_bitstream`) com `-Wall -Wextra -pedantic -std=c11` e execução dos casos unitários e negativos. | `TESTE;MODULO=BITSTREAM;VERIFICACOES=187;FALHAS=0` (0 avisos) |
| `gcc -Wall -Wextra -pedantic -std=c11 -Wconversion -Wshadow -fsanitize=address,undefined -Iinclude src/bitstream.c tests/test_bitstream.c -o build/test_bitstream_san && ./build/test_bitstream_san` | Conversões implícitas, sombreamento de variáveis, vazamentos/acessos inválidos de memória (ASan) e comportamento indefinido (UBSan). | `TESTE;MODULO=BITSTREAM;VERIFICACOES=187;FALHAS=0` (0 avisos, 0 erros de sanitizer) |
| `make check-runtime` | Regressão da suíte legada de primitivas, conformidade, entradas hostis e CLIs do runtime 1.0. | `PRIMITIVES: 98/0`, `CONFORMANCE: 364160/0`, `HOSTILE: 273/0` (280 mutações, 0 crashes/hangs) e CLIs OK |
| `make testes-codec08 && ./testes_codec08` | Regressão da suíte legada `codec08`. | `CODEC_TEST PASS` |

Casos cobertos em [`tests/test_bitstream.c`](../tests/test_bitstream.c):
1. Escrita de `101` (3 bits) + `11` (2 bits) gerando `0xB8` (com `bits_escritos = 5`, `bits_padding = 3`, `bytes_escritos = 1`) e leitura independente a partir de `0xB8`.
2. Bloco AMBTC da Figura 3 do enunciado (`a = 194`, `b = 25`, mapa `1100 0111 0001 0001`), validando `C2 19 C7 11` na escrita bit a bit e na leitura por 16 bits.
3. Campos cruzando limites de bytes (`0xA5`; `3 + 8 + 13` bits -> `B4 B9 5A`; `1 + 32 + 3` bits -> `C4 D5 E6 F7 A0`), largura `0` e fluxo vazio.
4. Alinhamento explícito intermediário (`alinhar_escritor_byte` / `alinhar_leitor_byte`), incluindo rejeição de padding não zero no meio do arquivo.
5. Validação de limites: valor `8` em 3 bits, `1` em 0 bits, `256` em 8 bits e largura `33` na escrita e na leitura.
6. Leitura truncada (`9` bits de 1 byte, `1` bit de arquivo vazio e `5 + 4` bits de 1 byte).
7. Padding inválido em todas as posições restantes (`0xB9`, `0xBA`, `0xBC`) e prioridade do erro de padding sobre byte extra (`0xB9 0x00`).
8. Bytes extras (`0xB8 0x00` e `0xB8 0xFF`) rejeitados quando `exigir_fim_arquivo == true` e preservados no `FILE *` quando `exigir_fim_arquivo == false`.
9. Dois contextos independentes operados de forma intercalada na escrita e na leitura, incluindo erro induzido em um contexto sem afetar o outro.
10. Falhas reais de E/S (gravar em `"rb"`, ler e checar EOF em `"wb"`), ponteiros `NULL`, uso após finalização e mensagens de erro.

---

## 6. Limitações e decisões que ainda dependem do formato AMBTC

O módulo `bitstream` trata exclusivamente da camada de transporte bit a bit e não impõe ainda o formato de arquivo AMBTC. As decisões abaixo seguem abertas para fechamento pela equipe antes de implementar `encoder` e `decoder`:

- **Cabeçalho binário:** assinatura (magic bytes), número de versão, representação das dimensões (ex.: expoente de 2 em 1 byte ou inteiros de 16/32 bits), tamanho do bloco e flags de modo/melhoria.
- **Endianness de campos multi-byte do cabeçalho:** ao gravar campos de 16 ou 32 bits diretamente via `escrever_bits`, eles saem em ordem MSB-first (big-endian). A equipe deve confirmar essa convenção no contrato do cabeçalho.
- **Ordem interna do bloco AMBTC:** confirmar `a` (tom alto), `b` (tom baixo) e mapa em ordem de linhas (`row-major`, MSB-first), alinhado à §2.1 do PDF oficial.
- **Alinhamento entre blocos:** no AMBTC 4×4 básico cada bloco tem 32 bits (múltiplo de 8), mas modos variáveis futuros (ex.: tons de 7 bits ou modos adaptativos) gerarão blocos que não terminam em fronteira de byte — o fluxo contínuo de bits já suporta isso sem padding intermediário, bastando chamar `finalizar_escritor` / `finalizar_leitor` apenas ao fim do arquivo.
- **Limitação por chamada:** cada chamada opera no máximo 32 bits; mapas maiores (como blocos `8×8` de 64 bits) devem ser gravados/lidos em partes (por exemplo, linha a linha ou em dois campos de 32 bits).

---

## 7. Preparação para a versão de apresentação e uso de IA

- **Cabeçalho obrigatório (§6 do PDF):** os arquivos `include/bitstream.h`, `src/bitstream.c` e `tests/test_bitstream.c` já incluem o bloco de identificação no formato exigido pelo professor com marcações `[PREENCHER]` para os nomes e matrículas da equipe.
- **Comentários na apresentação (§6, item 7 do PDF):** durante o desenvolvimento em `trabalho-final`, os arquivos mantêm comentários curtos em português explicando decisões importantes. Antes da apresentação (na preparação da branch `main`), remover todos os comentários do corpo dos arquivos exibidos, preservando **apenas** o cabeçalho obrigatório de identificação, revisar o `git diff`, recompilar com `make check-bitstream` e conferir que todos os testes continuam passando.
- **Contribuição de IA nesta etapa:** o detalhamento completo das contribuições assistidas por IA nesta rodada (arquivos gerados/alterados, validações e revisão necessária pela equipe) foi registrado na seção **Declaração de uso de IA** do [`README.md`](../README.md#declaração-de-uso-de-ia).

## Revisão posterior

Na limpeza, `make -B check-bitstream` e a compilação com `-Wconversion -Wshadow -fsanitize=undefined` executaram 202 verificações sem falhas. Os testes agora registram falha se um arquivo temporário não puder ser criado.
