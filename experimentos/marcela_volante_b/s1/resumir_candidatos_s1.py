#!/usr/bin/env python3
"""Recounts per-mode candidate fields and exports every binary-hypothesis exception."""
from __future__ import annotations
import csv,json,sys
from collections import Counter
from pathlib import Path

MODES=("uniforme","interpolado","completo","detalhado")
FIELDS=("imagem","bloco_x","bloco_y","modo","custo_total","sse_previsto","sse_recontado","estruturalmente_valido","elegivel_filtro_original","elegivel_seletor","excluido_pelo_filtro")

def main()->int:
    if len(sys.argv)!=3: raise SystemExit("uso: resumir_candidatos_s1.py candidatos.csv diretorio_resultados")
    src=Path(sys.argv[1]); out=Path(sys.argv[2]); out.mkdir(parents=True,exist_ok=True)
    image_stats={}; exceptions=[]; total=Counter(); blocks=0
    with src.open(newline="",encoding="utf-8") as fp:
        rd=csv.DictReader(fp)
        while True:
            rows=[next(rd,None) for _ in range(4)]
            if rows[0] is None: break
            if any(r is None for r in rows): raise ValueError("último macrobloco tem menos de quatro candidatos")
            name=Path(rows[0]["imagem"]).name; key=(rows[0]["bloco_x"],rows[0]["bloco_y"])
            if [r["modo"] for r in rows]!=list(MODES) or any((r["bloco_x"],r["bloco_y"])!=key for r in rows): raise ValueError("ordem de candidatos/macrobloco inválida")
            st=image_stats.setdefault(name,Counter()); blocks+=1; st["macroblocos"]+=1; total["macroblocos"]+=1
            for r in rows:
                for field in ("estruturalmente_valido","elegivel_filtro_original","elegivel_seletor","excluido_pelo_filtro"):
                    st[field]+=r[field]=="true"; total[field]+=r[field]=="true"
                if r["sse_recontado"]!="na":
                    st["sse_recontado"]+=1; total["sse_recontado"]+=1
                    if r["sse_recontado"]!=r["sse_previsto"]: raise ValueError(f"SSE recontado diverge: {name} {key} {r['modo']}")
            filter_candidates=[r for r in rows[1:] if r["elegivel_filtro_original"]=="true"]
            distinct={r["sse_previsto"] for r in filter_candidates}
            st["blocos_com_ate_um_sse_elegivel"]+=len(distinct)<=1; total["blocos_com_ate_um_sse_elegivel"]+=len(distinct)<=1
            frontier_options=[rows[0],*filter_candidates]
            front=[]
            for r in frontier_options:
                c,s=int(r["custo_total"]),int(r["sse_previsto"])
                if not any(q is not r and int(q["custo_total"])<=c and int(q["sse_previsto"])<=s and (int(q["custo_total"])<c or int(q["sse_previsto"])<s) for q in frontier_options): front.append(r)
            promotions_frontier=sum(r is not rows[0] for r in front)
            st["blocos_com_ate_uma_promocao_na_fronteira_com_uniforme"]+=promotions_frontier<=1; total["blocos_com_ate_uma_promocao_na_fronteira_com_uniforme"]+=promotions_frontier<=1
            if len(distinct)>1: exceptions.extend(rows)
    for r in image_stats.values():
        r["candidatos_estruturais_invalidos"]=r["macroblocos"]*4-r["estruturalmente_valido"]
    with (out/"analise_candidatos_por_imagem.csv").open("w",newline="",encoding="utf-8") as fp:
        fields=["imagem","macroblocos","estruturalmente_valido","elegivel_filtro_original","elegivel_seletor","excluido_pelo_filtro","sse_recontado","blocos_com_ate_um_sse_elegivel","blocos_com_ate_uma_promocao_na_fronteira_com_uniforme","candidatos_estruturais_invalidos"]
        w=csv.DictWriter(fp,fieldnames=fields); w.writeheader()
        for name,c in sorted(image_stats.items()): w.writerow({k:name if k=="imagem" else c[k] for k in fields})
    with (out/"contraexemplos_hipotese.csv").open("w",newline="",encoding="utf-8") as fp:
        w=csv.DictWriter(fp,fieldnames=FIELDS); w.writeheader(); w.writerows(exceptions)
    summary={"imagens":len(image_stats),"macroblocos":blocks,"registros_candidato":blocks*4,
      "candidatos_estruturalmente_validos":total["estruturalmente_valido"],"candidatos_elegiveis_pelo_filtro_original":total["elegivel_filtro_original"],
      "candidatos_com_ganho_que_entram_na_selecao":total["elegivel_seletor"]-blocks,"candidatos_excluidos_pelo_filtro":total["excluido_pelo_filtro"],
      "recontagens_sse":total["sse_recontado"],"divergencias_sse":0,"blocos_com_mais_de_um_sse_elegivel":blocks-total["blocos_com_ate_um_sse_elegivel"],
      "blocos_com_mais_de_uma_promocao_na_fronteira_com_uniforme":blocks-total["blocos_com_ate_uma_promocao_na_fronteira_com_uniforme"],
      "contraexemplos_exportados":len(exceptions)//4}
    (out/"analise_candidatos.json").write_text(json.dumps(summary,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")
    print(json.dumps(summary,ensure_ascii=False)); return 0

if __name__=="__main__": raise SystemExit(main())
