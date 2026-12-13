# Histogramas: só o PGM × PGM com AMBTC × PGM com AMBTC e VOLANTE

Pedido do Cauê: histograma das 3 imagens para ver o que alterar ou excluir na compressão.

## Qual imagem é qual (leitura adotada)

| Caso pedido | Arquivos usados | Taxa |
|---|---|---|
| 1. Só o PGM | original de `dados/oficiais/` (ou `dados/oficiais/imagens_pgm/`) | 8 bpp |
| 2. PGM com AMBTC | `resultados/categoria_a/reconstruidas/` (AMBTC 4×4, corte ótimo A2, formato A1) | ≤ 2 bpp |
| 3. PGM com AMBTC e VOLANTE | `resultados/categoria_b/reconstruidas/` (macrobloco 8×8 + VOLANTE guloso, formato v0) | ≤ 1 bpp |

O script faz as 39 imagens oficiais. A imagem de destaque do painel é a `house.pgm` (a mesma usada no guia de estudo); troque com `--destaque`.

Os 39 originais vieram de `imagens_pgm_originais/` (fora do Git, porque o `.gitignore` exclui `dados/oficiais/`). Os 39 conferem com o SHA-256 de `experimentos/a0/entradas.sha256`.

## Como rodar

Da raiz do repositório (precisa de `pip install numpy matplotlib`):

```sh
python3 scripts/histogramas.py
python3 scripts/histogramas.py --original ../imagens_pgm_originais --destaque boat.512.pgm
```

## O que é gerado em `resultados/histogramas/`

| Arquivo | Conteúdo |
|---|---|
| `hist_original.png`, `hist_ambtc.png`, `hist_ambtc_volante.png` | um histograma por versão (soma das 39 imagens) |
| `painel_comparativo.png` | as 3 versões lado a lado (destaque + 39 imagens) e os histogramas de diferença |
| `por_imagem/<imagem>.png` | as 3 versões de cada imagem |
| `csv/hist_<versao>.csv` | contagem de pixels por valor 0–255, uma coluna por imagem e `total` |
| `csv/diferenca_*.csv` | contagem por diferença de intensidade (A − B) entre versões |
| `estatisticas.csv` | por imagem e versão: min, max, média, desvio, níveis usados, entropia, fração de blocos 4×4 e 8×8 uniformes e MSE contra o original |

## Observações para decidir o que alterar ou excluir

Números das 39 imagens, tirados de `estatisticas.csv` e de `csv/diferenca_*.csv`.

| | Só o PGM | AMBTC (A) | AMBTC + VOLANTE (B) |
|---|---:|---:|---:|
| Níveis usados (média por imagem) | 189,7 | 195,2 | 193,9 |
| Entropia média (bits/pixel) | 6,20 | 6,42 | 6,37 |
| Pixels iguais ao original | 100% | 20,5% | 14,9% |
| Erro de no máximo ±4 | 100% | 75,3% | 62,0% |
| Erro de no máximo ±10 | 100% | 92,8% | 87,3% |
| Erro acima de ±40 | 0% | 0,10% | 0,22% |
| Macroblocos 8×8 com um tom só | 4,5% | 4,5% | 53,2% |

1. **O formato do histograma quase não muda nas 3 versões.** A forma geral fica igual, e nenhuma das duas compressões "achata" a imagem. A perda está em erros pequenos espalhados: o erro tem média ≈ 0, e 93% dos pixels da Categoria A ficam a até ±10 do original. Não vale gastar bits para preservar o histograma global, como em equalização ou tabelas de tons por imagem. O ganho está no detalhe local.
2. **O AMBTC cria níveis que não existiam.** Em média são 195 níveis contra 190 no original. Na série 7.1.xx o original tem 129 a 152 níveis seguidos, e a reconstrução passa de 180, porque a média de cada grupo cai entre os valores. Na `5.2.10` o original só tem 64 níveis (múltiplos de ~4, imagem de 6 bits), e na `gray21` só 21. Para essas imagens, gravar os tons com menos bits, ou como índice numa paleta da própria imagem, economiza bits sem piorar nada.
3. **O VOLANTE deixa ~53% dos macroblocos com um tom só, quase sempre a mesma fração.** Em 4.2.03, 5.3.02, 7.1.02, boat e house a fração fica entre 0,5259 e 0,5261. Quem decide é o orçamento de 1 bpp, não a imagem. Para ganhar PSNR na B é preciso deixar o modo detalhado mais barato. Por exemplo, tons em 6 ou 7 bits (erro extra de ±2 ou ±1) liberam 8 a 16 dos até 116 bits extras de cada promoção, o que dá cerca de 7% a 14% a mais de macroblocos detalhados.
4. **O VOLANTE estraga a `ruler.512`.** No AMBTC ela sai perfeita (MSE 0, 2 níveis), mas na B o MSE vai para 555,8 e aparecem 11 níveis que não existem no original. Imagem de 2 níveis (preto e branco) caberia em 1 bpp com um mapa de 1 bit por pixel. Vale um modo especial "imagem de 2 tons" ou uma paleta.
5. **Várias imagens não usam a faixa toda** (7.2.01: 4–192; 4.1.07: 28–206; 7.1.10: 15–212). Gravar os tons relativos ao mínimo e ao máximo da imagem, ou como diferença para o tom do vizinho, reduz bits sem perda.
6. **Pode excluir:** o "bit fantasma" do A1 (16 bits para bloco 4×4 de um tom só) quase não é usado nas imagens naturais. Só 6% dos blocos 4×4 são uniformes em média, e na house são 0,03%. Fora `gray21` e `ruler`, ele quase não rende.

## Como subir na branch

Extraia o zip na raiz do repositório (`ProjetoFinal\sensor-data`), de modo que fique `sensor-data\scripts\histogramas.py`. Depois rode no terminal:

```sh
git add scripts/histogramas.py docs/bruno-histogramas.md resultados/histogramas
git status
git commit -m "exp: histogramas de PGM original, AMBTC (cat. A) e AMBTC+VOLANTE (cat. B)"
git push
```
