#!/bin/sh
set -eu
ROOT=$(git rev-parse --show-toplevel)
OUT=$(mktemp "${TMPDIR:-/tmp}/ambtc-figura3.XXXXXX")
trap 'rm -f "$OUT"' EXIT HUP INT TERM
cc -std=c11 -Wall -Wextra -pedantic -I"$ROOT/include" \
  "$ROOT/experimentos/ambtc_s09/figura3.c" "$ROOT/src/ambtc/ambtc.c" -lm -o "$OUT"
"$OUT"
