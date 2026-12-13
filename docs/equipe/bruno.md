# Bruno — PGM e imagens

> Antes de começar qualquer tarefa ou abrir uma sessão com IA, leia o [SKILL.md](SKILL.md). Depois, consulte o documento do desafio e os arquivos relacionados à tarefa.

Enunciado resumido no [documento do desafio](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/desafio.md). Consulte também a [arquitetura](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/arquitetura.md), a [documentação técnica do módulo PGM](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/pgm.md), o [guia do Cauê](caue.md) e o [README](../../README.md).

Minha frente é **PGM e imagens**: entender, testar e conseguir explicar como o projeto lê e grava as imagens que entram no `encoder` e saem do `decoder`. O módulo já existe em [`include/pgm.h`](../../include/imagem/pgm.h) e [`src/pgm.c`](../../src/imagem/pgm.c), com a suíte [`tests/test_pgm.c`](../../tests/test_pgm.c). Este guia não altera código: ele explica o que está lá e registra o que eu verifiquei.

## 1. O formato PGM

PGM (*Portable GrayMap*) guarda uma imagem em tons de cinza. O arquivo tem duas partes: um **cabeçalho em texto** e o **raster** (os pixels, linha por linha, da esquerda para a direita e de cima para baixo).

### Cabeçalho

O cabeçalho tem quatro campos, separados por espaço em branco (espaço, TAB, CR ou LF):

| Campo | Exemplo | Significado |
|---|---|---|
| Assinatura | `P2` ou `P5` | `P2` = pixels em texto decimal; `P5` = pixels em bytes binários |
| Largura | `256` | colunas |
| Altura | `256` | linhas |
| `maxval` | `255` | maior valor **permitido** para um pixel (`1` a `255` neste trabalho) |

Um `#` no cabeçalho começa um **comentário**, que vai até o fim da linha (LF ou CR). Comentários podem aparecer entre quaisquer campos. Nos dados oficiais, `4.2.07.pgm` e `5.2.10.pgm` têm o comentário na mesma linha de `P5`.

### P2: pixels em texto

Uma imagem 2×1 com `maxval = 15` e pixels `3` e `15`:

```text
P2
2 1
15
3 15
```

São exatamente **15 bytes** (`P2\n2 1\n15\n3 15\n`). Em P2, cada pixel é um número decimal; comentários e espaços também são permitidos entre os pixels.

### P5: pixels em bytes

A mesma ideia em P5, agora com `maxval = 255` e pixels `35` e `10`:

```text
50 35 0A  32 20 31 0A  32 35 35 0A  23 0A
 P  5 LF   2 sp  1 LF   2  5  5 LF  |raster|
```

Depois de `maxval` vem **um único** caractere de espaço em branco (aqui o LF `0A`) e, logo em seguida, o raster. Os dois últimos bytes são **pixels**: `0x23` vale 35 (é o código de `#`) e `0x0A` vale 10 (é o código de LF). No raster esses bytes **não** são comentário nem quebra de linha. É o erro clássico de quem lê P5 como texto. Total: 11 bytes de cabeçalho + 2 de raster = **13 bytes**.

### Tamanho dos dados

- **P5:** o raster tem exatamente `largura × altura` bytes (um byte por pixel, pois `maxval ≤ 255`).
- **P2:** o tamanho varia, porque cada pixel ocupa 1 a 3 dígitos mais um separador.

Para um P5 escrito pelo nosso módulo (cabeçalho `P5\n<L> <L>\n255\n`, sem comentários), as contas são estas (conferidas com Python):

| Lado | Cabeçalho | Raster | Arquivo P5 |
|---|---:|---:|---:|
| 128 | 15 B | 16.384 B | 16.399 B |
| 256 | 15 B | 65.536 B | 65.551 B |
| 512 | 15 B | 262.144 B | 262.159 B |
| 1024 | 17 B | 1.048.576 B | 1.048.593 B |

O PGM original gasta **8 bpp**. O AMBTC de referência gasta 2 bpp só nos blocos, ou seja, cerca de um quarto do raster.

### `maxval`: limite, não máximo

A §4 do PDF descreve `maxval` como "o maior elemento da matriz". A especificação Netpbm diz que é o **limite** permitido. Os dados oficiais seguem o Netpbm: todos os 39 declaram `maxval = 255`, mas em 29 o maior pixel é menor que 255 (`house.pgm`, por exemplo, chega a 238). Por isso o módulo aceita `0 ≤ pixel ≤ maxval` e não exige que algum pixel atinja `maxval`. [Especificação PGM do Netpbm](https://netpbm.sourceforge.net/doc/pgm.html)

## 2. Como `pgm.h` e `pgm.c` funcionam

### A struct e os erros ([`pgm.h`](../../include/imagem/pgm.h))

```c
typedef struct {
    size_t largura;
    size_t altura;
    unsigned int maxval;
    uint8_t *pixels;   /* largura * altura bytes, indice = y * largura + x */
} ImagemPGM;
```

Toda função devolve um `ErroPGM`. Isso evita `exit()` dentro do módulo e deixa o chamador decidir a mensagem. Os códigos são: `PGM_OK`, `PGM_ARGUMENTO`, `PGM_IO`, `PGM_FORMATO`, `PGM_DIMENSOES`, `PGM_MAXVAL`, `PGM_AMOSTRA`, `PGM_TRUNCADO`, `PGM_MEMORIA` e `PGM_EXCEDENTE`. A tabela completa está em [`docs/pgm.md`](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/pgm.md#códigos-de-erro-erropgm).

**Posse de memória:** inicialize com `ImagemPGM imagem = {0};`. Se `pgm_ler` der certo, a struct passa a ser dona de `pixels`, e você chama `pgm_liberar(&imagem)` no fim. Se der errado, `*imagem` não é tocada.

### Leitura, função por função

A leitura é uma sequência de funções pequenas, cada uma com uma responsabilidade:

| Função ([`pgm.c`](../../src/imagem/pgm.c)) | O que faz | Erros que pode devolver |
|---|---|---|
| `pular_comentario` (linha 19) | Consome caracteres até LF, CR ou EOF. | `PGM_IO`; `PGM_TRUNCADO` se o comentário do cabeçalho termina em EOF |
| `pular_espacos_e_comentarios` (37) | Pula espaço e comentários e devolve o primeiro caractere útil. | `PGM_IO`, `PGM_TRUNCADO` |
| `ler_assinatura` (59) | Exige `P`, depois `2` ou `5`, depois um espaço ou `#`. Rejeita `P3`, `P5X`, `P5\0`. | `PGM_FORMATO` |
| `ler_numero` (99) | Lê um número decimal **sem** `fscanf`: dígito por dígito, detectando estouro de `size_t` e qualquer caractere que não seja dígito (inclusive `-` e NUL). | `PGM_FORMATO`; o código de estouro recebido (`PGM_DIMENSOES`, `PGM_MAXVAL` ou `PGM_AMOSTRA`) |
| `ler_cabecalho_pgm` (152) | Chama as anteriores na ordem assinatura → largura → altura → `maxval`. Rejeita dimensão zero, `largura × altura` que estoura `size_t` e `maxval` fora de `1..255`. | `PGM_DIMENSOES`, `PGM_MAXVAL` |
| `ler_raster_p5` (192) | Lê `largura × altura` bytes com `fgetc`; cada um vira um pixel, **seja qual for**. | `PGM_TRUNCADO`, `PGM_AMOSTRA` (byte > `maxval`) |
| `ler_raster_p2` (209) | Lê `largura × altura` números com `ler_numero`. | `PGM_TRUNCADO`, `PGM_AMOSTRA` |
| `verificar_excedente_p5` (227) | Depois do raster, aceita **nada** ou **um único LF**. | `PGM_EXCEDENTE` |
| `verificar_excedente_p2` (244) | Depois do raster, aceita só espaços e comentários. | `PGM_EXCEDENTE` |
| `pgm_ler` (332) | Abre em `"rb"`, lê o cabeçalho, aloca, lê o raster, verifica o excedente, fecha e só então copia para `*imagem`. Em qualquer erro, libera o buffer novo. | todos acima, mais `PGM_ARGUMENTO`, `PGM_MEMORIA` |

Dois detalhes que vale saber explicar:

1. **Por que abrir em `"rb"`?** No Windows, o modo texto troca `CR LF` por `LF` e pararia no byte `0x1A`. Num P5 isso corromperia pixels.
2. **Por que não usar `fscanf("%d")`?** Porque `fscanf` aceita `-1` e não avisa estouro de forma portável. No P5, um `fscanf` com espaço no formato (`"%d "`) consumiria também os primeiros bytes do raster que forem espaço em branco (valores 9 a 13 e 32), engolindo pixels.

### Escrita, função por função

| Função | O que faz |
|---|---|
| `validar_escrita` (384) | Antes de abrir qualquer arquivo, confere ponteiros, formato (`2` ou `5`), dimensões, `maxval` em `1..255` e se todo pixel cabe em `maxval`. |
| `escrever_imagem_validada` (411) | Grava o cabeçalho `P<n>\n<L> <A>\n<maxval>\n` e chama o raster certo. |
| `escrever_raster_p5` (265) | Um único `fwrite` com todos os bytes. |
| `escrever_raster_p2` (274) | Escreve os números separados por espaço, quebra a linha antes de passar de 70 caracteres (limite do Netpbm) e sempre ao fim de cada linha da imagem. |
| `pgm_escrever` (436) | Valida, abre em `"wb"`, escreve e confere `fclose`. Se algo falha depois de abrir, **apaga o arquivo parcial**. |
| `pgm_escrever_fluxo` (423) | Igual, mas num `FILE *` já aberto. O `decoder` usa esta função para gravar no temporário exclusivo dele. |
| `pgm_liberar` (314) | `free(pixels)` e zera os campos; aceita `NULL`. |
| `pgm_mensagem` (465) | Texto curto para cada `ErroPGM`. |

O escritor **não** preserva comentários do arquivo original nem o LF extra do fim. Ele grava sempre um cabeçalho "limpo". Isso importa no teste de ida e volta (seção 3).

### Os três casos de erro pedidos

**Imagem não quadrada e lado que não é potência de 2.** `pgm_ler` **aceita** qualquer dimensão válida. Ler e escrever PGM não depende do AMBTC. Quem barra é `pgm_dimensoes_trabalho` (linha 324), chamada pelo [`encoder`](../../apps/encoder.c) logo depois da leitura:

```c
if (imagem->largura != imagem->altura) return 0;          /* nao quadrada */
return lado == 128 || lado == 256 || lado == 512 || lado == 1024;
```

Repare que o código **não testa "potência de 2" em geral**. Ele usa a lista fechada da §2.3 do PDF. Assim, `300×300` (não é potência de 2), `64×64` e `2048×2048` (são potências de 2, mas estão fora da lista) são todos rejeitados. O motivo é o formato binário: o cabeçalho A0/A1 guarda o lado em **2 bits** (`0`=128, `1`=256, `2`=512, `3`=1024; veja `lado_para_codigo` em [`formato_a0.c`](https://github.com/ccauepereira/sensor-data/blob/bc5fce0/src/formato_a0.c)), então nenhum outro lado caberia no arquivo. A mensagem do encoder é:

```text
Erro: dimensoes 256x512 fora do padrao do trabalho (apenas quadradas 128, 256, 512 ou 1024).
```

**LF extra no fim do P5.** Quatro oficiais (`4.1.05.pgm`, `4.2.07.pgm`, `5.1.14.pgm`, `5.2.10.pgm`, justamente os que têm comentário) e os cinco exemplos com ruído terminam com um `0x0A` depois dos `largura × altura` bytes. `verificar_excedente_p5` lê o raster inteiro **primeiro** e só depois olha o que sobrou:

| O que vem depois do raster | Resultado |
|---|---|
| nada | `PGM_OK` |
| um `0A` | `PGM_OK` |
| `0A 0A`, `0D 0A` (CRLF), espaço, `00` ou outro lixo | `PGM_EXCEDENTE` |

Como o raster é lido antes, o LF extra nunca é confundido com um pixel.

## 3. Meu primeiro trabalho: testar as 39 imagens oficiais

### Objetivo

Para cada PGM oficial: **P5 original → ler → gravar P2 → ler → gravar P5 → ler**, e conferir que largura, altura, `maxval` e **todos os pixels** são iguais aos do original.

O que comparar (e o que não comparar):

- **Compare pixels, não o arquivo original byte a byte.** Os quatro oficiais com comentário perdem o comentário e o LF final quando regravados. O arquivo muda, a imagem não.
- **O P5 regravado tem tamanho previsível:** `15 + L²` bytes até 512 e `17 + L²` em 1024 (tabela da seção 1). Para os 35 oficiais sem comentário, o P5 regravado deve ser **idêntico byte a byte** ao original, porque o cabeçalho deles já é o mínimo. Isso é uma hipótese a confirmar com `cmp`, não um resultado medido.
- **P2 → P5 → P2:** o segundo P2 deve ser idêntico byte a byte ao primeiro, pois os dois são gerados pelo mesmo escritor.

### Passo a passo

1. Baixar `imagens_pgm.zip` (39 oficiais) e `images.zip` (5 com ruído) do Dropbox da disciplina e extrair só os PGMs, como no [README](../../README.md#dados-de-entrada-e-reprodução-dos-testes):

   ```sh
   unzip -j ~/Downloads/imagens_pgm.zip '*.pgm' -d dados/oficiais
   unzip -j ~/Downloads/images.zip '*.pgm' -d dados/exemplos
   ```

2. Guardar o SHA-256 dos originais antes de mexer (`sha256sum dados/oficiais/*.pgm > /tmp/antes.sha256`).
3. Rodar a leitura em lote, que já existe: `make check-pgm` e depois `find dados/oficiais dados/exemplos -name '*.pgm' -print0 | sort -z | xargs -0 ./build/test_pgm`. O Cauê registrou `FALHAS=0` nos 44 arquivos em 6/12/2026.
4. Rodar a ida e volta P5→P2→P5 nas 39 imagens. **Ainda não existe** um programa para isso no repositório: a suíte atual faz ida e volta só numa imagem 3×2 sintética. Proposta de próxima mudança (aguarda o ok da equipe): um teste em `tests/` que recebe caminhos pela linha de comando e, para cada um, executa `pgm_ler` → `pgm_escrever(P2)` → `pgm_ler` → `pgm_escrever(P5)` → `pgm_ler`, comparando com `memcmp` e imprimindo uma linha por imagem.
5. Conferir no fim: `sha256sum -c /tmp/antes.sha256` (os originais não podem mudar).

### Testes pequenos que dá para conferir à mão

Todos estes já estão em [`tests/test_pgm.c`](../../tests/test_pgm.c); a coluna "esperado" pode ser calculada no papel:

| Entrada | Esperado | Por quê |
|---|---|---|
| `P2\n2 1\n15\n3 15\n` (15 B) | `2×1`, `maxval 15`, pixels `[3, 15]` | exemplo da seção 1 |
| P5 cujo raster começa com `23 0A 20` | pixels `35, 10, 32` | no raster, `#`, LF e espaço são pixels |
| P5 + `0A` | `PGM_OK` | LF final tolerado |
| P5 + `0A 0A` ou `0D 0A` | `PGM_EXCEDENTE` | só um LF é aceito |
| `P5\n2 1\n255\nX` (falta 1 byte) | `PGM_TRUNCADO` | raster com 1 de 2 bytes |
| `maxval` `0` ou `256` | `PGM_MAXVAL` | fora de `1..255` |
| `P2\n1 1\n15\n16\n` | `PGM_AMOSTRA` | 16 > `maxval` 15 |
| `P2\n1 1\n15\n-1\n` | `PGM_FORMATO` | `-` não é dígito |
| imagem `256×512` | `pgm_dimensoes_trabalho = 0` | não quadrada |
| lados `0`, `64`, `300`, `2048` | `pgm_dimensoes_trabalho = 0` | fora da lista 128/256/512/1024 |
| pixels `{0, 35, 10, 32, 127, 200}` em `3×2`, `maxval 200` | ida e volta P2 e P5 idênticas | `maxval < 255` preservado |

Um caso novo que proponho, simples de conferir à mão: escrever `[3, 15]` (`2×1`, `maxval 15`) em P2 e verificar que o arquivo gerado tem **exatamente** os 15 bytes `P2\n2 1\n15\n3 15\n`. Isso testa o formato do escritor, e não só a ida e volta.

### O que eu executei nesta máquina (7/12/2026)

| Comando | Resultado real |
|---|---|
| `git branch --show-current`, `git status` | `trabalho-final`, árvore limpa, alinhada com `origin/trabalho-final` |
| `gcc -Wall -Wextra -pedantic -std=c11 -Iinclude -c src/pgm.c` e `-c tests/test_pgm.c` (saída numa pasta temporária fora do repositório) | compilou, **0 avisos** (GCC 16.2.0 MinGW-W64) |
| `gcc pgm.o test_pgm.o -o test_pgm.exe` | **falhou na linkagem**: `cannot find -lmsvcrt`, `-lpthread`, `-lshell32`, `-luser32`. A instalação do MinGW em `C:\mingw64` não tem as bibliotecas do Windows. |
| `wsl -e bash -lc 'gcc --version; make --version'` | o Ubuntu do WSL não tem `gcc` nem `make` |
| `ls dados/oficiais dados/exemplos` | vazios: os ZIPs não estão neste computador |

**Pendente:** instalar um compilador que linke (por exemplo, `sudo apt install build-essential` no WSL), extrair os ZIPs e então rodar os passos 3 a 5. Até lá, nenhum resultado de teste é declarado aqui como "passou" nesta máquina.

## 4. Perguntas que dependem de mim e o que falar na apresentação

### Perguntas para o professor Daniel

1. **`maxval < 255`.** Nenhuma imagem oficial tem `maxval < 255`, mas a imagem surpresa pode ter. Hoje o módulo aceita, o A0 guarda o `maxval` num byte extra do cabeçalho e o decoder o devolve. O avaliador usa pico **255** no PSNR (fórmula da §2.2) e exige `maxval` igual nas duas imagens. **Pergunta:** o pico continua 255 quando `maxval < 255`? E a §4 ("`maxval` é o maior elemento") deve ser lida como "limite", como no Netpbm?
2. **LF extra no fim do P5.** Hoje aceitamos 0 ou 1 LF e rejeitamos o resto. **Pergunta:** a imagem surpresa pode trazer outros bytes finais (CRLF, vários LF)? Se o professor quiser tolerância maior, a mudança fica só em `verificar_excedente_p5`.
3. **Imagem surpresa em P2 ou fora das dimensões.** O leitor aceita P2, mas o encoder só aceita lados 128/256/512/1024. **Pergunta:** a surpresa respeita a §2.3?

Essas três já aparecem em parte em [`docs/pgm.md`](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/pgm.md) e na [arquitetura](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/arquitetura.md#questões-para-o-professor-daniel). Aqui elas ficam com o responsável pela frente.

### Roteiro de fala (≈1 minuto)

1. "O PGM tem um cabeçalho em texto e pixels em texto (P2) ou em bytes (P5). Nosso leitor trata os dois."
2. "No P5, depois do `maxval`, vem um único espaço e começa o raster. A partir daí, `#` e LF são pixels; por isso lemos com `fgetc` em modo binário, e não com `fscanf`." (mostrar o exemplo `23 0A`)
3. "Cada parte do cabeçalho tem um erro próprio: assinatura, dimensões, `maxval`, amostra, truncado, excedente. A imagem só é entregue ao chamador se tudo deu certo, e a memória é liberada em caso de erro."
4. "`maxval` é o limite, não o máximo: 29 oficiais têm `maxval` 255 sem nenhum pixel 255."
5. "Quatro oficiais têm um LF depois dos pixels. Lemos o raster inteiro primeiro e aceitamos exatamente um LF; qualquer outra sobra é erro."
6. "O encoder recusa imagens que não sejam quadradas de lado 128, 256, 512 ou 1024, porque o nosso cabeçalho guarda o lado em 2 bits."

Para demonstrar ao vivo: `make check-pgm` e a leitura em lote do passo 3.

## Prompts pessoais

**Entender uma função do PGM**

> Leia primeiro o SKILL.md e depois o documento do desafio. Explique só a função `<nome>` de `src/pgm.c`: entradas, saídas, quem a chama e cada `ErroPGM` que ela pode devolver. Dê um arquivo de até 20 bytes que exercite cada erro e o resultado esperado, calculado à mão. Não altere código.

**Teste de ida e volta nas imagens oficiais**

> Leia primeiro o SKILL.md e depois o documento do desafio. Crie apenas um teste em `tests/` que receba caminhos de PGM pela linha de comando e faça P5 → P2 → P5 com `pgm_ler` e `pgm_escrever`, comparando dimensões, `maxval` e pixels com `memcmp`. Não altere `src/pgm.c`. Compile com `-Wall -Wextra -pedantic -std=c11`, rode nas 39 imagens oficiais, confira o SHA-256 dos originais antes e depois e mostre os comandos e os resultados reais.
