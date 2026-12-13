#!/usr/bin/env python3
"""Audita e resume o CSV determinístico do piloto M2."""

from __future__ import annotations

import argparse
import csv
import json
import math
from collections import defaultdict
from pathlib import Path


def psnr(sse: int, pixels: int) -> float:
    return math.inf if sse == 0 else 10.0 * math.log10(255.0**2 * pixels / sse)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv", type=Path)
    parser.add_argument("json", type=Path)
    args = parser.parse_args()
    with args.csv.open(newline="", encoding="utf-8") as stream:
        rows = list(csv.DictReader(stream))
    if len(rows) != 9000:
        raise SystemExit(f"esperadas 9000 linhas de resultados; encontradas {len(rows)}")
    indexed = {}
    groups = defaultdict(list)
    for row in rows:
        key = (row["id_instancia"], row["candidatos"], row["seletor"])
        if key in indexed:
            raise SystemExit(f"linha duplicada: {key}")
        indexed[key] = row
        groups[(row["grupo"], row["candidatos"], row["seletor"])].append(row)
        if row["viavel"] == "true" and row["violacao_orcamento"] != "false":
            raise SystemExit(f"viabilidade/orçamento divergem: {key}")
        if row["seletor"] == "oraculo_exato" and row["gap_sse"] != "0":
            raise SystemExit(f"oráculo com gap: {key}")

    aggregate = {}
    for key, items in sorted(groups.items()):
        valid = [r for r in items if r["viavel"] == "true"]
        gaps = [int(r["gap_sse"]) for r in valid]
        rel = [float(r["gap_relativo"]) for r in valid if r["gap_relativo"] not in {"inf", "invalid"}]
        aggregate["/".join(key)] = {
            "n": len(items),
            "viavel": len(valid),
            "otimas": sum(g == 0 for g in gaps),
            "gap_sse_medio": round(sum(gaps) / len(gaps), 6) if gaps else None,
            "gap_sse_maximo": max(gaps) if gaps else None,
            "gap_relativo_medio_otimo_positivo": round(sum(rel) / len(rel), 9) if rel else None,
            "otimo_sse_zero": sum(int(r["sse_otimo"]) == 0 for r in valid),
            "casos_gap_infinito_com_otimo_zero": sum(
                r["sse_otimo"] == "0" and r["gap_relativo"] == "inf" for r in valid
            ),
            "violacoes_orcamento": sum(r["violacao_orcamento"] == "true" for r in items),
            "deterministico": sum(r["deterministico"] == "true" for r in items),
            "bits_ociosos_medio": round(sum(int(r["bits_ociosos"]) for r in valid) / len(valid), 6)
            if valid else None,
            "bytes_previstos_medio": round(sum(int(r["bytes_previstos"]) for r in valid) / len(valid), 6)
            if valid else None,
            "bpp_previsto_medio": round(sum(float(r["bpp_previsto"]) for r in valid) / len(valid), 9)
            if valid else None,
            "tempo_selecao_cpu_us_medio": round(
                sum(float(r["tempo_selecao_cpu_us"]) for r in valid) / len(valid), 3
            ) if valid else None,
            "modos_totais": {
                mode: sum(int(r[col]) for r in valid)
                for mode, col in (("uniforme", "modo_uniforme"),
                                  ("interpolado", "modo_interpolado"),
                                  ("completo", "modo_completo"),
                                  ("detalhado", "modo_detalhado"))
            },
            "memoria": "nao_medida",
            "bytes": "previstos pelo modelo; nenhum bitstream experimental foi escrito",
        }

    changes = {}
    examples = {}
    for selector in ("guloso_multi", "lambda_m01_helper", "lambda_m01_reparos", "oraculo_exato"):
        deltas = []
        for case in range(500, 1000):
            before = indexed[(str(case), "original", selector)]
            after = indexed[(str(case), "pareto", selector)]
            before_sse, after_sse = int(before["sse"]), int(after["sse"])
            gap_delta = int(after["gap_sse"]) - int(before["gap_sse"])
            idle_delta = int(after["bits_ociosos"]) - int(before["bits_ociosos"])
            pdelta = psnr(after_sse, int(after["macroblocos"]) * 64) - psnr(
                before_sse, int(before["macroblocos"]) * 64
            )
            deltas.append({
                "id_instancia": case,
                "perfil": before["perfil"],
                "delta_sse_pareto_menos_original": after_sse - before_sse,
                "delta_gap_sse": gap_delta,
                "delta_psnr_db": pdelta,
                "delta_bits_ociosos": idle_delta,
                "sse_original": before_sse,
                "sse_pareto": after_sse,
                "sse_otimo_pareto": int(after["sse_otimo"]),
                "bits_original": int(before["bits_uteis"]),
                "bits_pareto": int(after["bits_uteis"]),
            })
        changes[selector] = {
            "instancias": len(deltas),
            "sse_aumentou": sum(x["delta_sse_pareto_menos_original"] > 0 for x in deltas),
            "sse_diminuiu": sum(x["delta_sse_pareto_menos_original"] < 0 for x in deltas),
            "sse_igual": sum(x["delta_sse_pareto_menos_original"] == 0 for x in deltas),
            "psnr_caiu": sum(x["delta_psnr_db"] < -1e-12 for x in deltas),
            "gap_oraculo_aumentou": sum(x["delta_gap_sse"] > 0 for x in deltas),
            "gap_oraculo_diminuiu": sum(x["delta_gap_sse"] < 0 for x in deltas),
            "deixou_mais_bits_ociosos": sum(x["delta_bits_ociosos"] > 0 for x in deltas),
            "gap_sse_delta_maximo": max(x["delta_gap_sse"] for x in deltas),
            "sse_delta_maximo": max(x["delta_sse_pareto_menos_original"] for x in deltas),
            "sse_delta_minimo": min(x["delta_sse_pareto_menos_original"] for x in deltas),
            "exemplos_piores": sorted(
                [x for x in deltas if x["delta_sse_pareto_menos_original"] > 0],
                key=lambda x: x["delta_sse_pareto_menos_original"], reverse=True
            )[:10],
        }

    repair = {}
    for view in ("original", "pareto"):
        pairs = []
        for case in range(500, 1000):
            helper = indexed[(str(case), view, "lambda_m01_helper")]
            repaired = indexed[(str(case), view, "lambda_m01_reparos")]
            pairs.append({
                "id_instancia": case,
                "perfil": helper["perfil"],
                "delta_sse_reparos_menos_helper": int(repaired["sse"]) - int(helper["sse"]),
                "delta_gap": int(repaired["gap_sse"]) - int(helper["gap_sse"]),
                "helper_sse": int(helper["sse"]),
                "reparos_sse": int(repaired["sse"]),
            })
        repair[view] = {
            "helper_puro": len(pairs),
            "reparos_pioraram_sse": sum(x["delta_sse_reparos_menos_helper"] > 0 for x in pairs),
            "reparos_melhoraram_sse": sum(x["delta_sse_reparos_menos_helper"] < 0 for x in pairs),
            "inalterado": sum(x["delta_sse_reparos_menos_helper"] == 0 for x in pairs),
            "maior_piora_sse": max(x["delta_sse_reparos_menos_helper"] for x in pairs),
            "maior_melhoria_sse": min(x["delta_sse_reparos_menos_helper"] for x in pairs),
            "piores_exemplos": sorted(
                [x for x in pairs if x["delta_sse_reparos_menos_helper"] > 0],
                key=lambda x: x["delta_sse_reparos_menos_helper"], reverse=True
            )[:10],
        }

    # O conjunto maior jamais pode piorar o ótimo quando custos/SSEs dos itens
    # comuns permanecem idênticos. Essa é uma verificação estrutural do oráculo.
    oracle_changes = changes["oraculo_exato"]
    if oracle_changes["sse_aumentou"] != 0:
        raise SystemExit("a inclusão de candidatos elevou o SSE ótimo; dados/instância inconsistentes")

    summary = {
        "seed": 20261213,
        "instances": 1000,
        "group_a_two_options": 500,
        "group_b_multiple_options": 500,
        "profiles": {name: 200 for name in (
            "apertado", "intermediario", "abundante", "custos_e_ganhos_heterogeneos", "empates"
        )},
        "rows": len(rows),
        "summary_by_group_view_selector": aggregate,
        "pareto_vs_original_same_selector_group_b": changes,
        "post_lambda_repairs_vs_helper_group_b": repair,
        "classification": {
            "selector_output": "C experimental; tempo de CPU com clock()",
            "oracle": "enumeração exata de todas as escolhas por macrobloco",
            "multi_selector": "adapter usa o seletor existente selecionar() em fronteira ordenada de Pareto",
            "lambda": "chama v1_selecionar_lambda_viavel do V1+M01 recomposto; não é o encoder V1 completo",
            "repairs": "simulação direta do preenchimento e das três rodadas de troca local do V1+M01",
            "psnr": "simulado a partir do SSE abstrato e 64 pixels por macrobloco; sem raster real",
            "bytes": "previstos; sem bitstream escrito",
            "memory": "não medida",
        },
    }
    args.json.parent.mkdir(parents=True, exist_ok=True)
    args.json.write_text(json.dumps(summary, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(f"Resumo validado: {args.json}; {len(rows)} linhas / 1000 instâncias.")
    for selector, values in changes.items():
        print(f"{selector}: Pareto aumentou SSE em {values['sse_aumentou']}/500, "
              f"diminuiu em {values['sse_diminuiu']}/500; gap do oráculo aumentou "
              f"em {values['gap_oraculo_aumentou']}/500.")
    for view, values in repair.items():
        print(f"reparos vs helper ({view}): SSE piorou em {values['reparos_pioraram_sse']}/500, "
              f"melhorou em {values['reparos_melhoraram_sse']}/500.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
