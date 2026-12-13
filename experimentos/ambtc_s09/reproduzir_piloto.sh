#!/bin/sh
set -eu
if [ "$#" -lt 2 ]; then
  echo "uso: $0 imagens_pgm.zip diretorio_saida" >&2
  exit 2
fi
ZIP=$(realpath "$1")
SAIDA=$(realpath -m "$2")
REF=64490d00168398871bd371f3706a8495e252c09d
ROOT=$(git rev-parse --show-toplevel)
TMP=$(mktemp -d "${TMPDIR:-/tmp}/ambtc-s09.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
git -C "$ROOT" archive "$REF" | tar -x -C "$TMP"
make -C "$TMP" -j4 all
mkdir -p "$TMP/dados"
unzip -jo "$ZIP" '*.pgm' -d "$TMP/dados"
(cd "$TMP/dados" && sha256sum -c "$TMP/experimentos/a0/entradas.sha256")
python3 "$TMP/experimentos/volante40/rodar.py" \
  "$TMP" "$TMP" "$TMP" "$TMP/dados" "$SAIDA" \
  --variantes v6_95a v6_127a \
  --imagens 5.2.10.pgm 4.2.03.pgm 5.1.10.pgm ruler.512.pgm house.pgm
