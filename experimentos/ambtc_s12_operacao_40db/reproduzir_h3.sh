#!/bin/sh
set -eu
if [ "$#" -ne 2 ]; then echo "uso: $0 imagens_pgm.zip diretorio_saida_novo" >&2; exit 2; fi
ZIP=$(realpath "$1"); OUT=$(realpath -m "$2"); ROOT=$(git rev-parse --show-toplevel)
REF=64490d00168398871bd371f3706a8495e252c09d
TMP=$(mktemp -d "${TMPDIR:-/tmp}/ambtc-s12-h3.XXXXXX"); trap 'rm -rf "$TMP"' EXIT HUP INT TERM
[ ! -e "$OUT" ] || { echo "saída já existe: $OUT" >&2; exit 2; }
mkdir -p "$OUT"; git -C "$ROOT" archive "$REF" | tar -x -C "$TMP"
mkdir -p "$TMP/dados/oficiais"; unzip -qjo "$ZIP" '*.pgm' -d "$TMP/dados/oficiais"
(cd "$TMP/dados/oficiais" && sha256sum -c "$TMP/experimentos/a0/entradas.sha256") > "$OUT/hashes.log"
STRICT='-Wall -Wextra -Werror -pedantic -O2 -std=c11'
COMMON="$TMP/src/ambtc/ambtc.c $TMP/src/formato/bitstream.c $TMP/src/imagem/pgm.c $TMP/src/volante/interpolacao_mapa.c $TMP/src/volante/formato_volante.c $TMP/src/volante/volante.c $TMP/src/volante/passarinho.c $TMP/src/volante/misto.c $TMP/src/volante/predicao.c $TMP/src/volante/residual.c"
# shellcheck disable=SC2086
cc $STRICT -I"$TMP/include" "$ROOT/experimentos/ambtc_s12_operacao_40db/h3_borda_residuo.c" $COMMON -lm -o "$TMP/h3_borda_residuo"
"$TMP/h3_borda_residuo" "$OUT/h3_fronteira.csv" \
  "$TMP/dados/oficiais/4.2.03.pgm" "$TMP/dados/oficiais/5.1.10.pgm" \
  "$TMP/dados/oficiais/5.2.10.pgm" "$TMP/dados/oficiais/4.1.06.pgm" \
  "$TMP/dados/oficiais/house.pgm" "$TMP/dados/oficiais/ruler.512.pgm" \
  "$TMP/dados/oficiais/gray21.512.pgm"
echo "Fronteira local H3, apenas experimental, em $OUT"
