#!/bin/sh
set -eu
if [ "$#" -ne 2 ]; then echo "uso: $0 imagens_pgm.zip diretorio_saida_novo" >&2; exit 2; fi
ZIP=$(realpath "$1"); OUT=$(realpath -m "$2"); ROOT=$(git rev-parse --show-toplevel)
REF=64490d00168398871bd371f3706a8495e252c09d
TMP=$(mktemp -d "${TMPDIR:-/tmp}/ambtc-s12-curve.XXXXXX"); trap 'rm -rf "$TMP"' EXIT HUP INT TERM
[ ! -e "$OUT" ] || { echo "saída já existe: $OUT" >&2; exit 2; }
mkdir -p "$OUT"; git -C "$ROOT" archive "$REF" | tar -x -C "$TMP"
mkdir -p "$TMP/dados/oficiais"; unzip -qjo "$ZIP" '*.pgm' -d "$TMP/dados/oficiais"
(cd "$TMP/dados/oficiais" && sha256sum -c "$TMP/experimentos/a0/entradas.sha256") > "$OUT/hashes.log"
STRICT='-Wall -Wextra -Werror -pedantic -O2 -std=c11'
COMMON="$TMP/src/ambtc/ambtc.c $TMP/src/formato/bitstream.c $TMP/src/imagem/pgm.c $TMP/src/volante/interpolacao_mapa.c $TMP/src/volante/formato_volante.c $TMP/src/volante/volante.c $TMP/src/volante/passarinho.c $TMP/src/volante/predicao.c $TMP/src/volante/residual.c"
# shellcheck disable=SC2086
cc $STRICT -I"$TMP/src" -I"$TMP/include" "$ROOT/experimentos/ambtc_s12_operacao_40db/curva_selecao.c" $COMMON -lm -o "$TMP/curva_selecao"
# shellcheck disable=SC2086
"$TMP/curva_selecao" "$OUT/curva_selecao_simulada.csv" "$TMP"/dados/oficiais/*.pgm
cp "$TMP/include/volante/residual.h" "$OUT/residual.h"
echo "Curvas simuladas concluídas em $OUT"
