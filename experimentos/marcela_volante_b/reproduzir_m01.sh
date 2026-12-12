#!/usr/bin/env bash
set -euo pipefail

repo="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
out="${1:-/tmp/volante-m01-repro-$$}"
base="$out/baseline"
m01="$out/m01"

if [[ -e "$out" ]]; then
  printf 'O caminho de saída deve ainda não existir: %s\n' "$out" >&2
  exit 2
fi
mkdir -p "$base"
git -C "$repo" archive 6c2976f1de9597294c47ce92d45234bc66d8cb71 | tar -x -C "$base"
patch -p1 -d "$base" < "$repo/experimentos/marcela_volante_b/patches/composicao-v1.patch"

cp -a "$base" "$m01"
patch -p1 -d "$m01" < "$repo/experimentos/marcela_volante_b/patches/test-v0-versao-5.patch"
patch -p1 -d "$m01" < "$repo/experimentos/marcela_volante_b/patches/M01-lambda-viable.patch"

make -C "$base" -B encoder decoder avaliador
make -C "$m01" -B check
make -C "$m01" -B encoder decoder avaliador

python3 "$repo/experimentos/marcela_volante_b/rodar_sinteticas.py" \
  --baseline "$base" --m01 "$m01" --output "$out/resultados" --regression-m01
printf 'Reprodução concluída em %s\n' "$out"
