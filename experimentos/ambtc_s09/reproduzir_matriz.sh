#!/bin/sh
set -eu
ROOT=$(git rev-parse --show-toplevel)
OUT=$(mktemp "${TMPDIR:-/tmp}/ambtc-matriz.XXXXXX")
CSV=$(mktemp "${TMPDIR:-/tmp}/ambtc-matriz-csv.XXXXXX")
trap 'rm -f "$OUT" "$CSV"' EXIT HUP INT TERM
cd "$ROOT"
cc -std=c11 -Wall -Wextra -pedantic -Iinclude \
  experimentos/ambtc_s09/matriz_8x8.c src/ambtc/ambtc.c \
  src/formato/bitstream.c src/imagem/pgm.c src/volante/interpolacao_mapa.c \
  src/volante/formato_volante.c src/volante/volante.c \
  src/volante/passarinho.c src/volante/misto.c src/volante/predicao.c \
  src/volante/residual.c -lm -o "$OUT"
"$OUT" > "$CSV"
cat "$CSV"
cmp "$CSV" experimentos/ambtc_s09/matriz_8x8.csv
