#!/bin/sh
set -eu
if [ "$#" -ne 2 ]; then echo "uso: $0 imagens_pgm.zip diretorio_saida_novo" >&2; exit 2; fi
ZIP=$(realpath "$1"); OUT=$(realpath -m "$2"); ROOT=$(git rev-parse --show-toplevel)
REF=64490d00168398871bd371f3706a8495e252c09d
TMP=$(mktemp -d "${TMPDIR:-/tmp}/ambtc-s12-macro.XXXXXX"); trap 'rm -rf "$TMP"' EXIT HUP INT TERM
[ ! -e "$OUT" ] || { echo "saída já existe: $OUT" >&2; exit 2; }
mkdir -p "$OUT"; git -C "$ROOT" archive "$REF" | tar -x -C "$TMP"
mkdir -p "$TMP/dados/oficiais"; unzip -qjo "$ZIP" '*.pgm' -d "$TMP/dados/oficiais"
(cd "$TMP/dados/oficiais" && sha256sum -c "$TMP/experimentos/a0/entradas.sha256") > "$OUT/hashes.log"
make -C "$TMP" -j4 all > "$OUT/build.log" 2>&1
python3 - "$TMP" "$OUT" <<'PY'
import csv,subprocess,sys
from pathlib import Path
root=Path(sys.argv[1]); out=Path(sys.argv[2]); names=[]
for r in csv.DictReader((root/'experimentos/volante_pos_auditoria/repeticao.csv').open()):
    if r['variante']=='v6_95a' and int(r['sse'])>0: names.append(r['imagem'])
subprocess.run(['python3',str(root/'experimentos/volante40/rodar.py'),str(root),str(root),str(root),str(root/'dados/oficiais'),str(out/'reais'),'--variantes','v6_95a','--imagens',*names],check=True)
PY
python3 "$ROOT/experimentos/ambtc_s12_operacao_40db/analisar_macroblocos.py" \
  "$TMP/dados/oficiais" "$OUT/reais/v6_95a" "$OUT/reais/v6_95a" "$OUT/analise"
echo "Encoder/decoder reais e análise por macrobloco em $OUT"
