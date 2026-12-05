# sensor-data — Compressor de Imagens PGM com AMBTC

Repositório oficial do trabalho final da disciplina (branch de desenvolvimento: `trabalho-final`; a branch `main` permanece reservada para a versão de apresentação).

O objetivo do projeto é implementar, em **C (C11)**, um compressor com perdas para imagens em tons de cinza no formato **PGM (Portable GrayMap)** utilizando **AMBTC (Absolute Moment Block Truncation Coding)**, composto por três executáveis principais e uma suíte de verificação em `tests/`.

> **Nota sobre requisitos do enunciado:** o PDF do enunciado não estava disponível no ambiente durante esta reorganização inicial. Os detalhes normativos específicos (como dimensões padrão de bloco, flags obrigatórias de linha de comando ou formato exato do CSV) devem ser conferidos diretamente no PDF pela equipe antes da implementação dos módulos.

---

## Fluxo previsto do sistema

```text
imagem_original.pgm
        │
        ▼
    [ encoder ]  ──►  bitstream (.ambtc)
                            │
                            ▼
                      [ decoder ]  ──►  imagem_reconstruida.pgm
                                                │
imagem_original.pgm + bitstream + reconstruída  ▼
                                          [ avaliador ]  ──►  resultados.csv
```

1. **`encoder`** (`apps/encoder.c`): lê uma imagem `.pgm`, aplica a codificação AMBTC por blocos e grava o bitstream comprimido.
2. **`decoder`** (`apps/decoder.c`): lê o bitstream comprimido, valida cabeçalho/payload e reconstrói a imagem `.pgm`.
3. **`avaliador`** (`apps/avaliador.c`): compara a imagem original com a reconstruída e contabiliza o tamanho do bitstream, produzindo métricas (como BPP, razão de compressão, MSE e PSNR) para consolidação em `resultados.csv`.

---

## Status do projeto

### O que já funciona e compila hoje

A base herdada do projeto anterior (`fase-1.0-runtime-hardening`) foi preservada e isolada em `legacy/` para não interferir no caminho principal do trabalho final. Todos os alvos legados continuam compilando e passando via `Makefile`:

- `make all` — compila o simulador de custos (`simulador`) e os testes básicos (`rodar_testes`, `rodar_testes_adicionais`).
- `make check` — executa os testes legados, `testes_codec08` e `rb-check`.
- `make benchmark-check` — compila e executa os testes do benchmark legado.
- `make check-runtime` — compila e valida o runtime 1.0 (`codificador`, `decodificador` e suítes unitária, de conformidade e hostil).
- `make check-deep` — executa a suíte profunda do runtime 1.0.
- `make check-all` — executa todas as verificações legadas acima.
- `make clean` — remove binários e arquivos temporários de compilação.

### O que ainda está planejado (pendente de implementação)

Nenhum arquivo `.c` ou `.h` do compressor AMBTC/PGM foi criado ainda; eles surgirão conforme a equipe implementar cada módulo (detalhes em [`docs/arquitetura.md`](docs/arquitetura.md)):

- **Pontos de entrada (`apps/`):** `encoder.c`, `decoder.c`, `avaliador.c`.
- **Interfaces (`include/`):** `pgm.h`, `ambtc.h`, `bitstream.h`, `metricas.h`.
- **Implementações (`src/`):** `pgm.c`, `ambtc.c`, `bitstream.c`, `metricas.c`.
- **Testes (`tests/`):** testes unitários de PGM, bitstream, AMBTC, métricas e testes ponta a ponta (`encoder → decoder → avaliador`).
- **Experimento posterior:** estudo de filtro aprendido pós-decodificação (registrado em `docs/arquitetura.md` como etapa futura, fora do núcleo mínimo).

---

## Estrutura do repositório

```text
apps/               # Pontos de entrada do trabalho final (encoder, decoder, avaliador - pendentes)
include/            # Headers públicos dos módulos AMBTC/PGM (pendentes)
src/                # Implementações dos módulos AMBTC/PGM (pendentes)
tests/              # Suíte de testes do trabalho final (pendente)
docs/
  arquitetura.md    # Responsabilidades dos módulos, contratos e decisões técnicas
  equipe/
    SKILL.md        # Guia de uso de IA e prompt inicial para a equipe
legacy/             # Código, benchmarks e testes da fase anterior (fase-1.0-runtime-hardening)
Makefile            # Alvos legados ativos e placeholders documentados do trabalho final
README.md           # Este documento
.gitignore          # Ignora binários de compilação e arquivos temporários
```

---

## Caminhos reservados para a entrega

Os caminhos abaixo ficam reservados para os artefatos de avaliação e entrega (ainda não gerados):

| Artefato | Caminho reservado | Descrição |
| :--- | :--- | :--- |
| Planilha de resultados | `resultados.csv` | Consolidação das métricas por imagem/configuração gerada pelo `avaliador`. |
| Bitstreams comprimidos | `saidas/bitstreams/` | Arquivos binários gerados pelo `encoder` (ex.: `saidas/bitstreams/<nome>.ambtc`). |
| Imagens reconstruídas | `saidas/reconstruidas/` | Imagens `.pgm` geradas pelo `decoder` (ex.: `saidas/reconstruidas/<nome>_rec.pgm`). |

> **Observação:** binários compilados (`encoder`, `decoder`, `avaliador`, executáveis de `legacy/`), arquivos objeto (`*.o`), `build/` e temporários (`*.bin`, `*.tmp`, `*.log`) são ignorados pelo `.gitignore`.

---

## Documentação da equipe

- [`docs/arquitetura.md`](docs/arquitetura.md): divisão modular, contratos a combinar pela equipe (começando pelo formato binário) e registro do filtro aprendido como experimento posterior.
- [`docs/equipe/SKILL.md`](docs/equipe/SKILL.md): boas práticas para uso assistido por IA no desenvolvimento em C e prompt inicial reutilizável.

---

## Declaração de uso de IA

Nesta etapa de organização inicial da branch `trabalho-final`, foi utilizado assistente de IA (Antigravity) para:

1. Inspecionar o estado do repositório, branches e alvos existentes baseados em `fase-1.0-runtime-hardening`.
2. Mover o código legado e os benchmarks para `legacy/`, separando-os da estrutura limpa (`apps/`, `include/`, `src/`, `tests/`).
3. Atualizar o `Makefile` e o `.gitignore` para preservar os alvos legados funcionais e evitar rastreamento de binários e temporários.
4. Redigir a documentação inicial (`README.md`, `docs/arquitetura.md` e `docs/equipe/SKILL.md`).
5. Executar as suítes de verificação existentes (`make check-all`) após a reorganização para confirmar que nada foi quebrado.

Nenhum código C/H novo do compressor AMBTC foi gerado por IA nesta etapa; os módulos do trabalho final serão desenvolvidos e revisados pela equipe nas próximas entregas.
