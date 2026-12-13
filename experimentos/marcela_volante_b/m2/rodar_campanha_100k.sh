#!/usr/bin/env bash
set -euo pipefail
repo="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
out="${1:-/tmp/volante-m2-campanha-100k-$$}"
summary="${2:-$out/resultados/campanha_100k_resumo.csv}"
counterexamples="${3:-$out/resultados/campanha_100k_contraexemplos.csv}"
stages="${4:-$out/resultados/campanha_100k_etapas.csv}"
paired="${5:-$out/resultados/campanha_100k_pareto_vs_original.csv}"
if [[ -e "$out" ]]; then
  printf 'O diretório de trabalho precisa ainda não existir: %s\n' "$out" >&2
  exit 2
fi
mkdir -p "$out/bin"
mkdir -p "$(dirname "$summary")" "$(dirname "$counterexamples")" \
  "$(dirname "$stages")" "$(dirname "$paired")"
bash "$repo/experimentos/marcela_volante_b/reproduzir_m01.sh" "$out/repro_m01"
m01="$out/repro_m01/m01"
common=(-std=c11 -O2 -Wall -Wextra -pedantic -Werror -I"$repo/include"
  -I"$repo/experimentos/b_mapa_parcial"
  -I"$repo/experimentos/marcela_volante_b/m2"
  -I"$m01/include" -I"$m01/src")
objects=("$m01/build/formato_a0.o" "$m01/build/formato_a1.o"
  "$m01/build/formato_v0.o" "$m01/build/formato_v1.o"
  "$m01/build/interpolacao_mapa.o" "$m01/build/volente_btv.o"
  "$m01/build/bitstream.o" "$m01/build/pgm.o" "$m01/build/ambtc.o"
  "$m01/build/metricas.o")
gcc "${common[@]}" "$repo/experimentos/marcela_volante_b/m2/testes_m2.c" \
  "$repo/experimentos/marcela_volante_b/m2/bancada_m2.c" \
  "$repo/experimentos/b_mapa_parcial/modelo.c" "${objects[@]}" -lm -o "$out/bin/testes_m2"
gcc "${common[@]}" "$repo/experimentos/marcela_volante_b/m2/campanha_100k.c" \
  "$repo/experimentos/marcela_volante_b/m2/bancada_m2.c" \
  "$repo/experimentos/b_mapa_parcial/modelo.c" "${objects[@]}" -lm -o "$out/bin/campanha_100k"
"$out/bin/testes_m2"
"$out/bin/campanha_100k" "$summary" "$counterexamples" "$stages" "$paired"
printf 'Campanha M2 reproduzida; binários e V1 temporário em %s\n' "$out"
