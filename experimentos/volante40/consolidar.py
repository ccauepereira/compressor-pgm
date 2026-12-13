#!/usr/bin/env python3
"""Consolida lotes preservando comparações em conjuntos idênticos."""
import argparse
import csv
import json
import math
import shutil
from collections import defaultdict
from pathlib import Path
from statistics import median


def media(valores):
    if any(math.isinf(x) for x in valores):
        return "inf"
    return math.fsum(valores) / len(valores)


def consolidar(lotes, saida):
    variantes = defaultdict(dict)
    origens = {}
    for lote in lotes:
        with (lote / "comparacao.csv").open() as f:
            for r in csv.DictReader(f):
                grupo, img = r["variante"], r["imagem"]
                anterior = variantes[grupo].get(img)
                if anterior is not None:
                    assert (r["sha256_bin"], r["sha256_pgm"]) == (
                        anterior["sha256_bin"], anterior["sha256_pgm"])
                    continue
                variantes[grupo][img] = r
                origens[grupo] = lote
    base = variantes["misto"]
    imagens = set(base)
    assert len(imagens) == 39 and all(set(v) == imagens for v in variantes.values())
    finitas_base = {n for n, r in base.items() if math.isfinite(float(r["psnr"]))}
    comuns = sorted(n for n in imagens if all(math.isfinite(float(v[n]["psnr"])) for v in variantes.values()))
    resultados = {}
    for grupo, v in variantes.items():
        valores = [float(v[n]["psnr"]) for n in comuns]
        deltas = [float(v[n]["psnr"]) - float(base[n]["psnr"]) for n in comuns]
        SSE = sum(int(r["sse"]) for r in v.values())
        pixels = sum(int(r["largura"]) * int(r["altura"]) for r in v.values())
        psnr_agregado = math.inf if SSE == 0 else 10 * math.log10(255**2 * pixels / SSE)
        dual = [int(v[n]["limite_sse"]) for n in comuns]
        if grupo.startswith("v6") or grupo == "misto":
            limite = media([
                math.inf if l == 0 else 10 * math.log10(
                    255**2 * int(v[n]["largura"]) * int(v[n]["altura"]) / l)
                for n, l in zip(comuns, dual, strict=True)])
            certificados = sum(int(v[n]["sse"]) == int(v[n]["limite_sse"]) for n in imagens)
        else:
            limite, certificados = None, None
        maior = max(v.values(), key=lambda r: float(r["encoder_s"]))
        resultados[grupo] = {
            "imagens": len(imagens), "finitas_comuns": len(comuns),
            "media_39": media([float(r["psnr"]) for r in v.values()]),
            "media_38_da_base": media([float(v[n]["psnr"]) for n in finitas_base]),
            "media_comum": media(valores), "mediana_comum": median(valores),
            "n_comuns_a_partir_35": sum(p >= 35 for p in valores),
            "n_comuns_a_partir_40": sum(p >= 40 for p in valores),
            "psnr_com_mse_agregado_39": "inf" if math.isinf(psnr_agregado) else psnr_agregado,
            "n_melhor_empate_piora": [sum(int(v[n]["sse"]) < int(base[n]["sse"]) for n in imagens),
                                     sum(int(v[n]["sse"]) == int(base[n]["sse"]) for n in imagens),
                                     sum(int(v[n]["sse"]) > int(base[n]["sse"]) for n in imagens)],
            "pior_delta_comum": [comuns[deltas.index(min(deltas))], min(deltas)],
            "melhor_delta_comum": [comuns[deltas.index(max(deltas))], max(deltas)],
            "psnr_infinito": sorted(n for n, r in v.items() if math.isinf(float(r["psnr"]))),
            "sse_39": SSE, "bytes_39": sum(int(r["bytes"]) for r in v.values()),
            "bpp_max": max(float(r["bpp"]) for r in v.values()),
            "encoder_max": [maior["imagem"], float(maior["encoder_s"])],
            "encoder_rss_kib_max": max(int(r["encoder_rss_kib"]) for r in v.values()),
            "certificados": certificados, "limite_psnr_media_comum": limite,
            "bits_por_campo": {k: sum(int(r[k]) for r in v.values()) for k in
                              ("bits_cabecalho", "bits_ancoras", "bits_modos", "bits_tons",
                               "bits_mapas", "bits_geometria", "bits_padding")},
        }
    melhor = max(resultados, key=lambda v: resultados[v]["media_comum"])
    pior = sorted(comuns, key=lambda n: float(variantes[melhor][n]["psnr"]))[:8]
    pasta = origens[melhor]
    saida.mkdir(exist_ok=True)
    shutil.copyfile(pasta / melhor / "resultados.csv", saida / "resultados.csv")
    with (saida / "comparacao.csv").open("w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=next(iter(base.values())), lineterminator="\n")
        writer.writeheader()
        for v in variantes.values():
            writer.writerows(v[n] for n in sorted(v))
    with (saida / "artefatos.sha256").open("w") as f:
        for n in sorted(imagens):
            r = variantes[melhor][n]
            f.write(f"{r['sha256_bin']}  {melhor}/{Path(n).with_suffix('.bin').name}\n")
            f.write(f"{r['sha256_pgm']}  {melhor}/{n}\n")
    (saida / "resumo.json").write_text(json.dumps(
        {"melhor": melhor, "finitas_comuns": comuns, "menores_psnr_na_melhor": pior,
         "variantes": resultados}, indent=2, allow_nan=False) + "\n")
    for grupo, info in resultados.items():
        print(f"| {grupo} | {info['media_comum']:.6f} | {info['sse_39']:,} | "
              f"{'/'.join(map(str, info['n_melhor_empate_piora']))} | "
              f"{info['encoder_max'][1]:.3f} | {info['encoder_rss_kib_max']:,} |")
    print("Melhor:", melhor, "arquivos:", pasta)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("saida", type=Path)
    p.add_argument("lotes", nargs="+", type=Path)
    a = p.parse_args()
    consolidar(a.lotes, a.saida)


if __name__ == "__main__":
    main()
