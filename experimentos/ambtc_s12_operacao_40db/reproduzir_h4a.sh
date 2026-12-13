#!/bin/sh
set -eu
if [ "$#" -ne 2 ]; then echo "uso: $0 imagens_pgm.zip diretorio_saida_novo" >&2; exit 2; fi
ZIP=$(realpath "$1"); OUT=$(realpath -m "$2"); ROOT=$(git rev-parse --show-toplevel)
REF=64490d00168398871bd371f3706a8495e252c09d
TMP=$(mktemp -d "${TMPDIR:-/tmp}/ambtc-s12-h4a.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
[ ! -e "$OUT" ] || { echo "saída já existe: $OUT" >&2; exit 2; }
mkdir -p "$OUT"; git -C "$ROOT" archive "$REF" | tar -x -C "$TMP"
(cd "$TMP" && patch -s -p1 < "$ROOT/experimentos/ambtc_s12_operacao_40db/h4a_todos_truncamentos.patch")
mkdir -p "$TMP/dados/oficiais"; unzip -qjo "$ZIP" '*.pgm' -d "$TMP/dados/oficiais"
(cd "$TMP/dados/oficiais" && sha256sum -c "$TMP/experimentos/a0/entradas.sha256") > "$OUT/hashes.log"
make -C "$TMP" clean >/dev/null; make -C "$TMP" -j4 all check > "$OUT/build_testes.log" 2>&1
cat > "$OUT/medir.py" <<'PY'
import csv,hashlib,math,subprocess,sys,time
from pathlib import Path
root=Path(sys.argv[1]); out=Path(sys.argv[2]); names=sys.argv[3:]
sys.path.insert(0,str(root/'scripts'))
from avaliar_volante import ler_pgm_pixels
from avaliar_passarinho import medir
rows=[]
for name in names:
    src=root/'dados/oficiais'/name; binf=out/(name+'.bin'); rec=out/name
    rssfile=out/(name+'.rss'); t=time.perf_counter(); s=subprocess.run(['/usr/bin/time','-f','%M','-o',rssfile,root/'encoder',src,binf,'--estatisticas','--preditivo=95','--residuo-ajustado'],check=True,capture_output=True,text=True,timeout=90); enc=time.perf_counter()-t; rss=int(rssfile.read_text().strip())
    dec=subprocess.run([root/'decoder',binf,rec],check=True,capture_output=True,text=True,timeout=90)
    vals=dict(x.split('=',1) for x in s.stdout.split()); stats=subprocess.run([root/'avaliador',src,rec,binf,'--parametros','h4a','--csv',out/'avaliador.csv'],check=True,capture_output=True,text=True)
    metrics=medir(ler_pgm_pixels(src),rec,binf)
    assert metrics['sse']==int(vals['sse_depois'])
    rows.append([name, vals.get('sse_depois',''),metrics['sse'],metrics['psnr'],metrics['bytes'],float(vals['bits_depois']),metrics['bpp'],int(vals.get('limite_inferior_sse','0')),enc,rss,hashlib.sha256(binf.read_bytes()).hexdigest(),hashlib.sha256(rec.read_bytes()).hexdigest()])
with (out/'metricas.csv').open('w') as f:
    w=csv.writer(f);w.writerow(['imagem','sse_encoder','sse_avaliador','psnr','bytes','bits_logicos','bpp_fisico','lb_reportado_nao_certificado','encoder_s','encoder_rss_kib','sha256_bitstream','sha256_recon']);w.writerows(rows)
PY
python3 "$OUT/medir.py" "$TMP" "$OUT" 4.2.03.pgm 5.1.10.pgm 5.2.10.pgm 4.1.06.pgm house.pgm ruler.512.pgm gray21.512.pgm
cp "$TMP/include/volante/residual.h" "$OUT/residual_h4a.h"; cp "$TMP/src/volante/residual.c" "$OUT/residual_h4a.c"; cp "$TMP/src/volante/misto.c" "$OUT/misto_h4a.c"
echo "H4A piloto real concluído em $OUT"
