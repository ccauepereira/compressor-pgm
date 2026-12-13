#!/bin/sh
set -eu
if [ "$#" -lt 2 ]; then
  echo "uso: $0 imagens_pgm.zip diretorio_saida_novo" >&2
  exit 2
fi
ZIP=$(realpath "$1")
OUT=$(realpath -m "$2")
ROOT=$(git rev-parse --show-toplevel)
REF=64490d00168398871bd371f3706a8495e252c09d
TMP=$(mktemp -d "${TMPDIR:-/tmp}/ambtc-s10.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
mkdir -p "$OUT"
git -C "$ROOT" archive "$REF" | tar -x -C "$TMP"
mkdir -p "$TMP/dados/oficiais"
unzip -qjo "$ZIP" '*.pgm' -d "$TMP/dados/oficiais"
(cd "$TMP/dados/oficiais" && sha256sum -c "$TMP/experimentos/a0/entradas.sha256")

# Baseline first, before applying the experiment.
make -C "$TMP" clean
make -C "$TMP" -j4 all
IMGS="5.2.10.pgm 4.2.03.pgm 5.1.10.pgm ruler.512.pgm house.pgm"
python3 "$TMP/experimentos/volante40/rodar.py" "$TMP" "$TMP" "$TMP" \
  "$TMP/dados/oficiais" "$OUT/referencia" --variantes v6_95a --imagens $IMGS

# Apply the experimental patch in the throwaway archive and test that build.
(cd "$TMP" && patch -s -p1 < "$ROOT/experimentos/ambtc_s10_taxa_distorcao/patch_misto_s10_rd.diff")
make -C "$TMP" clean
make -C "$TMP" -j4 all check
(cd "$TMP" && python3 tests/test_predicao.py -v)
(cd "$TMP" && python3 tests/test_misto.py -v)

# Reproduce the exact tone-pair oracle and the synthetic C-selector counterexample.
cc -std=c11 -O2 -Wall -Wextra -pedantic -I"$TMP/include" \
  "$ROOT/experimentos/ambtc_s10_taxa_distorcao/analisar_tons.c" \
  "$TMP/src/ambtc/ambtc.c" "$TMP/src/formato/bitstream.c" "$TMP/src/imagem/pgm.c" \
  "$TMP/src/volante/interpolacao_mapa.c" "$TMP/src/volante/formato_volante.c" \
  "$TMP/src/volante/volante.c" "$TMP/src/volante/passarinho.c" \
  "$TMP/src/volante/misto.c" "$TMP/src/volante/predicao.c" \
  "$TMP/src/volante/residual.c" -lm -o "$TMP/analisar_tons"
"$TMP/analisar_tons" "$TMP/dados/oficiais" "$OUT/quadrantes.csv" 2>"$OUT/oraculo.log"
cc -std=c11 -O2 -Wall -Wextra -pedantic -I"$TMP/include" \
  "$ROOT/experimentos/ambtc_s10_taxa_distorcao/refutar_selector.c" \
  "$TMP/src/ambtc/ambtc.c" "$TMP/src/formato/bitstream.c" "$TMP/src/imagem/pgm.c" \
  "$TMP/src/volante/interpolacao_mapa.c" "$TMP/src/volante/formato_volante.c" \
  "$TMP/src/volante/volante.c" "$TMP/src/volante/passarinho.c" \
  "$TMP/src/volante/predicao.c" "$TMP/src/volante/residual.c" -lm -o "$TMP/refutar_selector"
"$TMP/refutar_selector" >"$OUT/selector_sintetico.log" 2>&1

# Same five-image V6 95a command after the patch; the runner decodes, checks
# dimensions/maxval, recomputes SSE/PSNR and saves reconstructions.
python3 "$TMP/experimentos/volante40/rodar.py" "$TMP" "$TMP" "$TMP" \
  "$TMP/dados/oficiais" "$OUT/tons_rd" --variantes v6_95a --imagens $IMGS
echo "Resultados e reconstruções salvos em: $OUT"
