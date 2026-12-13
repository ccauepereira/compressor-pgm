#!/usr/bin/env python3
"""Recalcula shares físicos e atribuição de SSE da V6 95a."""
import argparse,csv,gzip,json,math
from collections import defaultdict
from pathlib import Path

FIELDS=("bits_cabecalho","bits_ancoras","bits_modos","bits_tons","bits_mapas","bits_residuos","bits_geometria","bits_padding")
def main():
 p=argparse.ArgumentParser();p.add_argument("repeticao",type=Path);p.add_argument("macroblocos_gz",type=Path);p.add_argument("saida",type=Path);a=p.parse_args()
 rows=[r for r in csv.DictReader(a.repeticao.open()) if r["variante"]=="v6_95a" and int(r["sse"])>0]
 tot={k:sum(int(r[k]) for r in rows) for k in FIELDS};physical=sum(8*int(r["bytes"]) for r in rows)
 a.saida.mkdir(parents=True,exist_ok=True)
 with (a.saida/"bits_por_campo_37.csv").open("w",newline="") as f:
  w=csv.writer(f);w.writerow(["campo","bits","percentual_bits_fisicos"])
  for k in FIELDS:w.writerow([k,tot[k],100*tot[k]/physical])
 modes=defaultdict(lambda:dict(macroblocos=0,sse=0,bits=0,**{k:0 for k in FIELDS}))
 all_count=res_count=0
 with gzip.open(a.macroblocos_gz,"rt") as f:
  for r in csv.DictReader(f):
   x=modes[r["modo"]];x["macroblocos"]+=1;x["sse"]+=int(r["sse"]);x["bits"]+=int(r["bits"]);all_count+=1
   res_count+=r["modo"]=="residual"
   for k in FIELDS:x[k]+=int(r[k])
 with (a.saida/"sse_por_modo_37.csv").open("w",newline="") as f:
  w=csv.DictWriter(f,fieldnames=["modo","macroblocos","sse","bits",*FIELDS]);w.writeheader()
  for mode,x in sorted(modes.items(),key=lambda p:-p[1]["sse"]):w.writerow(dict(modo=mode,**x))
 quads=sum(json.loads(r["quad"]).get("ambtc",0) for r in rows)
 summary={"imagens_finitas":len(rows),"bits_fisicos_totais":physical,"bits_por_campo":tot,
          "macroblocos":all_count,"macroblocos_residuais":res_count,"quadrantes_ambtc":quads,
          "sse_total":sum(int(r["sse"]) for r in rows),"media_psnr":sum(float(r["psnr"]) for r in rows)/len(rows)}
 (a.saida/"indicadores_37.json").write_text(json.dumps(summary,indent=2,ensure_ascii=False)+"\n")
 print(json.dumps(summary,ensure_ascii=False))
 if len(rows)!=37 or all_count!=145408 or res_count!=82578 or quads!=4610:raise SystemExit("contagens diferem dos indicadores de referência")
 if physical!=sum(tot.values()):raise SystemExit("fields não somam os bits físicos")
 if not math.isclose(100*tot["bits_residuos"]/physical,58.2967,abs_tol=.0001):raise SystemExit("share residual inesperado")
 if not math.isclose(100*tot["bits_tons"]/physical,15.7352,abs_tol=.0001):raise SystemExit("share tons inesperado")
 if not math.isclose(100*tot["bits_mapas"]/physical,10.5237,abs_tol=.0001):raise SystemExit("share maps inesperado")
 if not math.isclose(100*tot["bits_geometria"]/physical,8.5875,abs_tol=.0001):raise SystemExit("share geometry inesperado")
 if sum(x["sse"] for x in modes.values())!=summary["sse_total"]:raise SystemExit("SSE por modo não fecha")
 if sum(x["bits"] for x in modes.values())!=physical-sum(tot[k] for k in ("bits_cabecalho","bits_ancoras","bits_padding")):
  raise SystemExit("bits de macrobloco não conferem")
if __name__=="__main__":main()
