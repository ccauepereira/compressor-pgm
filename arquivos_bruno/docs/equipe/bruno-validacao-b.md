# Bruno — validação da reconstrução na Categoria B

Branch: `experimento/bruno-validacao-b`, criada a partir de `experimento/mapa-parcial` no commit `da4f813`.

## Regras validadas

1. Todo SSE reportado é recalculado pixel a pixel, com acumulador `uint64_t`, a partir da imagem que o decoder devolve.
2. A reconstrução de referência é independente: o bit do pixel `i` do quadrante é `(mapa >> (15 - i)) & 1`, e o pixel recebe `tom_alto` ou `tom_baixo` sem chamar `ambtc_decodificar_bloco_4x4`.
3. A ordem dos quadrantes do macrobloco 8x8 é TL, TR, BL, BR.
4. Para cada macrobloco V0, os pixels decodificados têm de ser iguais à opção segura (64 pixels com o tom) ou à detalhada, e o SSE medido tem de ser igual a `sse_seguro` ou `sse_detalhado` usado pelo VOLANTE.
5. O arquivo tem de ocupar no máximo `lado * lado / 8` bytes.
6. Dimensões e `maxval` são preservados na ida e volta V0 e na ida e volta P5 → P2 → P5.
7. Cada painel informa se veio do V0 físico (`v0_fisico`) ou de simulação em memória (`simulacao_memoria`).

## Como rodar

```sh
make clean
make check
make check-bruno
make check-bruno-imagens
make validar-v0
```

`make validar-v0` cria `saidas/validacao_v0_<data>/` com `metadados.txt`, `resultados.csv`, `conferencia_sse.txt`, `ida_volta.txt`, os painéis de `house.pgm`, `ruler.512.pgm` e `5.1.13.pgm` e a conferência dos SHA-256 antes e depois.

Painel avulso:

```sh
python3 scripts/paineis.py original.pgm reconstruida.pgm saidas/paineis --origem v0_fisico
```

Cada painel mostra original | reconstruída | diferença (ganho 4) e um recorte ampliado 4x da janela 32x32 de maior SSE.

## Resultados

| Execução | Imagens | Divergências | SSE previsto = SSE dos pixels | Dentro de 1 bpp | Ida e volta PGM |
| --- | --- | --- | --- | --- | --- |
| Sintéticas (`make check-bruno`) | 7 | 0 | 7 de 7 | 7 de 7 | 3 de 3 |
| Oficiais (`make validar-v0`) | a preencher | | | | |

## Limitações

- Os modos B a F da bancada `experimentos/b_mapa_parcial` ainda não têm bitstream nem decoder próprios; os painéis desses modos devem usar `--origem simulacao_memoria`.
- O PSNR usa pico 255 mesmo quando `maxval < 255`; falta confirmar com o professor.
- As imagens oficiais não são versionadas (`dados/oficiais/*` está no `.gitignore`).
