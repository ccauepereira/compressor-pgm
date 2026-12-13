#!/usr/bin/env python3
"""Lote de taxa e distorção com encoder, decoder e avaliador reais."""
import argparse
import csv
import json
import math
import os
import subprocess
import sys
from pathlib import Path
from time import perf_counter

RAIZ = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(RAIZ / "scripts"))
from avaliar_passarinho import conferir_hashes, ler_manifesto, medir, validar_csv
from avaliar_volante import ler_pgm_pixels, sha256_arquivo
from campos import inspecionar


def executar(*comando):
    return subprocess.run(comando, check=True, text=True, capture_output=True, timeout=60,
                          env={**os.environ, "LC_ALL": "C"}).stdout


def comprimir(binario, img, saida, flags, log_memoria):
    comando = ["/usr/bin/time", "-f", "%M", "-o", log_memoria, binario, img, saida,
               "--estatisticas", *flags]
    inicio = perf_counter()
    stdout = executar(*comando)
    segundos = perf_counter() - inicio
    memoria = int(log_memoria.read_text().strip())
    return dict(campo.split("=", 1) for campo in stdout.split()), segundos, memoria


def resumir(linhas, imagens_comuns):
    ref = {r["imagem"]: r for r in linhas if r["variante"] == "misto"}
    agrupados = {}
    for r in linhas:
        agrupados.setdefault(r["variante"], []).append(r)
    resumo = {}
    for nome, rs in agrupados.items():
        psnr = [r["psnr"] for r in rs]
        finitos = [p for p in psnr if math.isfinite(p)]
        comuns = [r for r in rs if r["imagem"] in imagens_comuns]
        limite_psnr = [10 * math.log10(255**2 * r["largura"] * r["altura"] / r["limite_sse"])
                       if r["limite_sse"] else math.inf for r in comuns]
        deltas = [r["psnr"] - ref[r["imagem"]]["psnr"]
                  for r in comuns] if ref else []
        maior_tempo = max(rs, key=lambda r: r["encoder_s"])
        resumo[nome] = dict(
            imagens=len(rs), media="inf" if len(finitos) < len(psnr) else math.fsum(psnr) / len(psnr),
            imagens_inf=[r["imagem"] for r in rs if math.isinf(r["psnr"])],
            n_finito_comum=len(comuns), media_finita_comum=math.fsum(r["psnr"] for r in comuns) / len(comuns) if comuns else None,
            limite_superior_comum=math.fsum(limite_psnr) / len(limite_psnr)
            if limite_psnr and all(map(math.isfinite, limite_psnr)) else "inf",
            sse=sum(r["sse"] for r in rs), bytes=sum(r["bytes"] for r in rs),
            bpp_max=max(r["bpp"] for r in rs),
            melhoras=sum(r["sse"] < ref[r["imagem"]]["sse"] for r in rs) if ref else None,
            empates=sum(r["sse"] == ref[r["imagem"]]["sse"] for r in rs) if ref else None,
            pioras=sum(r["sse"] > ref[r["imagem"]]["sse"] for r in rs) if ref else None,
            ganho_min=min(deltas) if deltas else None, ganho_max=max(deltas) if deltas else None,
            encoder_max_s=maior_tempo["encoder_s"], imagem_tempo_max=maior_tempo["imagem"],
            memoria_encoder_max_kib=max(r["encoder_rss_kib"] for r in rs),
            bits_por_campo={c: sum(r[c] for r in rs) for c in
                            ("bits_cabecalho", "bits_ancoras", "bits_modos", "bits_tons",
                             "bits_mapas", "bits_residuos", "bits_geometria", "bits_padding")},
        )
    return resumo


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("base", type=Path)
    p.add_argument("v4", type=Path)
    p.add_argument("atual", type=Path)
    p.add_argument("dados", type=Path)
    p.add_argument("saida", type=Path)
    p.add_argument("--variantes", nargs="+", default=["v4", "misto", "v6_0", "v6_1", "v6_2", "v6_4", "v6_7"])
    p.add_argument("--imagens", nargs="+")
    p.add_argument("--verificar-base", action="store_true")
    a = p.parse_args()
    entradas = ler_manifesto(RAIZ / "experimentos/a0/entradas.sha256")
    assert len(entradas) == 39 and {f.name for f in a.dados.glob("*.pgm")} == set(entradas)
    conferir_hashes(a.dados, entradas)
    a.saida.mkdir()
    registros = []
    historico = {}
    with (RAIZ / "experimentos/pesquisa_b/comparacao.csv").open() as f:
        for r in csv.DictReader(f):
            if r["variante"] in ("referencia", "misto"):
                historico[("v4" if r["variante"] == "referencia" else "misto", r["imagem"])] = r
    for nome in a.variantes:
        pasta = a.saida / nome
        pasta.mkdir()
        if nome == "v4":
            build, flags = a.v4, ["--passarinho"]
        elif nome == "misto":
            build, flags = a.base, ["--misto"]
        elif nome == "misto_corrigido":
            build, flags = a.atual, ["--misto"]
        elif nome == "v6_corrigido":
            build, flags = a.atual, ["--preditivo=31"]
        else:
            variante_v6 = nome.removeprefix("v6_").removesuffix("a")
            build, flags = a.atual, ["--preditivo=" + variante_v6]
            if nome.endswith("a"):
                flags.append("--residuo-ajustado")
        for imagem in sorted(a.imagens or entradas):
            img = a.dados / imagem
            binario, rec = pasta / img.with_suffix(".bin").name, pasta / imagem
            modo_rec = pasta / "medicao.txt"
            stats, segundos, memoria = comprimir(build / "encoder", img, binario, flags, modo_rec)
            executar(a.atual / "decoder", binario, rec)
            origem = ler_pgm_pixels(img)
            medidas = medir(origem, rec, binario)
            assert medidas["sse"] == int(stats["sse_depois"]), (nome, imagem, medidas, stats)
            assert medidas["bytes"] == (int(stats["bits_depois"]) + 7) // 8
            _, _, bits, modos, campos = inspecionar(binario)
            assert bits == int(stats["bits_depois"])
            executar(a.atual / "avaliador", img, rec, binario, "--parametros", nome,
                     "--csv", pasta / "resultados.csv")
            sha_bin, sha_rec = sha256_arquivo(binario), sha256_arquivo(rec)
            if (nome, imagem) in historico:
                antigo = historico[nome, imagem]
                assert sha_bin == antigo["sha256_bitstream"], (nome, imagem, "sha bin")
                assert sha_rec == antigo["sha256_reconstrucao"], (nome, imagem, "sha rec")
                if a.verificar_base and nome == "misto":
                    copia = pasta / "copia.bin"
                    executar(a.atual / "encoder", img, copia, "--misto")
                    assert sha256_arquivo(copia) == sha_bin
                    copia.unlink()
            limite = int(stats.get("limite_inferior_sse", 0))
            assert 0 <= limite <= medidas["sse"]
            macros, quads = {}, {}
            for macro, quad in modos:
                macros[macro] = macros.get(macro, 0) + 1
                for q in quad:
                    quads[q] = quads.get(q, 0) + 1
            registros.append(dict(variante=nome, imagem=imagem, largura=origem[0], altura=origem[1],
                                 maxval=origem[2], **medidas, limite_sse=limite,
                                 encoder_s=segundos, encoder_rss_kib=memoria, **campos,
                                 macro=json.dumps(macros, sort_keys=True, separators=(",", ":")),
                                 quad=json.dumps(quads, sort_keys=True, separators=(",", ":")),
                                 sha256_bin=sha_bin, sha256_pgm=sha_rec))
            print(nome, imagem, round(medidas["psnr"], 4), flush=True)
        validar_csv(pasta / "resultados.csv", [dict(imagem=r["imagem"], **{
            k + "_medido": r[k] for k in ("bytes", "bpp", "mse", "psnr")})
            for r in registros if r["variante"] == nome], "medido")

    conferir_hashes(a.dados, entradas)
    comuns = {r["imagem"] for r in registros} - {r["imagem"] for r in registros if math.isinf(r["psnr"])}
    ref = {r["imagem"]: r for r in registros if r["variante"] == "misto"}
    for r in registros:
        base = ref.get(r["imagem"])
        if base is not None:
            r["delta_sse_vs_misto"] = r["sse"] - base["sse"]
            r["delta_psnr_vs_misto"] = 0.0 if r["psnr"] == base["psnr"] else r["psnr"] - base["psnr"]
    with (a.saida / "comparacao.csv").open("w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=registros[0], lineterminator="\n")
        w.writeheader()
        w.writerows(registros)
    (a.saida / "resumo.json").write_text(json.dumps(resumir(registros, comuns), indent=2, allow_nan=False) + "\n")


if __name__ == "__main__":
    main()
