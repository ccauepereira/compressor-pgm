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
├── ferramentas/                # remover_comentarios.c (gera a versão sem comentários para a apresentação)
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
- **Shell POSIX** (`sh`, `cmp`, `sha256sum`) para `demo`, `benchmark`, `reproduzir` e `apresentacao`. No Linux já vem instalado; no Windows use o Git Bash ou o MSYS2.
- **Opcional:** `python3` para o script auxiliar `scripts/avaliar_volante.py`.

### Comandos principais

Na raiz do repositório:

```sh
make                 # compila ./encoder, ./decoder e ./avaliador
make check           # compila e executa as 7 suítes de teste em C (test_maxval leva ~30 s)
make demo            # demonstra o fluxo completo em 1 imagem PGM (saída em build/demo/)
make benchmark       # avalia todas as imagens de dados/oficiais/ (saída em build/benchmark/)
make reproduzir      # benchmark + confere resultados.csv e os 78 hashes do manifesto
make apresentacao    # copia os 39 bitstreams e as 39 reconstruções para saidas/
make sem-comentarios # gera build/sem_comentarios/ (fontes sem comentários) e confere os 78 hashes
make clean           # remove executáveis, objetos e arquivos temporários de build/
make help            # lista os comandos disponíveis
```

### Windows

O MinGW instala o Make com o nome `mingw32-make`. Troque `make` por `mingw32-make` em todos os comandos e rode-os no Git Bash ou no terminal do MSYS2:

```sh
mingw32-make
mingw32-make check
mingw32-make reproduzir
```

Os executáveis ficam como `encoder.exe`, `decoder.exe` e `avaliador.exe`. A instalação do MinGW precisa estar completa: se o gcc reclamar de `cannot find -lmsvcrt`, reinstale pelo MSYS2 (pacote `mingw-w64-ucrt-x86_64-gcc`) ou use o WSL.

---

## Como usar o compressor diretamente

Os programas **não sobrescrevem** arquivos de destino já existentes: se o arquivo de saída já existir, o encoder e o decoder param com a mensagem `o arquivo de saida ... ja existe`. O avaliador **acrescenta** uma linha ao CSV a cada execução (por padrão, `resultados.csv` na pasta atual); rodar duas vezes a mesma imagem gera duas linhas.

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
make reproduzir # avalia as 39 imagens e confere o CSV e os 78 hashes com resultados/categoria_b/
```

Saída esperada do `make reproduzir`:

```text
Dentro do limite de 1.0 bpp: 39/39 | bpp maximo: 1.000000
PSNR medio: 31.896791 dB
Reproducao OK: resultados.csv identico e 78/78 artefatos conferidos.
```

Para demonstrar em outra imagem específica ou avaliar outro diretório:

```sh
make demo DEMO_IMG=dados/oficiais/ruler.512.pgm
make benchmark BENCH_DIR=/caminho/das/imagens
```

A mesma conferência também pode ser feita em Python:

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

Reprodução conferida em 13/12/2026 com gcc 15.2.0 (Linux/WSL): o `resultados.csv` gerado saiu idêntico byte a byte ao versionado, e os 78 artefatos conferiram com o manifesto. O tempo máximo do encoder foi de 0,99 s por imagem (limite: 60 s).

### Evolução dos resultados

Valores medidos nas 39 imagens oficiais. "Média finita" exclui imagens reconstruídas sem erro (`PSNR = inf`); a regra oficial para `inf` ainda será confirmada com o professor.

| Versão | Melhoria | bpp máximo | PSNR médio (dB) | Categoria | Onde está |
|---|---|---:|---:|---|---|
| A0 | AMBTC básico 4×4 (§2.1 do enunciado) | 2,000244 | `inf` (ruler); média finita 33,159909 | fora de A e B | `trabalho-final`, `experimentos/a0/` |
| A1 | Mapa com "bit fantasma": economiza bits sem mudar a reconstrução | 1,937744 | `inf`; média finita 33,159909 | A | `trabalho-final`, `experimentos/a1/` |
| A2 | Limiar de menor erro em vez da média (AMBTC com corte ótimo) | 1,937744 | `inf`; média finita 33,810045 | A | `trabalho-final`, `experimentos/a2/` |
| **V1+M01** | **VOLANTE: blocos 8×8, 4 representações e seleção por λ dentro de 1 bpp** | **1,000000** | **31,896791** | **B** | **esta entrega** |

Versões experimentais (não entregues, preservadas na `trabalho-final`): preenchimento corrigido do VOLANTE (31,956364 dB), VOLANTE misto V5 (34,243172 dB em 38 finitas) e V6 com resíduo ajustado (36,566664 dB em 37 finitas). Todas ficaram em até 1 bpp.

### Onde está o AMBTC básico

O AMBTC do enunciado (média, mapa de bits, tons `a` e `b`) está em `ambtc_codificar_bloco_4x4` ([src/ambtc/ambtc.c](src/ambtc/ambtc.c)). O teste da Figura 3 do enunciado (tons 194 e 25) fica em [tests/test_ambtc.c](tests/test_ambtc.c) e roda com `make check-ambtc`. Na entrega, o VOLANTE usa como um dos candidatos a variante com limiar de menor erro (`ambtc_codificar_bloco_4x4_otimo`).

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

A equipe utilizou ferramentas de IA generativa. Todas as decisões técnicas, validações nos dados oficiais e a responsabilidade pelo código entregue são da equipe. Os registros detalhados estão em [docs/equipe/SKILL.md](docs/equipe/SKILL.md) e na branch de desenvolvimento `trabalho-final`.

| Ferramenta (versão) | Para que foi usada | Arquivos ou funções com contribuição | Como a equipe verificou |
|---|---|---|---|
| Antigravity/Gemini ([PREENCHER versão]) | [PREENCHER] | [PREENCHER] | [PREENCHER] |
| ChatGPT / Codex ([PREENCHER versão]) | [PREENCHER] | [PREENCHER] | [PREENCHER] |
| Claude, da Anthropic ([PREENCHER versão]) | Auditoria do repositório contra o enunciado, alvos `reproduzir`, `apresentacao` e `sem-comentarios` do Makefile, ferramenta de remoção de comentários, mensagem de "arquivo já existe" e revisão deste README | `Makefile`, `ferramentas/remover_comentarios.c`, `apps/encoder.c` e `apps/decoder.c` (`destino_ja_existe`), `README.md` | `make check`; `resultados.csv` idêntico byte a byte e 78/78 hashes antes e depois de cada mudança; fontes sem comentários recompilados com os mesmos 78 hashes |

Exemplos de prompts utilizados:

1. [PREENCHER — prompt real usado no AMBTC/VOLANTE]
2. [PREENCHER — prompt real usado nos testes]
3. "Audite o repositório contra o PDF do trabalho e marque cada requisito como atende, não atende ou precisa verificar, indicando como verificou." (Claude)

## Pendências externas (laboratório e professor)

- Confirmar o tempo de execução no computador do laboratório (limite de 60 s por imagem; nas medições locais, o máximo foi 0,99 s).
- Confirmar com o professor a política para `PSNR = inf`, pico 255 quando `maxval < 255`, `LF` final em `P5` e uso da interface adaptada de `pgm.c`.
- Para a apresentação, mostrar os fontes gerados por `make sem-comentarios` (§6.7). Eles mantêm só o cabeçalho de identificação.
