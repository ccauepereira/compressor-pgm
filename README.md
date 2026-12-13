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
│   │   ├── formato_volante.h   # Cabeçalho binário, serialização e proteção de arquivos
│   │   └── interpolacao_mapa.h # Interpolação bilinear inteira de mapa 4x4 para 8x8
│   └── avaliacao/metricas.h    # Cálculo de SSE, MSE, PSNR, bpp e CSV
├── src/                        # Implementação correspondente aos módulos de include/
├── tests/                      # Suítes automatizadas de teste em C
├── scripts/                    # Script auxiliar de avaliação em lote e geração de CSV
├── dados/oficiais/             # 39 imagens PGM oficiais do conjunto de avaliação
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
make check      # compila e executa todas as 7 suítes de teste em C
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

### Reprodução rápida após clonar o repositório

As **39 imagens PGM oficiais** já estão versionadas em `dados/oficiais/`. Após clonar o repositório, basta executar:

```sh
git clone https://github.com/ccauepereira/sensor-data.git
cd sensor-data
make check      # compila e executa todas as 7 suítes de teste em C
make demo       # executa o fluxo completo em dados/oficiais/house.pgm (saída em build/demo/)
make benchmark  # avalia todas as 39 imagens de dados/oficiais/ (saída em build/benchmark/)
```

Para demonstrar em outra imagem específica ou avaliar outro diretório:

```sh
make demo DEMO_IMG=dados/oficiais/ruler.512.pgm
make benchmark BENCH_DIR=/caminho/das/imagens
```

Para conferir também todos os hashes SHA-256 dos 39 bitstreams e 39 reconstruções contra o manifesto oficial:

```sh
python3 scripts/avaliar_volante.py \
  --dados dados/oficiais \
  --saida build/benchmark \
  --parametros volante \
  --manifesto-bitstreams resultados/categoria_b/artefatos_v1_m01.sha256
```

### Fonte e condições do conjunto oficial (`dados/oficiais/`)

- **Origem:** volume *Miscellaneous* do [USC-SIPI Image Database](https://sipi.usc.edu/database/database.php?volume=misc), convertido para PGM e distribuído em `imagens_pgm.zip` pelo prof. Daniel Ferreira na disciplina Laboratório de Programação (`04.505.23`, IFCE Maracanaú).
- **Condições de uso:** a USC-SIPI disponibiliza essas imagens para uso acadêmico e de pesquisa não comercial e informa que não detém os direitos autorais da maior parte do volume *Miscellaneous* (com parte das imagens de origem/copyright desconhecidos ou de terceiros). As imagens são mantidas neste repositório exclusivamente para reprodutibilidade acadêmica do trabalho da disciplina.

---

## Resultados oficiais (Categoria B — 39 imagens)

Os resultados validados da entrega estão em [resultados/categoria_b/resultados.csv](resultados/categoria_b/resultados.csv) (com metadados em [resultados/metadados.txt](resultados/metadados.txt) e manifesto dos 39 bitstreams e 39 reconstruções em [resultados/categoria_b/artefatos_v1_m01.sha256](resultados/categoria_b/artefatos_v1_m01.sha256)).

| Métrica nas 39 imagens oficiais | Valor medido com arquivos físicos |
|---|---:|
| Imagens dentro do limite de 1,0 bpp | **39 / 39** |
| Tamanho total dos 39 arquivos `.bin` | **1.202.812 bytes** |
| Taxa máxima física (`bpp`) | **1,000000 bpp** |
| **PSNR médio exato (sobre SSE real)** | **31,896791506 dB** *(31,896792 dB)* |
| PSNR médio a partir das 6 casas do CSV | 31,896791 dB |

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

## Pendências externas (laboratório e professor)

- Confirmar o tempo de execução no computador do laboratório (limite de 60 s por imagem; medições locais ficaram bem abaixo de 1 s por imagem).
- Confirmar validação nativa em Windows (além do suporte a `.exe` no `Makefile`).
- Confirmar com o professor a política para `PSNR = inf`, pico 255 quando `maxval < 255`, `LF` final em `P5` e uso da interface adaptada de `pgm.c`.
- Retirar comentários do corpo dos fontes na apresentação conforme a §6, preservando o cabeçalho de identificação.
