#!/usr/bin/env python3
"""Compara executáveis reais e audita métricas a partir dos PGMs."""
import argparse
import csv
import json
import math
import sys
from pathlib import Path

RAIZ = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(RAIZ / "scripts"))
from avaliar_passarinho import conferir_hashes, executar, exigir, ler_manifesto, medir, validar_csv
from avaliar_volante import ler_pgm_pixels, sha256_arquivo
from modos import contagens, ler_modos


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("referencia", type=Path)
    parser.add_argument("atual", type=Path)
    parser.add_argument("dados", type=Path)
    parser.add_argument("saida", type=Path)
    parser.add_argument("--somente-mapas", action="store_true")
    args = parser.parse_args()
    entradas = ler_manifesto(RAIZ / "experimentos/a0/entradas.sha256")
    exigir(len(entradas) == 39 and set(entradas) == {p.name for p in args.dados.glob("*.pgm")},
           "São necessários os 39 PGMs oficiais")
    conferir_hashes(args.dados, entradas)
    args.saida.mkdir()
    variantes = [("referencia", args.referencia, ("--passarinho",)),
                 ("mapas", args.atual, ("--passarinho", "--mapas"))]
    if not args.somente_mapas:
        variantes.extend((("misto", args.atual, ("--misto",)),
                          ("misto_sem_paletas", args.atual, ("--misto-sem-paletas",)),
                          ("misto_sem_planos", args.atual, ("--misto-sem-planos",))))
    registros = []
    for variante, build, flags in variantes:
        pasta = args.saida / variante
        pasta.mkdir()
        for nome in sorted(entradas):
            img = args.dados / nome
            arquivo = pasta / img.with_suffix(".bin").name
            rec = pasta / nome
            origem = ler_pgm_pixels(img)
            tempo, stdout = executar(build / "encoder", img, arquivo, "--estatisticas",
                                     *flags, capturar=True)
            stats = dict(item.split("=", 1) for item in stdout.split())
            executar(args.atual / "decoder", arquivo, rec)
            registro = medir(origem, rec, arquivo)
            bits = int(stats["bits_depois"])
            exigir(registro["sse"] == int(stats["sse_depois"]) and
                   (bits + 7) // 8 == registro["bytes"], f"Predição divergiu: {variante} {nome}")
            limite = stats.get("limite_inferior_sse")
            exigir(limite is None or 0 <= int(limite) <= registro["sse"],
                   f"Limite dual incompatível: {variante} {nome}")
            csv_oficial = pasta / "resultados.csv"
            executar(args.atual / "avaliador", img, rec, arquivo, "--parametros", variante,
                     "--csv", csv_oficial)
            lado, maxval, bits_lidos, lista_modos = ler_modos(arquivo)
            exigir((lado, lado, maxval, bits_lidos) == (*origem[:3], bits),
                   f"Leitura independente divergiu: {variante} {nome}")
            macros, quads = contagens(lista_modos)
            if variante in ("referencia", "mapas"):
                copia = pasta / "v4-antigo.pgm"
                executar(args.referencia / "decoder", arquivo, copia)
                exigir(sha256_arquivo(copia) == sha256_arquivo(rec),
                       f"Os decoders V4 divergiram em {nome}")
                copia.unlink()
            registros.append(dict(variante=variante, imagem=nome, **registro,
                                 largura=origem[0], altura=origem[1], maxval=origem[2],
                                 tempo_encoder_s=tempo, bits=bits,
                                 limite_inferior_sse=stats.get("limite_inferior_sse", ""),
                                 modos_8x8=json.dumps(macros, separators=(",", ":")),
                                 modos_4x4=json.dumps(quads, separators=(",", ":")),
                                 sha256_bitstream=sha256_arquivo(arquivo),
                                 sha256_reconstrucao=sha256_arquivo(rec)))
        validar_csv(pasta / "resultados.csv", [dict(imagem=r["imagem"], **{
            k + "_medido": r[k] for k in ("bytes", "bpp", "mse", "psnr")})
            for r in registros if r["variante"] == variante], "medido")
        print(variante, flush=True)
    conferir_hashes(args.dados, entradas)
    refs = {r["imagem"]: r for r in registros if r["variante"] == "referencia"}
    anterior = RAIZ / "experimentos/correcoes_volante/comparacao.csv"
    with anterior.open() as f:
        for r in csv.DictReader(f):
            if r["variante"] != "combinado":
                continue
            ref = refs[r["imagem"]]
            exigir((ref["bytes"], ref["sse"], ref["bits"]) ==
                   (int(r["bytes"]), int(r["sse"]), int(r["bits_sem_padding"])),
                   f"Referência divergiu do experimento anterior: {r['imagem']}")
    for linha in registros:
        ref = refs[linha["imagem"]]["psnr"]
        p = linha["psnr"]
        linha["delta_db"] = 0.0 if p == ref else p - ref
    with (args.saida / "comparacao.csv").open("w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=registros[0])
        w.writeheader()
        w.writerows(registros)
    resumo = {}
    comparaveis = {r["imagem"] for r in registros} - {
        r["imagem"] for r in registros if math.isinf(r["psnr"])}
    for variante, _, _ in variantes:
        linhas = [r for r in registros if r["variante"] == variante]
        psnrs = [r["psnr"] for r in linhas]
        finitos = [p for p in psnrs if math.isfinite(p)]
        maior_tempo = max(linhas, key=lambda r: r["tempo_encoder_s"])
        melhor = max(linhas, key=lambda r: r["delta_db"])
        pior = min(linhas, key=lambda r: r["delta_db"])
        duais = [r for r in linhas if r["limite_inferior_sse"] != ""]
        teto_psnr = [10 * math.log10(255**2 * r["largura"] * r["altura"] / limite)
                     if limite else math.inf for r in duais if r["imagem"] in comparaveis
                     for limite in [int(r["limite_inferior_sse"])]]
        resumo[variante] = dict(
            imagens=len(linhas), infinitos=len(linhas) - len(finitos),
            media="inf" if len(finitos) < len(linhas) else math.fsum(psnrs) / len(psnrs),
            media_finita=math.fsum(finitos) / len(finitos) if finitos else None,
            media_comparavel=math.fsum(r["psnr"] for r in linhas if r["imagem"] in comparaveis)
            / len(comparaveis) if comparaveis else None, n_comparavel=len(comparaveis),
            teto_1bpp=sum(r["bytes"] * 8 <= r["largura"] * r["altura"] for r in linhas),
            bpp_max=max(r["bpp"] for r in linhas), bytes_total=sum(r["bytes"] for r in linhas),
            sse_total=sum(r["sse"] for r in linhas),
            melhoras=sum(r["delta_db"] > 0 for r in linhas),
            empates=sum(r["delta_db"] == 0 for r in linhas),
            pioras=sum(r["delta_db"] < 0 for r in linhas),
            maior_ganho=[melhor["imagem"], str(melhor["delta_db"])],
            menor_ganho=[pior["imagem"], str(pior["delta_db"])],
            tempo_max_s=maior_tempo["tempo_encoder_s"], imagem_tempo_max=maior_tempo["imagem"],
            certificados_otimos=sum(r["sse"] == int(r["limite_inferior_sse"]) for r in duais),
            lacuna_sse_max=max((r["sse"] - int(r["limite_inferior_sse"]) for r in duais), default=None),
            psnr_comparavel_limite_superior=(
                None if not teto_psnr else "inf" if math.inf in teto_psnr else
                math.fsum(teto_psnr) / len(teto_psnr)),

        )
    (args.saida / "resumo.json").write_text(json.dumps(resumo, indent=2, allow_nan=False) + "\n")


if __name__ == "__main__":
    main()
