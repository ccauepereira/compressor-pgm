#!/usr/bin/env python3
"""Compara os três estágios do VOLANTE com o decoder da referência."""

import argparse
import csv
import json
import math
import shutil
from pathlib import Path

from avaliar_passarinho import (RAIZ, conferir_hashes, executar, exigir,
                                 ler_manifesto, medir, validar_csv)
from avaliar_volante import ler_pgm_pixels, sha256_arquivo


def instrumentar_referencia(base, destino):
    """Conta alterações nos dois trechos legados em uma cópia do commit base."""
    destino.mkdir()
    shutil.copy2(base / "Makefile", destino)
    for pasta in ("src", "include", "apps"):
        shutil.copytree(base / pasta, destino / pasta)
    arquivo = destino / "src/volante/volante.c"
    fonte = arquivo.read_text(encoding="utf-8")
    inicio = fonte.index("VolanteErro volante_codificar_imagem_experimental(")
    antes, trecho = fonte[:inicio], fonte[inicio:]
    mudancas = (
        ("    uint64_t bits_usados = 0U;", "    size_t trocas_fill = 0U, trocas_raster = 0U;"),
        ("        modos[candidato->indice] = candidato->modo;", "        trocas_fill++;"),
        ("                modos[indice] = melhor;", "                trocas_raster++;"),
    )
    for ancora, adicao in mudancas:
        exigir(trecho.count(ancora) == 1, f"Âncora de instrumentação inexata: {ancora}")
        trecho = trecho.replace(ancora, ancora + "\n" + adicao, 1)
    ancora = "    cabecalho = (CabecalhoVolante)"
    ponto = trecho.index(ancora)
    trecho = (trecho[:ponto]
              + '    if (estatisticas != NULL) printf("legado_fill=%zu legado_raster=%zu\\n",'
                ' trocas_fill, trocas_raster);\n'
              + trecho[ponto:])
    arquivo.write_text(antes + trecho, encoding="utf-8")
    executar(Path(shutil.which("make")), "-C", destino, "-j4", "encoder")
    return destino / "encoder"


def psnr_diferenca(novo, ref):
    return 0.0 if novo == ref else novo - ref


def resumir(registros):
    ref = [r for r in registros if r["variante"] == "referencia"]
    res = {}
    for nome in ("referencia", "preenchimento", "combinado"):
        linhas = [r for r in registros if r["variante"] == nome]
        pares = list(zip(ref, linhas))
        maior = max(linhas, key=lambda r: r["tempo_encoder_s"])
        busca = max(linhas, key=lambda r: r["tempo_busca_cpu_s"])
        min_delta = min(linhas, key=lambda r: r["delta_psnr_db"])
        max_delta = max(linhas, key=lambda r: r["delta_psnr_db"])
        media = sum(r["psnr"] for r in linhas) / len(linhas)
        res[nome] = {
            "imagens": len(linhas), "psnr_medio": media if math.isfinite(media) else "inf",
            "sse_total": sum(r["sse"] for r in linhas),
            "bytes_totais": sum(r["bytes"] for r in linhas), "bpp_max": max(r["bpp"] for r in linhas),
            "melhoras": sum(b["sse"] < a["sse"] for a, b in pares),
            "empates": sum(b["sse"] == a["sse"] for a, b in pares),
            "pioras": sum(b["sse"] > a["sse"] for a, b in pares),
            "trocas_preenchimento": sum(r["trocas_preenchimento"] for r in linhas),
            "trocas_simples": sum(r["trocas_simples"] for r in linhas),
            "trocas_duplas": sum(r["trocas_duplas"] for r in linhas),
            "economias": sum(r["economias"] for r in linhas),
            "limites_atingidos": sum(r["limite_atingido"] for r in linhas),
            "max_rodadas": max(r["rodadas"] for r in linhas),
            "tempo_encoder_max_s": maior["tempo_encoder_s"], "imagem_encoder_max": maior["imagem"],
            "tempo_busca_cpu_max_s": busca["tempo_busca_cpu_s"], "imagem_busca_max": busca["imagem"],
            "melhor_delta": [max_delta["imagem"], str(max_delta["delta_psnr_db"])],
            "pior_delta": [min_delta["imagem"], str(min_delta["delta_psnr_db"])],
        }
    return res


def rodar(args):
    entradas = ler_manifesto(RAIZ / "experimentos/a0/entradas.sha256")
    oficiais = ler_manifesto(RAIZ / "resultados/categoria_b/artefatos_v1_m01.sha256")
    exigir(len(entradas) == 39 and set(entradas) == {p.name for p in args.dados.glob("*.pgm")},
           "Esperados os 39 PGMs do manifesto")
    conferir_hashes(args.dados, entradas)
    args.saida.mkdir()
    instrumentado = instrumentar_referencia(args.referencia, args.saida / "referencia_instrumentada")
    variantes = (
        ("referencia", args.referencia, ()),
        ("preenchimento", args.preenchimento, ()),
        ("combinado", args.final, ("--passarinho",)),
    )
    registros = []
    medidas_agy = {nome: [] for nome in ("ref", "fix_fill", "passarinho", "fix_fill_passarinho")}
    correspondencia = dict(referencia="ref", preenchimento="fix_fill", combinado="fix_fill_passarinho")
    iguais_agy = dict.fromkeys(correspondencia, 0)
    for nome, _, _ in variantes:
        for pasta in ("bitstreams", "reconstruidas"):
            (args.saida / nome / pasta).mkdir(parents=True)
    for nome in sorted(entradas):
        img = args.dados / nome
        origem = ler_pgm_pixels(img)
        if args.agy:
            for grupo, lista in medidas_agy.items():
                arquivo = args.agy / grupo / img.with_suffix(".bin").name
                rec = args.agy / grupo / nome
                lista.append(medir(origem, rec, arquivo))
        for variante, build, flags in variantes:
            pasta = args.saida / variante
            arquivo = pasta / "bitstreams" / img.with_suffix(".bin").name
            rec = pasta / "reconstruidas" / nome
            tempo, stdout = executar(build / "encoder", img, arquivo, "--estatisticas", *flags, capturar=True)
            stats = dict(item.split("=", 1) for item in stdout.split())
            if variante == "referencia":
                copia = pasta / "instrumentado.bin"
                _, contagem = executar(instrumentado, img, copia, "--estatisticas", capturar=True)
                exigir(sha256_arquivo(copia) == sha256_arquivo(arquivo), f"Instrumentação alterou {nome}")
                stats.update(dict(item.split("=", 1) for item in contagem.split()))
                copia.unlink()
            executar(args.referencia / "decoder", arquivo, rec)
            copia = pasta / "decoder_atual.pgm"
            executar(args.final / "decoder", arquivo, copia)
            exigir(sha256_arquivo(copia) == sha256_arquivo(rec), f"Decoders divergiram: {nome}")
            copia.unlink()
            executar(args.final / "avaliador", img, rec, arquivo, "--parametros", variante,
                     "--csv", pasta / "resultados.csv")
            medido = medir(origem, rec, arquivo)
            bits = int(stats["bits_depois"])
            exigir(medido["sse"] == int(stats["sse_depois"]) and (bits+7)//8 == medido["bytes"],
                   f"Predição divergiu do arquivo: {nome}, {variante}")
            if variante == "referencia":
                ref_psnr = medido["psnr"]
            if variante == "preenchimento":
                sse_fill, bits_fill = medido["sse"], bits
            if variante == "combinado":
                exigir(sse_fill == int(stats["sse_antes"]) and bits_fill == int(stats["bits_antes"]),
                       f"PASSARINHO recebeu uma seleção inicial divergente: {nome}")
                exigir(medido["sse"] <= sse_fill, f"PASSARINHO aumentou SSE: {nome}")
            if args.agy:
                agy_bin = args.agy / correspondencia[variante] / arquivo.name
                iguais_agy[variante] += sha256_arquivo(arquivo) == sha256_arquivo(agy_bin)
            registros.append({
                "imagem": nome, "variante": variante, "largura": origem[0], "altura": origem[1],
                "maxval": origem[2], **medido, "dentro_categoria_b": True, "bits_sem_padding": bits,
                "folga_bits": origem[0]*origem[1]-bits, "sse_previsto": int(stats["sse_depois"]),
                "delta_psnr_db": psnr_diferenca(medido["psnr"], ref_psnr),
                "tempo_encoder_s": tempo, "tempo_busca_cpu_s": float(stats["tempo_busca_cpu_s"]),
                "trocas_preenchimento": int(stats.get("trocas_preenchimento", stats.get("legado_fill", 0))),
                "trocas_raster_legado_ref": int(stats["legado_raster"]) if variante == "referencia" else "",
                "trocas_simples": int(stats["trocas_simples"]), "trocas_duplas": int(stats["trocas_duplas"]),
                "economias": int(stats.get("economias", 0)), "rodadas": int(stats["rodadas"]),
                "convergiu": int(stats["convergiu"]), "limite_atingido": int(stats.get("limite_atingido", 0)),
            })
    conferir_hashes(args.dados, entradas)
    conferir_hashes(args.saida / "referencia", oficiais)
    for nome, _, _ in variantes:
        linhas = [dict(r, bytes_check=r["bytes"], bpp_check=r["bpp"],
                       mse_check=r["mse"], psnr_check=r["psnr"])
                  for r in registros if r["variante"] == nome]
        validar_csv(args.saida / nome / "resultados.csv", linhas, "check")
    with (args.saida / "comparacao.csv").open("w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=list(registros[0]), lineterminator="\n")
        w.writeheader()
        w.writerows(registros)
    resumo = resumir(registros)
    if args.agy:
        resumo["agy_recalculado"] = {
            grupo: {"psnr_medio": sum(r["psnr"] for r in lista)/len(lista),
                    "sse_total": sum(r["sse"] for r in lista), "bytes_totais": sum(r["bytes"] for r in lista)}
            for grupo, lista in medidas_agy.items()
        }
        resumo["bitstreams_iguais_agy"] = iguais_agy
    texto = json.dumps(resumo, ensure_ascii=False, indent=2, allow_nan=False)
    (args.saida / "resumo.json").write_text(texto + "\n", encoding="utf-8")
    print(texto)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for argumento in ("referencia", "preenchimento", "final", "dados", "saida"):
        parser.add_argument(argumento, type=lambda p: Path(p).resolve())
    parser.add_argument("--agy", type=Path, help="Diretório opcional bench_4v com artefatos da auditoria")
    rodar(parser.parse_args())
