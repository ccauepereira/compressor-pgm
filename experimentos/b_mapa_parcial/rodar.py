#!/usr/bin/env python3
"""Roda a bancada C sobre um diretório ou sobre os PGMs informados."""
import argparse
import csv
import hashlib
from pathlib import Path
import subprocess
import sys

MEDIDAS = (
    "largura altura maxval sse psnr_simulado bits_cabecalho bits_previstos "
    "bits_padding bytes_previstos limite_bytes tempo_cpu_s bytes_v0_reais "
    "macro_seguro macro_detalhado macro_misto quad_a2 quad_binario "
    "quad_interpolado quad_hibrido quad_quatro"
).split()
INDIVIDUAIS = ["A=A", "B=B", "C=I", "D=H", "E=Q"]


def sha256(caminho):
    return hashlib.sha256(caminho.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("grupo", choices=["oficiais", "cascalho", "extras"])
    parser.add_argument("entrada", type=Path, nargs="+")
    parser.add_argument("--bancada", type=Path, default=Path("build/bancada_mapa_parcial"))
    parser.add_argument("--cenario", action="append", metavar="ROTULO=MODOS",
                        help="Por padrão A a E. Modos: A (V0), B, I, H, Q ou combinação.")
    parser.add_argument("--manifesto", type=Path)
    args = parser.parse_args()
    imagens = sorted(pgm for p in args.entrada for pgm in
                     (sorted(p.glob("*.pgm")) if p.is_dir() else [p]))
    if not imagens or len({p.name for p in imagens}) != len(imagens):
        parser.error("Informe PGMs com nomes únicos.")
    hashes = {p.name: sha256(p) for p in imagens}
    if args.manifesto:
        esperados = dict((nome, digest) for digest, nome in
                         (linha.split(maxsplit=1) for linha in
                          args.manifesto.read_text().splitlines() if linha.strip()))
        if hashes != esperados:
            parser.error("O conjunto de nomes e SHA-256 diverge do manifesto.")
    cenarios = [v.partition("=") for v in (args.cenario or INDIVIDUAIS)]
    if any(not rotulo or not igual or not modos for rotulo, igual, modos in cenarios):
        parser.error("Informe cenários como ROTULO=MODOS.")
    csv_saida = csv.writer(sys.stdout, lineterminator="\n")
    linhas = []
    for imagem in imagens:
        for rotulo, _, modos in cenarios:
            medidas = subprocess.check_output(
                [str(args.bancada.resolve()), str(imagem), modos], text=True
            ).strip().split(",")
            if len(medidas) != len(MEDIDAS):
                raise ValueError(f"Número inesperado de colunas para {imagem}: {medidas}")
            linhas.append([args.grupo, imagem.name, hashes[imagem.name], rotulo, modos, *medidas])
    if hashes != {p.name: sha256(p) for p in imagens}:
        parser.error("As entradas mudaram durante o processamento.")
    csv_saida.writerow(["grupo", "imagem", "sha256", "cenario", "modos", *MEDIDAS])
    csv_saida.writerows(linhas)


if __name__ == "__main__":
    main()
