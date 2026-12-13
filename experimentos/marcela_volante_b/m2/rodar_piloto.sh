#!/usr/bin/env bash
set -euo pipefail

repo="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
out="${1:-/tmp/volante-m2-piloto-$$}"
if [[ -e "$out" ]]; then
  printf 'O diretório de trabalho precisa ainda não existir: %s\n' "$out" >&2
  exit 2
fi
mkdir -p "$out"
base="$out/repro_m01"
build="$out/bin"
results="$out/resultados"
mkdir -p "$build" "$results"

bash "$repo/experimentos/marcela_volante_b/reproduzir_m01.sh" "$base"
m01="$base/m01"
common=(
  -std=c11 -Wall -Wextra -pedantic -Werror
  -I"$repo/include"
  -I"$repo/experimentos/b_mapa_parcial"
  -I"$repo/experimentos/marcela_volante_b/m2"
  -I"$m01/include" -I"$m01/src"
)
objects=(
  "$m01/build/formato_a0.o" "$m01/build/formato_a1.o"
  "$m01/build/formato_v0.o" "$m01/build/formato_v1.o"
  "$m01/build/interpolacao_mapa.o" "$m01/build/volente_btv.o"
  "$m01/build/bitstream.o" "$m01/build/pgm.o" "$m01/build/ambtc.o"
  "$m01/build/metricas.o"
)
gcc "${common[@]}" \
  "$repo/experimentos/marcela_volante_b/m2/testes_m2.c" \
  "$repo/experimentos/marcela_volante_b/m2/bancada_m2.c" \
  "$repo/experimentos/b_mapa_parcial/modelo.c" "${objects[@]}" \
  -lm -o "$build/testes_m2"
gcc "${common[@]}" \
  "$repo/experimentos/marcela_volante_b/m2/piloto_m2.c" \
  "$repo/experimentos/marcela_volante_b/m2/bancada_m2.c" \
  "$repo/experimentos/b_mapa_parcial/modelo.c" "${objects[@]}" \
  -lm -o "$build/piloto_m2"
gcc "${common[@]}" \
  "$repo/experimentos/marcela_volante_b/m2/inspecionar_instancias.c" \
  "$repo/experimentos/marcela_volante_b/m2/bancada_m2.c" \
  "$repo/experimentos/b_mapa_parcial/modelo.c" "${objects[@]}" \
  -lm -o "$build/inspecionar_instancias_m2"

"$build/testes_m2"
"$build/piloto_m2" "$results/piloto_m2.csv"
python3 "$repo/experimentos/marcela_volante_b/m2/resumir_piloto.py" \
  "$results/piloto_m2.csv" "$results/piloto_m2_resumo.json"
"$build/inspecionar_instancias_m2" "$results/instancias_693_991.csv"
printf 'Reprodução M2 concluída: %s\n' "$out"
