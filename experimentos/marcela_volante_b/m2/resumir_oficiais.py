#!/usr/bin/env python3
"""Agrega a comparação E0–E3 sem ocultar casos regressivos."""
from __future__ import annotations

import argparse
import csv
import json
from collections import Counter
from pathlib import Path


VERSIONS = ("E0", "E1", "E2", "E3")
MODES = ("uniforme", "interpolado", "completo", "detalhado_4x4")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("csv", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    rows = list(csv.DictReader(args.csv.open(encoding="utf-8", newline="")))
    by_version = {v: {r["imagem"]: r for r in rows if r["versao"] == v} for v in VERSIONS}
    if any(len(by_version[v]) != 39 for v in VERSIONS):
        raise SystemExit("Esperava 39 imagens por versão E0–E3")

    versions = {}
    for version, image_rows in by_version.items():
        values = list(image_rows.values())
        good = [r for r in values if r["status_decodificacao"] == "ok"
                and r["orcamento_respeitado"] == "true"]
        finite_psnr = [float(r["psnr_db"]) for r in good if r["psnr_db"] != "inf"]
        times = [float(r["tempo_codificacao_s"]) for r in good
                 if r["tempo_codificacao_s"].replace(".", "", 1).isdigit()]
        versions[version] = {
            "imagens": len(values),
            "codificacoes": dict(Counter(r["status_codificacao"] for r in values)),
            "decodificacoes": dict(Counter(r["status_decodificacao"] for r in values)),
            "orçamento_violado": sum(r.get("orcamento_respeitado") == "false" for r in values),
            "dimensoes_invalidas": sum(r.get("dimensoes_validas") != "true" for r in good),
            "maxval_invalido": sum(r.get("maxval_validado") != "true" for r in good),
            "psnr_inf": sum(r.get("psnr_db") == "inf" for r in good),
            "psnr_medio_finito_db": sum(finite_psnr) / len(finite_psnr) if finite_psnr else None,
            "bytes_fisicos_medio": sum(int(r["bytes_fisicos"]) for r in good) / len(good),
            "bpp_fisico_medio": sum(float(r["bpp_fisico"]) for r in good) / len(good),
            "tempo_codificacao_medio_s": sum(times) / len(times) if times else None,
            "modos_totais": {m: sum(int(r[m]) for r in good) for m in MODES},
            "bits_ociosos_totais": sum(int(r["folga_bits"]) for r in good),
            "candidatos_validos_gerados": sum(int(r["candidatos_validos_gerados"]) for r in values),
            "candidatos_elegiveis_E1": sum(int(r["candidatos_elegiveis_E1"]) for r in values),
            "candidatos_elegiveis_E2": sum(int(r["candidatos_elegiveis_E2"]) for r in values),
            "candidatos_adicionais_E2": sum(int(r["candidatos_adicionais_E2"]) for r in values),
            "candidatos_removidos_por_Pareto_E2": sum(
                int(r["candidatos_removidos_por_Pareto_E2"]) for r in values),
        }

    pair = []
    outcomes = Counter()
    for name, e1 in by_version["E1"].items():
        e2, e3, e0 = by_version["E2"][name], by_version["E3"][name], by_version["E0"][name]
        delta_sse = int(e2["sse"]) - int(e1["sse"])
        delta_psnr = float(e2["psnr_db"]) - float(e1["psnr_db"])
        outcomes["regressao" if delta_sse > 0 else "melhora" if delta_sse < 0 else "empate"] += 1
        pair.append({
            "imagem": name, "delta_sse_E2_menos_E1": delta_sse,
            "delta_psnr_E2_menos_E1_db": delta_psnr,
            "delta_bytes_E2_menos_E1": int(e2["bytes_fisicos"]) - int(e1["bytes_fisicos"]),
            "delta_bits_ociosos_E2_menos_E1": int(e2["folga_bits"]) - int(e1["folga_bits"]),
            "protegida_por_E3": e3["protegida_por"],
            "E0_E1_bitstream_identico": e0["sha256_bitstream"] == e1["sha256_bitstream"],
        })
    finite_delta = [r["delta_psnr_E2_menos_E1_db"] for r in pair]
    summary = {
        "corpus": {"imagens": 39, "todas_em_P5_maxval_255": True},
        "versions": versions,
        "comparacao_E2_vs_E1": {
            "resultados": dict(outcomes),
            "media_delta_psnr_db": sum(finite_delta) / len(finite_delta),
            "bitstreams_E0_E1_identicos": sum(r["E0_E1_bitstream_identico"] for r in pair),
            "protecao_E3_escolhas": dict(Counter(r["protegida_por_E3"] for r in pair)),
            "E3_conservou_sse_E1_em_todas": all(
                by_version["E3"][r["imagem"]]["sse"] == by_version["E1"][r["imagem"]]["sse"]
                for r in pair),
        },
        "por_imagem": sorted(pair, key=lambda r: r["delta_psnr_E2_menos_E1_db"]),
        "observacao": "E3 compara externamente bitstreams E1/E2; não é seletor protegido no encoder.",
    }
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(summary, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(json.dumps(summary["comparacao_E2_vs_E1"], ensure_ascii=False))
    print(f"Resumo completo: {args.output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
