# Compressão de imagens em tons de cinza

Projeto acadêmico em C11 que comprime imagens PGM usando **AMBTC** e uma estratégia própria, chamada **VOLANTE**, para escolher onde gastar os bits.

Este README explica o projeto pelo que cada parte faz. Os nomes internos curtos do código não são usados como nomes das ideias.

## Equipe

| Integrante | Matrícula |
|---|---:|
| Ana Marcela Lucena Pontes | 20261045050426 |
| Bruno Vinicius Peregrino Bomfim | 20261045050043 |
| Ruan Fernandes Azevedo | 20261045050353 |
| Cauê Cavalcante Pereira | 20261045050612 |

## O projeto em um minuto

A imagem original passa pelo codificador, que representa regiões usando poucos valores e mapas de bits. O arquivo comprimido guarda o que o decodificador precisa para reconstruir a imagem. O avaliador compara a reconstrução com a original.

```mermaid
flowchart LR
    PGM["Imagem original PGM"] --> ENC["Codificador"]
    ENC --> BIN["Arquivo comprimido"]
    BIN --> DEC["Decodificador"]
    DEC --> REC["Imagem reconstruída"]
    PGM --> MET["Avaliador"]
    REC --> MET
    BIN --> MET
    MET --> CSV["Métricas e CSV"]
```

O decodificador recebe somente o arquivo comprimido. Ele não precisa da imagem original para reconstruir os pixels.

## O que é AMBTC

Uma imagem em tons de cinza é uma matriz de intensidades. O AMBTC divide a matriz em blocos e representa os pixels de cada bloco com dois tons e um mapa binário.

Neste projeto, o bloco de referência tem **4×4 pixels**:

1. O codificador separa os pixels em dois grupos de intensidade.
2. Calcula um tom representativo para cada grupo.
3. Grava os dois tons e um mapa com um bit para cada posição.
4. Na reconstrução, cada bit indica qual dos dois tons ocupará aquela posição.

Um bit do mapa não guarda o valor original do pixel; ele escolhe entre os dois tons transmitidos.

```mermaid
flowchart LR
    B["Bloco original 4×4"] --> C["Separar em dois grupos"]
    C --> T["Calcular dois tons"]
    C --> M["Montar mapa de 16 bits"]
    T --> R["Tons + mapa"]
    M --> R
    R --> D["Reconstruir 16 pixels"]
```

Na Figura 3 do enunciado, a divisão clássica produz os tons **194** e **25** e o mapa **0xC711**. O exemplo completo, com somas, posições e matriz reconstruída, está em [docs/ambtc.md](docs/ambtc.md).

### Como o codificador escolhe os dois tons

O projeto tem duas maneiras de escolher a divisão:

- **Divisão pela média:** compara os pixels com a média do bloco e calcula os tons dos dois grupos.
- **Busca da menor distorção:** ordena os valores do bloco, testa divisões possíveis entre intensidades diferentes, reconstrói cada opção e mantém a que produz o menor SSE.

SSE é a soma dos erros quadráticos: calcula-se a diferença entre cada pixel original e reconstruído, eleva-se ao quadrado e somam-se os resultados. Menor SSE significa menor erro naquele bloco. As duas estratégias usam a mesma representação AMBTC; o que muda é a escolha dos tons e do mapa.

## Como o VOLANTE trabalha com o limite de 1 bpp

A Categoria B permite no máximo **1,0 bit por pixel (bpp)** em cada imagem. O limite considera o arquivo inteiro: cabeçalho, sinalização, dados dos blocos e padding final.

Para largura W e altura H, o teto físico é:

**limite em bytes = piso(W × H / 8)**

A imagem é percorrida em macroblocos de **8×8 pixels**. Para cada macrobloco, o codificador calcula duas opções:

- **Econômica:** um tom para os 64 pixels; custa 9 bits incluindo a sinalização da opção.
- **Detalhada:** divide em quatro blocos 4×4 e aplica AMBTC em cada um; custa de 65 a 125 bits, conforme os blocos sejam uniformes ou tenham dois tons.

O codificador mede o SSE das duas reconstruções. Quando a detalhada reduz o erro, calcula quanto erro ela elimina e quantos bits extras exige:

- **ganho de qualidade = SSE econômico − SSE detalhado**
- **custo adicional = bits da opção detalhada − bits da opção econômica**
- **prioridade = ganho de qualidade / custo adicional**

O VOLANTE ordena as opções pela redução de SSE por bit adicional. Compara essas razões por multiplicação cruzada em inteiros, sem arredondar a divisão. Em caso de empate, prefere o menor custo adicional e depois a posição mais cedo na imagem. Se uma opção não cabe no orçamento restante, pula para a próxima que talvez caiba.

```mermaid
flowchart TD
    I["Analisar macrobloco 8×8"] --> S["Medir opção econômica"]
    I --> D["Medir quatro blocos AMBTC 4×4"]
    S --> G["Calcular ganho e bits extras"]
    D --> G
    G --> O["Ordenar ganho por bit"]
    O --> F{"Cabe no orçamento?"}
    F -- "Sim" --> P["Escolher opção detalhada"]
    F -- "Não" --> N["Pular e testar a próxima"]
    P --> R["Gravar na ordem da imagem"]
    N --> R
```

**Os bits não são retirados de um macrobloco para serem transferidos a outro.** O codificador começa com todos na opção econômica e usa a folga total do arquivo para escolher promoções. O método é guloso e determinístico; não garante a combinação global de menor erro.

## Implementações

| Implementação | O que faz |
|---|---|
| **Implementação 1 — Leitura de imagens e fluxo de bits** | Lê e grava PGM, lê e grava bits e valida os fluxos. |
| **Implementação 2 — AMBTC de referência** | Codifica e reconstrói blocos 4×4 pela divisão clássica baseada na média. |
| **Implementação 3 — Representação compacta** | Reduz o custo de blocos uniformes e de mapas, preservando a reconstrução definida pelo AMBTC. |
| **Implementação 4 — Busca da divisão de menor erro** | Testa cortes possíveis e escolhe os tons e o mapa com menor SSE, sem mudar a regra de reconstrução. |
| **Implementação 5 — Base da Categoria B** | Usa macroblocos 8×8 com a opção econômica de um tom, contando cabeçalho e padding no limite. |
| **Implementação 6 — VOLANTE** | Escolhe quais macroblocos recebem a representação detalhada, respeitando o orçamento físico de 1,0 bpp. |
| **Implementação 7 — Validação adversarial e lote oficial** | Verifica taxa, reconstrução, decodificador, reprodutibilidade e as 39 imagens oficiais. |
| **Implementação 8 — V1 interpolado** | Compara modos uniforme, mapa interpolado 4×4→8×8, mapa completo 8×8 e quatro AMBTC 4×4 sob o mesmo orçamento. |

As implementações 5 e 6 usam o mesmo formato de arquivo. O decodificador identifica as opções pelo cabeçalho e reconstrói cada macrobloco na ordem correta.

## Resultados medidos

### 39 imagens oficiais

A maratona registrada em [experimentos/b2_maratona/resumo.md](experimentos/b2_maratona/resumo.md) colocou **39 de 39 imagens** dentro do teto físico da Categoria B. A média de PSNR registrada passou de **22,817602 dB** na representação econômica para **31,722597 dB** com o VOLANTE. O maior tempo local de codificação medido foi **0,289782 s**.

Esse tempo foi medido em uma máquina local; ainda precisa ser confirmado no computador do laboratório.

### Cinco imagens de exemplo com ruído

Esses arquivos foram avaliados separadamente e não fazem parte das 39 imagens oficiais. Todos ficaram dentro de 1,0 bpp; a média registrada passou de **16,925385 dB** para **21,818524 dB**.

### Testes

O relatório da maratona registra suítes C e Python, compilação com avisos estritos, ASan/UBSan, testes do seletor contra referência independente, entradas adversariais do decodificador e comparação de reprodutibilidade. Consulte o relatório para comandos, condições e limitações.

## Como compilar e executar

Na raiz do repositório:

```sh
make encoder decoder avaliador
make check
```

Exemplo básico:

```sh
./encoder entrada.pgm comprimida.bin
./decoder comprimida.bin reconstruida.pgm
./avaliador entrada.pgm reconstruida.pgm comprimida.bin --csv resultados.csv
```

Para escolher a busca de menor erro ou o VOLANTE, a CLI atual exige opções com identificadores internos:

```sh
./encoder entrada.pgm comprimida.bin --formato a1 --corte otimo
./encoder entrada.pgm comprimida.bin --formato v0 --volente guloso
./encoder entrada.pgm comprimida-v1.bin --formato v1
```

Os identificadores nas opções existem por compatibilidade com o código. Neste documento, as implementações são chamadas pelo que fazem. Consulte as opções disponíveis com ./encoder --ajuda e ./decoder --ajuda.

## Onde encontrar o código

| Parte | Arquivos principais | O que procurar |
|---|---|---|
| Programas | apps/encoder.c, apps/decoder.c, apps/avaliador.c | Argumentos e ligação entre os módulos. |
| Leitura e escrita PGM | include/pgm.h, src/pgm.c | Cabeçalho, dimensões, intensidade máxima e pixels. |
| AMBTC 4×4 | include/ambtc.h, src/ambtc.c | Tons, mapa, reconstrução e cálculo do SSE. |
| Representações e formatos binários | include/formato_a0.h, include/formato_a1.h, include/formato_v0.h, include/formato_v1.h e arquivos correspondentes em src/ | Cabeçalho, sinalização, custos e serialização. |
| VOLANTE | include/volente_btv.h, src/volente_btv.c | Ordenação dos candidatos e seleção sob a folga de bits. |
| Fluxo de bits | include/bitstream.h, src/bitstream.c | Leitura/escrita contínua, padding e erros de entrada/saída. |
| Métricas | include/metricas.h, src/metricas.c | SSE, MSE, PSNR, bpp e CSV. |
| Verificações | tests/ e Makefile | Testes unitários, integração e alvos de compilação. |

## Métricas em palavras simples

- **SSE:** soma dos erros quadráticos dos pixels; serve para comparar reconstruções.
- **MSE:** SSE dividido pela quantidade de pixels.
- **PSNR:** medida em decibéis derivada do MSE. Em geral, PSNR maior indica erro menor. Se MSE for zero, o PSNR é infinito.
- **bpp:** bits do arquivo divididos pela quantidade de pixels. Para o limite da categoria, contam os bytes físicos completos, incluindo cabeçalho e padding.

A regra de classificação para PSNR infinito ainda precisa ser confirmada com o professor.

## Ideias e uso de inteligência artificial

Cauê propôs as ideias e definiu a direção dos experimentos. A ideia do **VOLANTE** veio de uma inspiração conceitual dele ao observar no **nnInteractive** componentes/agentes que participam da escolha de uma segmentação. Cauê adaptou essa inspiração para outro problema: escolher quais regiões da imagem recebem mais bits sem ultrapassar o limite de compressão. O algoritmo do compressor foi desenvolvido para este projeto; não é uma implementação do nnInteractive.

As ferramentas de IA foram usadas principalmente como **apoio à codificação**: transformar especificações e decisões da equipe em código, sugerir e ampliar testes, ajudar a investigar falhas e organizar a documentação. A equipe definiu objetivos e critérios, revisou as alterações e os resultados, e é responsável por compreender e apresentar o trabalho.

## Para estudar mais

- [Requisitos do trabalho](docs/desafio.md)
- [Arquitetura e decisões técnicas](docs/arquitetura.md)
- [AMBTC explicado com o exemplo do enunciado](docs/ambtc.md)
- [Leitura e escrita de bits](docs/bitstream.md)
- [Leitura e escrita PGM](docs/pgm.md)
- [Ideias e planejamento do VOLANTE](docs/equipe/ideias_volante_btv.md)
- [Relatório completo dos testes da Categoria B](experimentos/b2_maratona/resumo.md)
- [Simulação de candidatos experimentais 4×4 da Categoria B](experimentos/b_mapa_parcial/README.md) (`make bancada-mapa-parcial` e `make check-mapa-parcial`)
- [Experimentos VOLANTE B (M2 e S1) e registro da Sessão 01](experimentos/marcela_volante_b/README.md)
- [Guia de uso de IA da equipe](docs/equipe/SKILL.md)
