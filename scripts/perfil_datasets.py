#!/usr/bin/env python3
"""Perfil exploratorio dos datasets PGM (blocos 4x4 e residuos de predicao).

Uso:
    python3 scripts/perfil_datasets.py <dir_dados> <dir_saida> [dir_downloads]

Quando <dir_downloads> e informado, tambem confere byte a byte os PGMs locais
contra os ZIPs originais presentes nesse diretorio.
"""

import csv
import math
import statistics
import sys
from collections import Counter
from pathlib import Path
from zipfile import ZipFile

LIMIARES = (0, 1, 2, 4, 8, 16, 32, 64)
ESPACOS = b" \t\r\n\v\f"


def ler_p5(caminho):
    dados = caminho.read_bytes()
    pos = 0
    comentarios = 0
    tokens = []
    for _ in range(4):
        while pos < len(dados):
            if dados[pos] in ESPACOS:
                pos += 1
            elif dados[pos] == 35:
                comentarios += 1
                while pos < len(dados) and dados[pos] not in b"\r\n":
                    pos += 1
            else:
                break
        inicio = pos
        while pos < len(dados) and dados[pos] not in ESPACOS + b"#":
            pos += 1
        tokens.append(dados[inicio:pos])
    formato, largura, altura, maxval = tokens
    w, h, m = map(int, (largura, altura, maxval))
    assert formato == b"P5" and 0 < m <= 255 and w > 0 and h > 0, caminho
    assert dados[pos:pos + 1] and dados[pos] in ESPACOS, caminho
    pos += 1
    raster = dados[pos:pos + w * h]
    sobra = dados[pos + w * h:]
    assert len(raster) == w * h and sobra in (b"", b"\n") and max(raster) <= m, caminho
    return w, h, m, raster, comentarios, len(sobra)


def medir(caminho):
    w, h, m, raster, comentarios, sobra = ler_p5(caminho)
    assert w % 4 == h % 4 == 0, caminho
    n = w * h
    hist_pixel = Counter(raster)
    media = sum(x * c for x, c in hist_pixel.items()) / n
    variancia = math.fsum((x - media) ** 2 * c for x, c in hist_pixel.items()) / n
    amplitudes = Counter()
    for y in range(0, h, 4):
        for x in range(0, w, 4):
            bloco = raster[y * w + x:y * w + x + 4]
            for dy in (1, 2, 3):
                i = (y + dy) * w + x
                bloco += raster[i:i + 4]
            amplitudes[max(bloco) - min(bloco)] += 1
    dif = 0
    residuos = Counter()
    for y in range(h):
        for x in range(w):
            i = y * w + x
            p = raster[i]
            if x:
                dif += abs(p - raster[i - 1])
            if y:
                dif += abs(p - raster[i - w])
            if x and y:
                pred = (raster[i - 1] + raster[i - w]) // 2
            elif x:
                pred = raster[i - 1]
            elif y:
                pred = raster[i - w]
            else:
                pred = 0
            residuos[p - pred] += 1
    nb = n // 16
    pares = h * (w - 1) + w * (h - 1)
    assert sum(amplitudes.values()) == nb and sum(residuos.values()) == n
    medidas = dict(
        imagem=caminho.name,
        formato="P5",
        largura=w,
        altura=h,
        maxval=m,
        minimo=min(hist_pixel),
        maximo=max(hist_pixel),
        media=media,
        variancia_populacional=variancia,
        pixels=n,
        blocos=nb,
        comentarios=comentarios,
        lf_final=sobra,
        variacao_vizinhos=dif / pares,
        entropia_residuos=math.fsum(-c / n * math.log2(c / n) for c in residuos.values()),
        frac_residuo_zero=residuos[0] / n,
        frac_residuo_abs_le_2=sum(residuos[i] for i in range(-2, 3)) / n,
    )
    medidas.update({f"frac_amp_le_{t}": sum(amplitudes[i] for i in range(t + 1)) / nb for t in LIMIARES})
    return medidas, amplitudes, residuos


def escrever(path, campos, linhas):
    with path.open("w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(campos)
        w.writerows(linhas)


def verificar_zip(zip_path, arquivos):
    with ZipFile(zip_path) as z:
        membros = [m for m in z.infolist() if m.filename.lower().endswith(".pgm")]
        por_nome = {Path(m.filename).name: m for m in membros}
        assert len(por_nome) == len(membros) == len(arquivos)
        for p in arquivos:
            assert z.read(por_nome[p.name]) == p.read_bytes(), (zip_path, p)
    print(f"{zip_path.name}: {len(arquivos)} PGMs conferem byte a byte")


def main(dados, saida, downloads=None):
    saida.mkdir(parents=True, exist_ok=True)
    for lote, quantidade, zips in (
        ("oficiais", 39, ("imagens_pgm.zip", "imagens_pgm(1).zip")),
        ("exemplos", 5, ("images.zip", "LerDiretorio.zip")),
    ):
        arquivos = sorted((dados / lote).glob("*.pgm"))
        assert len(arquivos) == quantidade, (lote, len(arquivos), quantidade)
        if downloads is not None:
            for nome in zips:
                zip_path = downloads / nome
                if zip_path.exists():
                    verificar_zip(zip_path, arquivos)
        resultados = [medir(p) for p in arquivos]
        perfis = [m for m, _, _ in resultados]
        escrever(saida / f"{lote}-perfil.csv", perfis[0], (m.values() for m in perfis))
        for nome, indice, campo, valores, total in (
            ("amplitudes", 1, "amplitude", range(256), "blocos"),
            ("residuos", 2, "residuo", range(-255, 256), "pixels"),
        ):
            escrever(
                saida / f"{lote}-{nome}.csv",
                ("imagem", campo, "contagem", "frequencia"),
                (
                    (r[0]["imagem"], v, r[indice][v], r[indice][v] / r[0][total])
                    for r in resultados
                    for v in valores
                ),
            )
        print(
            lote,
            Counter((m["largura"], m["altura"], m["maxval"]) for m in perfis),
            "pixels",
            sum(m["pixels"] for m in perfis),
            "blocos",
            sum(m["blocos"] for m in perfis),
        )
        for k in [
            "variacao_vizinhos",
            "entropia_residuos",
            "frac_residuo_zero",
            "frac_residuo_abs_le_2",
            *(f"frac_amp_le_{t}" for t in LIMIARES),
        ]:
            ordem = sorted(perfis, key=lambda p: p[k])
            peso = "blocos" if k.startswith("frac_amp") else "pixels"
            media = sum(p[k] * p[peso] for p in perfis) / sum(p[peso] for p in perfis)
            print(
                f"{k}: min={ordem[0][k]:.6f} ({ordem[0]['imagem']}) "
                f"mediana={statistics.median(p[k] for p in perfis):.6f} "
                f"max={ordem[-1][k]:.6f} ({ordem[-1]['imagem']}) media_pond={media:.6f}"
            )
        for p in perfis:
            if lote == "exemplos" or p["frac_amp_le_8"] > 0.5:
                print(
                    p["imagem"],
                    *(
                        f"{p[k]:.4f}"
                        for k in (
                            "frac_amp_le_0",
                            "frac_amp_le_8",
                            "variacao_vizinhos",
                            "entropia_residuos",
                            "frac_residuo_abs_le_2",
                        )
                    ),
                )


if __name__ == "__main__":
    if len(sys.argv) not in (3, 4):
        sys.exit("Uso: python3 scripts/perfil_datasets.py <dir_dados> <dir_saida> [dir_downloads]")
    main(*map(Path, sys.argv[1:]))
