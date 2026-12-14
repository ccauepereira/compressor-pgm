#!/usr/bin/env python3
"""Avalia um conjunto de imagens PGM usando ./encoder, ./decoder e ./avaliador."""

from __future__ import annotations

import argparse
import csv
import hashlib
import math
import subprocess
import sys
from pathlib import Path

FLAGS_CONFIG_ESCOLHIDA = [
    "--preditivo=95",
    "--residuo-ajustado",
    "--omitir-flag-final",
    "--mapa-ambtc=ambos",
]


def sha256_arquivo(caminho: Path) -> str:
    h = hashlib.sha256()
    with caminho.open("rb") as f:
        for bloco in iter(lambda: f.read(65536), b""):
            h.update(bloco)
    return h.hexdigest()


def ler_pgm_pixels(caminho: Path) -> tuple[int, int, int, bytes]:
    dados = caminho.read_bytes()
    n = len(dados)
    pos = 0

    def ler_token() -> bytes:
        nonlocal pos
        while pos < n:
            b = dados[pos]
            if b == ord("#"):
                while pos < n and dados[pos] not in (10, 13):
                    pos += 1
            elif b in (9, 10, 11, 12, 13, 32):
                pos += 1
            else:
                break
        inicio = pos
        while pos < n and dados[pos] not in (9, 10, 11, 12, 13, 32, ord("#")):
            pos += 1
        return dados[inicio:pos]

    magic = ler_token()
    largura = int(ler_token())
    altura = int(ler_token())
    maxval = int(ler_token())
    if magic == b"P5":
        pos += 1
        pixels = dados[pos : pos + largura * altura]
    elif magic == b"P2":
        pixels = bytes(int(ler_token()) for _ in range(largura * altura))
    else:
        raise ValueError(f"Formato PGM nao suportado: {magic!r}")
    return largura, altura, maxval, pixels


def main() -> int:
    parser = argparse.ArgumentParser(
        description=(
            "Executa encoder, decoder e avaliador em lote (por padrao na "
            "configuracao escolhida com mapa compacto e residuo) e gera resultados.csv."
        )
    )
    parser.add_argument(
        "--dados",
        type=Path,
        default=Path("dados/oficiais"),
        help="Diretorio com as imagens PGM de entrada (padrao: dados/oficiais).",
    )
    parser.add_argument(
        "--saida",
        type=Path,
        default=Path("build/benchmark"),
        help="Diretorio para bitstreams, reconstrucoes e CSV (padrao: build/benchmark).",
    )
    parser.add_argument(
        "--csv",
        type=Path,
        default=None,
        help="Caminho do CSV gerado (padrao: <saida>/resultados.csv).",
    )
    parser.add_argument(
        "--parametros",
        default=None,
        help="Valor da coluna parametros no CSV (padrao: preditivo=95;residuo-ajustado=1;omitir-flag-final=1;mapa-ambtc=ambos, ou volante com --referencia-v4).",
    )
    parser.add_argument(
        "--referencia-v4",
        action="store_true",
        help="Executa o encoder sem flags adicionais (referencia historica anterior).",
    )
    parser.add_argument("--encoder", type=Path, default=Path("./encoder"))
    parser.add_argument("--decoder", type=Path, default=Path("./decoder"))
    parser.add_argument("--avaliador", type=Path, default=Path("./avaliador"))
    parser.add_argument(
        "--manifesto-bitstreams",
        type=Path,
        default=None,
        help="Manifesto SHA-256 opcional para conferir os bitstreams e reconstrucoes gerados.",
    )
    args = parser.parse_args()

    if not args.dados.is_dir():
        print(
            f"Erro: diretorio '{args.dados}' nao encontrado. "
            "Coloque as imagens PGM localmente ou informe --dados <diretorio>.",
            file=sys.stderr,
        )
        return 1

    imagens = sorted(p for p in args.dados.glob("*.pgm") if p.name not in {"gray21.512.pgm", "ruler.512.pgm"})
    if not imagens:
        print(
            f"Erro: nenhuma imagem .pgm encontrada em '{args.dados}'.",
            file=sys.stderr,
        )
        return 1

    encoder_flags = [] if args.referencia_v4 else list(FLAGS_CONFIG_ESCOLHIDA)
    parametros = args.parametros or ("volante" if args.referencia_v4 else "preditivo=95;residuo-ajustado=1;omitir-flag-final=1;mapa-ambtc=ambos")

    dir_bin = args.saida / "bitstreams"
    dir_rec = args.saida / "reconstruidas"
    csv_path = args.csv or (args.saida / "resultados.csv")

    dir_bin.mkdir(parents=True, exist_ok=True)
    dir_rec.mkdir(parents=True, exist_ok=True)
    if csv_path.exists():
        csv_path.unlink()

    total_bytes = 0
    ok_cat_b = 0
    max_bpp = 0.0
    psnrs_exatos: list[float] = []
    infs = 0

    for img in imagens:
        out_bin = dir_bin / f"{img.stem}.bin"
        out_rec = dir_rec / f"{img.stem}.pgm"
        if out_bin.exists():
            out_bin.unlink()
        if out_rec.exists():
            out_rec.unlink()

        subprocess.run(
            [str(args.encoder.resolve()), str(img), str(out_bin), *encoder_flags],
            check=True,
        )
        subprocess.run([str(args.decoder.resolve()), str(out_bin), str(out_rec)], check=True)
        subprocess.run(
            [
                str(args.avaliador.resolve()),
                str(img),
                str(out_rec),
                str(out_bin),
                "--parametros",
                parametros,
                "--csv",
                str(csv_path),
            ],
            check=True,
            stdout=subprocess.DEVNULL,
        )

        w, h, _, orig = ler_pgm_pixels(img)
        _, _, _, rec = ler_pgm_pixels(out_rec)
        nbytes = out_bin.stat().st_size
        total_bytes += nbytes
        if nbytes * 8 <= w * h:
            ok_cat_b += 1
        bpp = (8.0 * nbytes) / (w * h)
        if bpp > max_bpp:
            max_bpp = bpp
        sse = sum((a - b) * (a - b) for a, b in zip(orig, rec))
        if sse == 0:
            infs += 1
        else:
            mse = sse / (w * h)
            psnrs_exatos.append(10.0 * math.log10((255.0 * 255.0) / mse))

    soma_csv = 0.0
    n_csv = 0
    with csv_path.open(newline="") as f:
        for row in csv.DictReader(f):
            n_csv += 1
            if row["psnr"] != "inf":
                soma_csv += float(row["psnr"])

    print(f"Avaliadas: {len(imagens)} imagens ({args.dados})")
    print(
        f"Dentro do limite de 1,0 bpp: {ok_cat_b}/{len(imagens)} | "
        f"bytes totais: {total_bytes} | bpp maximo: {max_bpp:.6f}"
    )
    if infs > 0:
        media_fin = sum(psnrs_exatos) / len(psnrs_exatos) if psnrs_exatos else 0.0
        print(
            f"PSNR medio: inf ({infs} sem erro; "
            f"media auxiliar das {len(psnrs_exatos)} finitas: {media_fin:.9f} dB)"
        )
    else:
        print(
            f"PSNR medio exato: {sum(psnrs_exatos) / len(psnrs_exatos):.9f} dB "
            f"(media do CSV a 6 casas: {soma_csv / n_csv:.6f} dB)"
        )
    print(f"CSV gerado: {csv_path}")

    if args.manifesto_bitstreams is not None:
        divergencias = 0
        conferidos = 0
        for linha in args.manifesto_bitstreams.read_text().splitlines():
            linha = linha.strip()
            if not linha:
                continue
            esperado, rel = linha.split(None, 1)
            alvo = args.saida / rel
            if not alvo.is_file() or sha256_arquivo(alvo) != esperado:
                print(f"DIVERGENCIA SHA-256: {rel}", file=sys.stderr)
                divergencias += 1
            conferidos += 1
        print(f"Manifesto conferido: {conferidos - divergencias}/{conferidos} identicos")
        if divergencias > 0:
            return 1

    return 0 if ok_cat_b == len(imagens) else 1


if __name__ == "__main__":
    raise SystemExit(main())
