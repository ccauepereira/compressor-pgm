# Bruno: reconstrução, SSE e maxval (V0 / VOLANTE)

Base: branch `trabalho-final`, commit `d214822`. Nada do código existente foi alterado; só há arquivos novos.

## O que foi pedido

1. Conferir se o programa reconstrói as imagens corretamente e se o SSE medido bate com os pixels reconstruídos, começando pelos testes que já existem.
2. Estudar e ajeitar o Makefile.
3. Conferir o nível máximo da imagem (`maxval`) em todo o caminho: leitura, encoder V0, decoder e avaliador.

## Arquivos novos (todos dentro de `bruno/`)

| Arquivo | Para que serve |
|---|---|
| `bruno/tests/test_reconstrucao_v0.c` | Decoder de referência escrito do zero (leitor de bits próprio, sem `bitstream.c`, `formato_a1.c` nem `ambtc_decodificar_bloco_4x4`). Compara pixel a pixel com o decoder oficial e confere o SSE. |
| `bruno/tests/test_maxval.c` | Confere `maxval` na ida e volta P5 → P2 → P5, no cabeçalho do V0, no decoder, no avaliador e nas rejeições. |
| `bruno/Makefile.bruno` | Makefile proposto. Usa-se da raiz do repositório com `make -f bruno/Makefile.bruno ...` sem mexer no `Makefile` original. |
| `bruno/docs/bruno-reconstrucao-maxval.md` | Este relatório. |
| `bruno/ENTREGA.md` | Passo a passo do Git/VS Code e mensagens para a equipe. |
| `bruno/Makefile.diff` | Diferença linha a linha entre o `Makefile` da raiz e o `bruno/Makefile.bruno`. |
| `bruno/resultados/` | `resultados.csv`, bitstreams e imagens reconstruídas das 39 oficiais (Categorias B e A). |

## 1. Reconstrução e SSE

### Testes que já existiam

| Comando | Resultado |
|---|---|
| `make check` | 9 suítes, 0 falhas (V0: 51.118 verificações). As mensagens "Erro ao publicar..." durante o `check-v0` são testes negativos esperados. |
| `python3 tests/test_volente_integracao.py` | OK. Simula o V0 em Python e compara bitstream e pixels. |
| `python3 -m unittest tests/test_avaliar_lote.py` | 37 de 37 OK. |

As duas suítes Python já conferiam reconstrução e SSE, mas **nenhum alvo do Makefile as executava**. Além disso, `test_volente_integracao.py --house` só aceita P5 sem comentário: falharia em `4.1.05`, `4.2.07`, `5.1.14` e `5.2.10`.

### O que `test_reconstrucao_v0` confere, para cada imagem, na Base B e no VOLANTE

1. O decoder oficial e o decoder de referência aceitam o mesmo arquivo.
2. Os pixels dos dois são iguais em 100% das posições (isso também prova a ordem TL, TR, BL, BR dos quadrantes).
3. O SSE de **cada** macrobloco 8×8 é igual ao `sse_seguro` ou `sse_detalhado` que o encoder usou para decidir, conforme o modo gravado no arquivo.
4. O SSE total dos pixels é igual à soma prevista e ao SSE de `metricas_calcular` (o mesmo usado pelo `avaliador`).
5. O tamanho do arquivo é igual aos bits usados arredondados para byte, cabe em `lado²/8` bytes e passa em `metricas_respeita_categoria_b`.
6. Dimensões, `maxval` e a flag de `maxval` explícito são preservados.

Se o teste for alterado para ler os quadrantes na ordem errada, ele acusa 65 falhas; ou seja, ele de fato detecta erro de reconstrução.

### Resultados (gcc 13.3.0, `-Wall -Wextra -pedantic -std=c11`, 0 avisos)

| Execução | Imagens | Verificações | Falhas |
|---|---:|---:|---:|
| `make -f bruno/Makefile.bruno check-reconstrucao` (sintéticas: lados 128 a 1024, `maxval` 255, 254, 180, 15 e 1, seis padrões, mais um macrobloco assimétrico) | 101 | 3.117 | 0 |
| `make -f bruno/Makefile.bruno validar-imagens` em 4 imagens de teste próprias (256, 512 com comentário e LF final, 1024, 256 com `maxval` 180) | 4 | 129 | 0 |
| `make -f bruno/Makefile.bruno validar-imagens` nas **39 imagens oficiais** | 39 | 1.248 | 0 |

Conferência cruzada: na imagem de teste 256×256, o SSE do VOLANTE foi 1.856.049 no teste em C e também 1.856.049 na simulação Python independente que já existia.

Nas 39 oficiais também passaram a leitura PGM (148 verificações) e o teste de maxval (624), ambos com 0 falhas. Os 5 exemplos com ruído ainda não foram rodados.

## 2. Makefile

O `Makefile` atual compila sem avisos e as dependências de cabeçalho estão certas (conferido com `gcc -MM`). Problemas encontrados e o que o `bruno/Makefile.bruno` faz:

| Problema | Mudança no `bruno/Makefile.bruno` |
|---|---|
| `make check` não roda as suítes Python de `tests/`. | Alvos `check-python` e `check-completo`. |
| Nenhum alvo roda os testes nas imagens reais (`check-pgm` mostra `ARQUIVOS=0`). | Alvo `validar-imagens`, que lê `dados/oficiais` e `dados/exemplos`. |
| No Windows (MinGW) o gcc cria `encoder.exe`; o `make` religa tudo a cada chamada e o `clean` deixa os `.exe`. | Variável `EXE` (vazia no Linux, `.exe` no Windows) e `clean` que apaga os `.exe`. |
| Faltava teste de reconstrução independente e de `maxval`. | Alvos `check-reconstrucao` e `check-maxval`, incluídos no `check`. |

Os comentários originais foram mantidos; cada linha nova ou alterada tem um comentário `[Bruno]`.

Sugestão fora do Makefile: o `.gitignore` ignora `/encoder`, mas não `encoder.exe`. No Windows é preciso cuidado para não commitar os `.exe`.

## Resultados das 39 imagens oficiais (`bruno/resultados/`)

| | Categoria B (`--formato v0 --volente guloso`) | Categoria A (`--formato a1 --corte otimo`) |
|---|---:|---:|
| Dentro do teto | 39/39 (≤ 1 bpp) | 39/39 (≤ 2 bpp) |
| bpp médio / máximo | 0,976903 / 1,000000 | 1,882478 / 1,937744 |
| PSNR médio | 31,722597 dB | infinito (`ruler.512.pgm` sem erro); 33,810045 dB nas outras 38 |

Os valores de MSE e PSNR são iguais aos já registrados em `experimentos/b2_maratona/` e `experimentos/a2/`. As entradas conferem com `experimentos/a0/entradas.sha256` (39/39).

## 3. maxval

Resultado de `make -f bruno/Makefile.bruno check-maxval`: 434 verificações, 0 falhas, em 28 imagens sintéticas (`maxval` 1, 2, 15, 100, 180, 254 e 255, com e sem algum pixel igual ao `maxval`).

- A leitura aceita `maxval` de 1 a 255, rejeita 0 e 256 e rejeita amostra acima do `maxval`.
- P5 → P2 → P5 preserva `maxval` e pixels.
- O V0 grava `maxval` 255 em 2 bytes de cabeçalho e qualquer outro em 3 bytes. Esse byte extra já entra no orçamento de 1 bpp.
- O decoder devolve o mesmo `maxval` e nenhum pixel passa dele.
- O encoder recusa pixel acima do `maxval`, e o avaliador recusa original e reconstruída com `maxval` diferentes.
- `maxval` é limite, não máximo: imagens com `maxval` 255 e nenhum pixel 255 funcionam normalmente.

**Ponto para o professor.** O PSNR usa pico 255 sempre. Com `maxval` baixo isso infla o PSNR: numa imagem 128×128 com `maxval` 15, o PSNR com pico 255 deu 43,58 dB e com pico 15 daria 18,97 dB. O teste imprime os dois valores (`psnr_pico255` e `psnr_pico_maxval`) apenas para comparação; o avaliador continua com 255, como diz a §2.2.

## Como rodar

```sh
make -f bruno/Makefile.bruno clean
make -f bruno/Makefile.bruno check
make -f bruno/Makefile.bruno check-python
make -f bruno/Makefile.bruno validar-imagens
```

O último comando precisa dos PGMs em `dados/oficiais/` e `dados/exemplos/`.
