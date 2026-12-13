#!/usr/bin/env python3
"""Adds temporary CPU timers to a disposable V1 composition for measurement."""
from __future__ import annotations

import sys
from pathlib import Path


def instrument(path: Path) -> None:
    text = path.read_text(encoding="utf-8")
    text = text.replace("#include <string.h>\n", "#include <string.h>\n#include <time.h>\n", 1)
    fn = text.index("A1Erro v1_codificar_volente(")
    decl = text.index("    A1Erro erro = A1_OK;", fn) + len("    A1Erro erro = A1_OK;")
    text = text[:decl] + "\n    clock_t inicio_trecho = 0;\n    double cpu_candidatos = 0.0;\n    double cpu_selecao = 0.0;" + text[decl:]
    fn = text.index("A1Erro v1_codificar_volente(")
    loop = text.index("    for (size_t y = 0U; y < (size_t)imagem->c;", fn)
    text = text[:loop] + "    inicio_trecho = clock();\n" + text[loop:]
    marker = "    {\n        uint64_t extras_uniformes = 0U;"
    endgen = text.index(marker, loop)
    text = text[:endgen] + "    cpu_candidatos = (double)(clock() - inicio_trecho) / CLOCKS_PER_SEC;\n" + text[endgen:]
    fn = text.index("A1Erro v1_codificar_volente(")
    if "v1_selecionar_s1(" in text[fn:]:
        select = text.index("    erro = v1_selecionar_s1(", fn)
        text = text[:select] + "    inicio_trecho = clock();\n" + text[select:]
        select_end = text.index("    cabecalho = (CabecalhoA1)", select)
        text = text[:select_end] + "    cpu_selecao = (double)(clock() - inicio_trecho) / CLOCKS_PER_SEC;\n\n" + text[select_end:]
    else:
        select = text.index("    /* A busca começa e permanece", fn)
        text = text[:select] + "    inicio_trecho = clock();\n" + text[select:]
        select_end = text.index("    cabecalho = (CabecalhoA1)", select)
        text = text[:select_end] + "    cpu_selecao = (double)(clock() - inicio_trecho) / CLOCKS_PER_SEC;\n\n" + text[select_end:]
    fn = text.index("A1Erro v1_codificar_volente(")
    success = text.index("\nliberar:\n", fn)
    text = text[:success] + "\n    if (erro == A1_OK) {\n        fprintf(stderr, \"VOLANTE_TIMING candidate_cpu=%.9f selection_cpu=%.9f\\n\", cpu_candidatos, cpu_selecao);\n    }" + text[success:]
    path.write_text(text, encoding="utf-8")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("uso: instrumentar_tempos.py src/formato_v1.c")
    instrument(Path(sys.argv[1]))
