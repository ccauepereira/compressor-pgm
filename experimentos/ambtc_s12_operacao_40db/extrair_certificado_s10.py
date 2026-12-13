#!/usr/bin/env python3
import argparse
import csv
from pathlib import Path

p=argparse.ArgumentParser();p.add_argument("log",type=Path);p.add_argument("saida",type=Path);a=p.parse_args()
macro=[];quads=[];lam=None
for line in a.log.read_text().splitlines():
    x=line.split(',')
    if x[0]=="S10LAMBDA":lam=x[1:]
    elif x[0]=="S10SEL":
        idx,xp,yp,code,bits,sse=map(int,x[1:])
        macro.append(dict(indice=idx,x=xp,y=yp,codigo=code,modo=code&7,bits=bits,sse=sse))
    elif x[0]=="S10Q":
        idx,q,t,lo,hi=map(int,x[1:6]);mp=int(x[6],16);sse,bits=map(int,x[7:9])
        quads.append(dict(indice_macrobloco=idx,quadrante=q,tipo_interno=t,tom_baixo=lo,
                          tom_alto=hi,mapa=f"{mp:04X}",sse=sse,bits=bits))
if lam is None: raise SystemExit("registro S10LAMBDA ausente")
a.saida.mkdir(parents=True,exist_ok=True)
for name,rows,fields in (
    ("s10_selecao_5.2.10_macroblocos.csv",macro,["indice","x","y","codigo","modo","bits","sse"]),
    ("s10_selecao_5.2.10_quadrantes.csv",quads,["indice_macrobloco","quadrante","tipo_interno","tom_baixo","tom_alto","mapa","sse","bits"])):
    with (a.saida/name).open("w",newline="") as f:
        w=csv.DictWriter(f,fieldnames=fields);w.writeheader();w.writerows(rows)
with (a.saida/"s10_selecao_5.2.10_resumo.txt").open("w") as f:
    f.write(f"lambda_final={lam[0]}\nteto_macroblocos={lam[1]}\nbits_macroblocos={lam[2]}\nsse={lam[3]}\n")
    f.write(f"macroblocos={len(macro)}\nsoma_bits={sum(r['bits'] for r in macro)}\nsoma_sse={sum(r['sse'] for r in macro)}\n")
    f.write(f"quadrantes_emitidos={len(quads)}\nquadrantes_rd_selecionados={sum(r['tipo_interno']>=6 for r in quads)}\n")
