# Compressor de Imagens em Tons de Cinza — AMBTC com VOLANTE

Projeto em C11 desenvolvido para o Trabalho Final de Laboratório de Programação (IFCE Maracanaú, prof. Daniel Ferreira). O compressor reduz imagens em tons de cinza no formato **PGM** usando **AMBTC** como base e a estratégia **VOLANTE** para cumprir o limite da **Categoria B** (**até 1,0 bit por pixel** em cada imagem, buscando o maior PSNR médio).

## Equipe

| Integrante | Matrícula |
|---|---:|
| Ana Marcela Lucena Pontes | 20261045050426 |
| Bruno Vinicius Peregrino Bomfim | 20261045050043 |
| Ruan Fernandes Azevedo | 20261045050353 |
| Cauê Cavalcante Pereira | 20261045050612 |

---

## Fluxo principal

```mermaid
flowchart LR
    PGM["Imagem PGM"] --> ENC["encoder (VOLANTE)"]
    ENC --> BIN["Arquivo comprimido (.bin)"]
    BIN --> DEC["decoder"]
    DEC --> REC["Imagem reconstruída (.pgm)"]
    PGM --> AVAL["avaliador"]
    REC --> AVAL
    BIN --> AVAL
    AVAL --> CSV["CSV de métricas"]
```

1. **PGM:** formato de imagem em tons de cinza (`P2` texto ou `P5` binário) com dimensões quadradas de lado 128, 256, 512 ou 1024 e `maxval` entre 1 e 255.
2. **AMBTC:** divide regiões em blocos 4×4 e representa cada bloco por dois tons e um mapa binário, utilizando busca de menor erro quadrático dentro do bloco.
3. **VOLANTE:** analisa a imagem em macroblocos de 8×8 pixels e escolhe, entre quatro representações (1 tom uniforme, mapa reduzido 4×4 interpolado para 8×8, mapa completo 8×8 ou quatro blocos AMBTC 4×4), a combinação que reduz mais o erro mantendo o arquivo físico completo dentro de **1,0 bpp** ($\lfloor W^2 / 8 \rfloor$ bytes).
4. **Decoder (`./decoder`):** lê apenas o arquivo `.bin` autossuficiente e reconstrói a imagem PGM sem acesso à imagem original.
5. **Avaliador (`./avaliador`):** compara a imagem original, a reconstruída e o tamanho físico do `.bin`, gerando as métricas no terminal e em CSV.

---

## Estrutura do projeto

```text
.
├── apps/                       # Programas executáveis (encoder.c, decoder.c, avaliador.c)
├── include/
│   ├── imagem/pgm.h            # Interface de leitura e escrita PGM
│   ├── ambtc/ambtc.h           # Núcleo AMBTC 4x4 (clássico e corte de menor erro)
│   ├── formato/bitstream.h     # Fluxo contínuo de bits MSB-first
│   ├── volante/
│   │   ├── volante.h           # Orçamento, análise 8x8, seleção λ viável e codec
│   │   ├── passarinho.h        # Busca local experimental e estatísticas
│   │   ├── formato_volante.h   # Cabeçalho binário, serialização e proteção de arquivos
│   │   └── interpolacao_mapa.h # Interpolação bilinear inteira de mapa 4x4 para 8x8
│   └── avaliacao/metricas.h    # Cálculo de SSE, MSE, PSNR, bpp e CSV
├── src/                        # Implementação correspondente aos módulos de include/
├── tests/                      # Suítes automatizadas de teste em C
├── scripts/                    # Script auxiliar de avaliação em lote e geração de CSV
├── resultados/                 # Resultados oficiais validados da Categoria B
├── saidas/                     # Pastas preparadas para bitstreams e reconstruções geradas
├── docs/
│   ├── equipe/                 # Guias individuais da equipe e SKILL.md
│   └── estudo/                 # Notebook didático e figuras de estudo
├── Makefile
└── README.md
```

*(Experimentos exploratórios, bancadas históricas e relatórios de desenvolvimento ficam preservados na branch `trabalho-final`.)*

---

## Compilação e comandos do Makefile

### Requisitos
- **Compilador C11 e Make:** `gcc` e `make` (Linux ou MinGW/MSYS2 no Windows).
- **Opcional:** `python3` para o script auxiliar `scripts/avaliar_volante.py`.

### Comandos principais

Na raiz do repositório:

```sh
make            # compila ./encoder, ./decoder e ./avaliador
make check      # compila e executa todas as 8 suítes de teste em C
make demo       # demonstra o fluxo completo em 1 imagem PGM (saída em build/demo/)
make benchmark  # avalia todas as imagens de dados/oficiais/ (saída em build/benchmark/)
make clean      # remove executáveis, objetos e arquivos temporários de build/
make help       # lista os comandos disponíveis
```

---

## Como usar o compressor diretamente

Os programas **não sobrescrevem** arquivos de destino já existentes.

```sh
# 1. Comprimir uma imagem PGM com o VOLANTE (<= 1,0 bpp)
./encoder caminho/imagem.pgm saidas/bitstreams/imagem.bin

# 2. Reconstruir a imagem a partir do arquivo comprimido (P5 padrão; use --p2 para ASCII)
./decoder saidas/bitstreams/imagem.bin saidas/reconstruidas/imagem.pgm

# 3. Avaliar e registrar no CSV oficial
./avaliador caminho/imagem.pgm saidas/reconstruidas/imagem.pgm saidas/bitstreams/imagem.bin \
  --parametros volante --csv build/resultados.csv
```

### PASSARINHO (experimental)

PASSARINHO é o apelido dado pela equipe à busca local por trocas aplicada às escolhas do VOLANTE.

Ative com `./encoder entrada.pgm saida-nova.bin --passarinho`. Use também
`--estatisticas` para ver SSE previsto, bits antes do padding, contagem
de trocas do preenchimento, economias e trocas simples ou duplas do PASSARINHO,
além do tempo de CPU da busca. A chamada sem flag usa o preenchimento marginal
corrigido. O mesmo decoder lê a referência e as duas variantes medidas.

Depois do lambda e dos ajustes atuais do VOLANTE, o PASSARINHO compara os
custos e os erros das representações que o encoder já calculou, incluindo
os quatro quadrantes AMBTC. Pode promover um bloco com a folga que sobrou
ou baratear um bloco para financiar a promoção de outro. Por exemplo,
liberar 32 bits custa 25 de SSE, e aplicar os 32 bits em outro bloco economiza
60 de SSE. O custo total fica igual e o SSE cai 35. A busca também aplica opções mais baratas com SSE igual ou menor antes
de escolher os doadores. Todas as mudanças respeitam o teto físico de 1 bpp.

A busca visita os blocos em ordem de leitura, usa no máximo um doador por
promoção e pode parar antes do ótimo global. A CLI informa quando termina
no teto de 32 rodadas sem uma rodada estável. Consulte a
[comparação das correções](experimentos/correcoes_volante/README.md) e o
[experimento anterior](experimentos/passarinho/README.md).

### VOLANTE misto (experimental)

```sh
./encoder entrada.pgm saida-nova.bin --misto --estatisticas
./decoder saida-nova.bin reconstruida-nova.pgm
```

O formato V5 oferece mais representações ao VOLANTE, incluindo quadrantes
AMBTC, planos e paletas. O decoder atual lê V4 e V5 a partir do cabeçalho.
`--estatisticas` mostra o SSE previsto, os bits antes do padding e um
limite inferior de SSE para os candidatos gerados. Nas 39 oficiais,
todos os arquivos ficaram em até **1,000000 bpp**. A média das 38
imagens com PSNR finito foi **34,243172 dB**. A imagem
`gray21.512.pgm` foi reconstruída exatamente e tem PSNR `inf`.
A comparação e os
comandos de reprodução estão no [experimento de Categoria B](experimentos/pesquisa_b/README.md).

### Pesquisa de versão 6

`--preditivo=31` ativa os candidatos experimentais de borda e resíduo
cosseno, com tons preditivos e mapas compactos no VOLANTE. O formato é
experimental e mantém AMBTC 4×4 entre os candidatos. O decoder usa o
cabeçalho para distinguir V4, V5 e V6.

Na mesma seleção de 37 imagens com PSNR finito, o V5 obteve **34,123737 dB**
e o V6 mediu **36,258681 dB**. `gray21.512.pgm` e `ruler.512.pgm`
foram reconstruídas exatamente no V6. Todos os 39 arquivos
permaneceram em até 1 bpp. O [relatório da pesquisa](experimentos/volante40/README.md)
reúne o lote, as limitações e as dúvidas de conformidade.

### Revisão da V6 e quantização por custo

`--preditivo=95 --residuo-ajustado` ativa dois passos de quantização
adicionais e considera o custo dos símbolos na geração do resíduo.
Na lista comum de 37 imagens, a média passou de 36,258681 dB na V6
original para **36,566664 dB**. As 39 saídas cumpriram 1 bpp físico.
O [relatório após a auditoria](experimentos/volante_pos_auditoria/README.md)
separa o efeito da correção DIV-002 das novas opções e preserva os
resultados negativos da rodada.

### Como fornecer as 39 imagens oficiais localmente

O diretório `dados/` não é versionado na entrega. Para reproduzir o benchmark oficial localmente:

1. Crie a pasta e extraia as 39 imagens PGM oficiais dentro dela:
   ```sh
   mkdir -p dados/oficiais
   # extraia os 39 arquivos .pgm oficiais em dados/oficiais/
   ```
2. Execute `make benchmark` (ou indique outro diretório com `make benchmark BENCH_DIR=/caminho/das/imagens`).
3. Para conferir os SHA-256 da entrega V1+M01, compile o commit de referência
   e execute a [comparação reproduzível](experimentos/correcoes_volante/README.md#reprodução).
   O manifesto da entrega registra os artefatos daquele commit.

Para demonstrar em uma única imagem fora de `dados/oficiais/`:

```sh
make demo DEMO_IMG=/caminho/para/imagem.pgm
```

Quando as imagens não estiverem presentes no diretório esperado, `make demo` e `make benchmark` interrompem com aviso claro indicando onde colocá-las ou qual variável informar.

---

## Referência da entrega (Categoria B — 39 imagens)

Os resultados validados da entrega estão em [resultados/categoria_b/resultados.csv](resultados/categoria_b/resultados.csv) (com metadados em [resultados/metadados.txt](resultados/metadados.txt) e manifesto dos 39 bitstreams e 39 reconstruções em [resultados/categoria_b/artefatos_v1_m01.sha256](resultados/categoria_b/artefatos_v1_m01.sha256)).

| Métrica nas 39 imagens oficiais | Valor medido com arquivos físicos |
|---|---:|
| Imagens dentro do limite de 1,0 bpp | **39 / 39** |
| Tamanho total dos 39 arquivos `.bin` | **1.202.812 bytes** |
| Taxa máxima física (`bpp`) | **1,000000 bpp** |
| **PSNR médio exato (sobre SSE real)** | **31,896791506 dB** *(31,896792 dB)* |
| PSNR médio a partir das 6 casas do CSV | 31,896791 dB |

Com a revisão do VOLANTE, o preenchimento corrigido mediu **31,956364 dB**.
Com o PASSARINHO corrigido também ativado, a média foi **31,956403 dB**.
Cada configuração manteve os 39 arquivos em até 1 bpp.
[Resultados por imagem](experimentos/correcoes_volante/comparacao.csv).

### Formato do CSV gerado

```csv
imagem,largura,altura,bytes,bpp,mse,psnr,parametros
```

### Métricas

- **bpp (bits por pixel):** `8 × bytes_do_arquivo / (largura × altura)`, contando o arquivo físico inteiro em disco (cabeçalho, dados e preenchimento final).
- **MSE:** erro quadrático médio entre os pixels originais e reconstruídos (`SSE / (largura × altura)`).
- **PSNR:** `10 × log10(255² / MSE)` em decibéis, usando pico 255 conforme o enunciado (`inf` quando `MSE = 0`).

---

## Estudo e documentação da equipe

- [Notebook de estudos (AMBTC e VOLANTE)](docs/estudo/notebook_estudos.ipynb)
- [Guia de uso de IA da equipe (SKILL.md)](docs/equipe/SKILL.md)
- Guias individuais: [Ana Marcela](docs/equipe/marcela.md), [Bruno](docs/equipe/bruno.md), [Cauê](docs/equipe/caue.md) e [Ruan Fernandes](docs/equipe/fernandes.md).

## Declaração de uso de IA

A equipe utilizou assistentes de IA generativa (Antigravity/Gemini, ChatGPT e Codex) como apoio à organização modular, revisão de código, criação e execução de testes automatizados e documentação. Todas as decisões técnicas, validações nos dados oficiais e responsabilidade pelo código entregue são da equipe. Os registros detalhados estão em [docs/equipe/SKILL.md](docs/equipe/SKILL.md) e na branch de desenvolvimento `trabalho-final`.

Nesta versão experimental, o ChatGPT Codex implementou o PASSARINHO, os testes
e a rotina de comparação. O pedido central foi “implemente uma busca local
por trocas depois da seleção do VOLANTE, usando os candidatos e custos reais”.
A validação comparou a referência, o decoder independente, um oráculo em
casos pequenos e os pixels reconstruídos nas 39 imagens. A revisão humana e
o parecer final sobre integração à entrega cabem à equipe. A auditoria inicial
do Agy embasou a revisão DIV-003 e as economias B1/B2. Nesta revisão, o Codex
adaptou a fila do patch e os testes sintéticos, recompilou as três versões e
conferiu o lote e os bitstreams contra a auditoria. O conjunto revisado está
disponível para a próxima auditoria do Agy.

No VOLANTE misto, a Codex pesquisou a literatura, adaptou as bancadas da
equipe, implementou a escrita e leitura V5 e conferiu os 39 arquivos
decodificados. O pedido foi pesquisar candidatos para aumentar o PSNR
até 1 bpp e comparar a seleção com um oráculo. O relatório registra a
reprodução e os pontos para revisão pelo Agy e pela equipe.

## Pendências externas (laboratório e professor)

- Confirmar o tempo de execução no computador do laboratório (limite de 60 s por imagem, com medições locais separadas por configuração).
- Confirmar validação nativa em Windows (além do suporte a `.exe` no `Makefile`).
- Confirmar com o professor a política para `PSNR = inf`, pico 255 quando `maxval < 255`, `LF` final em `P5` e uso da interface adaptada de `pgm.c`.
- Retirar comentários do corpo dos fontes na apresentação conforme a §6, preservando o cabeçalho de identificação.
