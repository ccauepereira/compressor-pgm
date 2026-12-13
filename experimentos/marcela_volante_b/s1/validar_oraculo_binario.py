#!/usr/bin/env python3
"""Exact 0-1 checks from measured V1 promotions plus a textbook counterexample."""
from __future__ import annotations

import argparse
import csv
from functools import cmp_to_key
import json
from pathlib import Path
import subprocess


def run(items: list[dict], budget: int) -> tuple[int, int, list[int], list[int]]:
    def compare(i: int, j: int) -> int:
        left=items[i]["gain"]*items[j]["cost"]
        right=items[j]["gain"]*items[i]["cost"]
        if left!=right: return -1 if left>right else 1
        left_tie=(items[i]["cost"],items[i]["index"],i)
        right_tie=(items[j]["cost"],items[j]["index"],j)
        return -1 if left_tie<right_tie else (1 if left_tie>right_tie else 0)
    ordered = sorted(range(len(items)), key=cmp_to_key(compare))
    greedy: list[int] = []; left = budget
    for i in ordered:
        if items[i]["cost"] <= left:
            greedy.append(i); left -= items[i]["cost"]
    greedy_gain = sum(items[i]["gain"] for i in greedy)
    best_gain = -1; best: list[int] = []
    for mask in range(1 << len(items)):
        cost = sum(items[i]["cost"] for i in range(len(items)) if mask >> i & 1)
        if cost > budget: continue
        gain = sum(items[i]["gain"] for i in range(len(items)) if mask >> i & 1)
        chosen = [i for i in range(len(items)) if mask >> i & 1]
        if gain > best_gain or (gain == best_gain and (cost, chosen) < (
                sum(items[i]["cost"] for i in best), best)):
            best_gain, best = gain, chosen
    return greedy_gain, best_gain, greedy, best


def main() -> int:
    ap=argparse.ArgumentParser(); ap.add_argument("candidates",type=Path); ap.add_argument("out",type=Path); ap.add_argument("--c-selector",type=Path); args=ap.parse_args()
    by_image: dict[str,dict[tuple[int,int],dict[str,dict[str,str]]]]={}
    with args.candidates.open(newline="",encoding="utf-8") as fp:
        for row in csv.DictReader(fp):
            image=Path(row["imagem"]).name; key=(int(row["bloco_x"]),int(row["bloco_y"]))
            by_image.setdefault(image,{}).setdefault(key,{})[row["modo"]]=row
    rows=[]; largest=None; instances=0
    for image, blocks in sorted(by_image.items()):
        promos=[]
        for (x,y), modes in sorted(blocks.items(),key=lambda z:(z[0][1],z[0][0])):
            u=modes["uniforme"]; u_sse=int(u["sse_previsto"]); u_cost=int(u["custo_total"])
            eligible=[r for n,r in modes.items() if n!="uniforme" and r["elegivel_seletor"]=="true" and int(r["sse_previsto"])<u_sse]
            if eligible:
                best=min(eligible,key=lambda r:(int(r["sse_previsto"]),int(r["custo_total"]),r["modo"]))
                cost=int(best["custo_total"])-u_cost; gain=u_sse-int(best["sse_previsto"])
                if cost>0 and gain>0: promos.append({"x":x,"y":y,"gain":gain,"cost":cost,"mode":best["modo"],"options":modes})
        for start in range(0,min(len(promos),30),10):
            group=promos[start:start+10]
            if len(group)<4: continue
            for frac in (0.25,0.40,0.55,0.70):
                budget=max(0,int(sum(q["cost"] for q in group)*frac))
                g,o,gs,os=run([dict(q,index=i) for i,q in enumerate(group)],budget)
                instances+=1
                c_gain=g; c_bits=budget
                if args.c_selector:
                    lines=[]
                    for q in group:
                        opts=q["options"]
                        def vals(name:str)->tuple[int,int,int]:
                            r=opts[name]; valid=int(r["elegivel_filtro_original"]=="true")
                            return valid,int(r["sse_previsto"]),int(r["custo_total"])
                        _,us,uc=vals("uniforme"); iv,is_,ic=vals("interpolado"); cv,cs,cc=vals("completo"); dv,ds,dc=vals("detalhado")
                        lines.append(f"{us},{uc},{iv},{is_},{ic},{cv},{cs},{cc},{dv},{ds},{dc}")
                    proc=subprocess.run([str(args.c_selector),str(budget)],input="\n".join(lines)+"\n",capture_output=True,text=True,check=False)
                    if proc.returncode: raise RuntimeError(f"seletor C falhou: {proc.stderr} {proc.stdout}")
                    chosen={int(a):int(b) for a,b in (line.split(",") for line in proc.stdout.splitlines() if "," in line)}
                    mode_names=["uniforme","interpolado","completo","detalhado"]
                    c_gain=sum(int(q["options"]["uniforme"]["sse_previsto"])-int(q["options"][mode_names[chosen[i]]]["sse_previsto"]) for i,q in enumerate(group))
                    c_bits=int(next(line.split("=",1)[1] for line in proc.stdout.splitlines() if line.startswith("bits=")))
                    if c_gain!=g: raise AssertionError(f"seletor C e referência gulosa diferem em {image}: C={c_gain} Python={g}")
                row={"imagem":image,"inicio_promocoes":start,"n_blocos":len(group),"fracao_orcamento":frac,
                     "orcamento_bits":budget,"ganho_guloso":g,"ganho_otimo":o,"gap_absoluto":o-g,
                     "gap_relativo":(o-g)/o if o else 0.0,
                     "ganho_seletor_C":c_gain,"bits_seletor_C":c_bits,
                     "promocoes_gulosas":";".join(f'{group[i]["x"]}:{group[i]["y"]}' for i in gs),
                     "promocoes_otimas":";".join(f'{group[i]["x"]}:{group[i]["y"]}' for i in os)}
                rows.append(row)
                if largest is None or row["gap_absoluto"]>largest["gap_absoluto"]: largest=row
    args.out.mkdir(parents=True,exist_ok=True)
    fields=list(rows[0]) if rows else ["imagem","inicio_promocoes","n_blocos","fracao_orcamento","orcamento_bits","ganho_guloso","ganho_otimo","gap_absoluto","gap_relativo","promocoes_gulosas","promocoes_otimas"]
    with (args.out/"oraculo_instancias.csv").open("w",newline="",encoding="utf-8") as fp:
        w=csv.DictWriter(fp,fieldnames=fields); w.writeheader(); w.writerows(rows)
    with (args.out/"contraexemplos_guloso.csv").open("w",newline="",encoding="utf-8") as fp:
        w=csv.DictWriter(fp,fieldnames=fields); w.writeheader(); w.writerows(r for r in rows if r["gap_absoluto"]>0)
    textbook=[{"index":0,"gain":12,"cost":6},{"index":1,"gain":9,"cost":5},{"index":2,"gain":9,"cost":5}]
    tg,to,tgs,tos=run(textbook,10)
    report={"instancias_reais_exatas":instances,"seletor_C_validado":bool(args.c_selector),"seletor_C_correspondeu_a_guloso_em":instances if args.c_selector else 0,
            "greedy_otimo":sum(r["gap_absoluto"]==0 for r in rows),
            "greedy_subotimo":sum(r["gap_absoluto"]>0 for r in rows),
            "gap_maximo":max((r["gap_absoluto"] for r in rows),default=0),
            "maior_contraexemplo_real":largest,
            "contraexemplo_0_1": {"capacidade":10,"itens":textbook,"ganho_guloso":tg,"indices_guloso":tgs,
                                 "ganho_otimo":to,"indices_otimo":tos}}
    (args.out/"oraculo_resumo.json").write_text(json.dumps(report,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")
    print(json.dumps(report,ensure_ascii=False)); return 0

if __name__=="__main__": raise SystemExit(main())
