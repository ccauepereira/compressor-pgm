#!/usr/bin/env python3
"""Resume a curva de seleção usando dimensões reais da medição de referência."""
import csv, math, sys
from collections import defaultdict
from pathlib import Path

curve, reference, output = map(Path, sys.argv[1:])
ref={r["imagem"]:r for r in csv.DictReader(reference.open()) if r["variante"]=="v6_95a"}
groups=defaultdict(list)
for r in csv.DictReader(curve.open()):
    image=ref[r["imagem"]]; n=int(image["largura"])*int(image["altura"]); s=int(r["sse_previsto"])
    psnr=math.inf if s==0 else 10*math.log10(int(image["maxval"])**2*n/s)
    groups[float(r["bpp_mirado"])].append((r,s,psnr))
with output.open("w",newline="") as f:
    w=csv.writer(f);w.writerow(["bpp_mirado","natureza","imagens","finitas","media_psnr_finita","sse_agregado","status_na_taxa_1"])
    for rate,rows in sorted(groups.items()):
        finite=[p for _,_,p in rows if math.isfinite(p)]
        mismatch=[]
        for row,s,_ in rows:
            if rate==1.0 and s!=int(ref[row["imagem"]]["sse"]):mismatch.append(row["imagem"])
        w.writerow([f"{rate:.2f}","simulada; sem bitstream",len(rows),len(finite),
                    f"{sum(finite)/len(finite):.9f}",sum(s for _,s,_ in rows),
                    "igual às métricas reais" if rate==1.0 and not mismatch else
                    "divergiu: "+"|".join(mismatch) if rate==1.0 else "não comparado"])
