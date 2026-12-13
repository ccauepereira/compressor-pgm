#!/usr/bin/env python3
"""Validates and aggregates the deterministic M2 100k campaign summaries."""
import csv
import json
import sys
from collections import defaultdict
from pathlib import Path

M2 = Path(__file__).resolve().parent
RESULTS = M2 / "resultados"


def read(path):
    with path.open(newline="") as stream:
        return list(csv.DictReader(stream))


def weighted(rows, fields):
    n = sum(int(r["n_unicos_oraculo_concluido"]) for r in rows)
    out = {"n_unique_per_view": n}
    if not n:
        return out
    for key in fields:
        if key == "max_gap_sse":
            out[key] = max(int(r[key]) for r in rows)
        elif key in ("violacoes", "casos_otimo_sse_zero", "relative_gap_infinito",
                     "falhas_seletor"):
            out[key] = sum(int(r[key]) for r in rows)
        elif key.startswith(("abs_", "rel_", "modo_")):
            out[key] = sum(int(r[key]) for r in rows)
        else:
            out[key] = sum(float(r[key]) * int(r["n_unicos_oraculo_concluido"])
                           for r in rows) / n
    out["optimal_pct"] = sum(float(r["otimos_pct"]) *
                             int(r["n_unicos_oraculo_concluido"]) for r in rows) / n
    return out


def main():
    result_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else RESULTS
    rows = read(result_dir / "campanha_100k_resumo.csv")
    paired = read(result_dir / "campanha_100k_pareto_vs_original.csv")
    stages = read(result_dir / "campanha_100k_etapas.csv")
    cex = read(result_dir / "campanha_100k_contraexemplos.csv")
    expected_rows = 90  # (5 selectors x 5 profiles x 2 views) + (4 x 5 x 2)
    errors = []
    if len(rows) != expected_rows:
        errors.append(f"esperadas {expected_rows} linhas resumo, recebidas {len(rows)}")
    for r in rows:
        if int(r["n_unicos_oraculo_concluido"]) != 10000:
            errors.append(f"contagem por célula diverge: {r['grupo']}/{r['perfil']}/{r['visao']}/{r['seletor']}")
        if int(r["violacoes"]) or int(r["falhas_seletor"]):
            errors.append(f"falha de orçamento/seletor: {r}")
    for r in paired:
        if int(r["n_instancias"]) != 10000:
            errors.append(f"pareamento por perfil não soma 10.000: {r}")
        if sum(int(r[k]) for k in ("pareto_melhora", "pareto_empata", "pareto_regride")) != 10000:
            errors.append(f"contagens pareadas não fecham: {r}")
    grouped = defaultdict(list)
    for row in rows:
        grouped[(row["grupo"], row["visao"], row["seletor"])].append(row)
    aggregate = {
        "|".join(key): weighted(value, [
            "media_gap_sse", "max_gap_sse", "media_bits_ociosos", "media_bytes",
            "media_bpp", "media_tempo_us", "violacoes", "casos_otimo_sse_zero",
            "relative_gap_infinito", "falhas_seletor",
            "abs_0", "abs_1_9", "abs_10_99", "abs_100_999", "abs_1k_9k",
            "abs_10k_99k", "abs_100k_999k", "abs_ge_1m", "rel_0",
            "rel_lt_0_01pct", "rel_0_01_0_1pct", "rel_0_1_1pct",
            "rel_1_5pct", "rel_5_10pct", "rel_10_25pct", "rel_ge_25pct",
            "modo_0", "modo_1", "modo_2", "modo_3"
        ]) for key, value in grouped.items()
    }
    paired_aggregate = defaultdict(lambda: [0, 0, 0, 0])
    for r in paired:
        key = (r["grupo"], r["seletor"])
        for i, field in enumerate(("pareto_melhora", "pareto_empata",
                                   "pareto_regride", "n_instancias")):
            paired_aggregate[key][i] += int(r[field])
    stage_summary = defaultdict(list)
    for r in stages:
        stage_summary[(r["grupo"], r["etapa"])].append(r)
    stage_aggregate = {}
    for key, values in stage_summary.items():
        count = len(values)
        stage_aggregate["|".join(key)] = {
            "gap_medio_sse": sum(float(r["gap_medio_sse"]) for r in values) / count,
            "delta_medio_vs_etapa_anterior": sum(
                float(r["delta_medio_vs_etapa_anterior"]) for r in values) / count,
            "casos_sse_pior": sum(int(r["casos_sse_pior"]) for r in values),
        }
    output = {
        "campaign": {
            "distinct_instances": 100000,
            "unique_instance_rule": "ID 0..99999 is encoded injectively as safe SSE of macroblock 0 (20000+ID).",
            "group_counts": {"A_binary": 50000, "B_multioption": 50000},
            "profile_counts_per_group": 10000,
            "selector_rows_are_not_new_instances": True,
            "oracle_calls": 200000,
            "oracle_completed_views": 200000,
            "oracle_unresolved": 0,
            "seed": 20261213,
            "generator": "32-bit LCG: state = state*1664525 + 1013904223; use state>>8",
            "macroblocks": "4..6 per instance",
            "options": "2 for binary; up to 4 for multioption",
            "profiles": ["apertado", "intermediario", "abundante",
                         "heterogeneo", "empates"],
            "shared_candidate_method": "Original or Pareto eligibility is formed, then a single canonical strict nondominated frontier is passed to every selector and the oracle for that view. Cost, SSE and budget are unchanged.",
            "memory": "not measured",
            "time": "CPU clock() per selector; local abstract-model timings, not encoder or laboratory throughput",
        },
        "aggregate_by_group_view_selector": aggregate,
        "pareto_vs_original_by_group_selector": {
            "|".join(k): dict(zip(("pareto_better", "tie", "pareto_worse",
                                  "paired_instances"), v))
            for k, v in paired_aggregate.items()
        },
        "phase_analysis_by_group": stage_aggregate,
        "counterexamples_kept": len(cex),
        "validation_errors": errors,
    }
    target = result_dir / "campanha_100k_resumo.json"
    target.write_text(json.dumps(output, indent=2, ensure_ascii=False) + "\n")
    print(json.dumps({"output": str(target), "errors": errors,
                      "distinct": 100000, "oracle_completed_views": 200000},
                     ensure_ascii=False, indent=2))
    return 1 if errors else 0


if __name__ == "__main__":
    raise SystemExit(main())
