#!/usr/bin/env bash
set -euo pipefail

repo="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
out="${1:-/tmp/volante-oficiais-$(date +%Y%m%d-%H%M%S)}"
if [[ -e "$out" ]]; then
  printf 'O diretório de saída precisa ainda não existir: %s\n' "$out" >&2
  exit 2
fi
mkdir -p "$out"

(cd "$repo/dados/oficiais" && sha256sum -c "$repo/experimentos/a0/entradas.sha256")
bash "$repo/experimentos/marcela_volante_b/reproduzir_m01.sh" "$out/composicao_m01"
e0="$out/composicao_m01/baseline"
e1="$out/composicao_m01/m01"
e2="$out/E2-pareto"
cp -a "$e1" "$e2"
patch -p1 -d "$e2" < "$repo/experimentos/marcela_volante_b/patches/M02-pareto-eligibility.patch"
make -C "$e2" -B encoder decoder avaliador

common=(
  --e0 "$e0" --e1 "$e1" --e2 "$e2"
  --images "$repo/dados/oficiais"
)
python3 "$repo/experimentos/marcela_volante_b/m2/rodar_oficiais.py" \
  "${common[@]}" \
  --names 5.2.10.pgm ruler.512.pgm 4.1.06.pgm 4.2.03.pgm 5.1.10.pgm \
          7.1.01.pgm 7.1.05.pgm 7.1.06.pgm 7.1.07.pgm 7.1.10.pgm 7.2.01.pgm \
  --csv "$out/oficiais_prioritarias.csv" \
  --artifacts "$out/prioritarias" --bridge-panel

python3 "$repo/experimentos/marcela_volante_b/m2/rodar_oficiais.py" \
  "${common[@]}" \
  --csv "$out/oficiais_comparacao.csv" \
  --artifacts "$out/corpus_39"
python3 "$repo/experimentos/marcela_volante_b/m2/resumir_oficiais.py" \
  "$out/oficiais_comparacao.csv" \
  "$out/oficiais_resumo.json"
printf 'Experimento oficial concluído. Cópias, bitstreams e reconstruções preservados em %s\n' "$out"
