#!/usr/bin/env python3
"""Diagnóstico espacial, histogramas e verificação independente com Pillow."""
import argparse
import csv
import heapq
import json
from collections import Counter
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

from campos import inspecionar
import paineis


def erros(origem, reconstrucao):
    """Implementação independente da leitura PGM e medição no lote."""
    a = Image.open(origem).convert("L")
    b = Image.open(reconstrucao).convert("L")
    if a.size != b.size:
        raise ValueError("dimensões diferentes")
    w, h = a.size
    pixels_a, pixels_b = a.tobytes(), b.tobytes()
    diferencas = bytes(abs(x-y) for x, y in zip(pixels_a, pixels_b, strict=True))
    hist = Counter(diferencas)
    sse = sum(d * d * n for d, n in hist.items())
    return w, h, diferencas, dict(sse=sse, mse=sse / (w*h), pixels_diferentes=w*h-hist[0],
                                    erro_max=max(hist), histograma=dict(sorted(hist.items())))


def lancar_paineis(dados, artefatos, saida, melhor, imagens, fonte):
    import sys
    def leitor(caminho):
        return inspecionar(caminho)[:4]
    paineis.ler_modos = leitor
    paineis.CORES.update(borda="#e8e95f", residual="#b1e3eb", residual_ambtc="#e5a9e7")
    paineis.NOMES.update(borda="8x8 borda/faixa", residual="8x8 resíduo cosseno", residual_ambtc="8x8 AMBTC + resíduo")
    # O painel anterior espera dois subdiretórios com nomes específicos.
    argumentos = sys.argv
    try:
        sys.argv = [argumentos[0], str(dados), str(artefatos), str(saida),
                    "--variante", melhor, "--fonte", fonte, *imagens]
        paineis.main()
    finally:
        sys.argv = argumentos


def histograma(hists, saida, arquivo_fonte):
    w, h = 940, 450
    im = Image.new("RGB", (w, h), "#111925")
    d = ImageDraw.Draw(im)
    fonte = ImageFont.truetype(arquivo_fonte, 16)
    d.text((20, 14), "Histograma do erro absoluto | frequências de todos os 39 PGMs",
           font=ImageFont.truetype(arquivo_fonte, 22), fill="white")
    x0, y0, xmax, ymax = 72, 370, 900, 65
    d.line((x0, ymax, x0, y0, xmax, y0), fill="#8493a5", width=2)
    cores = ("#e4bb63", "#62cde3")
    import math
    escala = max(math.log10(1 + n) for hist in hists.values() for n in hist.values())
    for y in range(8):
        yp = round(y0 - (y0-ymax)*y/max(7, escala))
        d.line((x0, yp, xmax, yp), fill="#313d4c")
        d.text((27, yp-9), str(y), font=fonte, fill="white")
    for i, (nome, hist) in enumerate(hists.items()):
        pontos = [(x0 + (xmax-x0)*p/255, y0-(y0-ymax)*math.log10(1+hist[p])/max(7, escala))
                  for p in range(256)]
        d.line(pontos, fill=cores[i], width=2)
        d.text((600+145*i, 40), nome, font=fonte, fill=cores[i])
    for erro in (0, 64, 128, 192, 255):
        d.text((x0+(xmax-x0)*erro/255-10, 380), str(erro), font=fonte, fill="white")
    d.text((330, 416), "Erro absoluto em tons (eixo Y = log10(1 + frequência))", font=fonte, fill="white")
    im.save(saida, optimize=True)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("dados", type=Path)
    p.add_argument("lote_v5", type=Path)
    p.add_argument("lote_atual", type=Path)
    p.add_argument("melhor")
    p.add_argument("saida", type=Path)
    p.add_argument("--painel", type=Path, required=True, help="Diretório temporário para os links dos painéis")
    p.add_argument("--fonte", default="DejaVuSans.ttf")
    p.add_argument("--referencia", default="misto")
    a = p.parse_args()
    a.saida.mkdir(exist_ok=True)
    a.painel.mkdir()
    (a.painel / "referencia").symlink_to((a.lote_v5 / a.referencia).resolve(), target_is_directory=True)
    (a.painel / a.melhor).symlink_to((a.lote_atual / a.melhor).resolve(), target_is_directory=True)
    resumo, regiões, linhas_painel = [], [], []
    totais = {a.referencia: Counter(), a.melhor: Counter()}
    with (a.lote_v5 / "comparacao.csv").open() as f:
        csv_base = {r["imagem"]: r for r in csv.DictReader(f) if r["variante"] == a.referencia}
    with (a.lote_atual / "comparacao.csv").open() as f:
        csv_novo = {r["imagem"]: r for r in csv.DictReader(f) if r["variante"] == a.melhor}
    for nome, csv_lote in ((a.referencia, csv_base), (a.melhor, csv_novo)):
        pasta = a.painel / ("referencia" if nome == a.referencia else a.melhor)
        for img in sorted(a.dados.glob("*.pgm")):
            w, h, erro, medido = erros(img, pasta / img.name)
            binario = pasta / img.with_suffix(".bin").name
            registro = csv_lote[img.name]
            assert medido["sse"] == int(registro["sse"])
            resumo.append(dict(imagem=img.name, variante=nome, bytes=binario.stat().st_size,
                               **{k: v for k, v in medido.items() if k != "histograma"}))
            totais[nome].update(medido["histograma"])
            linhas_painel.append(dict(registro, variante="referencia" if nome == a.referencia else nome))
            custos = []
            _, _, _, modos, _ = inspecionar(binario, custos)
            sse_blocos = paineis.sse_blocos(erro, w)
            for indice in heapq.nlargest(8, range(len(sse_blocos)), key=sse_blocos.__getitem__):
                y, x = divmod(indice, w // 8)
                macro, quad = modos[indice]
                regiões.append(dict(imagem=img.name, variante=nome, x=8*x, y=8*y,
                                    sse=sse_blocos[indice], modo=macro, quadrantes=";".join(quad),
                                    bits=custos[indice]))
    for linhas, path in ((resumo, a.saida / "auditoria_pixels.csv"), (regiões, a.saida / "regioes.csv"),
                         (linhas_painel, a.painel / "comparacao.csv")):
        with path.open("w", newline="") as f:
            writer = csv.DictWriter(f, fieldnames=linhas[0], lineterminator="\n")
            writer.writeheader()
            writer.writerows(linhas)
    (a.saida / "histograma.json").write_text(json.dumps(totais, indent=2) + "\n")
    histograma(totais, a.saida / "histograma.png", a.fonte)
    lancar_paineis(a.dados, a.painel, a.saida, a.melhor,
                   ["4.2.03.pgm", "5.1.10.pgm", "5.2.10.pgm", "house.pgm", "ruler.512.pgm", "gray21.512.pgm"], a.fonte)


if __name__ == "__main__":
    main()
