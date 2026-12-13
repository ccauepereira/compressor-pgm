#!/usr/bin/env python3
"""Compara PASSARINHO com a referência e confere os artefatos publicados."""

import argparse
import csv
import json
import math
import os
import subprocess
from pathlib import Path
from time import perf_counter

from avaliar_volante import ler_pgm_pixels, sha256_arquivo

RAIZ = Path(__file__).resolve().parents[1]


def ler_manifesto(caminho):
    linhas = [linha.split(maxsplit=1) for linha in caminho.read_text().splitlines() if linha.strip()]
    regras = {nome: digest for digest, nome in linhas}
    exigir(len(linhas) == len(regras), f"Nomes repetidos no manifesto {caminho}")
    return regras


def exigir(condicao, mensagem):
    if not condicao:
        raise ValueError(mensagem)


def conferir_hashes(pasta, manifesto):
    for nome, digest in manifesto.items():
        exigir(sha256_arquivo(pasta / nome) == digest, f"SHA-256 divergente: {nome}")


def executar(programa, *argumentos, capturar=False):
    inicio = perf_counter()
    processo = subprocess.run(
        [str(programa), *map(str, argumentos)], check=True, text=True,
        stdout=subprocess.PIPE if capturar else subprocess.DEVNULL,
        env={**os.environ, "LC_ALL": "C"},
    )
    return perf_counter() - inicio, processo.stdout


def medir(origem, reconstruida, comprimido):
    w, h, maxval, original = origem
    wr, hr, mvr, rec = ler_pgm_pixels(reconstruida)
    n = w * h
    exigir((w, h, maxval) == (wr, hr, mvr) and len(rec) == len(original) == n,
           f"Dimensões, maxval ou raster divergente: {reconstruida.name}")
    sse = sum((a - b)**2 for a, b in zip(original, rec))
    tamanho = comprimido.stat().st_size
    exigir(tamanho * 8 <= n, f"Bitstream acima de 1 bpp: {comprimido.name}")
    return dict(bytes=tamanho, bpp=tamanho*8/n, sse=sse, mse=sse/n,
                psnr=math.inf if sse == 0 else 10 * math.log10(255**2 * n / sse))


def validar_csv(caminho, linhas, sufixo):
    with caminho.open(newline="") as f:
        linhas_avaliador = list(csv.DictReader(f))
    linhas_csv = {l["imagem"]: l for l in linhas_avaliador}
    exigir(len(linhas_avaliador) == len(linhas_csv) == len(linhas),
           f"Contagem divergente em {caminho}")
    for l in linhas:
        csv_l = linhas_csv[l["imagem"]]
        exigir(int(csv_l["bytes"]) == l[f"bytes_{sufixo}"], f"Bytes divergentes em {caminho}")
        # O avaliador grava MSE com 4 casas e bpp/PSNR com 6.
        for campo, tolerancia in (("bpp", 5.1e-7), ("mse", 5.1e-5), ("psnr", 5.1e-7)):
            exigir(math.isclose(float(csv_l[campo]), l[f"{campo}_{sufixo}"],
                                rel_tol=0, abs_tol=tolerancia),
                   f"Avaliador divergiu em {l['imagem']}: {campo} {sufixo}")


def comparar(args):
    entradas = ler_manifesto(RAIZ / "experimentos/a0/entradas.sha256")
    oficiais = ler_manifesto(RAIZ / "resultados/categoria_b/artefatos_v1_m01.sha256")
    nomes = sorted(p.name for p in args.dados.glob("*.pgm"))
    exigir(len(nomes) == 39 and set(nomes) == entradas.keys(), "Esperadas as 39 entradas do manifesto")
    conferir_hashes(args.dados, entradas)
    referencia = args.saida / "referencia"
    passarinho = args.saida / "passarinho"
    args.saida.mkdir()
    for rodada in (referencia, passarinho):
        for pasta in ("bitstreams", "reconstruidas"):
            (rodada / pasta).mkdir(parents=True)

    linhas = []
    for nome in nomes:
        img = args.dados / nome
        origem = ler_pgm_pixels(img)
        bin_ref = referencia / "bitstreams" / f"{img.stem}.bin"
        bin_novo = passarinho / "bitstreams" / bin_ref.name
        ref_rec = referencia / "reconstruidas" / nome
        novo_rec = passarinho / "reconstruidas" / nome
        bin_checagem = referencia / f"{img.stem}.instrumentado.bin"
        tempo_ref, _ = executar(args.base / "encoder", img, bin_ref)
        _, relato_ref = executar(args.novo / "encoder", img, bin_checagem, "--estatisticas", capturar=True)
        exigir(sha256_arquivo(bin_ref) == sha256_arquivo(bin_checagem), f"Referência mudou: {nome}")
        bin_checagem.unlink()
        tempo_novo, relato_novo = executar(args.novo / "encoder", img, bin_novo,
                                           "--passarinho", "--estatisticas", capturar=True)
        executar(args.base / "decoder", bin_ref, ref_rec)
        executar(args.novo / "decoder", bin_novo, novo_rec)
        rec_checagem = passarinho / f"{img.stem}.decoder-antigo.pgm"
        executar(args.base / "decoder", bin_novo, rec_checagem)
        exigir(sha256_arquivo(rec_checagem) == sha256_arquivo(novo_rec),
               f"Reconstrução incompatível com o decoder de referência: {nome}")
        rec_checagem.unlink()

        for modo, rec, arquivo, pasta in (
            ("volante", ref_rec, bin_ref, referencia),
            ("passarinho", novo_rec, bin_novo, passarinho),
        ):
            executar(args.novo / "avaliador", img, rec, arquivo,
                     "--parametros", modo, "--csv", pasta / "resultados.csv")

        ref = medir(origem, ref_rec, bin_ref)
        novo = medir(origem, novo_rec, bin_novo)
        estat_ref = dict(campo.split("=") for campo in relato_ref.split())
        estat = dict(campo.split("=") for campo in relato_novo.split())
        exigir(int(estat["sse_antes"]) == int(estat_ref["sse_depois"]) == ref["sse"] and
               int(estat["sse_depois"]) == novo["sse"] <= ref["sse"], f"SSE previsto divergiu: {nome}")
        bits_antes = int(estat["bits_antes"])
        bits_depois = int(estat["bits_depois"])
        exigir(bits_antes == int(estat_ref["bits_depois"]) and
               (bits_antes+7)//8 == ref["bytes"] and (bits_depois+7)//8 == novo["bytes"],
               f"Contagem de bits divergiu: {nome}")

        linhas.append(dict(
            imagem=nome, largura=origem[0], altura=origem[1], maxval=origem[2],
            **{f"{k}_ref": v for k, v in ref.items()}, **{f"{k}_passarinho": v for k, v in novo.items()},
            delta_psnr_db=0.0 if novo["sse"] == ref["sse"] else novo["psnr"]-ref["psnr"],
            dentro_categoria_b_ref=True, dentro_categoria_b_passarinho=True,
            sse_previsto_ref=int(estat_ref["sse_depois"]), sse_previsto_passarinho=int(estat["sse_depois"]),
            bits_ref=bits_antes, bits_passarinho=bits_depois,
            trocas_simples=int(estat["trocas_simples"]), trocas_duplas=int(estat["trocas_duplas"]),
            rodadas=int(estat["rodadas"]), convergiu=bool(int(estat["convergiu"])),
            tempo_encoder_ref_s=tempo_ref, tempo_encoder_passarinho_s=tempo_novo,
            tempo_busca_cpu_s=float(estat["tempo_busca_cpu_s"]),
        ))

    exigir(len(oficiais) == 78, "Esperados 78 hashes no manifesto de artefatos")
    conferir_hashes(referencia, oficiais)
    conferir_hashes(args.dados, entradas)
    validar_csv(referencia / "resultados.csv", linhas, "ref")
    validar_csv(passarinho / "resultados.csv", linhas, "passarinho")
    with (args.saida / "comparacao.csv").open("w", newline="", encoding="utf-8") as f:
        csv_saida = csv.DictWriter(f, fieldnames=linhas[0].keys(), lineterminator="\n")
        csv_saida.writeheader()
        csv_saida.writerows(linhas)

    extremos = {}
    for chave in ("tempo_encoder_ref_s", "tempo_encoder_passarinho_s",
                  "tempo_busca_cpu_s", "delta_psnr_db"):
        maior = max(linhas, key=lambda l: l[chave])
        valor = maior[chave]
        extremos[chave] = {"imagem": maior["imagem"], chave: valor if math.isfinite(valor) else "inf"}

    chaves_psnr = ("psnr_ref", "psnr_passarinho")
    medias = {k: sum(l[k] for l in linhas) / len(linhas) for k in chaves_psnr}
    resumo = dict(
        imagens=len(linhas), melhoras=sum(l["sse_passarinho"] < l["sse_ref"] for l in linhas),
        empates=sum(l["sse_passarinho"] == l["sse_ref"] for l in linhas),
        pioras=sum(l["sse_passarinho"] > l["sse_ref"] for l in linhas),
        convergencias=sum(l["convergiu"] for l in linhas),
        rodadas_maximas=max(l["rodadas"] for l in linhas),
        **{f"media_{k}": v if math.isfinite(v) else "inf" for k, v in medias.items()},
        **{k: sum(l[k] for l in linhas) for k in
           ("bytes_ref", "bytes_passarinho", "sse_ref", "sse_passarinho", "trocas_simples", "trocas_duplas")},
        **{k: max(l[k] for l in linhas) for k in ("bpp_ref", "bpp_passarinho")},
        **extremos,
    )
    texto = json.dumps(resumo, ensure_ascii=False, indent=2, allow_nan=False)
    (args.saida / "resumo.json").write_text(texto + "\n", encoding="utf-8")
    print(texto)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for nome in ("base", "novo", "dados", "saida"):
        parser.add_argument(nome, type=lambda p: Path(p).resolve())
    comparar(parser.parse_args())
