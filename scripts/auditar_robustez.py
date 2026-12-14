#!/usr/bin/env python3
"""Gera entradas independentes e verifica o fluxo encoder/decoder/avaliador.

Uso: python3 scripts/auditar_robustez.py [--saida build/auditoria-robustez]
O destino precisa ser novo. As imagens e saídas são temporárias locais.
"""
import argparse, csv, hashlib, json, math, random, subprocess, sys
from pathlib import Path

FLAGS=["--preditivo=95", "--residuo-ajustado", "--omitir-flag-final", "--mapa-ambtc=ambos"]
PARAM="preditivo=95;residuo-ajustado=1;omitir-flag-final=1;mapa-ambtc=ambos"

def write_pgm(path, side, pixels, maxval=255, fmt="P5"):
    head=f"{fmt}\n{side} {side}\n{maxval}\n".encode()
    if fmt == "P5": path.write_bytes(head+bytes(pixels))
    else: path.write_bytes(head+(" ".join(map(str,pixels))+"\n").encode())

def pgm(path):
    data=path.read_bytes(); i=0; tok=[]
    while len(tok)<4:
        while i<len(data) and chr(data[i]).isspace(): i+=1
        if i<len(data) and data[i]==35:
            while i<len(data) and data[i] not in (10,13): i+=1
            continue
        j=i
        while i<len(data) and not chr(data[i]).isspace(): i+=1
        tok.append(data[j:i].decode())
    magic,w,h,mv=tok; w=int(w); h=int(h); mv=int(mv)
    if magic=="P5":
        if i>=len(data): raise AssertionError("P5 sem separador do raster")
        i+=1; px=list(data[i:])
    else: px=list(map(int,data[i:].split()))
    if len(px)!=w*h or max(px,default=0)>mv: raise AssertionError(f"PGM inválido {path}: {len(px)} pixels")
    return w,h,mv,px

def call(args, expect=0):
    p=subprocess.run(args,stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True,timeout=300)
    if (p.returncode==0)!=(expect==0): raise AssertionError(f"ret={p.returncode}, esperado={expect}: {args}\n{p.stdout}\n{p.stderr}")
    return p

def main():
    ap=argparse.ArgumentParser(); ap.add_argument("--saida",default="build/auditoria-robustez"); ns=ap.parse_args()
    root=Path(__file__).resolve().parents[1]; out=(root/ns.saida).resolve()
    if out.exists(): raise SystemExit(f"Destino já existe; preservado: {out}")
    out.mkdir(parents=True)
    cases=[]
    for side in (128,256,512,1024):
        x=[]
        x.append(("uniforme",255,[117]*(side*side),"P5"))
        x.append(("rampa",255,[((i%side)*255)//(side-1) for i in range(side*side)],"P5"))
        x.append(("borda_horizontal",255,[0 if i//side<side//2 else 255 for i in range(side*side)],"P5"))
        if side in (128,512): x.append(("borda_diagonal",255,[255 if (i%side)>(i//side) else 0 for i in range(side*side)],"P5"))
        if side==128: x.append(("gradiente_maxval15_P2",15,[((i%side)*15)//(side-1) for i in range(side*side)],"P2"))
        if side==256: x.append(("textura",255,[((i*17+(i//side)*31+((i%side)*(i//side))%97)%256) for i in range(side*side)],"P5"))
        if side==128:
            rng=random.Random(20261214); x.append(("aleatoria_seed20261214",255,[rng.randrange(256) for _ in range(side*side)],"P5"))
        for kind,mv,pix,fmt in x: cases.append((side,kind,mv,pix,fmt))
    results=[]
    for n,(side,kind,mv,pix,fmt) in enumerate(cases):
        stem=f"{side}_{kind}"; src=out/(stem+".pgm"); binp=out/(stem+".bin"); rec=out/(stem+"_rec.pgm"); csvp=out/(stem+".csv")
        write_pgm(src,side,pix,mv,fmt)
        call([str(root/"encoder"),str(src),str(binp),*FLAGS])
        call([str(root/"decoder"),str(binp),str(rec)])
        call([str(root/"avaliador"),str(src),str(rec),str(binp),"--parametros",PARAM,"--csv",str(csvp)])
        w,h,rmv,rpix=pgm(rec); assert (w,h,rmv)==(side,side,mv), (stem,w,h,rmv,mv)
        sse=sum((a-b)**2 for a,b in zip(pix,rpix)); physical=binp.stat().st_size; bpp=8*physical/(side*side)
        assert sse>=0 and bpp<=1.0,(stem,physical,bpp)
        with csvp.open(newline="") as f: row=next(csv.DictReader(f))
        csv_mse=float(row["mse"])
        assert abs(csv_mse-sse/(side*side)) < 0.000051,(stem,sse,csv_mse)
        results.append({"imagem":stem,"dimensao":side,"formato":fmt,"maxval":mv,"sse_direto":sse,"bytes":physical,"bpp":bpp,"sha256_bin":hashlib.sha256(binp.read_bytes()).hexdigest(),"sha256_rec":hashlib.sha256(rec.read_bytes()).hexdigest()})
    # PGM inválidos: cabeçalho, dimensão, maxval, amostra e truncamento P2/P5.
    malformed={"magic":b"P3\n128 128\n255\n"+bytes(128*128),"retangular":b"P5\n128 127\n255\n"+bytes(128*127),"maxval_zero":b"P2\n128 128\n0\n"+b"0 "*16384,"maxval_256":b"P2\n128 128\n256\n"+b"0 "*16384,"p2_truncado":b"P2\n128 128\n255\n0 0 0","p5_truncado":b"P5\n128 128\n255\n"+bytes(10),"p2_amostra_excessiva":b"P2\n128 128\n15\n16 "+b"0 "*16383,"dimensao_nao_permitida":b"P2\n130 130\n255\n"+b"0 "*(130*130)}
    bad=[]
    for name,blob in malformed.items():
        p=out/("invalid_"+name+".pgm"); p.write_bytes(blob); target=out/("invalid_"+name+".bin")
        call([str(root/"encoder"),str(p),str(target),*FLAGS],expect=1); assert not target.exists(); bad.append(name)
    # Saída pré-existente deve permanecer byte a byte.
    src=out/("128_uniforme.pgm"); protected=out/"preexistente.bin"; protected.write_bytes(b"KEEP")
    call([str(root/"encoder"),str(src),str(protected),*FLAGS],expect=1); assert protected.read_bytes()==b"KEEP"
    recsrc=out/"preexistente.pgm"; recsrc.write_bytes(b"KEEP-PGM")
    call([str(root/"decoder"),str(out/("128_uniforme.bin")),str(recsrc)],expect=1); assert recsrc.read_bytes()==b"KEEP-PGM"
    # Determinismo: re-encode fixed random case and compare bitstream.
    src=out/"128_aleatoria_seed20261214.pgm"; bin1=out/"128_aleatoria_seed20261214.bin"; bin2=out/"determinismo.bin"
    call([str(root/"encoder"),str(src),str(bin2),*FLAGS]); assert bin1.read_bytes()==bin2.read_bytes()
    # Decoder rejects truncation and appended bytes; originals remain preserved.
    valid=out/"128_uniforme.bin"; original=valid.read_bytes()
    for name,blob in (("truncado",original[:-1]),("byte_extra",original+b"\0")):
        badbin=out/(name+".bin"); badbin.write_bytes(blob); dest=out/(name+".pgm")
        call([str(root/"decoder"),str(badbin),str(dest)],expect=1); assert not dest.exists()
    summary={"valid_cases":len(results),"invalid_pgms_rejected":len(bad),"invalid_cases":bad,"encoder_preexisting_output_preserved":True,"deterministic_bitstream":True,"decoder_truncation_and_trailing_byte_rejected":True,"results":results}
    (out/"summary.json").write_text(json.dumps(summary,indent=2)+"\n")
    print(json.dumps({k:v for k,v in summary.items() if k!="results"},indent=2))
if __name__=="__main__": main()
