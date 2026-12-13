# Perfil exploratório dos datasets PGM

Esta pasta preserva os resumos leves por imagem do perfil exploratório dos datasets locais (`oficiais-perfil.csv` e `exemplos-perfil.csv`), produzidos pelo script [`scripts/perfil_datasets.py`](../../scripts/perfil_datasets.py).

Os arquivos PGM originais (39 oficiais em `dados/oficiais/` e 5 exemplos com ruído em `dados/exemplos/`) permanecem locais e fora do Git, conforme o [`.gitignore`](../../.gitignore). Os histogramas completos por imagem (`*-amplitudes.csv` e `*-residuos.csv`) não são versionados por serem volumosos e totalmente reproduzíveis pelo script.

---

## 1. Método de medição

Implementado exatamente em [`scripts/perfil_datasets.py`](../../scripts/perfil_datasets.py):

- **Particionamento:** blocos `4×4` sem sobreposição (`largura % 4 == 0` e `altura % 4 == 0`).
- **Amplitude do bloco:** `max(bloco) - min(bloco)` entre os 16 pixels de cada bloco `4×4`.
- **Preditor causal sobre os pixels originais:**
  - pixel `(0, 0)`: `pred = 0`;
  - primeira linha (`y == 0, x > 0`): `pred = pixel(x - 1, 0)` (vizinho esquerdo);
  - primeira coluna (`x == 0, y > 0`): `pred = pixel(0, y - 1)` (vizinho superior);
  - interior (`x > 0, y > 0`): `pred = (pixel(x - 1, y) + pixel(x, y - 1)) // 2` (média inteira truncada dos vizinhos esquerdo e superior).
- **Resíduos:** `pixel - pred`, calculados sobre os **pixels originais** (não sobre tons AMBTC reconstruídos).
- **Entropia marginal dos resíduos:** $-\sum p(r)\log_2 p(r)$ calculada sobre o histograma empírico dos resíduos de cada imagem.
- **Agregação:** mediana aritmética calculada **por imagem** (`statistics.median`), além de mínimo, máximo e média ponderada por blocos ou pixels no log do script.

---

## 2. Resultados observados e reproduzidos

Reexecutado em [`scripts/perfil_datasets.py`](../../scripts/perfil_datasets.py) sobre as 39 imagens oficiais e os 5 exemplos locais, com saída **idêntica byte a byte** aos CSVs da execução anterior:

- **Lote oficial (`dados/oficiais/`):** 39 imagens P5 (`maxval = 255`: 14 de `256×256`, 22 de `512×512`, 3 de `1024×1024`), totalizando `9.830.400` pixels e **`614.400` blocos `4×4`**.
- **Exemplos com ruído (`dados/exemplos/`):** 5 imagens P5 (`maxval = 255`: 3 de `256×256`, 2 de `512×512`), totalizando `720.896` pixels e **`45.056` blocos `4×4`**.

| Métrica (mediana por imagem) | Oficiais (39 imagens) | Exemplos com ruído (5 imagens) |
| :--- | ---: | ---: |
| Blocos `4×4` com amplitude `<= 0` (constantes) | `0,00%` | `0,00%` |
| Blocos `4×4` com amplitude `<= 8` | **`9,39%`** (`0.093872`) | `12,96%` (`0.129639`) |
| Blocos `4×4` com amplitude `<= 16` | **`40,50%`** (`0.404968`) | `24,12%` (`0.241211`) |
| Blocos `4×4` com amplitude `<= 32` | `73,68%` (`0.736755`) | `34,84%` (`0.348389`) |
| Resíduos de pixel com `\|resíduo\| <= 2` | **`40,20%`** (`0.402008`) | `46,68%` (`0.466766`) |
| Entropia empírica marginal dos resíduos | **`4,74` bits/resíduo** (`4.736881`) | `5,48` bits/resíduo (`5.475683`) |
| Variação média entre vizinhos | `6,68` (`6.677409`) | `17,79` (`17.787377`) |

Detalhes por imagem constam em [`oficiais-perfil.csv`](oficiais-perfil.csv) e [`exemplos-perfil.csv`](exemplos-perfil.csv).

---

## 3. Limites de interpretação

- **Entropia marginal não é tamanho real de arquivo:** não inclui cabeçalho, sinalização de modos, tabelas, alinhamento a byte nem eficiência de um codificador real.
- **O perfil de pixels originais não comprova ganho de `CONST`, `DELTA` ou predição em AMBTC:** qualquer melhoria precisa ser medida no codec completo em C, comparando bytes completos em disco (`bpp`), `PSNR` do PGM efetivamente decodificado e tempo de execução nas 39 imagens oficiais.
- **Orçamento de taxa do trabalho:** 32 bits por bloco `4×4` no AMBTC básico equivalem a `2,0` bpp **antes do cabeçalho**; as categorias A (`<= 2,0` bpp) e B (`<= 1,0` bpp) avaliam o tamanho integral do arquivo comprimido por imagem.

---

## 4. Como reproduzir

Com os datasets extraídos localmente em `dados/oficiais/` e `dados/exemplos/` (conforme o [`README.md`](../../README.md)):

```sh
python3 scripts/perfil_datasets.py dados /tmp/perfil-saida
```

Para também conferir byte a byte os PGMs locais contra os ZIPs originais distribuídos pelo professor:

```sh
python3 scripts/perfil_datasets.py dados /tmp/perfil-saida ~/Downloads
```
