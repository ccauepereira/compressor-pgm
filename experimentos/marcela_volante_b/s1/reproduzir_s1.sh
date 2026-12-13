#!/usr/bin/env bash
set -euo pipefail

repo="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
out="${1:-/tmp/volante-s1-repro-$$}"
base="$out/base"
e1="$out/e1"
s1="$out/s1"
results="$out/resultados"

if [[ -e "$out" ]]; then
  printf 'O diretório de saída deve ainda não existir: %s\n' "$out" >&2
  exit 2
fi
mkdir -p "$base"
git -C "$repo" archive 6c2976f1de9597294c47ce92d45234bc66d8cb71 | tar -x -C "$base"
patch -p1 -d "$base" < "$repo/experimentos/marcela_volante_b/patches/composicao-v1.patch"
cp -a "$base" "$e1"
cp -a "$base" "$s1"

for tree in "$e1" "$s1"; do
  patch -p1 -d "$tree" < "$repo/experimentos/marcela_volante_b/patches/test-v0-versao-5.patch"
  patch -p1 -d "$tree" < "$repo/experimentos/marcela_volante_b/patches/M01-lambda-viable.patch"
done
patch -p1 -d "$s1" < "$repo/experimentos/marcela_volante_b/s1/patches/S1-guloso-binario.patch"

python3 "$repo/experimentos/marcela_volante_b/s1/instrumentar_tempos.py" "$e1/src/formato_v1.c"
python3 "$repo/experimentos/marcela_volante_b/s1/instrumentar_tempos.py" "$s1/src/formato_v1.c"

make -C "$e1" -B check
make -C "$s1" -B check
make -C "$e1" CFLAGS='-Wall -Wextra -Werror -pedantic -std=c11' -B encoder decoder
make -C "$s1" CFLAGS='-Wall -Wextra -Werror -pedantic -std=c11' -B encoder decoder

mkdir -p "$results"
python3 "$repo/experimentos/marcela_volante_b/s1/rodar_s1.py" \
  --e1 "$e1" --s1 "$s1" --images "$repo/dados/oficiais" \
  --output "$results" --priority-repeats 5 --repeats 3
python3 "$repo/experimentos/marcela_volante_b/s1/resumir_s1.py" "$results"
python3 "$repo/experimentos/marcela_volante_b/s1/resumir_candidatos_s1.py" \
  "$results/candidatos_oficiais_39.csv" "$results"

gcc -std=c11 -Wall -Wextra -Werror -pedantic -I"$s1/include" -I"$s1/src" \
  "$repo/experimentos/marcela_volante_b/s1/seletor_real_s1.c" \
  "$s1/src/formato_v1_s1.c" "$s1/src/volente_btv.c" \
  "$s1/src/formato_v1.c" "$s1/src/formato_a1.c" "$s1/src/formato_a0.c" \
  "$s1/src/formato_v0.c" "$s1/src/interpolacao_mapa.c" "$s1/src/bitstream.c" \
  "$s1/src/pgm.c" "$s1/src/ambtc.c" -lm -o "$results/seletor_real_s1"
python3 "$repo/experimentos/marcela_volante_b/s1/validar_oraculo_binario.py" \
  "$results/candidatos_oficiais_39.csv" "$results/oraculo" \
  --c-selector "$results/seletor_real_s1"
printf 'Reprodução S1 concluída em %s\n' "$out"
