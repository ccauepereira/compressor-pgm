#!/usr/bin/env python3
"""Audita bitstreams V6 95a por macrobloco, usando a gramática física."""
import argparse
import csv
import gzip
import json
import math
import statistics
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "experimentos/volante40"))
sys.path.insert(0, str(ROOT / "scripts"))
from campos import Campos
from avaliar_volante import ler_pgm_pixels

FIELDS = ("bits_cabecalho", "bits_ancoras", "bits_modos", "bits_tons",
          "bits_mapas", "bits_residuos", "bits_geometria", "bits_padding")


def read_blocks(src: Path, bitstream: Path, recon: Path):
    w, h, maxval, orig = ler_pgm_pixels(src)
    rw, rh, rmax, rec = ler_pgm_pixels(recon)
    if (w, h, maxval) != (rw, rh, rmax):
        raise ValueError(f"reconstrução incompatível: {src}")
    b = Campos(bitstream.read_bytes())
    assert b.campo("cabecalho", 8) == 0xAB
    version = b.campo("cabecalho", 3)
    side = 128 << b.campo("cabecalho", 2)
    block_size = b.campo("cabecalho", 2)
    explicit = b.campo("cabecalho", 1)
    coded_max = b.campo("cabecalho", 8) if explicit else 255
    assert version == 6 and block_size == 1 and side == w == h and coded_max == maxval
    flags = b.campo("cabecalho", 8)
    if flags & 1:
        b.campo("ancoras", (side // 32) ** 2 * 8)
    grid = side // 8
    for idx in range(grid * grid):
        start = b.pos
        before = b.custos.copy()
        mode, quads = b.v6(flags)
        bits = b.pos - start
        delta = {k: b.custos[k] - before[k] for k in FIELDS}
        if sum(delta.values()) != bits:
            raise AssertionError((src.name, idx, bits, delta))
        x, y = (idx % grid) * 8, (idx // grid) * 8
        vals = [orig[(y + dy) * w + x + dx] for dy in range(8) for dx in range(8)]
        errs = [vals[i] - rec[(y + i // 8) * w + x + i % 8] for i in range(64)]
        sse = sum(e * e for e in errs)
        mean = statistics.fmean(vals)
        var = statistics.pvariance(vals)
        gx = sum(abs(vals[y0 * 8 + x0] - vals[y0 * 8 + x0 + 1])
                 for y0 in range(8) for x0 in range(7)) / 56
        gy = sum(abs(vals[y0 * 8 + x0] - vals[(y0 + 1) * 8 + x0])
                 for y0 in range(7) for x0 in range(8)) / 56
        yield dict(imagem=src.name, indice=idx, x=x, y=y, modo=mode,
                   quadrantes=";".join(quads), bits=bits, sse=sse,
                   mean=mean, variance=var, grad_h=gx, grad_v=gy,
                   **delta)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("dados", type=Path)
    p.add_argument("bitstreams", type=Path)
    p.add_argument("reconstruidas", type=Path)
    p.add_argument("saida", type=Path)
    a = p.parse_args()
    a.saida.mkdir(parents=True, exist_ok=True)
    totals = defaultdict(lambda: {"macroblocos": 0, "sse": 0, "bits": 0,
                                 **{k: 0 for k in FIELDS}})
    top = []
    with gzip.open(a.saida / "macroblocos_v6_95a.csv.gz", "wt", newline="") as f:
        cols = ("imagem", "indice", "x", "y", "modo", "quadrantes", "bits", "sse",
                "mean", "variance", "grad_h", "grad_v", *FIELDS)
        w = csv.DictWriter(f, fieldnames=cols)
        w.writeheader()
        for src in sorted(a.dados.glob("*.pgm")):
            binf, rec = a.bitstreams / f"{src.stem}.bin", a.reconstruidas / f"{src.stem}.pgm"
            if not binf.exists() or not rec.exists():
                continue
            for row in read_blocks(src, binf, rec):
                w.writerow(row)
                g = totals[row["modo"]]
                g["macroblocos"] += 1; g["sse"] += row["sse"]; g["bits"] += row["bits"]
                for k in FIELDS: g[k] += row[k]
                top.append(row)
    with (a.saida / "agregado_por_modo.csv").open("w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=("modo", "macroblocos", "sse", "bits", *FIELDS))
        w.writeheader()
        for mode, d in sorted(totals.items(), key=lambda it: -it[1]["sse"]):
            w.writerow(dict(modo=mode, **d))
    top.sort(key=lambda r: -r["sse"])
    with (a.saida / "maiores_sse_macrobloco.csv").open("w", newline="") as f:
        cols = ("imagem", "indice", "x", "y", "modo", "quadrantes", "bits", "sse",
                "mean", "variance", "grad_h", "grad_v", *FIELDS)
        w = csv.DictWriter(f, fieldnames=cols); w.writeheader(); w.writerows(top[:1000])


if __name__ == "__main__":
    main()
