#!/usr/bin/env python3
"""Executa encoder, decoder e avaliador em uma pasta de imagens PGM."""

import argparse
import csv
import math
import shlex
import shutil
import subprocess
from pathlib import Path


IMAGENS_IGNORADAS = {"gray21.512.pgm", "ruler.512.pgm"}


def executar_comando(comando):
    subprocess.run(comando, check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--imagens", type=Path, required=True)
    parser.add_argument("--saida", type=Path, required=True)
    parser.add_argument("--build-dir", type=Path, required=True)
    parser.add_argument("--encoder", type=Path, required=True)
    parser.add_argument("--decoder", type=Path, required=True)
    parser.add_argument("--avaliador", type=Path, required=True)
    parser.add_argument("--flags", default="")
    parser.add_argument("--parametros", required=True)
    parser.add_argument("--historico-v4", action="store_true")
    argumentos = parser.parse_args()

    pasta_build = argumentos.build_dir.resolve()
    pasta_saida = argumentos.saida.resolve()
    if pasta_saida.parent != pasta_build or pasta_saida.name not in {"benchmark", "benchmark-v4"}:
        parser.error("a saída deve ser build/benchmark ou build/benchmark-v4")

    imagens = sorted(
        imagem for imagem in argumentos.imagens.glob("*.pgm")
        if imagem.is_file() and imagem.name not in IMAGENS_IGNORADAS
    )
    if not imagens:
        parser.error(f"nenhuma imagem PGM encontrada em {argumentos.imagens}")

    if pasta_saida.exists():
        shutil.rmtree(pasta_saida)
    pasta_bitstreams = pasta_saida / "bitstreams"
    pasta_reconstruidas = pasta_saida / "reconstruidas"
    pasta_bitstreams.mkdir(parents=True)
    pasta_reconstruidas.mkdir()
    caminho_csv = pasta_saida / "resultados.csv"
    flags_encoder = shlex.split(argumentos.flags)
    caminho_encoder = str(argumentos.encoder.resolve())
    caminho_decoder = str(argumentos.decoder.resolve())
    caminho_avaliador = str(argumentos.avaliador.resolve())

    for imagem in imagens:
        nome_base = imagem.stem
        bitstream = pasta_bitstreams / f"{nome_base}.bin"
        reconstruida = pasta_reconstruidas / f"{nome_base}.pgm"
        executar_comando([caminho_encoder, str(imagem), str(bitstream), *flags_encoder])
        executar_comando([caminho_decoder, str(bitstream), str(reconstruida)])
        comando_avaliador = [
            caminho_avaliador, str(imagem), str(reconstruida), str(bitstream),
            "--parametros", argumentos.parametros, "--csv", str(caminho_csv),
        ]
        subprocess.run(comando_avaliador, check=True, stdout=subprocess.DEVNULL)

    with caminho_csv.open(newline="", encoding="utf-8") as arquivo_csv:
        linhas = list(csv.DictReader(arquivo_csv))

    quantidade = len(linhas)
    bytes_totais = sum(int(linha["bytes"]) for linha in linhas)
    bpp_maximo = max(float(linha["bpp"]) for linha in linhas)
    dentro_orcamento = sum(
        int(linha["bytes"]) * 8 <= int(linha["largura"]) * int(linha["altura"])
        for linha in linhas
    )
    psnr_finitos = [float(linha["psnr"]) for linha in linhas if linha["psnr"] != "inf"]
    quantidade_infinitos = quantidade - len(psnr_finitos)
    media_psnr = math.inf if quantidade_infinitos == quantidade else (
        sum(psnr_finitos) / len(psnr_finitos) if quantidade_infinitos else
        sum(psnr_finitos) / quantidade
    )
    rotulo = "Referência histórica V4" if argumentos.historico_v4 else "Benchmark"
    print(f"{rotulo}: {quantidade} imagens ({argumentos.imagens})")
    print(
        f"Orçamento 1 bpp: {dentro_orcamento}/{quantidade} | "
        f"bytes: {bytes_totais} | máximo: {bpp_maximo:.6f} bpp"
    )
    if math.isinf(media_psnr):
        print(f"PSNR médio: inf ({quantidade_infinitos} imagens com SSE zero)")
    elif quantidade_infinitos:
        media_auxiliar = sum(psnr_finitos) / len(psnr_finitos) if psnr_finitos else 0.0
        print(
            f"PSNR médio: inf ({quantidade_infinitos} sem erro; "
            f"média das finitas: {media_auxiliar:.6f} dB)"
        )
    else:
        print(f"PSNR médio: {media_psnr:.6f} dB")
    print(f"CSV: {caminho_csv}")
    if quantidade != len(imagens):
        raise SystemExit("erro: o CSV não contém uma linha por imagem executada")
    if dentro_orcamento != quantidade:
        raise SystemExit("erro: uma ou mais imagens excederam o limite físico de 1 bpp")


if __name__ == "__main__":
    main()
