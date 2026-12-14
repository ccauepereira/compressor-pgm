# Compressor PGM com AMBTC e VOLANTE

Trabalho final de Laboratório de Programação do IFCE, desenvolvido por Cauê Cavalcante Pereira, Ana Marcela Lucena Pontes, Bruno Vinicius Peregrino Bomfim e Ruan Fernandes Azevedo.

O projeto comprime imagens em tons de cinza. Na Categoria B, cada arquivo completo deve ter até 1 bit por pixel, contando cabeçalho e preenchimento. A implementação escolhida combina representações baseadas em AMBTC, mapas compactos e resíduos, escolhidas pelo VOLANTE.

## Compilação e execução

É necessário um compilador C11, Make e a biblioteca matemática padrão. Python 3 é usado nos testes adicionais e scripts de pesquisa. Para repetir as medições publicadas, use otimização `-O2`.

```sh
make CFLAGS='-Wall -Wextra -Werror -pedantic -O2 -std=c11'
make test
make run
```

O alvo `make run` usa a configuração escolhida e grava as saídas em uma pasta nova dentro de `build/`. O comando abaixo permite escolher os caminhos. Use caminhos de saída ainda inexistentes. A opção `--preditivo=95` habilita os recursos desse perfil, `--residuo-ajustado` avalia o custo dos coeficientes, `--omitir-flag-final` usa a sintaxe V7 e `--mapa-ambtc=ambos` acrescenta o mapa compacto com e sem resíduo. `--estatisticas` mostra bits e SSE previstos.

```sh
./encoder entrada.pgm saida.bin --preditivo=95 --residuo-ajustado --omitir-flag-final --mapa-ambtc=ambos --estatisticas
./decoder saida.bin reconstruida.pgm
./avaliador entrada.pgm reconstruida.pgm saida.bin --parametros mapa_ambtc --csv resultados.csv
```

Sem opções, o encoder usa o VOLANTE V4. A referência V7 usa as três primeiras opções do encoder acima e dispensa `--mapa-ambtc=ambos`. Os alvos `make demo` e `make benchmark` também usam o encoder sem opções e precisam de imagens em `dados/oficiais/` ou de `DEMO_IMG` e `BENCH_DIR`. Os alvos recriam seus diretórios em `build/`. `make clean` remove os arquivos de compilação e essas saídas. `make help` lista os alvos.

## Como funciona

```mermaid
flowchart LR
 P[Imagem PGM] --> E[Encoder]
 E --> C[Candidatos e VOLANTE]
 C --> B[Bitstream]
 B --> D[Decoder]
 D --> R[PGM reconstruído]
 P --> A[Avaliador]
 R --> A
 B --> A
```

No AMBTC, os pixels de um bloco são divididos pela média em dois grupos. As médias dos grupos fornecem dois tons e o mapa binário indica qual tom usar em cada posição. O núcleo básico 4×4 está em `src/ambtc/ambtc.c`.

Na configuração escolhida, um candidato 8×8 aproxima um mapa de dois tons por um corte reto. Outro candidato soma à reconstrução uma aproximação do resíduo, obtida pela diferença entre original e base. O projeto também oferece resíduo calculado sobre uma base uniforme. O VOLANTE compara esses candidatos com planos, paletas, AMBTC e outras representações.

```mermaid
flowchart TD
 G[Gerar candidatos por macrobloco] --> M[Medir SSE e custo em bits]
 M --> F[Manter fronteira de custo e erro]
 F --> L[Seleção por lambda e preenchimento]
 L --> O[Conferir orçamento e escrever escolhas]
```

O encoder reserva os bits fixos, calcula custo e SSE para cada candidato e seleciona alternativas dentro do orçamento. O decoder recebe apenas o bitstream. O formato escolhido usa assinatura `0xAC`, subversão 0, dimensões, escala, flags, âncoras e dados dos blocos. O decoder também suporta os formatos VOLANTE V4 a V7. O PASSARINHO é uma busca de trocas disponível em outra configuração experimental e não é chamado pelo caminho escolhido acima.

O avaliador calcula SSE como soma dos quadrados das diferenças, MSE dividindo SSE pelo número de pixels, e PSNR usando pico 255. O bpp considera os bytes físicos completos. Com SSE zero, o PSNR é infinito. A representação desse valor para classificação precisa ser confirmada com o professor.

## Organização e arquitetura

`apps/` contém os pontos de entrada de encoder, decoder e avaliador. `include/` declara as interfaces e `src/` contém suas implementações, organizadas em imagem, AMBTC, formato, VOLANTE e avaliação. Essa separação permite testar os contratos sem depender da linha de comando. `tests/` contém testes C e Python. `docs/` reúne os guias e o [notebook de estudos](docs/estudo/notebook_estudos.ipynb). `experimentos/` preserva medições e histórico da equipe.

## Resultados

As médias abaixo usam as mesmas 37 imagens finitas, a partir de arquivos reais com teto de 1 bpp. As imagens `gray21.512.pgm` e `ruler.512.pgm` tiveram SSE zero e PSNR infinito.

| Configuração | Código e flags | PSNR médio auxiliar | Situação |
| --- | --- | ---: | --- |
| Referência V6 | `64490d0`, `--preditivo=95 --residuo-ajustado` | 36,566664 dB | Experimento auditado |
| V7 | `26ce1fb`, referência V6 e `--omitir-flag-final` | 36,621602 dB | Experimento auditado |
| Mapa compacto com resíduo | `6a52729`, comando acima | 36,647659 dB | Versão escolhida, auditada |

O CSV da configuração escolhida está em [resultados/categoria_b/resultados.csv](resultados/categoria_b/resultados.csv). O resultado V4 anterior foi preservado em [resultados_v4_historico.csv](resultados/categoria_b/resultados_v4_historico.csv). Na última linha, as 39 saídas ficaram em até 1 bpp e somaram 1.188.226 bytes. Houve 37 melhoras e dois empates perante V7. Veja [comparação por imagem](experimentos/volante_ambtc_mapa/comparacao.csv). O tempo máximo precisa ser verificado no computador do laboratório.

## Uso de IA e pendências

Codex auxiliou o desenho, a implementação, os testes e a documentação da V7 e do mapa compacto, incluindo `src/volante/residual.c`, `src/volante/predicao.c`, `src/volante/misto.c` e os testes correspondentes. As sugestões foram verificadas com vetores de bytes, builds com sanitizadores, decoder independente, SSE calculado em Python e comparação de hashes. O [comparação do experimento](experimentos/volante_ambtc_mapa/comparacao.csv) descreve as verificações. Um pedido registrado no guia da equipe foi “Leia o enunciado e o código antes de editar”; outro pediu para conferir cada mudança com um exemplo pequeno em C. [Guia de trabalho com IA](docs/equipe/SKILL.md).

O registro histórico menciona contribuições de outras ferramentas. A equipe deve preencher a lista completa de ferramentas e versões, os prompts usados e a revisão humana efetivamente realizada antes da entrega.

A leitura do PDF oficial e a regra de classificação com PSNR infinito dependem de confirmação. A equipe deve revisar o formato escolhido, validar os tempos no laboratório e preparar os fontes apresentados conforme o enunciado.
