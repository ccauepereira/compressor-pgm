# 01 — Rodar o sensor-data-main do zero

Bruno, 13/12/2026, com apoio do Claude (Anthropic). Repositório analisado: `sensor-data-main` (o que será entregue).

## Base usada

| Item | Valor |
|---|---|
| Pasta | `sensor-data-main` (cópia local **sem `.git`**, então não sei o commit) |
| Onde rodei | Cópia da pasta em diretório temporário. A pasta da equipe não foi alterada |
| Compilador | gcc 15.2.0 (Ubuntu no WSL), `-Wall -Wextra -pedantic -std=c11` |
| CPU | Intel Core i5-1334U (notebook do Bruno) |
| Imagens | `dados/oficiais/` (39 PGM, versionadas na main). SHA-256 iguais às de `imagens_pgm_originais/` |

## Prioridade 1 — Rodar do zero

| # | Comando | Esperado | Aconteceu | Deu certo? | O que está confuso |
|---|---|---|---|---|---|
| 1 | `make` no Windows | Compilar | `make` não existe; só `mingw32-make` | não | README não cita `mingw32-make` |
| 2 | `mingw32-make` | Compilar | Linkedição falha (`-lmsvcrt`, `-lpthread`, `-luser32` não encontradas), até em "hello world" | não | Problema do MinGW instalado nesta máquina, não do projeto |
| 3 | Comandos de `mingw32-make -n EXE= all check`, executados no WSL | Compilar e passar nas 7 suítes | **0 avisos**. 7/7 suítes com `FALHAS=0` (bitstream 202, pgm 109, ambtc 119, volante 193, volante_lambda 1359, metricas 135, maxval 434 verificações) | sim | — |
| 4 | `make demo` (house.pgm) | .bin, .pgm e CSV | 32765 bytes, 0,999908 bpp, PSNR 29,903090 dB | sim | — |
| 5 | `make benchmark` (39 imagens) | Igual ao README | 39/39 ≤ 1 bpp, bpp máx 1,000000, **PSNR médio 31,896791 dB**; 34 s no total | sim | — |
| 6 | `cmp build/benchmark/resultados.csv resultados/categoria_b/resultados.csv` | Iguais | **Arquivos idênticos byte a byte** | sim | — |
| 7 | `sha256sum -c resultados/categoria_b/artefatos_v1_m01.sha256` | 78/78 | **78/78 OK** (39 .bin + 39 .pgm), mesmo com gcc 15.2 em vez do 13.3 | sim | — |
| 8 | `python3 scripts/avaliar_volante.py ... --manifesto-bitstreams ...` (README) | 78/78 | 78/78 idênticos, 31,896791506 dB | sim | No Windows desta máquina o Python não está instalado (só no WSL) |
| 9 | Tempo do encoder por imagem | < 60 s | Máximo 0,99 s (7.2.01) | sim | — |
| 10 | Encoder com 200×100 e 100×100 | Recusar | `Erro: dimensoes 200x100 fora do padrao do trabalho (...)` | sim | — |
| 11 | Encoder em P2 com comentário | Ler | OK | sim | — |
| 12 | Encoder com destino existente | Recusar | `Erro ao publicar (o destino deve ser novo) ...: falha de entrada/saida...` | sim | Mensagem parece erro de disco |
| 13 | Decoder `--p2` / padrão | P2 / P5 | Correto | sim | — |
| 14 | Decoder com arquivo que não é bitstream | Recusar | `assinatura invalida (esperado 0xAB)` | sim | — |
| 15 | Avaliador sem `--csv` | Mostrar MSE/PSNR/bpp e acrescentar a `resultados.csv` | Cria `resultados.csv` com cabeçalho; repetir duplica a linha | sim | A duplicação precisa estar explicada |
| 16 | Encoder com flag inexistente | Recusar | Mostra uso, sai com 1 | sim | — |

