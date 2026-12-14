#!/usr/bin/env python3
"""Executa em sequência encoder, decoder e avaliador para uma imagem PGM."""

import argparse
import shlex
import shutil
import subprocess
import tempfile
from pathlib import Path


def executar_comando(rotulo, comando):
    print(f"[{rotulo}] {' '.join(comando)}", flush=True)
    subprocess.run(comando, check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--imagem", type=Path, required=True)
    parser.add_argument("--build-dir", type=Path, required=True)
    parser.add_argument("--saida", type=Path)
    parser.add_argument("--temporaria", action="store_true")
    parser.add_argument("--encoder", type=Path, required=True)
    parser.add_argument("--decoder", type=Path, required=True)
    parser.add_argument("--avaliador", type=Path, required=True)
    parser.add_argument("--flags", default="")
    parser.add_argument("--parametros", required=True)
    parser.add_argument("--estatisticas", action="store_true")
    argumentos = parser.parse_args()

    if not argumentos.imagem.is_file():
        parser.error(f"imagem não encontrada: {argumentos.imagem}")
    pasta_build = argumentos.build_dir.resolve()
    pasta_build.mkdir(parents=True, exist_ok=True)
    if argumentos.temporaria:
        pasta_saida = Path(tempfile.mkdtemp(prefix="execucao.", dir=pasta_build))
    else:
        if argumentos.saida is None:
            parser.error("informe --saida ou use --temporaria")
        pasta_saida = argumentos.saida.resolve()
        if pasta_saida.parent != pasta_build or pasta_saida.name not in {"demo", "demo-v4"}:
            parser.error("a saída fixa deve ser build/demo ou build/demo-v4")
        if pasta_saida.exists():
            shutil.rmtree(pasta_saida)
        pasta_saida.mkdir(parents=True)

    bitstream = pasta_saida / "comprimida.bin"
    reconstruida = pasta_saida / "reconstruida.pgm"
    caminho_csv = pasta_saida / "resultados.csv"
    caminho_encoder = str(argumentos.encoder.resolve())
    caminho_decoder = str(argumentos.decoder.resolve())
    caminho_avaliador = str(argumentos.avaliador.resolve())
    argumentos_encoder = [caminho_encoder, str(argumentos.imagem), str(bitstream)]
    argumentos_encoder.extend(shlex.split(argumentos.flags))
    if argumentos.estatisticas:
        argumentos_encoder.append("--estatisticas")
    executar_comando("ENCODANDO", argumentos_encoder)
    executar_comando("DECODIFICANDO", [caminho_decoder, str(bitstream), str(reconstruida)])
    executar_comando(
        "AVALIANDO",
        [
            caminho_avaliador, str(argumentos.imagem), str(reconstruida), str(bitstream),
            "--parametros", argumentos.parametros, "--csv", str(caminho_csv),
        ],
    )
    print(f"[SAÍDAS] {pasta_saida}")


if __name__ == "__main__":
    main()
