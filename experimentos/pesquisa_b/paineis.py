#!/usr/bin/env python3
"""Painéis para inspeção. Usa Pillow apenas para os PNGs de pesquisa."""
import argparse
import csv
import math
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

from modos import ler_modos
from rodar import ler_pgm_pixels

CORES = {
    "uniforme": "#e4bb63", "interpolado": "#64aadb", "completo": "#497dc3",
    "const": "#df9762", "ambtc": "#3cbca3", "hibrido": "#9dcf6b",
    "paleta16": "#6c79ee", "paleta64": "#4bd3e2", "quatro": "#bf84d9", "tres": "#8657be", "plano4": "#c14563", "plano8": "#f17393",
}
NOMES = {
    "uniforme": "8x8 uniforme", "interpolado": "8x8 interpolado", "completo": "8x8 completo",
    "const": "4x4 uniforme", "ambtc": "4x4 AMBTC", "hibrido": "4x4 híbrido",
    "paleta16": "8x8 paleta reduzida", "paleta64": "8x8 paleta completa",
    "quatro": "4x4 quatro tons", "tres": "4x4 três tons", "plano4": "4x4 plano", "plano8": "8x8 plano",
}


def mapa_modos(lado, modos):
    imagem = Image.new("RGB", (lado, lado))
    d = ImageDraw.Draw(imagem)
    for i, (macro, quads) in enumerate(modos):
        y, x = divmod(i, lado // 8)
        x, y = x * 8, y * 8
        if quads:
            for q, modo in enumerate(quads):
                xx, yy = x + q % 2 * 4, y + q // 2 * 4
                d.rectangle((xx, yy, xx + 3, yy + 3), fill=CORES[modo])
        else:
            d.rectangle((x, y, x + 7, y + 7), fill=CORES[macro])
    return imagem


def sse_blocos(erro, lado):
    return [sum(erro[(y + j) * lado + x + i] ** 2 for j in range(8) for i in range(8))
            for y in range(0, lado, 8) for x in range(0, lado, 8)]


def mapa_calor(valores, largura, maximo):
    mapa = Image.new("RGB", (largura, largura))
    fatores = [v / max(1, maximo) for v in valores]
    mapa.putdata([(round(255 * f**0.55), round(223 * f), round(89 * f**2)) for f in fatores])
    return mapa


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("dados", type=Path)
    p.add_argument("lote", type=Path)
    p.add_argument("saida", type=Path)
    p.add_argument("--variante", default="misto")
    p.add_argument("--fonte", help="Nome ou caminho de uma fonte TrueType")
    p.add_argument("imagens", nargs="+")
    a = p.parse_intermixed_args()
    a.saida.mkdir(exist_ok=True)
    with (a.lote / "comparacao.csv").open() as f:
        linhas = {(r["variante"], r["imagem"]): r for r in csv.DictReader(f)}
    for nome in a.imagens:
        lado, _, _, original = ler_pgm_pixels(a.dados / nome)
        pgm = Image.frombytes("L", (lado, lado), original)
        dados = []
        for var in ("referencia", a.variante):
            pasta = a.lote / var
            _, _, _, rec = ler_pgm_pixels(pasta / nome)
            _, _, _, modos = ler_modos(pasta / Path(nome).with_suffix(".bin"))
            erro = [abs(x - y) for x, y in zip(original, rec)]
            dados.append((rec, erro, sse_blocos(erro, lado), modos))
        max_erro = max(max(r[1]) for r in dados)
        max_sse = max(max(r[2]) for r in dados)
        margem, linha, col = 24, lado + 62, lado + 16
        painel = Image.new("RGB", (5 * col + margem, 2 * linha + 123), "#111925")
        d = ImageDraw.Draw(painel)
        texto = ImageFont.truetype(a.fonte, 16) if a.fonte else ImageFont.load_default(size=16)
        titulo_painel = ImageFont.truetype(a.fonte, 20) if a.fonte else ImageFont.load_default(size=20)
        d.text((margem, 13), f"{nome}  |  VOLANTE de referência e VOLANTE experimental",
               fill="white", font=titulo_painel)
        for i, ((rec, erro, sse, modos), var) in enumerate(zip(dados, ("referencia", a.variante))):
            y = 48 + i * linha
            r = linhas[var, nome]
            psnr = float(r["psnr"])
            psnr_texto = f"{psnr:.3f} dB" if math.isfinite(psnr) else "inf (SSE = 0)"
            d.text((margem, y), f"{var}  |  {psnr_texto}  |  {float(r['bpp']):.6f} bpp",
                   fill="white", font=texto)
            titulos = ("Original", "Reconstrução", f"Erro absoluto [0, {max_erro}]",
                       f"SSE 8x8 [0, {max_sse}]", "Modos do bitstream")
            mapas = (pgm, Image.frombytes("L", (lado, lado), rec),
                     mapa_calor(erro, lado, max_erro), mapa_calor(sse, lado // 8, max_sse),
                     mapa_modos(lado, modos))
            for j, (titulo, mapa) in enumerate(zip(titulos, mapas)):
                x = margem + j * col
                d.text((x, y + 21), titulo, fill="#c2d1e6", font=texto)
                painel.paste(mapa.resize((lado, lado), Image.Resampling.NEAREST), (x, y + 41))
        for i, (modo, cor) in enumerate(CORES.items()):
            x = margem + (i % 5) * col
            y = 40 + 2 * linha + (i // 5) * 23
            d.rectangle((x, y, x + 12, y + 12), fill=cor)
            d.text((x + 19, y - 2), NOMES[modo], fill="white", font=texto)
        painel.save(a.saida / Path(nome).with_suffix(".png").name, optimize=True)


if __name__ == "__main__":
    main()
