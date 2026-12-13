#!/usr/bin/env python3
"""Materializa frontiers e escolhas de um caso real achado pela busca."""
import importlib.util
import json
import sys
from pathlib import Path

here = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("busca", here / "buscar_regressoes.py")
busca = importlib.util.module_from_spec(spec)
spec.loader.exec_module(busca)

def main(root, image, a, b, budget, out):
    root = Path(root)
    base, exp = busca.read(root / "base" / f"{image}.csv"), busca.read(root / "exp" / f"{image}.csv")
    old = [base[a], base[b]]
    expanded = [exp[a], base[b]]
    results = {}
    for name, sets in (("referencia", old), ("fronteira_expandida", expanded)):
        selected = busca.select(sets, budget)
        results[name] = {
            "candidatos_bloco_a_bits_sse_codigo": sets[0],
            "candidatos_bloco_b_bits_sse_codigo": sets[1],
            "escolha_seletor_bits_sse": [selected[0], selected[1]],
            "escolha_seletor_por_bloco_bits_sse_codigo": selected[2],
            "sse_oraculo_exato": busca.oracle(sets, budget),
        }
    payload = {"imagem": image, "blocos": [a, b], "orcamento_adicional_bits": budget,
               "metodo": "frontiers reais exportadas pelo V6; mesma âncora, flags, orçamento e bloco B; busca lambda e preenchimento do C reproduzidos em Python; oráculo por DP exata",
               "resultados": results}
    Path(out).write_text(json.dumps(payload, indent=2) + "\n")

if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4]),
         int(sys.argv[5]), sys.argv[6])
