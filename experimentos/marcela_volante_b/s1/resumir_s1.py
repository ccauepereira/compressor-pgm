#!/usr/bin/env python3
"""Builds cumulative quality, budget and timing summary from per-run evidence."""
from __future__ import annotations
import csv,json,math,statistics,sys
from pathlib import Path

MODES=("uniforme","interpolado","completo","detalhado")
TIMES=("tempo_geracao_candidatos_cpu_s","tempo_selecao_cpu_s","tempo_total_codificacao_wall_s")

def main()->int:
    if len(sys.argv)!=2: raise SystemExit("uso: resumir_s1.py diretorio_resultados")
    root=Path(sys.argv[1]); med=list(csv.DictReader((root/"oficiais_mediana.csv").open(newline="",encoding="utf-8")))
    by={(r["imagem"],r["versao"]):r for r in med}; names=sorted({r["imagem"] for r in med})
    if len(by)!=2*len(names): raise ValueError("faltam linhas E1/S1 na tabela agregada")
    per=[]; deltas=[]; slack=[]; mode_totals={v:{m:0 for m in MODES} for v in ("E1","S1")}; improvements=ties=regressions=0
    for name in names:
        e,s=by[name,"E1"],by[name,"S1"]
        se,ss=int(e["sse_real"]),int(s["sse_real"]); delta_sse=se-ss
        delta_psnr=float(s["psnr_db"])-float(e["psnr_db"]) if e["psnr_db"]!="inf" and s["psnr_db"]!="inf" else 0.0
        improvements+=delta_sse>0; ties+=delta_sse==0; regressions+=delta_sse<0; deltas.append(delta_sse)
        dslack=int(s["folga_bits"])-int(e["folga_bits"]); slack.append(dslack)
        for v,row in (("E1",e),("S1",s)):
            for mode in MODES: mode_totals[v][mode]+=int(row[mode])
        per.append({"imagem":name,"sse_e1":se,"sse_s1":ss,"delta_sse_e1_menos_s1":delta_sse,
          "psnr_e1_db":e["psnr_db"],"psnr_s1_db":s["psnr_db"],"delta_psnr_s1_menos_e1_db":delta_psnr,
          "bpp_e1":float(e["bpp_fisico"]),"bpp_s1":float(s["bpp_fisico"]),"folga_e1_bits":int(e["folga_bits"]),"folga_s1_bits":int(s["folga_bits"]),"delta_folga_bits":dslack,
          "modos_e1":{m:int(e[m]) for m in MODES},"modos_s1":{m:int(s[m]) for m in MODES}})
    finite_e=[float(r["psnr_db"]) for r in med if r["versao"]=="E1" and r["psnr_db"]!="inf"]
    finite_s=[float(r["psnr_db"]) for r in med if r["versao"]=="S1" and r["psnr_db"]!="inf"]
    times={}
    for field in TIMES:
        e=[float(by[n,"E1"][field]) for n in names]; s=[float(by[n,"S1"][field]) for n in names]
        ratios=[s[i]/e[i] for i in range(len(names)) if e[i]>0]
        times[field]={"median_image_median_E1_s":statistics.median(e),"median_image_median_S1_s":statistics.median(s),
          "median_per_image_ratio_S1_over_E1":statistics.median(ratios),"median_reduction_percent":100*(1-statistics.median(ratios)),
          "median_image_MAD_E1_s":statistics.median(float(by[n,"E1"][field[:-2]+"_mad_s"]) for n in names),
          "median_image_MAD_S1_s":statistics.median(float(by[n,"S1"][field[:-2]+"_mad_s"]) for n in names)}
    best=max(per,key=lambda r:r["delta_psnr_s1_menos_e1_db"]); worst=min(per,key=lambda r:r["delta_psnr_s1_menos_e1_db"])
    report={"imagens_comparadas":len(names),"PSNR_infinito_E1":sum(r["psnr_e1_db"]=="inf" for r in per),"PSNR_infinito_S1":sum(r["psnr_s1_db"]=="inf" for r in per),
      "media_psnr_E1_db":statistics.fmean(finite_e),"media_psnr_S1_db":statistics.fmean(finite_s),"delta_media_psnr_db":statistics.fmean(finite_s)-statistics.fmean(finite_e),
      "melhorias_SSE":improvements,"empates_SSE":ties,"regressoes_SSE":regressions,"maior_ganho_psnr":best,"maior_perda_psnr":worst,
      "maior_reducao_SSE":max(deltas),"maior_aumento_SSE":max(0,-min(deltas)),
      "folga_bits":{"delta_mediano":statistics.median(slack),"minimo":min(slack),"maximo":max(slack),"maior_folga_em_S1":sum(x>0 for x in slack),"igual":sum(x==0 for x in slack),"menor_folga_em_S1":sum(x<0 for x in slack)},
      "distribuicao_total_modos":mode_totals,"imagens_com_distribuicao_de_modos_diferente":sum(any(perrow["modos_e1"][m]!=perrow["modos_s1"][m] for m in MODES) for perrow in per),
      "tempo":{"metodologia":"mediana e MAD das repetições por imagem; resumo usa mediana entre imagens",**times},"por_imagem":per}
    (root/"resumo.json").write_text(json.dumps(report,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")
    print(json.dumps({k:v for k,v in report.items() if k!="por_imagem"},ensure_ascii=False)); return 0

if __name__=="__main__": raise SystemExit(main())
