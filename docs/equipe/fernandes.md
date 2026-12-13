# Fernandes — decoder e avaliador

> Antes de começar uma tarefa ou abrir uma sessão com IA, leia o
> [guia da equipe](SKILL.md), o [desafio](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/desafio.md), a
> [arquitetura](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/arquitetura.md) e os arquivos relacionados à tarefa.

Minha frente é **decoder e avaliador**. Preciso entender, testar e
explicar como o arquivo comprimido é transformado em uma imagem PGM
e como são calculados MSE, PSNR e bpp. Este guia descreve o estado
registrado no README; confira o código e os testes antes de alterá-lo.

## 1. Arquivos da minha frente

| Responsabilidade | Arquivos |
|---|---|
| Executável decoder | [`apps/decoder.c`](../../apps/decoder.c) |
| Formatos A0 e A1 | [`include/formato_a0.h`](https://github.com/ccauepereira/sensor-data/blob/bc5fce0/include/formato_a0.h), [`src/formato_a0.c`](https://github.com/ccauepereira/sensor-data/blob/bc5fce0/src/formato_a0.c), [`include/formato_a1.h`](https://github.com/ccauepereira/sensor-data/blob/bc5fce0/include/formato_a1.h), [`src/formato_a1.c`](https://github.com/ccauepereira/sensor-data/blob/bc5fce0/src/formato_a1.c) |
| Reconstrução de blocos | [`include/ambtc.h`](../../include/ambtc/ambtc.h), [`src/ambtc.c`](../../src/ambtc/ambtc.c) |
| Leitura de bits | [`include/bitstream.h`](../../include/formato/bitstream.h), [`src/bitstream.c`](../../src/formato/bitstream.c) |
| Executável avaliador | [`apps/avaliador.c`](../../apps/avaliador.c) |
| Métricas | [`include/metricas.h`](../../include/avaliacao/metricas.h), [`src/metricas.c`](../../src/avaliacao/metricas.c) |
| Leitura e escrita PGM | [`include/pgm.h`](../../include/imagem/pgm.h), [`src/pgm.c`](../../src/imagem/pgm.c) |
| Testes | [`tests/test_a0.c`](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/experimentos/testes_legados/test_a0.c), [`tests/test_a1.c`](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/experimentos/testes_legados/test_a1.c), [`tests/test_metricas.c`](../../tests/test_metricas.c) |

Os módulos de formato, AMBTC, bitstream e PGM são compartilhados com
outras frentes. Combine mudanças em seus contratos com a equipe.

## 2. Decoder: do arquivo comprimido ao PGM

O decoder recebe o arquivo comprimido e reconstrói a imagem sem
consultar o PGM original. O cabeçalho informa a versão do formato,
o lado da imagem, o tamanho do bloco e o `maxval`.

```text
arquivo.bin → ler e validar cabeçalho → identificar A0 ou A1
            → ler e validar blocos → reconstruir pixels → gravar PGM
```

### A0: referência

Cada bloco 4×4 tem dois tons e um mapa de 16 bits. Para cada posição,
o bit `1` seleciona o tom alto `a` e o bit `0` seleciona o tom baixo
`b`. O primeiro pixel corresponde ao bit mais significativo do mapa.

No exemplo da Figura 3, o bloco é gravado como `C2 19 C7 11`:

- `C2` representa `a = 194`;
- `19` representa `b = 25`;
- `C7 11` representa o mapa `1100 0111 0001 0001`.

O decoder percorre esse mapa na ordem dos pixels e recompõe os
16 valores. O formato também exige tons e mapas válidos e rejeita
dados extras após os blocos esperados.

### A1: bit fantasma

O decoder identifica A1 pela versão no cabeçalho:

- Se os dois tons gravados são iguais, o bloco é uniforme e não há
  mapa a ler.
- Se são diferentes, o primeiro tom pertence ao pixel 0. Os 15 bits
  seguintes escolhem entre os dois tons para os pixels restantes.
- Os blocos são concatenados sem alinhamento entre eles; somente o
  último byte pode ter bits de preenchimento, que devem ser zero.

A1 usa uma representação menor, mas deve reconstruir os mesmos pixels
que A0 para a mesma codificação AMBTC. A comparação das 39 imagens
ainda precisa confirmar isso no lote oficial.

### Comandos

Na raiz de `trabalho-final`:

```sh
make encoder decoder
./encoder entrada.pgm saida.bin --formato a1
./decoder saida.bin reconstruida.pgm
./decoder saida.bin reconstruida-p2.pgm --p2
```

O decoder escolhe A0 ou A1 automaticamente. A saída padrão é P5;
`--p2` pede P2. Use caminhos de saída novos: a CLI recusa destinos
existentes.

### O que conferir ao revisar

1. Cabeçalho válido, versão reconhecida, dimensões e `maxval`.
2. Quantidade correta de blocos e rejeição de dados truncados.
3. Tons, mapas, preenchimento e bytes extras conforme o formato.
4. Posição dos pixels e preservação das dimensões e do `maxval`.
5. Tratamento de erros de leitura, escrita e memória, sem substituir
   arquivos existentes.

Consulte os contratos completos em
[`docs/arquitetura.md`](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/arquitetura.md); esta lista não substitui
as regras de cada formato.

## 3. Avaliador: qualidade e taxa

O avaliador recebe a imagem original, a imagem reconstruída e o
arquivo comprimido:

```sh
make avaliador
./avaliador entrada.pgm reconstruida.pgm saida.bin
./avaliador entrada.pgm reconstruida.pgm saida.bin \
  --parametros 'versao=A1;bloco=4' --csv resultados-a1.csv
```

Ele compara as imagens pixel a pixel e conta os bytes físicos do
arquivo comprimido. A medição de bytes não valida o formato binário
nem prova que a imagem foi produzida por aquele arquivo: para isso,
execute o decoder independente e controle os caminhos da rodada.

### Fórmulas

Para `N = largura × altura`, pixels originais `xᵢ` e reconstruídos `yᵢ`:

```text
SSE  = soma((xᵢ - yᵢ)²)
MSE  = SSE / N
PSNR = 10 × log10(255² / MSE)
bpp  = 8 × bytes do arquivo comprimido / N
```

- **MSE:** quanto menor, menor o erro quadrático médio.
- **PSNR:** quanto maior, melhor a reconstrução nessa métrica.
  Se `MSE = 0`, o PSNR é infinito.
- **bpp:** inclui o arquivo inteiro, inclusive cabeçalho e padding.

Exemplo calculável: para os pixels originais `[10, 20]` e
reconstruídos `[12, 18]`, o SSE é `4 + 4 = 8` e o MSE é `4`.
O PSNR é aproximadamente `42,11 dB`. Esse exemplo ilustra as
fórmulas; não representa uma imagem aceita pelo encoder do trabalho.

O avaliador exige dimensões e `maxval` iguais entre as imagens e
usa pico fixo `255`. O tratamento de `inf` no CSV e a política de
`maxval` ainda devem ser confirmados com o professor.

### Categorias e CSV

O limite vale **para cada imagem**, considerando todos os bytes:

| Categoria | Limite | Conferência por bytes |
|---|---:|---|
| A | até 2,0 bpp | `bytes ≤ floor(N / 4)` |
| B | até 1,0 bpp | `bytes ≤ floor(N / 8)` |

Compare os bytes inteiros antes de arredondar o bpp exibido. A0 gasta
2,0 bpp apenas com os blocos; o cabeçalho faz a referência ultrapassar
o teto A.

O CSV padrão é `resultados.csv`, com as colunas:

```csv
imagem,largura,altura,bytes,bpp,mse,psnr,parametros
```

Use um CSV separado para cada rodada e uma instância do avaliador por
arquivo. Confira a política de atualização e recuperação de erros no
[README](../../README.md).

## 4. Testes e próximos passos

```sh
make check-a0
make check-a1
make check-metricas
make check
```

Ao revisar uma mudança, registre o comando, o resultado e ao menos um
caso pequeno com resposta conhecida. Teste também arquivos truncados,
campos inválidos e erros de E/S relacionados à alteração.

A linha de base A0 já foi medida nas 39 imagens oficiais e está em
[`experimentos/a0/`](https://github.com/ccauepereira/sensor-data/tree/trabalho-final/experimentos/a0). A próxima comparação
registrada no README é executar A1 no mesmo conjunto e conferir:

1. Reconstruções e métricas de qualidade de A1 contra A0.
2. Bytes e bpp de cada arquivo completo, inclusive o maior bpp.
3. PSNR médio, tempos, parâmetros e resultados reproduzíveis.
4. Atendimento ao limite da categoria em cada imagem.

Não apresente previsões de tamanho ou resultados sintéticos como
medições do lote oficial.

## 5. Perguntas para a apresentação

- Como o decoder identifica A0 e A1 sem receber uma flag?
- Como um mapa e dois tons viram os 16 pixels de um bloco?
- Por que o primeiro bit do mapa A1 não precisa ser gravado?
- Como detectar truncamento, padding inválido e dados extras?
- Qual a diferença entre SSE, MSE, PSNR e bpp?
- Por que a referência A0 ultrapassa 2,0 bpp?
- Por que o avaliador sozinho não comprova que a reconstrução veio
  do bitstream informado?

## 6. Prompt inicial para uma tarefa

> Leia `docs/equipe/SKILL.md`, `docs/desafio.md`,
> `docs/arquitetura.md` e os arquivos relacionados à tarefa. Confira
> o estado atual do código antes de propor alterações. Trabalhe em
> uma mudança pequena por vez, preserve os contratos A0/A1 e explique
> como validar o comportamento com um exemplo calculável. Informe os
> comandos e resultados dos testes e registre o auxílio de IA conforme
> o README.
>
> Minha tarefa atual: [descrever aqui].
