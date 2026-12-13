#!/bin/sh
set -eu
if [ "$#" -ne 2 ]; then echo "uso: $0 imagens_pgm.zip diretorio_saida_novo" >&2; exit 2; fi
ZIP=$(realpath "$1"); OUT=$(realpath -m "$2"); ROOT=$(git rev-parse --show-toplevel)
REF=64490d00168398871bd371f3706a8495e252c09d
TMP=$(mktemp -d "${TMPDIR:-/tmp}/ambtc-s12-cert.XXXXXX"); trap 'rm -rf "$TMP"' EXIT HUP INT TERM
[ ! -e "$OUT" ] || { echo "saída já existe: $OUT" >&2; exit 2; }
mkdir -p "$OUT"; git -C "$ROOT" archive "$REF" | tar -x -C "$TMP"
mkdir -p "$TMP/dados/oficiais"; unzip -qjo "$ZIP" '*.pgm' -d "$TMP/dados/oficiais"
(cd "$TMP/dados/oficiais" && sha256sum -c "$TMP/experimentos/a0/entradas.sha256") > "$OUT/hashes.log"
(cd "$TMP" && patch -s -p1 < "$ROOT/experimentos/ambtc_s10_taxa_distorcao/patch_misto_s10_rd.diff")
python3 - "$TMP/src/volante/misto.c" <<'PY'
import sys
p=sys.argv[1];s=open(p).read()
needle='''    erro = selecionar(blocos, n, orcamento.limite_bits - bits_fixos, &resultado);\n    if (erro != VOLANTE_OK) goto liberar;'''
insert='''    erro = selecionar(blocos, n, orcamento.limite_bits - bits_fixos, &resultado);\n    if (erro != VOLANTE_OK) goto liberar;\n    fprintf(stderr,"S10LAMBDA,%llu,%llu,%llu,%llu\\n",(unsigned long long)s10_final_lambda,(unsigned long long)(orcamento.limite_bits-bits_fixos),(unsigned long long)resultado.bits,(unsigned long long)resultado.sse);\n    for (size_t dbg_i = 0; dbg_i < n; dbg_i++) {\n        const Alternativa dbg_a = blocos[dbg_i].opcoes[blocos[dbg_i].escolhida];\n        unsigned int dbg_mode = dbg_a.codigo & 7U;\n        size_t dbg_x = (dbg_i % (lado / 8U)) * 8U, dbg_y = (dbg_i / (lado / 8U)) * 8U;\n        fprintf(stderr, "S10SEL,%zu,%zu,%zu,%u,%u,%u\\n", dbg_i, dbg_x, dbg_y, dbg_a.codigo, dbg_a.bits, dbg_a.sse);\n        if (dbg_mode == MISTO_QUADRANTES) for (unsigned int dbg_q = 0; dbg_q < 4U; dbg_q++) {\n            unsigned int dbg_t = (dbg_a.codigo >> (3U + 4U * dbg_q)) & 15U;\n            const Quadrante *dbg_v = &blocos[dbg_i].quadrantes[dbg_q][dbg_t];\n            fprintf(stderr, "S10Q,%zu,%u,%u,%u,%u,%04X,%u,%u\\n", dbg_i, dbg_q, dbg_t, dbg_v->tons[0], dbg_v->tons[1], (unsigned int)dbg_v->mapa, dbg_v->sse, blocos[dbg_i].custos[dbg_q][dbg_t]);\n        }\n    }'''
assert needle in s
open(p,'w').write(s.replace(needle,insert,1))
PY
make -C "$TMP" -j4 all > "$OUT/build.log" 2>&1
"$TMP/encoder" "$TMP/dados/oficiais/5.2.10.pgm" "$OUT/5.2.10.bin" --estatisticas --preditivo=95 --residuo-ajustado > "$OUT/stats.txt" 2> "$OUT/selection.log"
python3 "$ROOT/experimentos/ambtc_s12_operacao_40db/extrair_certificado_s10.py" "$OUT/selection.log" "$OUT"
echo "Certificado S10 de 5.2.10 em $OUT"
