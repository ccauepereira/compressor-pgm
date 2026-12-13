# Maratona de Testes — VOLENTE BTV / Categoria B (Formato V0)

> **Aviso de procedência:** esta maratona foi executada sobre uma cópia isolada do checkout na branch `trabalho-final` (partindo de `713e97dba8ceff8a4190c71bdd1cc61b17d10d22` + alterações locais e arquivos novos da B1, B2.1, B2.2 e auditoria B2.2). Todos os 34 arquivos de código, `Makefile`, testes e scripts usados na maratona foram posteriormente registrados **sem alteração de bytes** no commit `5937d78b0ab38796edcffec348266193eeeb69c7` (conferido por SHA-256 em `metadados.json`). Este diretório não constitui submissão automática na planilha nem altera `experimentos/a0/`, `a1/` ou `a2/`.

---

## 1. Ambiente, compilação e sementes

- **Sistema:** `Linux 7.0.0-44-generic x86_64 GNU/Linux`
- **CPU:** `Intel(R) Core(TM) i5-1035G1 CPU @ 1.00GHz` (8 CPUs)
- **Compilador:** `gcc (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0` (`clang`: não instalado)
- **Python:** `3.12.3`
- **Build padrão (sem sanitizers):** `-Wall -Wextra -pedantic -std=c11` (`-lm` no `avaliador`)
  - `encoder`: `310922b5f12d0fbabbe4d12cbb10c0812ff66683e5ee799a2c0d4c2e6c6840da`
  - `decoder`: `d28215719b349cd1c6252f21530c954b2d184ea1f32c4ca138459afb3a48aedc`
  - `avaliador`: `2affdf63363ec37d5b6a8fe96673939d4de746a412decdc704cbaec774b5f0f5`
- **Build `-O2`:**
  - `encoder`: `874534d4e521ea636e1aa5f2e8650c27628d750e4654d9866b5480a902935655`
  - `decoder`: `d485ec0c2c1a07e0e57970b34538d7bb346a9e5d63541e212014086724a2f3c0`
  - `avaliador`: `b7375b187b9529d5bedeb3de2509c68c3ea024ca50c3a62e4cca337b30f25035`
- **Sementes registradas:**
  - Bancada do seletor (12.000 instâncias): `20261207`
  - Imagens sintéticas adversariais: `20261208`
  - Mutações de payload no decoder (250 casos): `20261209`

---

## 2. Regressões, avisos estritos e sanitizers

- `make check` padrão: **52.589 verificações C, 0 falhas** (`BITSTREAM 202`, `PGM 109`, `AMBTC 119`, `A0 255`, `A1 404`, `A2 109`, `V0 51.118`, `VOLENTE BTV 139`, `METRICAS 134`).
- `make check` estrito (`-Wconversion -Wsign-conversion -Wshadow -Werror`): **0 avisos, 52.589/0**.
- `make check` ASan + UBSan (`ASAN_OPTIONS=detect_leaks=1:halt_on_error=1`, `UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1`): **0 erros, 0 vazamentos, 52.589/0**.
- `tests/test_volente_integracao.py`: **OK** no build padrão e no build ASan + UBSan.
- `tests/test_avaliar_lote.py`: **37/37 OK**.

---

## 3. Bancada pesada do seletor (`seletor-12000-resumo.json`)

- **18 casos dirigidos** + validações diretas em C (`5` custos V0 reais `{56, 71, 86, 101, 116}` via `v0_analisar_macrobloco`, orçamento `1024×1024`, precisão perto de `UINT32_MAX` além de `double`, erros da API e 5 permutações invariantes): **100% aprovados** em build padrão e ASan/UBSan.
- **12.000 instâncias determinísticas (`seed = 20261207`):** **0 divergências** entre `volente_selecionar_guloso` (C) e a referência independente em Python (`fractions.Fraction`), **0 excessos de orçamento**, **0 erros de SSE < ótimo**, **0 erros em ASan/UBSan**:

| Perfil (3.000 instâncias cada) | Ótimos | Com lacuna | Empates de razão | Lacuna média (todas) | Lacuna máx. |
|---|---:|---:|---:|---:|---:|
| `A_v0_realista` (custos `{56,71,86,101,116}`) | 2.560 | 440 | 0 | 0,8815% | 46,9964% |
| `B_empates` (empates forçados de razão/custo) | 1.239 | 1.761 | 2.877 | 9,6950% | 90,0000% |
| `C_adversarial` (orçamento apertado / grandes `uint32`) | 870 | 2.130 | 127 | 7,2873% | 67,2073% |
| `D_custos_iguais` (custos adicionais iguais) | 3.000 | 0 | 0 | 0,0000% | 0,0000% |

*Aviso:* a frequência de lacunas em instâncias sintéticas pequenas não prevê ganho ou perda nas imagens oficiais.

---

## 4. Imagens sintéticas adversariais e decoder adversarial (`sinteticas-e-decoder-resumo.json`)

- **16 sintéticas adversariais** (`128/256/512/1024`, `maxval` `255/180/127/15`, `P2` e `P5` com comentários, bytes de controle `0x00, 0x0A, 0x0D, 0x1A, 0x23, 0xFF`, uniformes, quadrantes distintos, gradientes, bordas/diagonais/degraus, xadrez, alternado, impulso 1 pixel, Figura 3 + vetor B1, PRNG e liso + ruído): **16/16** cumpriram `8 * bytes <= W * H`, `SSE_VOLENTE <= SSE_BASE`, `bytes_previstos == bytes_fisicos` e igualdade de 100% dos pixels contra o parser independente em Python; uniformes fizeram `0` promoções; `04_quadrantes_distintos_128` (`64` promoções) e `10_impulso_1pixel_128` (`1` promoção) reduziram `SSE` a `0`.
- **280 testes adversariais do decoder** executados em **build padrão e ASan/UBSan**:
  - **30 casos dirigidos inválidos pelo contrato** (cabeçalho incompleto, assinatura, versões `0/4/7`, blocos reservados `00/10/11`, `maxval` `0/255`, 6 truncamentos, 3 bytes extras, tons acima de `maxval` modo 0 e 1, sub-bloco A1 não canônico e cada bit de padding corrompido): **30/30 rejeitados** sem publicar arquivo parcial, `0` aceitos indevidamente, `0` erros de sanitizer.
  - **250 mutações de bits no payload (`seed = 20261209`):** `97` inválidos pelo contrato e rejeitados, `153` formaram outro fluxo V0 estruturalmente válido (decodificados com 100% de igualdade pixel a pixel contra o parser Python independente), `0` inválidos aceitos e `0` crashes/sanitizers.

---

## 5. Datasets reais (separados)

### 5.1 39 imagens oficiais (`oficiais-resultados-*.csv`, `oficiais-comparacao-auxiliar.csv`)

Entradas verificadas contra `experimentos/a0/entradas.sha256` antes e depois (`39/39 OK`).

| Métrica (39 imagens oficiais) | Base B (`--formato v0`) | VOLENTE (`--formato v0 --volente guloso`) |
|---|---:|---:|
| Elegíveis no teto B (`8 * bytes <= W * H`) | `39/39` | `39/39` |
| Bytes totais | `172.878` | `1.204.033` |
| `bpp` máximo físico | `0,140869141` (`4.1.01.pgm` e 13 empates `256²`) | `1,000000000` (`32.768` B em 6 imagens `512²`) |
| SSE agregado | `4.798.163.674` | `723.382.859` (`−84,923756%`) |
| Macroblocos modo 0 / modo 1 | `153.600` / `0` | `81.751` / `71.849` |
| Imagens com `PSNR = inf` | `0` | `0` |
| **PSNR médio aritmético (39 imagens)** | **`22,817602 dB`** | **`31,722597 dB`** (`+8,904995 dB`) |
| Pioras de SSE (VOLENTE vs Base B) | — | `0` (`39/39` melhorias) |
| Maior tempo local do `encoder` (sem sanitizer) | `0,037880 s` (`5.3.01.pgm`) | `0,289782 s` (`7.2.01.pgm`) |

### 5.2 Cinco exemplos com ruído (`exemplos-resultados-*.csv`, `exemplos-comparacao-auxiliar.csv` — SEPARADOS)

| Métrica (5 exemplos `Salt_Pepper`) | Base B | VOLENTE |
|---|---:|---:|
| Elegíveis no teto B | `5/5` | `5/5` |
| Bytes totais | `12.682` | `90.067` |
| `bpp` máximo físico | `0,140869141` | `0,999603271` |
| SSE agregado | `910.304.769` | `300.372.958` (`−67,003034%`) |
| Macroblocos modo 0 / modo 1 | `11.264` / `0` | `5.927` / `5.337` |
| PSNR médio aritmético (5 exemplos) | `16,925385 dB` | `21,818524 dB` (`+4,893139 dB`) |
| Maior tempo local do `encoder` | `0,010731 s` | `0,074153 s` (`img04_Salt_Pepper.pgm`) |

---

## 6. Reprodutibilidade e limitações (`reprodutibilidade-e-lotes-resumo.json`)

- **Repetibilidade (`run1` vs `run2`):** 100% idênticos byte a byte nos bitstreams e pixels na amostra (`4.1.01`, `house`, `ruler.512`, `5.3.02`, `img01_Salt_Pepper`, Base B e VOLENTE).
- **Builds `-O0` vs `-O2`:** 100% idênticos byte a byte nos bitstreams, dimensões, `maxval`, pixels e `SSE` em toda a amostra.
- **Limitações não cobertas nesta máquina:** `clang` não instalado; Windows nativo não testado; limite oficial de `60 s` por imagem no computador do laboratório ainda não medido; `imagens_pgm.zip` localizado fora da sandbox (as 39 entradas oficiais foram confirmadas pelo manifesto SHA-256 `experimentos/a0/entradas.sha256`).
