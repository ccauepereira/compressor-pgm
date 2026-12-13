#!/usr/bin/env python3
"""Compara opções H3 locais com a solução real, sob teto de bits por bloco."""
import argparse
import csv
import gzip
from collections import defaultdict
from pathlib import Path


def main():
    p=argparse.ArgumentParser();p.add_argument("macroblocos_gz",type=Path);p.add_argument("fronteira_h3",type=Path);p.add_argument("saida",type=Path);a=p.parse_args()
    candidates=defaultdict(list)
    with a.fronteira_h3.open() as f:
        for r in csv.DictReader(f):
            name=Path(r["imagem"]).name;key=(name,int(r["macrobloco"]))
            candidates[key].append((int(r["bits_sintaxe_estimados"]),int(r["sse"])))
    candidate_names={k[0] for k in candidates}
    by_image=defaultdict(lambda:dict(blocks=0,sse_base=0,sse_best_local=0,bits_base=0,bits_h3=0,
                                    local_improvements=0,dc_sum=0,dc_abs_sum=0,dc_abs_max=0))
    with gzip.open(a.macroblocos_gz,"rt") as f:
        for r in csv.DictReader(f):
            name=r["imagem"]
            if name not in candidate_names:continue
            key=(name,int(r["indice"]));base_bits=int(r["bits"]);base_sse=int(r["sse"])
            feasible=[(c,s) for c,s in candidates.get(key,[]) if c<=base_bits]
            if feasible:
                cost,sse=min(feasible,key=lambda x:x[1])
            else: cost,sse=base_bits,base_sse
            if sse>base_sse: cost,sse=base_bits,base_sse
            z=by_image[name];z["blocks"]+=1;z["sse_base"]+=base_sse;z["sse_best_local"]+=sse
            z["bits_base"]+=base_bits;z["bits_h3"]+=cost;z["local_improvements"]+=sse<base_sse
    a.saida.mkdir(parents=True,exist_ok=True)
    with (a.saida/"h3_sob_teto_local.csv").open("w",newline="") as f:
        w=csv.writer(f);w.writerow(["imagem","macroblocos","sse_base","sse_H3_protegido_local","delta_sse","bits_base","bits_H3","melhoras_locais"])
        for name,z in sorted(by_image.items()):w.writerow([name,z["blocks"],z["sse_base"],z["sse_best_local"],z["sse_best_local"]-z["sse_base"],z["bits_base"],z["bits_h3"],z["local_improvements"]])
    print("Totals: blocks",sum(x["blocks"] for x in by_image.values()),
          "baseline SSE",sum(x["sse_base"] for x in by_image.values()),
          "locally protected H3 SSE",sum(x["sse_best_local"] for x in by_image.values()),
          "gain",sum(x["sse_base"]-x["sse_best_local"] for x in by_image.values()),
          "improving macroblocks",sum(x["local_improvements"] for x in by_image.values()))

if __name__=="__main__":main()
