#!/usr/bin/env python3
"""Independent pixel/hash/physical-budget audit for the 39 official PGM runs."""
import csv
import hashlib
import json
import math
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path


def read_p5(path):
    data = Path(path).read_bytes()
    pos = 0

    def token():
        nonlocal pos
        while pos < len(data):
            if data[pos] in b" \t\r\n":
                pos += 1
            elif data[pos] == ord("#"):
                end = data.find(b"\n", pos)
                pos = len(data) if end < 0 else end + 1
            else:
                break
        start = pos
        while pos < len(data) and data[pos] not in b" \t\r\n#":
            pos += 1
        if start == pos:
            raise ValueError(f"header PGM incompleto: {path}")
        return data[start:pos]

    if token() != b"P5":
        raise ValueError(f"formato não é P5: {path}")
    width, height, maxval = int(token()), int(token()), int(token())
    if pos >= len(data) or data[pos] not in b" \t\r\n":
        raise ValueError(f"separador de raster PGM ausente: {path}")
    # Após maxval há um único whitespace separador; não consumir bytes de pixel.
    pos += 1
    if data[pos - 1:pos] == b"\r" and pos < len(data) and data[pos:pos + 1] == b"\n":
        pos += 1
    raster = data[pos:pos + width * height]
    tail = data[pos + width * height:]
    if maxval > 255 or len(raster) != width * height or any(c not in b" \t\r\n" for c in tail):
        raise ValueError(f"raster P5 inesperado: {path}")
    return width, height, maxval, raster


def main():
    repo = Path(__file__).resolve().parents[3]
    csv_path = Path(sys.argv[1]) if len(sys.argv) > 1 else repo / "experimentos/marcela_volante_b/m2/resultados/oficiais_comparacao.csv"
    results = Path(sys.argv[2]) if len(sys.argv) > 2 else Path("/tmp/volante-oficiais-final-validacao-completa-20261212/corpus_39")
    inputs = Path(sys.argv[3]) if len(sys.argv) > 3 else repo / "dados/oficiais"
    manifest = repo / "experimentos/a0/entradas.sha256"
    expected = {}
    for line in manifest.read_text().splitlines():
        digest, name = line.split()
        expected[name] = digest
    hash_ok = {name: hashlib.sha256((inputs / name).read_bytes()).hexdigest() == digest
               for name, digest in expected.items()}
    rows = list(csv.DictReader(csv_path.open(newline="")))
    by = defaultdict(dict)
    calc_psnr = defaultdict(list)
    failures = []
    dims = Counter()
    names = sorted(expected)
    for name in names:
        w, h, maxval, orig = read_p5(inputs / name)
        dims[(w, h)] += 1
        for version in ("E0", "E1", "E2", "E3"):
            row = next(r for r in rows if r["imagem"] == name and r["versao"] == version)
            recon_path = results / "reconstrucoes" / version / name
            rw, rh, rmax, recon = read_p5(recon_path)
            if (rw, rh, rmax) != (w, h, maxval):
                failures.append(f"{name}/{version}: dimensões ou maxval divergentes")
            sse = sum((a - b) ** 2 for a, b in zip(orig, recon))
            mse = sse / (w * h)
            psnr = math.inf if sse == 0 else 10.0 * math.log10(maxval * maxval / mse)
            stream = results / "bitstreams" / version / (Path(name).stem + ".bin")
            stream_bytes = stream.read_bytes()
            size = len(stream_bytes)
            stream_hash = hashlib.sha256(stream_bytes).hexdigest()
            budget = w * h // 8
            for field, actual in (("sse", sse), ("bytes_fisicos", size)):
                if int(row[field]) != actual:
                    failures.append(f"{name}/{version}: {field}: CSV={row[field]} recalculado={actual}")
            if abs(float(row["mse"]) - mse) > 1e-8:
                failures.append(f"{name}/{version}: MSE divergente")
            if not math.isinf(psnr) and abs(float(row["psnr_db"]) - psnr) > 2e-6:
                failures.append(f"{name}/{version}: PSNR divergente")
            if size > budget or row["orcamento_respeitado"].lower() != "true":
                failures.append(f"{name}/{version}: orçamento físico excedido")
            if int(row["bits_uteis"]) > budget * 8 or int(row["padding_bits"]) > 7:
                failures.append(f"{name}/{version}: bits úteis/padding fora dos limites")
            useful = int(row["bits_uteis"])
            padding = int(row["padding_bits"])
            if useful + padding != size * 8:
                failures.append(f"{name}/{version}: bits úteis + padding não fecham bytes físicos")
            if int(row["folga_bits"]) != budget * 8 - useful:
                failures.append(f"{name}/{version}: folga declarada divergente")
            if int(row["orcamento_bytes"]) != budget:
                failures.append(f"{name}/{version}: orçamento de bytes divergente")
            bpp = size * 8.0 / (w * h)
            if abs(float(row["bpp_fisico"]) - bpp) > 1e-9:
                failures.append(f"{name}/{version}: bpp físico divergente")
            if row["sha256_bitstream"] != stream_hash:
                failures.append(f"{name}/{version}: hash de bitstream no CSV divergente")
            mode_count = sum(int(row[field]) for field in (
                "uniforme", "interpolado", "completo", "detalhado_4x4"))
            if mode_count != (w * h) // 64:
                failures.append(f"{name}/{version}: modos não cobrem os macroblocos")
            calc_psnr[version].append(psnr)
            by[name][version] = (sse, stream_hash, size)
    if len(names) != 39 or not all(hash_ok.values()):
        failures.append("manifesto não contém 39 entradas válidas")
    identical = sum(by[n]["E0"][1] == by[n]["E1"][1] for n in names)
    regressions = sum(by[n]["E2"][0] > by[n]["E1"][0] for n in names)
    ties = sum(by[n]["E2"][0] == by[n]["E1"][0] for n in names)
    improvements = sum(by[n]["E2"][0] < by[n]["E1"][0] for n in names)
    e3_e1 = sum(by[n]["E3"][0] == by[n]["E1"][0] and by[n]["E3"][1] == by[n]["E1"][1] for n in names)
    e3_selected_e1 = sum(next(r for r in rows if r["imagem"] == n and r["versao"] == "E3")["protegida_por"] == "E1" for n in names)
    means = {v: sum(calc_psnr[v]) / len(calc_psnr[v]) for v in calc_psnr}
    result = {
        "images": len(names), "hashes_ok": sum(hash_ok.values()),
        "dimensions": {f"{w}x{h}": n for (w, h), n in sorted(dims.items())},
        "e0_e1_bitstreams_identical": identical,
        "e2_vs_e1": {"regressions": regressions, "ties": ties, "improvements": improvements},
        "e3_equals_e1_stream_and_sse": e3_e1,
        "e3_selection_metadata_e1": e3_selected_e1,
        "mean_psnr_db_recomputed": means,
        "budget_or_reconstruction_failures": failures,
        "protection_semantics": "E3 selects externally between completed E1/E2 streams; it is not an in-encoder protected selector."
    }
    print(json.dumps(result, indent=2, ensure_ascii=False))
    return 1 if failures or (identical, regressions, ties, improvements, e3_e1, e3_selected_e1) != (39, 37, 2, 0, 39, 39) else 0


if __name__ == "__main__":
    raise SystemExit(main())
