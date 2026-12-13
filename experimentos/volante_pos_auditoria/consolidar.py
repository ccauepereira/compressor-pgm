#!/usr/bin/env python3
"""Cruza rodadas, verifica as duplicatas e guarda as diferenças por imagem."""
import argparse
from collections import Counter
import csv
import json
import math
from pathlib import Path
import shutil
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "volante40"))
from campos import inspecionar


def numero(v, casas=6):
    return f"{v:.{casas}f}".replace(".", ",")


def media(xs):
    return "inf" if any(math.isinf(x) for x in xs) else math.fsum(xs) / len(xs)


def consolidar(saida, lotes):
    todos = {}
    locais = {}
    for lote in lotes:
        with (lote / "comparacao.csv").open() as f:
            for row in csv.DictReader(f):
                v, nome = row["variante"], row["imagem"]
                grupo = todos.setdefault(v, {})
                if nome in grupo:
                    outra = grupo[nome]
                    assert (row["sha256_bin"], row["sha256_pgm"]) == (outra["sha256_bin"], outra["sha256_pgm"]), (v,nome)
                    continue
                grupo[nome] = row
                locais[v] = lote
    ref, corr = todos["v6_31"], todos["v6_corrigido"]
    nomes = sorted(ref)
    assert len(nomes) == 39 and all(sorted(g) == nomes for g in todos.values())
    comuns = [n for n in nomes if all(math.isfinite(float(g[n]["psnr"])) for g in todos.values())]
    resumo = {}
    for nome, grupo in todos.items():
        for n in nomes:
            p, r = grupo[n], ref[n]
            p["delta_sse_vs_v6"] = int(p["sse"]) - int(r["sse"])
            p["delta_psnr_vs_v6"] = 0.0 if p["psnr"] == r["psnr"] else float(p["psnr"]) - float(r["psnr"])
            p["delta_sse_vs_v6_corrigido"] = int(p["sse"]) - int(corr[n]["sse"])
        rs = list(grupo.values())
        limites = {n: int(grupo[n]["limite_sse"]) for n in comuns}
        superior = [
            10 * math.log10(255**2 * int(grupo[n]["largura"]) * int(grupo[n]["altura"]) / limites[n])
            if limites[n] else math.inf for n in comuns
        ]
        vs = Counter("melhoras" if r["delta_sse_vs_v6"] < 0 else "empates" if r["delta_sse_vs_v6"] == 0 else "pioras"
                     for r in rs)
        vsc = Counter("melhoras" if r["delta_sse_vs_v6_corrigido"] < 0 else
                      "empates" if r["delta_sse_vs_v6_corrigido"] == 0 else "pioras" for r in rs)
        extremos = sorted(comuns, key=lambda n: float(grupo[n]["delta_psnr_vs_v6"]))
        mais_lenta = max(rs, key=lambda r: float(r["encoder_s"]))
        resumo[nome] = dict(
            media_37=media([float(grupo[n]["psnr"]) for n in comuns]),
            media_39=media([float(r["psnr"]) for r in rs]),
            limite_superior=media(superior), n=len(rs),
            infs=[n for n in nomes if math.isinf(float(grupo[n]["psnr"]))],
            sse_total=sum(int(r["sse"]) for r in rs),
            bytes_total=sum(int(r["bytes"]) for r in rs),
            bpp_max=max(float(r["bpp"]) for r in rs),
            max_encoder_s=float(mais_lenta["encoder_s"]), mais_lenta=mais_lenta["imagem"],
            max_rss_kib=max(int(r["encoder_rss_kib"]) for r in rs),
            delta_min=[extremos[0],grupo[extremos[0]]["delta_psnr_vs_v6"]],
            delta_max=[extremos[-1],grupo[extremos[-1]]["delta_psnr_vs_v6"]],
            certidoes=sum(int(r["sse"]) == int(r["limite_sse"]) for r in rs),
            max_lacuna=max(int(r["sse"]) - int(r["limite_sse"]) for r in rs),
            vs_v6={k: vs[k] for k in ("melhoras","empates","pioras")},
            vs_corr={k: vsc[k] for k in ("melhoras","empates","pioras")},
        )
    melhor = max(todos, key=lambda v: resumo[v]["media_37"])
    grupos = ["misto", "v6_31", melhor]
    por_campo = []
    for v in grupos:
        pasta = locais[v] / v
        for n in nomes:
            arquivo = pasta / Path(n).with_suffix(".bin").name
            _, _, _, _, campos = inspecionar(arquivo)
            por_campo.append(dict(variante=v, imagem=n, **campos))
    saida.mkdir(exist_ok=True)
    for nome, linhas in (("comparacao.csv", [g[n] for g in todos.values() for n in nomes]),
                         ("por_campo.csv", por_campo)):
        # Os lotes anteriores ao novo desdobramento não têm bits_residuos.
        campos = list(dict.fromkeys(k for row in linhas for k in row))
        with (saida / nome).open("w", newline="") as f:
            writer = csv.DictWriter(f, fieldnames=campos, lineterminator="\n")
            writer.writeheader()
            writer.writerows(linhas)
    shutil.copy2(locais[melhor] / melhor / "resultados.csv", saida / "resultados.csv")
    with (saida / "artefatos.sha256").open("w") as f:
        for v in grupos:
            for n in nomes:
                r = todos[v][n]
                f.write(f"{r['sha256_bin']}  {v}/{Path(n).with_suffix('.bin').name}\n")
                f.write(f"{r['sha256_pgm']}  {v}/{n}\n")
    (saida / "resumo.json").write_text(json.dumps(dict(melhor=melhor, comuns=comuns, variantes=resumo),
                                                 indent=2, allow_nan=False)+"\n")
    for nome, r in resumo.items():
        v = r["vs_v6"]
        print(f"| {nome} | {numero(r['media_37'])} | {v['melhoras']} / {v['empates']} / {v['pioras']} | "
              f"{r['bytes_total']} | {numero(r['max_encoder_s'],3)} |")
    print(f"Melhor: {melhor} em {locais[melhor]}")


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("saida", type=Path)
    p.add_argument("lotes", type=Path, nargs="+")
    a = p.parse_args()
    consolidar(a.saida, a.lotes)
