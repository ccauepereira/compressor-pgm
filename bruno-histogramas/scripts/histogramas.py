#!/usr/bin/env python3
"""Histogramas de intensidade das 3 versoes de cada imagem PGM.

Versoes comparadas (mesmo nome de arquivo nas tres pastas):
  original       PGM original (dados/oficiais)                  "so o PGM"
  ambtc          reconstrucao Categoria A (AMBTC 4x4, A2, 2 bpp)  "PGM com AMBTC"
  ambtc_volante  reconstrucao Categoria B (VOLANTE, 1 bpp)        "PGM com AMBTC e VOLANTE"

Uso (da raiz do repositorio):
  python3 scripts/histogramas.py
  python3 scripts/histogramas.py --original dados/oficiais/imagens_pgm --destaque house.pgm

Se a pasta dos originais nao existir, o script gera tudo para as versoes
disponiveis e avisa. Requer numpy e matplotlib (pip install numpy matplotlib).
"""

import argparse
import csv
import math
import os
import sys

import numpy as np

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402

CURTO = {"original": "Só o PGM", "ambtc": "AMBTC (Cat. A)", "ambtc_volante": "AMBTC + VOLANTE (Cat. B)"}
VERSOES = [
    ("original", "Só o PGM (original)", "#257de0"),
    ("ambtc", "PGM + AMBTC (Cat. A, 2 bpp)", "#f47230"),
    ("ambtc_volante", "PGM + AMBTC + VOLANTE (Cat. B, 1 bpp)", "#00a888"),
]
TEXTO = "#191919"
TEXTO2 = "#666666"
GRADE = "#e6e6e6"


def ler_pgm(caminho):
    """Le PGM P2 ou P5 (1 byte por pixel). Devolve (matriz uint8 HxW, maxval)."""
    with open(caminho, "rb") as f:
        dados = f.read()
    pos = 0
    campos = []

    def proximo_token():
        nonlocal pos
        while pos < len(dados):
            c = dados[pos:pos + 1]
            if c == b"#":
                while pos < len(dados) and dados[pos:pos + 1] not in (b"\n", b"\r"):
                    pos += 1
            elif c.isspace():
                pos += 1
            else:
                break
        ini = pos
        while pos < len(dados) and not dados[pos:pos + 1].isspace() and dados[pos:pos + 1] != b"#":
            pos += 1
        return dados[ini:pos]

    for _ in range(4):
        campos.append(proximo_token())
    tipo = campos[0]
    larg, alt, maxval = int(campos[1]), int(campos[2]), int(campos[3])
    n = larg * alt
    if tipo == b"P5":
        pos += 1  # um unico separador depois do maxval
        pix = np.frombuffer(dados, dtype=np.uint8, count=n, offset=pos)
    elif tipo == b"P2":
        pix = np.array([int(proximo_token()) for _ in range(n)], dtype=np.uint8)
    else:
        raise ValueError(f"{caminho}: assinatura {tipo!r} nao suportada")
    return pix.reshape(alt, larg).copy(), maxval


def entropia(hist):
    p = hist[hist > 0] / hist.sum()
    return float(-(p * np.log2(p)).sum())


def frac_blocos_uniformes(img, lado):
    h, w = img.shape
    if h % lado or w % lado:
        return float("nan")
    b = img.reshape(h // lado, lado, w // lado, lado).swapaxes(1, 2).reshape(-1, lado * lado)
    return float((b.max(axis=1) == b.min(axis=1)).mean())


def frac_blocos_ate_2_tons(img, lado):
    """Fracao de blocos lado x lado com no maximo 2 valores distintos."""
    h, w = img.shape
    b = np.sort(img.reshape(h // lado, lado, w // lado, lado).swapaxes(1, 2).reshape(-1, lado * lado), axis=1)
    distintos = 1 + (np.diff(b.astype(np.int16), axis=1) != 0).sum(axis=1)
    return float((distintos <= 2).mean())


def achar_originais(arg):
    candidatos = [arg] if arg else ["dados/oficiais/imagens_pgm", "dados/oficiais"]
    for c in candidatos:
        if c and os.path.isdir(c) and any(x.lower().endswith(".pgm") for x in os.listdir(c)):
            return c
    return None


def eixo_hist(ax, hist, cor, titulo, sub=None, ymax=None):
    x = np.arange(256)
    ax.bar(x, hist, width=1.0, color=cor, linewidth=0)
    ax.set_xlim(-1, 256)
    if ymax:
        ax.set_ylim(0, ymax)
    ax.set_title(titulo, loc="left", fontsize=10, color=TEXTO)
    if sub:
        ax.text(1.0, 1.02, sub, transform=ax.transAxes, ha="right", va="bottom", fontsize=8, color=TEXTO2)
    ax.grid(axis="y", color=GRADE, linewidth=0.6)
    ax.set_axisbelow(True)
    for lado in ("top", "right"):
        ax.spines[lado].set_visible(False)
    for lado in ("left", "bottom"):
        ax.spines[lado].set_color("#b3b3b3")
    ax.tick_params(colors=TEXTO2, labelsize=8)
    ax.set_xticks([0, 32, 64, 96, 128, 160, 192, 224, 255])


def eixo_vazio(ax, titulo, msg):
    ax.set_title(titulo, loc="left", fontsize=10, color=TEXTO)
    ax.text(0.5, 0.5, msg, transform=ax.transAxes, ha="center", va="center", fontsize=9, color=TEXTO2)
    ax.set_xticks([])
    ax.set_yticks([])
    for s in ax.spines.values():
        s.set_color(GRADE)


def figura_versoes(hists, titulo, legenda_sub, caminho, msg_falta):
    fig, eixos = plt.subplots(3, 1, figsize=(9, 8), sharex=True)
    ymax = max((h.max() for h in hists.values() if h is not None), default=1) * 1.05
    for ax, (chave, rotulo, cor) in zip(eixos, VERSOES):
        h = hists.get(chave)
        if h is None:
            eixo_vazio(ax, rotulo, msg_falta)
        else:
            eixo_hist(ax, h, cor, rotulo, legenda_sub(chave, h), ymax)
            ax.set_ylabel("pixels", fontsize=8, color=TEXTO2)
    eixos[-1].set_xlabel("intensidade (0 = preto, 255 = branco)", fontsize=9, color=TEXTO2)
    fig.suptitle(titulo, x=0.06, ha="left", fontsize=12, color=TEXTO)
    fig.tight_layout()
    fig.savefig(caminho, dpi=110)
    plt.close(fig)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--original", help="pasta dos PGMs originais (padrao: dados/oficiais/imagens_pgm ou dados/oficiais)")
    ap.add_argument("--ambtc", default="resultados/categoria_a/reconstruidas")
    ap.add_argument("--volante", default="resultados/categoria_b/reconstruidas")
    ap.add_argument("--saida", default="resultados/histogramas")
    ap.add_argument("--destaque", default="house.pgm", help="imagem do painel comparativo")
    args = ap.parse_args()

    pastas = {"original": achar_originais(args.original), "ambtc": args.ambtc, "ambtc_volante": args.volante}
    for k in ("ambtc", "ambtc_volante"):
        if not os.path.isdir(pastas[k]):
            sys.exit(f"pasta nao encontrada: {pastas[k]}")
    if pastas["original"] is None:
        print("AVISO: PGMs originais nao encontrados (dados/oficiais). Gerando so AMBTC e AMBTC+VOLANTE.")

    nomes = sorted(set(os.listdir(pastas["ambtc"])) & set(os.listdir(pastas["ambtc_volante"])))
    nomes = [n for n in nomes if n.lower().endswith(".pgm")]
    if pastas["original"]:
        orig = set(os.listdir(pastas["original"]))
        faltam = [n for n in nomes if n not in orig]
        if faltam:
            print(f"AVISO: {len(faltam)} originais ausentes: {', '.join(faltam)}")

    os.makedirs(os.path.join(args.saida, "por_imagem"), exist_ok=True)
    os.makedirs(os.path.join(args.saida, "csv"), exist_ok=True)

    hist = {k: {} for k, _, _ in VERSOES}
    erros = {"original-ambtc": {}, "original-ambtc_volante": {}, "ambtc-ambtc_volante": {}}
    estat = []

    for nome in nomes:
        imgs = {}
        for chave, _, _ in VERSOES:
            pasta = pastas[chave]
            cam = os.path.join(pasta, nome) if pasta else None
            if cam and os.path.isfile(cam):
                imgs[chave] = ler_pgm(cam)
        for chave, (img, mv) in imgs.items():
            h = np.bincount(img.ravel(), minlength=256).astype(np.int64)
            hist[chave][nome] = h
            lin = {
                "imagem": nome, "versao": chave, "largura": img.shape[1], "altura": img.shape[0],
                "maxval": mv, "min": int(img.min()), "max": int(img.max()),
                "media": round(float(img.mean()), 4), "desvio": round(float(img.std()), 4),
                "niveis_usados": int((h > 0).sum()), "entropia_bits": round(entropia(h), 4),
                "blocos4_uniformes": round(frac_blocos_uniformes(img, 4), 4),
                "blocos4_ate_2_tons": round(frac_blocos_ate_2_tons(img, 4), 4),
                "blocos8_uniformes": round(frac_blocos_uniformes(img, 8), 4),
                "mse_vs_original": "",
            }
            if "original" in imgs and chave != "original":
                d = imgs["original"][0].astype(np.int32) - img.astype(np.int32)
                lin["mse_vs_original"] = round(float((d * d).mean()), 4)
            estat.append(lin)
        for par in erros:
            a, b = par.split("-", 1)
            if a in imgs and b in imgs:
                d = imgs[a][0].astype(np.int32) - imgs[b][0].astype(np.int32)
                erros[par][nome] = np.bincount((d + 255).ravel(), minlength=511).astype(np.int64)

        hs = {k: hist[k].get(nome) for k, _, _ in VERSOES}

        def sub(chave, h, nome=nome):
            return f"{int((h > 0).sum())} níveis · entropia {entropia(h):.2f} bits/pixel"

        figura_versoes(hs, f"Histograma de {nome}: as 3 versões", sub,
                       os.path.join(args.saida, "por_imagem", nome.replace(".pgm", ".png")),
                       "original não encontrado (dados/oficiais)")

    # CSVs de contagem (uma coluna por imagem + total)
    for chave, _, _ in VERSOES:
        if not hist[chave]:
            continue
        cols = [n for n in nomes if n in hist[chave]]
        with open(os.path.join(args.saida, "csv", f"hist_{chave}.csv"), "w", newline="") as f:
            w = csv.writer(f)
            w.writerow(["valor"] + cols + ["total"])
            for v in range(256):
                linha = [int(hist[chave][n][v]) for n in cols]
                w.writerow([v] + linha + [sum(linha)])
    for par, dic in erros.items():
        if not dic:
            continue
        cols = [n for n in nomes if n in dic]
        with open(os.path.join(args.saida, "csv", f"diferenca_{par.replace('-', '_menos_')}.csv"), "w", newline="") as f:
            w = csv.writer(f)
            w.writerow(["diferenca"] + cols + ["total"])
            for i in range(511):
                linha = [int(dic[n][i]) for n in cols]
                if any(linha):
                    w.writerow([i - 255] + linha + [sum(linha)])
    with open(os.path.join(args.saida, "estatisticas.csv"), "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(estat[0].keys()))
        w.writeheader()
        w.writerows(estat)

    # Um histograma por versao (soma das imagens) = "as 3 imagens"
    totais = {k: (sum(hist[k].values()) if hist[k] else None) for k, _, _ in VERSOES}
    for chave, rotulo, cor in VERSOES:
        if totais[chave] is None:
            continue
        fig, ax = plt.subplots(figsize=(9, 3.6))
        h = totais[chave]
        eixo_hist(ax, h, cor, f"{rotulo}: soma das {len(hist[chave])} imagens",
                  f"{int((h > 0).sum())} níveis · entropia {entropia(h):.2f} bits/pixel")
        ax.set_xlabel("intensidade (0 = preto, 255 = branco)", fontsize=9, color=TEXTO2)
        ax.set_ylabel("pixels", fontsize=8, color=TEXTO2)
        fig.tight_layout()
        fig.savefig(os.path.join(args.saida, f"hist_{chave}.png"), dpi=110)
        plt.close(fig)

    # Painel comparativo: destaque | soma das imagens | diferencas
    fig, eixos = plt.subplots(3, 3, figsize=(16, 9), gridspec_kw={"width_ratios": [1, 1, 1]})
    dest = args.destaque if args.destaque in nomes else nomes[0]
    for i, (chave, rotulo, cor) in enumerate(VERSOES):
        for j, (h, alvo) in enumerate(((hist[chave].get(dest), dest), (totais[chave], f"{len(nomes)} imagens"))):
            ax = eixos[i, j]
            if h is None:
                eixo_vazio(ax, f"{CURTO[chave]} · {alvo}", "original não encontrado\n(coloque os PGMs em dados/oficiais)")
            else:
                eixo_hist(ax, h, cor, f"{CURTO[chave]} · {alvo}",
                          f"{int((h > 0).sum())} níveis · H={entropia(h):.2f}")
    ordem = [("original-ambtc", "Erro: original − AMBTC", "#f47230"),
             ("original-ambtc_volante", "Erro: original − AMBTC+VOLANTE", "#00a888"),
             ("ambtc-ambtc_volante", "VOLANTE: AMBTC − AMBTC+VOLANTE", "#6a4ce2")]
    for i, (par, rot, cor) in enumerate(ordem):
        ax = eixos[i, 2]
        if not erros[par]:
            eixo_vazio(ax, rot, "precisa dos originais")
            continue
        h = sum(erros[par].values())
        x = np.arange(-255, 256)
        lim = 40
        m = (x >= -lim) & (x <= lim)
        ax.bar(x[m], h[m], width=1.0, color=cor, linewidth=0)
        fora = h[~m].sum() / h.sum()
        ax.set_title(f"{rot}", loc="left", fontsize=10, color=TEXTO)
        ax.text(1.0, 1.02, f"|d|>{lim}: {fora:.2%} dos pixels", transform=ax.transAxes, ha="right",
                va="bottom", fontsize=8, color=TEXTO2)
        ax.grid(axis="y", color=GRADE, linewidth=0.6)
        ax.set_axisbelow(True)
        for s in ("top", "right"):
            ax.spines[s].set_visible(False)
        ax.tick_params(colors=TEXTO2, labelsize=8)
        ax.set_xlim(-lim - 1, lim + 1)
    for j in range(2):
        eixos[2, j].set_xlabel("intensidade", fontsize=9, color=TEXTO2)
    eixos[2, 2].set_xlabel("diferença de intensidade por pixel", fontsize=9, color=TEXTO2)
    fig.suptitle(f"Histogramas: só o PGM × PGM com AMBTC × PGM com AMBTC e VOLANTE  (destaque: {dest})",
                 x=0.02, ha="left", fontsize=13, color=TEXTO)
    fig.tight_layout()
    fig.savefig(os.path.join(args.saida, "painel_comparativo.png"), dpi=100)
    plt.close(fig)

    print(f"{len(nomes)} imagens processadas; saida em {args.saida}/")
    print("originais:", pastas["original"] or "NAO ENCONTRADOS")


if __name__ == "__main__":
    main()
