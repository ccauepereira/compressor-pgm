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
TMP=$(mktemp -d "${TMPDIR:-/tmp}/ambtc-s11.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
if [ -e "$OUT" ]; then
  echo "diretorio de saida ja existe; preservei o conteudo: $OUT" >&2
  exit 2
fi
mkdir -p "$OUT"
git -C "$ROOT" archive "$REF" | tar -x -C "$TMP"
mkdir -p "$TMP/dados/oficiais"
unzip -qjo "$ZIP" '*.pgm' -d "$TMP/dados/oficiais"
(cd "$TMP/dados/oficiais" && sha256sum -c "$TMP/experimentos/a0/entradas.sha256") > "$OUT/hashes.log"

STRICT='-Wall -Wextra -Werror -pedantic -O2 -std=c11'
make -C "$TMP" clean
make -C "$TMP" -j4 all check CFLAGS="$STRICT" > "$OUT/testes_c.log" 2>&1 || {
  tail -n 100 "$OUT/testes_c.log" >&2
  exit 1
}
(cd "$TMP" && python3 tests/test_predicao.py -v) > "$OUT/teste_predicao_python.log" 2>&1
(cd "$TMP" && python3 tests/test_misto.py -v) > "$OUT/teste_misto_python.log" 2>&1

COMMON="$TMP/src/ambtc/ambtc.c $TMP/src/formato/bitstream.c $TMP/src/imagem/pgm.c $TMP/src/volante/interpolacao_mapa.c $TMP/src/volante/formato_volante.c $TMP/src/volante/volante.c $TMP/src/volante/passarinho.c $TMP/src/volante/predicao.c $TMP/src/volante/residual.c"
# shellcheck disable=SC2086
cc $STRICT -I"$TMP/include" "$ROOT/experimentos/ambtc_s11_limiar_taxa/oraculo_cortes.c" \
  $COMMON "$TMP/src/volante/misto.c" -lm -o "$TMP/oraculo_cortes"
"$TMP/oraculo_cortes" "$TMP/dados/oficiais" "$OUT/cortes_amostra.csv" > "$OUT/oraculo.log"
# This harness includes the reference Misto source from the temporary archive.
# shellcheck disable=SC2086
cc $STRICT -I"$TMP/src" -I"$TMP/include" \
  "$ROOT/experimentos/ambtc_s11_limiar_taxa/limite_dual.c" $COMMON -lm \
  -o "$TMP/limite_dual"
"$TMP/limite_dual" "$TMP/dados/oficiais" "$OUT/limite_dual.csv" \
  "$OUT/escolhas_macrobloco.csv"

SAN='-Wall -Wextra -Werror -pedantic -O1 -g -std=c11 -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie'
# shellcheck disable=SC2086
cc $SAN -I"$TMP/include" "$ROOT/experimentos/ambtc_s11_limiar_taxa/oraculo_cortes.c" \
  $COMMON "$TMP/src/volante/misto.c" -lm -o "$TMP/oraculo_cortes_san"
ASAN_OPTIONS=detect_leaks=0 "$TMP/oraculo_cortes_san" "$TMP/dados/oficiais" \
  "$TMP/san_cortes.csv" > "$OUT/oraculo_sanitizadores.log"
# shellcheck disable=SC2086
cc $SAN -I"$TMP/src" -I"$TMP/include" \
  "$ROOT/experimentos/ambtc_s11_limiar_taxa/limite_dual.c" $COMMON -lm \
  -o "$TMP/limite_dual_san"
ASAN_OPTIONS=detect_leaks=0 "$TMP/limite_dual_san" "$TMP/dados/oficiais" \
  "$TMP/san_dual.csv" "$TMP/san_choices.csv"
echo "PASS: limite_dual com AddressSanitizer e UndefinedBehaviorSanitizer (LeakSanitizer desativado)" \
  > "$OUT/dual_sanitizadores.log"
echo "Experimento H0/H1/H1T concluido em $OUT"
