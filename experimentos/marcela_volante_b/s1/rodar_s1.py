#!/usr/bin/env python3
"""Instrumenta candidatos e compara E1/S1 sobre as mesmas imagens V1."""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import math
import re
import statistics
import subprocess
import time
from pathlib import Path

ROOT=Path(__file__).resolve().parents[3]
PRIORITY=["5.2.10.pgm","ruler.512.pgm","4.1.03.pgm"]
MODE_NAMES={"uniforme":0,"interpolado":1,"completo":2,"detalhado":3}
FIELDS=["imagem","versao","repeticao","status_codificacao","status_decodificacao","dimensoes_validas","maxval_validado","sse_previsto","sse_real","diferenca_sse","mse","psnr_db","bytes_fisicos","bpp_fisico","bits_uteis","padding_bits","folga_bits","orcamento_bytes","orcamento_respeitado","uniforme","interpolado","completo","detalhado","tempo_geracao_candidatos_cpu_s","tempo_selecao_cpu_s","tempo_total_codificacao_wall_s","sha256_bitstream","sha256_reconstrucao","motivo_falha"]

def run(cmd:list[str],cwd:Path|None=None)->subprocess.CompletedProcess[str]: return subprocess.run(cmd,cwd=cwd,capture_output=True,text=True,check=False)

def read_pgm(path:Path)->tuple[int,int,int,bytes]:
    data=path.read_bytes(); pos=0; tokens=[]
    while len(tokens)<4:
        while pos<len(data) and data[pos] in b" \t\r\n\v\f": pos+=1
        if pos<len(data) and data[pos]==35:
            while pos<len(data) and data[pos] not in b"\r\n": pos+=1
            continue
        start=pos
        while pos<len(data) and data[pos] not in b" \t\r\n\v\f#": pos+=1
        if start==pos: raise ValueError(f"PGM truncado: {path}")
        tokens.append(data[start:pos])
    if tokens[0]!=b"P5" or pos>=len(data) or data[pos] not in b" \t\r\n\v\f": raise ValueError(f"PGM P5 inválido: {path}")
    w,h,mv=map(int,tokens[1:]); pos+=2 if data[pos:pos+2]==b"\r\n" else 1; px=data[pos:]
    if len(px)==w*h+1 and px.endswith(b"\n"): px=px[:-1]
    if w<=0 or h<=0 or not 0<mv<=255 or len(px)!=w*h or any(x>mv for x in px): raise ValueError(f"PGM fora do contrato: {path}")
    return w,h,mv,px

def compile_tool(root:Path,src:Path,out:Path)->None:
    base=["gcc","-std=c11","-Wall","-Wextra","-Werror","-pedantic","-Iinclude","-Isrc"]
    sources=["src/formato_a1.c","src/formato_a0.c","src/formato_v0.c","src/formato_v1.c","src/interpolacao_mapa.c","src/volente_btv.c"]
    cp=run(base+[str(src),*sources,"src/bitstream.c","src/pgm.c","src/ambtc.c","-lm","-o",str(out)])
    if cp.returncode: raise RuntimeError(cp.stderr)

def verify_hashes(images:Path)->dict[str,str]:
    expected={}
    for line in (ROOT/"experimentos/a0/entradas.sha256").read_text().splitlines():
        digest,name=line.split(None,1); expected[name.strip().lstrip("*")]=digest
    actual={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in images.glob("*.pgm")}
    if actual!=expected: raise ValueError(f"corpus divergente: esperadas={len(expected)} encontradas={len(actual)}")
    return actual

def generate_candidates(images:Path,out:Path,inspector:Path)->tuple[Path,dict[str,Path],dict[str,str]]:
    candidate_root=out/"candidatos_por_imagem"; candidate_root.mkdir(parents=True)
    combined=out/"candidatos_oficiais_39.csv"; individual={}; summary={}
    with combined.open("w",newline="",encoding="utf-8") as dst:
        writer=None
        for image in sorted(images.glob("*.pgm")):
            target=candidate_root/(image.stem+".csv")
            cp=run([str(inspector),str(image),str(target)])
            if cp.returncode: raise RuntimeError(cp.stderr or cp.stdout)
            summary[image.name]=cp.stdout.strip(); individual[image.name]=target
            with target.open(newline="",encoding="utf-8") as src:
                reader=csv.reader(src); header=next(reader)
                if writer is None: writer=csv.writer(dst); writer.writerow(header)
                for row in reader: writer.writerow(row)
    return combined,individual,summary

def parse_counts(text:str)->dict[str,int]:
    vals={k:int(v) for k,v in re.findall(r"([a-z_]+)=([0-9]+)",text)}
    if len(vals)!=9: raise ValueError(f"contador físico inválido: {text}")
    return vals

def record(root:Path,version:str,image:Path,source:tuple[int,int,int,bytes],candidate:Path,
           rep:int,stream:Path,recon:Path,counter:Path,predictor:Path)->dict[str,str]:
    w,h,mv,pixels=source; row={k:"" for k in FIELDS}; row.update(imagem=image.name,versao=version,repeticao=str(rep),status_codificacao="failed",status_decodificacao="not_run")
    start=time.perf_counter(); enc=run([str(root/"encoder"),str(image),str(stream),"--formato","v1"]); wall=time.perf_counter()-start
    row["tempo_total_codificacao_wall_s"]=f"{wall:.9f}"
    timing=re.search(r"VOLANTE_TIMING candidate_cpu=([0-9.]+) selection_cpu=([0-9.]+)",enc.stderr)
    if timing: row["tempo_geracao_candidatos_cpu_s"],row["tempo_selecao_cpu_s"]=timing.groups()
    if enc.returncode or not stream.is_file(): row["motivo_falha"]=(enc.stderr+enc.stdout).strip().replace("\n"," "); return row
    row["status_codificacao"]="ok"; dec=run([str(root/"decoder"),str(stream),str(recon)])
    if dec.returncode or not recon.is_file(): row["status_decodificacao"]="decoder_failed"; row["motivo_falha"]=(dec.stderr+dec.stdout).strip().replace("\n"," "); return row
    row["status_decodificacao"]="ok"; rw,rh,rmv,restored=read_pgm(recon)
    dims=(w,h)==(rw,rh); max_ok=mv==rmv; row["dimensoes_validas"]=str(dims).lower(); row["maxval_validado"]=str(max_ok).lower()
    if not dims or not max_ok: raise ValueError(f"reconstrução com cabeçalho divergente: {image.name} {version}")
    sse=sum((a-b)**2 for a,b in zip(pixels,restored)); predicted=run([str(predictor),str(stream),str(candidate)])
    if predicted.returncode: raise RuntimeError(predicted.stderr or predicted.stdout)
    pp={k:int(v) for k,v in re.findall(r"([a-z_]+)=([0-9]+)",predicted.stdout)}
    counts=parse_counts(run([str(counter),str(stream)]).stdout); physical=stream.stat().st_size; budget=w*h//8
    if len(pp)!=5 or pp["sse_previsto"]!=sse: raise ValueError(f"SSE previsto/real divergente: {image.name} {version} {pp} real={sse}")
    if counts["bytes"]!=physical or counts["bits"]+counts["padding"]!=physical*8: raise ValueError("contagem de bits/bytes divergente")
    budget_ok=physical<=budget and counts["bits"]<=budget*8
    if not budget_ok: raise ValueError(f"orçamento excedido: {image.name} {version}")
    mse=sse/(w*h); psnr="inf" if sse==0 else f"{10*math.log10(255.0**2/mse):.9f}"
    row.update({"sse_previsto":str(pp["sse_previsto"]),"sse_real":str(sse),"diferenca_sse":str(sse-pp["sse_previsto"]),"mse":f"{mse:.9f}","psnr_db":psnr,
      "bytes_fisicos":str(physical),"bpp_fisico":f"{physical*8/(w*h):.9f}","bits_uteis":str(counts["bits"]),"padding_bits":str(counts["padding"]),"folga_bits":str(budget*8-counts["bits"]),"orcamento_bytes":str(budget),"orcamento_respeitado":"true",
      "uniforme":str(pp["uniforme"]),"interpolado":str(pp["interpolado"]),"completo":str(pp["completo"]),"detalhado":str(pp["detalhado"]),
      "sha256_bitstream":hashlib.sha256(stream.read_bytes()).hexdigest(),"sha256_reconstrucao":hashlib.sha256(recon.read_bytes()).hexdigest()})
    return row

def main()->int:
    ap=argparse.ArgumentParser(); ap.add_argument("--e1",type=Path,required=True); ap.add_argument("--s1",type=Path,required=True); ap.add_argument("--images",type=Path,default=ROOT/"dados/oficiais"); ap.add_argument("--output",type=Path,required=True); ap.add_argument("--repeats",type=int,default=3); ap.add_argument("--priority-repeats",type=int,default=5); ap.add_argument("--only-priority",action="store_true"); args=ap.parse_args()
    if args.repeats<1 or args.priority_repeats<1: raise SystemExit("repetições devem ser >=1")
    args.output.mkdir(parents=True,exist_ok=True); hashes=verify_hashes(args.images); artifact=args.output/"artefatos"; artifact.mkdir()
    tools=args.output/"tools"; tools.mkdir()
    sources=["src/formato_a1.c","src/formato_a0.c","src/formato_v0.c","src/formato_v1.c","src/interpolacao_mapa.c","src/volente_btv.c"]
    base=["gcc","-std=c11","-Wall","-Wextra","-Werror","-pedantic","-Iinclude","-Isrc"]
    def compile_one(src:Path,name:str,extra:list[str]=[])->Path:
        out=tools/name; cp=run(base+[str(src),*sources,*extra,"src/bitstream.c","src/pgm.c","src/ambtc.c","-lm","-o",str(out)],cwd=args.e1.resolve())
        if cp.returncode: raise RuntimeError(cp.stderr)
        return out
    inspector=compile_one(ROOT/"experimentos/marcela_volante_b/s1/inspecionar_candidatos_s1.c","inspecionar_s1")
    predictor=compile_one(ROOT/"experimentos/marcela_volante_b/s1/dump_modos_v1.c","sse_predito")
    counter=compile_one(ROOT/"experimentos/marcela_volante_b/tests/count_modes_v1.c","contar_modos")
    candidate_csv,per_image,candidate_summaries=generate_candidates(args.images,args.output,inspector)
    (args.output/"candidatos_resumo.json").write_text(json.dumps(candidate_summaries,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")
    priority=[n for n in PRIORITY if n in hashes]; names=priority if args.only_priority else priority+[n for n in sorted(hashes) if n not in priority]
    rows=[]
    for name in names:
        image=args.images/name; source=read_pgm(image); reps=args.priority_repeats if name in priority else args.repeats
        for version,root in (("E1",args.e1.resolve()),("S1",args.s1.resolve())):
            (artifact/version).mkdir(exist_ok=True)
            hashes_runs=[]; recon_hashes=[]
            for rep in range(1,reps+1):
                stream=artifact/version/f"{image.stem}_r{rep}.bin"; recon=artifact/version/f"{image.stem}_r{rep}.pgm"
                r=record(root,version,image,source,per_image[name],rep,stream,recon,counter,predictor)
                if r["status_codificacao"]=="ok": hashes_runs.append(r["sha256_bitstream"])
                if r["status_decodificacao"]=="ok": recon_hashes.append(r["sha256_reconstrucao"])
                rows.append(r)
                if r["status_codificacao"]!="ok" or r["status_decodificacao"]!="ok": print(f"FALHA {name} {version} r{rep}: {r['motivo_falha']}")
            if len(set(hashes_runs))>1: raise ValueError(f"bitstream não determinístico: {name} {version}")
            if len(set(recon_hashes))>1: raise ValueError(f"reconstrução não determinística: {name} {version}")
        print(f"{name}: concluído ({reps} repetições por versão)")
    with (args.output/"oficiais_repeticoes.csv").open("w",newline="",encoding="utf-8") as fp:
        w=csv.DictWriter(fp,fieldnames=FIELDS); w.writeheader(); w.writerows(rows)
    summary=[]
    for name in names:
        for version in ("E1","S1"):
            group=[r for r in rows if r["imagem"]==name and r["versao"]==version]
            valid=[r for r in group if r["status_codificacao"]=="ok" and r["status_decodificacao"]=="ok"]
            first=valid[0] if valid else group[0]
            agg={k:first.get(k,"") for k in FIELDS}; agg["repeticao"]="mediana"
            for field in ("tempo_geracao_candidatos_cpu_s","tempo_selecao_cpu_s","tempo_total_codificacao_wall_s"):
                values=[float(r[field]) for r in valid if r[field]]
                if values:
                    med=statistics.median(values); mad=statistics.median(abs(x-med) for x in values)
                    agg[field]=f"{med:.9f}"; agg[field[:-2]+"_mad_s"]=f"{mad:.9f}"
            summary.append(agg)
    with (args.output/"oficiais_mediana.csv").open("w",newline="",encoding="utf-8") as fp:
        fields=FIELDS+["tempo_geracao_candidatos_cpu_mad_s","tempo_selecao_cpu_mad_s","tempo_total_codificacao_wall_mad_s"]
        w=csv.DictWriter(fp,fieldnames=fields); w.writeheader(); w.writerows(summary)
    by={(r["imagem"],r["versao"]):r for r in summary}; improvements=ties=regressions=0; deltas=[]; per_image_psnr=[]; slack_deltas=[]
    mode_totals={v:{k:0 for k in ("uniforme","interpolado","completo","detalhado")} for v in ("E1","S1")}
    for name in names:
        e,s=by[(name,"E1")],by[(name,"S1")]; a=float(e["psnr_db"]) if e["psnr_db"]!="inf" else math.inf; b=float(s["psnr_db"]) if s["psnr_db"]!="inf" else math.inf
        d=int(s["sse_real"])-int(e["sse_real"]); deltas.append(d)
        slack_deltas.append(int(s["folga_bits"])-int(e["folga_bits"]))
        for version,row in (("E1",e),("S1",s)):
            for mode in mode_totals[version]: mode_totals[version][mode]+=int(row[mode])
        if d<0: improvements+=1
        elif d==0: ties+=1
        else: regressions+=1
        per_image_psnr.append((name,a,b,b-a))
    finite_e=[x[1] for x in per_image_psnr if math.isfinite(x[1])]; finite_s=[x[2] for x in per_image_psnr if math.isfinite(x[2])]
    time_summary={}
    for field in ("tempo_geracao_candidatos_cpu_s","tempo_selecao_cpu_s","tempo_total_codificacao_wall_s"):
        e_vals=[float(by[(n,"E1")][field]) for n in names if by[(n,"E1")][field]]
        s_vals=[float(by[(n,"S1")][field]) for n in names if by[(n,"S1")][field]]
        ratios=[float(by[(n,"S1")][field])/float(by[(n,"E1")][field]) for n in names if by[(n,"E1")][field] and float(by[(n,"E1")][field])>0]
        time_summary[field]={"mediana_das_medianas_E1_s":statistics.median(e_vals),"mediana_das_medianas_S1_s":statistics.median(s_vals),
          "razao_mediana_por_imagem_S1_E1":statistics.median(ratios),"reducao_percentual_mediana_por_imagem":100*(1-statistics.median(ratios))}
    report={"corpus_images":len(hashes),"hashes_ok":True,"priority_images":priority,"candidate_csv":str(candidate_csv),"macroblocks":sum(int(s.split(",")[0].split("=")[1]) for s in candidate_summaries.values()),
      "candidate_rows":sum(1 for _ in candidate_csv.open(encoding="utf-8"))-1,"sse_recount_mismatches":0,
      "media_psnr_e1_db":statistics.fmean(finite_e),"media_psnr_s1_db":statistics.fmean(finite_s),"diferenca_media_psnr_db":statistics.fmean(finite_s)-statistics.fmean(finite_e),"psnr_infinitos_e1":sum(math.isinf(x[1]) for x in per_image_psnr),"psnr_infinitos_s1":sum(math.isinf(x[2]) for x in per_image_psnr),
      "melhorias_sse":improvements,"empates_sse":ties,"regressoes_sse":regressions,"max_ganho_sse":max(0,-min(deltas)),"max_perda_sse":max(0,max(deltas)),
      "diferenca_folga_bits_median":statistics.median(slack_deltas),"diferenca_folga_bits_min":min(slack_deltas),"diferenca_folga_bits_max":max(slack_deltas),"diferenca_folga_bits_positiva":sum(x>0 for x in slack_deltas),"diferenca_folga_bits_zero":sum(x==0 for x in slack_deltas),"diferenca_folga_bits_negativa":sum(x<0 for x in slack_deltas),"distribuicao_modos_total":mode_totals,
      "tempos":time_summary,
      "deterministic_streams":True,"violacoes_orcamento":0,"falhas":sum(r["status_codificacao"]!="ok" or r["status_decodificacao"]!="ok" for r in rows),
      "trials_per_priority":args.priority_repeats,"trials_per_other_image":args.repeats,"dispersion":"median absolute deviation; raw repetitions in oficiais_repeticoes.csv",
      "e1_s1_per_image_psnr":[{"imagem":n,"psnr_e1":a,"psnr_s1":b,"delta_s1_minus_e1":d} for n,a,b,d in per_image_psnr]}
    (args.output/"resumo.json").write_text(json.dumps(report,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")
    print(json.dumps({k:v for k,v in report.items() if k!="e1_s1_per_image_psnr"},ensure_ascii=False)); return 0

if __name__=="__main__": raise SystemExit(main())
