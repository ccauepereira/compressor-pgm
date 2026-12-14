#!/usr/bin/env python3
"""Compara o CSV reproduzido e valida o manifesto SHA-256 oficial."""

import argparse
import hashlib
from pathlib import Path


def ler_manifesto(caminho_manifesto):
    hashes = {}
    for numero_linha, linha in enumerate(
        caminho_manifesto.read_text(encoding="utf-8").splitlines(), start=1
    ):
        if not linha.strip():
            continue
        try:
            hash_esperado, nome_arquivo = linha.split(maxsplit=1)
        except ValueError as erro:
            raise ValueError(f"linha inválida {numero_linha} no manifesto") from erro
        nome_arquivo = nome_arquivo.lstrip("* ")
        if nome_arquivo in hashes:
            raise ValueError(f"arquivo repetido no manifesto: {nome_arquivo}")
        if len(hash_esperado) != 64:
            raise ValueError(f"SHA-256 inválido na linha {numero_linha}")
        hashes[nome_arquivo] = hash_esperado.lower()
    return hashes


def sha256(caminho):
    calculador = hashlib.sha256()
    with caminho.open("rb") as arquivo:
        for bloco in iter(lambda: arquivo.read(1024 * 1024), b""):
            calculador.update(bloco)
    return calculador.hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--csv-gerado", type=Path, required=True)
    parser.add_argument("--csv-referencia", type=Path, required=True)
    parser.add_argument("--artefatos", type=Path, required=True)
    parser.add_argument("--manifesto", type=Path, required=True)
    argumentos = parser.parse_args()

    if argumentos.csv_gerado.read_bytes() != argumentos.csv_referencia.read_bytes():
        raise SystemExit(
            f"erro: CSV divergente: {argumentos.csv_gerado} != {argumentos.csv_referencia}"
        )
    print(f"[OK] CSV idêntico: {argumentos.csv_referencia}")

    try:
        hashes = ler_manifesto(argumentos.manifesto)
    except (OSError, ValueError) as erro:
        raise SystemExit(f"erro: manifesto inválido: {erro}") from erro
    if len(hashes) != 74:
        raise SystemExit(f"erro: manifesto tem {len(hashes)} entradas; esperado: 74")

    divergencias = []
    for nome_arquivo, hash_esperado in hashes.items():
        caminho = argumentos.artefatos / nome_arquivo
        if not caminho.is_file():
            divergencias.append(f"ausente: {nome_arquivo}")
            continue
        hash_obtido = sha256(caminho)
        if hash_obtido != hash_esperado:
            divergencias.append(f"hash divergente: {nome_arquivo}")
    if divergencias:
        for divergencia in divergencias:
            print(f"[FALHA] {divergencia}")
        raise SystemExit(f"erro: {len(divergencias)} dos 74 hashes não conferem")
    print("[OK] Hashes SHA-256: 74/74 artefatos idênticos")


if __name__ == "__main__":
    main()
