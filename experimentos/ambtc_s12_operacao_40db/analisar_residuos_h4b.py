#!/usr/bin/env python3
"""Extrai símbolos residuais de bitstreams V6 e compara custos escritos."""
import argparse
import csv
import math
import sys
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "experimentos/volante40"))
from campos import Campos

STEP = (1, 2, 4, 8, 16, 32, 12, 24)


class Capture(Campos):
    def __init__(self, data):
        super().__init__(data)
        self.residuals = []

    def v6(self, flags):
        start, costs = self.pos, self.custos.copy()
        mode = self.campo("modos", 3)
        if mode != 7:
            self.pos, self.custos = start, costs
            return Campos.v6(self, flags)
        residual = self.campo("modos", 1) if flags & 2 and flags & 8 else bool(flags & 8)
        if not residual:
            self.pos, self.custos = start, costs
            return Campos.v6(self, flags)
        base = self.campo("modos", 1) if flags & 32 else 0
        self.tons(2 if base else 1, bool(flags & 1), True)
        if base:
            self.mapa(16, bool(flags & 4))
        q = self.campo("geometria", 3)
        grouped = self.campo("modos", 1) if flags & 128 else 0
        if not grouped:
            last = self.campo("geometria", 6)
        elif not self.campo("geometria", 1):
            last = 1 + self.campo("geometria", 3)
        elif not self.campo("geometria", 1):
            last = 9 + self.campo("geometria", 4)
        else:
            last = self.campo("geometria", 6)
        coeffs = [0] * (last + 1)
        i = 1
        while i <= last:
            n = min(4, last - i + 1) if grouped else 1
            mask = self.campo("residuos", 1)
            if grouped and mask:
                mask = self.campo("residuos", n)
            for p in range(n - 1, -1, -1):
                idx = i + (n - 1 - p)
                if (mask >> p) & 1:
                    order = 0
                    while self.campo("residuos", 1) == 0:
                        order += 1
                    rest = self.campo("residuos", order) if order else 0
                    sign = self.campo("residuos", 1)
                    mag = (1 << order) | rest
                    coeffs[idx] = -mag if sign else mag
            i += n
        payload_bits = (self.custos["bits_residuos"] + self.custos["bits_geometria"] -
                        costs["bits_residuos"] - costs["bits_geometria"])
        self.residuals.append((q, last, coeffs, payload_bits))
        return ("residual_ambtc" if base else "residual"), []


def gamma_len(n):
    return 2 * (n.bit_length() - 1) + 1


def current_len(coeffs):
    n = len(coeffs) - 1
    return 3 + 6 + sum(1 + (2 * abs(v).bit_length() if v else 0) for v in coeffs[1:])


def rle_len(coeffs):
    n = len(coeffs) - 1
    total, run = 0, 0
    for v in coeffs[1:]:
        if not v:
            run += 1
        else:
            total += gamma_len(run + 1) + 2 * abs(v).bit_length()
            run = 0
    return 3 + 6 + 1 + total  # coder flag + q + fixed last + RLE pairs


def zigzag(v):
    return 2 * v - 1 if v > 0 else -2 * v


def rice_len(n, k):
    return (n >> k) + 1 + k


def rice_block(coeffs, k, transmit=False):
    total, run = 0, 0
    for v in coeffs[1:]:
        if not v:
            run += 1
        else:
            total += rice_len(run, k) + rice_len(zigzag(v), k)
            run = 0
    return 3 + 6 + 1 + (3 if transmit else 0) + total


def parse(path):
    b = Capture(path.read_bytes())
    assert b.campo("cabecalho", 8) == 0xAB
    assert b.campo("cabecalho", 3) == 6
    side = 128 << b.campo("cabecalho", 2)
    assert b.campo("cabecalho", 2) == 1
    exp = b.campo("cabecalho", 1)
    maxval = b.campo("cabecalho", 8) if exp else 255
    flags = b.campo("cabecalho", 8)
    if flags & 1:
        b.campo("ancoras", (side // 32) ** 2 * 8)
    for _ in range((side // 8) ** 2):
        before = len(b.residuals)
        b.v6(flags)
    if len(b.texto) - b.pos > 7 or "1" in b.texto[b.pos:]:
        raise ValueError(f"padding inválido: {path}")
    return b.residuals


def main():
    p = argparse.ArgumentParser()
    p.add_argument("bitstreams", type=Path)
    p.add_argument("saida", type=Path)
    a = p.parse_args()
    blocks = []
    pos_nonzero = Counter(); mag = Counter(); run_hist = Counter()
    for path in sorted(a.bitstreams.glob("*.bin")):
        for q, last, coeffs, parsed_bits in parse(path):
            actual = current_len(coeffs)
            if actual != parsed_bits:
                raise AssertionError((path.name, actual, parsed_bits, q, last))
            runs=[]; run=0
            for i,v in enumerate(coeffs[1:], 1):
                if v:
                    pos_nonzero[i]+=1; mag[abs(v)]+=1; runs.append(run);run_hist[run]+=1;run=0
                else: run+=1
            A=rle_len(coeffs)
            Bs=[rice_block(coeffs,k,False) for k in range(8)]
            Bt=[rice_block(coeffs,k,True) for k in range(8)]
            blocks.append(dict(imagem=path.stem, q=q, ultimo=last, n_nz=sum(v!=0 for v in coeffs),
                               current=actual, A=A, A_delta=A-actual,
                               B_fixed=min(Bs), B_k=Bs.index(min(Bs)),
                               B_signal=min(Bt), B_signal_k=Bt.index(min(Bt)),
                               maxmag=max((abs(v) for v in coeffs),default=0),
                               maxrun=max(runs,default=0),coeffs=coeffs))
    a.saida.mkdir(parents=True, exist_ok=True)
    with (a.saida/"residuo_h4b_por_bloco.csv").open("w",newline="") as f:
        cols=[k for k in blocks[0] if k!="coeffs"]
        w=csv.DictWriter(f,fieldnames=cols,extrasaction="ignore");w.writeheader();w.writerows(blocks)
    total_cur=sum(x["current"] for x in blocks)
    summaries=[]
    summaries.append(dict(codificador="atual",parametro="n/a",blocos=len(blocks),
                          bits=sum(x["current"] for x in blocks),
                          economia_vs_atual=0,
                          blocos_economizam=0))
    a_total=sum(x["A"] for x in blocks)
    summaries.append(dict(codificador="A_RLE_gamma_run_e_magnitude_atual",parametro="gamma",
                          blocos=len(blocks),bits=a_total,economia_vs_atual=total_cur-a_total,
                          blocos_economizam=sum(x["A"]<x["current"] for x in blocks)))
    for k in range(8):
        total=sum(rice_block_for_row(x,k) for x in blocks)
        summaries.append(dict(codificador="B_Rice_fixado",parametro=k,blocos=len(blocks),
                              bits=total,economia_vs_atual=total_cur-total,
                              blocos_economizam=sum(rice_block_for_row(x,k)<x["current"] for x in blocks)))
        tx=sum(rice_block_for_row(x,k,True) for x in blocks)
        summaries.append(dict(codificador="B_Rice_k_transmitido",parametro=k,blocos=len(blocks),
                              bits=tx,economia_vs_atual=total_cur-tx,
                              blocos_economizam=sum(rice_block_for_row(x,k,True)<x["current"] for x in blocks)))
    with (a.saida/"residuo_h4b_resumo.csv").open("w",newline="") as f:
        w=csv.DictWriter(f,fieldnames=list(summaries[0]));w.writeheader();w.writerows(summaries)
    pos_nonzero=Counter(); mag=Counter(); run_hist=Counter()
    for path in sorted(a.bitstreams.glob("*.bin")):
        for _,last,coeffs,_ in parse(path):
            run=0
            for i,v in enumerate(coeffs[1:],1):
                if v: pos_nonzero[i]+=1;mag[abs(v)]+=1;run_hist[run]+=1;run=0
                else: run+=1
    for filename, counter, name in (("residuo_h4b_posicoes.csv",pos_nonzero,"posicao"),
                                    ("residuo_h4b_magnitudes.csv",mag,"magnitude"),
                                    ("residuo_h4b_runs_zero.csv",run_hist,"zeros_antes_nao_zero")):
        with (a.saida/filename).open("w",newline="") as f:
            w=csv.writer(f);w.writerow([name,"contagem"]);w.writerows(sorted(counter.items()))
    print("blocos_residuais",len(blocks),"current_bits",total_cur,
          "RLE_bits",a_total,"RLE_saving",total_cur-a_total,
          "Rice_best_global",min((sum(rice_block_for_row(x,k) for x in blocks),k) for k in range(8)))


def rice_block_for_row(row,k,transmit=False):
    coeffs=row.get("coeffs")
    return rice_block(coeffs,k,transmit)


if __name__ == "__main__":
    main()
