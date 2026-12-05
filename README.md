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

O primeiro módulo do trabalho final — **bitstream** (`include/bitstream.h`, `src/bitstream.c`, `tests/test_bitstream.c`) — já está implementado com compilação separada:

- `make check-bitstream` — compila separadamente `src/bitstream.c` e `tests/test_bitstream.c`, linka `build/test_bitstream` e executa a suíte de verificação de bits (MSB-first, padding, erros e contextos intercalados).

O módulo de bitstream está implementado e pode ser compilado e verificado com `make check-bitstream`. `make all` compila o teste e `make check` o executa. O código de sensores está no commit `cdb55d4` da branch `fase-1.0-runtime-hardening`.

### O que ainda está planejado (pendente de implementação)

O módulo `bitstream` já foi criado em `include/bitstream.h`, `src/bitstream.c` e `tests/test_bitstream.c`. Os demais módulos do compressor AMBTC/PGM permanecem pendentes (detalhes em [`docs/arquitetura.md`](docs/arquitetura.md)):

- **Pontos de entrada (`apps/`):** `encoder.c`, `decoder.c`, `avaliador.c`.
- **Interfaces (`include/`):** `pgm.h`, `ambtc.h`, `metricas.h`.
- **Implementações (`src/`):** `pgm.c`, `ambtc.c`, `metricas.c`.
- **Testes (`tests/`):** testes unitários de PGM, AMBTC, métricas e testes ponta a ponta (`encoder → decoder → avaliador`).
- **Experimento posterior:** estudo de filtro aprendido pós-decodificação (registrado em `docs/arquitetura.md` e `docs/equipe/caue.md` como etapa futura, fora do núcleo mínimo).

---

## Estrutura do repositório

```text
apps/               # Pontos de entrada do trabalho final (encoder, decoder, avaliador - pendentes)
include/            # Headers públicos (bitstream.h implementado; demais pendentes)
src/                # Implementações dos módulos (bitstream.c implementado; demais pendentes)
tests/              # Suíte de testes do trabalho final (test_bitstream.c implementado)
docs/
  arquitetura.md    # Responsabilidades dos módulos, contratos e decisões técnicas
  bitstream.md      # Contrato, estrutura e testes do módulo de bitstream
  desafio.md        # Resumo do enunciado oficial do trabalho final
  equipe/
    SKILL.md        # Guia de uso de IA e prompt inicial para a equipe
    caue.md         # Auditoria, exemplo didático de bits e ideias de melhorias
Makefile            # Alvos do trabalho final (check-bitstream) e alvos legados ativos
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

Os executáveis produzidos na raiz, objetos e temporários são ignorados pelo `.gitignore`. Gere os novos executáveis de teste em `build/`. Bitstreams `.ambtc` e `.bin` em `saidas/bitstreams/`, PGMs em `saidas/reconstruidas/` e `resultados.csv` podem entrar na entrega.

---

## Documentação da equipe

- [`docs/desafio.md`](docs/desafio.md): resumo normativo do enunciado oficial do trabalho final (`trabalho_final.pdf`).
- [`docs/arquitetura.md`](docs/arquitetura.md): divisão modular, contratos a combinar pela equipe (começando pelo formato binário) e registro do filtro aprendido como experimento posterior.
- [`docs/bitstream.md`](docs/bitstream.md): documentação técnica do módulo de bits adaptado do legado, structs, contratos e casos testados.
- [`docs/equipe/SKILL.md`](docs/equipe/SKILL.md): boas práticas para uso assistido por IA no desenvolvimento em C e prompt inicial reutilizável.
- [`docs/equipe/caue.md`](docs/equipe/caue.md): auditoria do legado, exemplo passo a passo do módulo de bits e registro de ideias futuras.

### Comentários e versão de apresentação

Durante o desenvolvimento em `trabalho-final`, use comentários em português para explicar decisões que o código sozinho não deixa claras. Identifique o responsável quando isso ajudar a equipe a tirar dúvidas. Por exemplo, `// Cauê: junta os bits do mapa até formar um byte.`

Na versão de apresentação, retire os comentários do corpo dos fontes exibidos e mantenha o cabeçalho de identificação exigido na §6 do enunciado. Prepare essa versão separadamente em `main` quando o compressor estiver pronto. Revise o diff para confirmar que a retirada dos comentários preservou o código, recompile e repita os testes e a geração dos resultados usados na apresentação.

---

## Declaração de uso de IA

Nesta etapa de organização inicial da branch `trabalho-final`, foi utilizado assistente de IA (Antigravity) para:

1. Inspecionar o estado do repositório, branches e alvos existentes baseados em `fase-1.0-runtime-hardening`.
2. Mover o código legado e os benchmarks para `legacy/`, separando-os da estrutura limpa (`apps/`, `include/`, `src/`, `tests/`).
3. Atualizar o `Makefile` e o `.gitignore` para preservar os alvos legados funcionais e evitar rastreamento de binários e temporários.
4. Redigir a documentação inicial (`README.md`, `docs/arquitetura.md` e `docs/equipe/SKILL.md`).
5. Executar as suítes de verificação existentes (`make check-all`) após a reorganização para confirmar que nada foi quebrado.

### Etapa 2 — Adaptação do módulo de bitstream (em revisão pela equipe)

Na adaptação das primitivas de bits do legado para o compressor AMBTC, foi utilizado assistente de IA (Antigravity / Gemini) para:

1. Auditar `legacy/src/runtime/codificador/bit_writer.c`, `legacy/src/runtime/decodificador/bit_reader.c`, seus cabeçalhos (`writer.h`, `reader.h`) e os testes legados de primitivas e entradas hostis, confrontando com o enunciado oficial (`trabalho_final.pdf`).
2. Propor e implementar `include/bitstream.h` e `src/bitstream.c` com contextos explícitos (`EscritorBits` e `LeitorBits`), ordem MSB-first, preenchimento em zero, validação de largura/faixa (`0..32` bits) e separação entre erros de E/S, truncamento, padding e bytes extras.
3. Escrever a suíte unitária e negativa `tests/test_bitstream.c` com bytes calculados independentemente (`0xB8`, bloco AMBTC `C2 19 C7 11`, cruzamento de bytes, falhas e contextos intercalados) e configurar compilação separada (`make check-bitstream`) no `Makefile`.
4. Redigir `docs/bitstream.md` e atualizar `docs/arquitetura.md`, `docs/equipe/caue.md` e este `README.md`.

**Validação executada:** `make check-bitstream` (`187` verificações, `0` falhas), compilação estrita com `-Wconversion -Wshadow -fsanitize=address,undefined` (`0` avisos, `0` falhas) e regressão dos testes legados (`make check-runtime` e `testes_codec08`).

**Pendência de revisão humana:** a equipe deve revisar integralmente o diff de `include/bitstream.h`, `src/bitstream.c`, `tests/test_bitstream.c` e documentação, preencher os campos `[PREENCHER]` dos cabeçalhos obrigatórios e confirmar que todos os integrantes conseguem explicar o módulo antes do commit.

### Revisão e limpeza com Codex

Codex revisou o bitstream, reforçou a verificação de falhas de criação de arquivos temporários nos testes e atualizou Makefile e documentação para retirar a árvore de sensores. A equipe deve revisar os resultados e preencher os dados de identificação dos fontes.
