#!/usr/bin/env python3
"""Gera e compara os onze PGM sintéticos V0/V1 baseline/V1 M01."""
from __future__ import annotations

import argparse
import csv
import hashlib
import math
import random
import re
import subprocess
import sys
import time
from dataclasses import dataclass
from pathlib import Path


N = 128
LIMIT_BYTES = N * N // 8
LIMIT_BITS = LIMIT_BYTES * 8
PATTERNS = {
    255: ("uniform", "white255", "gradient", "checker", "quadrants", "noise"),
    180: ("uniform", "gradient", "checker", "quadrants", "noise"),
}
UNCHANGED_BASELINE_CASES = {
    ("uniform", 255), ("white255", 255), ("gradient", 255),
    ("checker", 255), ("noise", 255), ("uniform", 180),
    ("gradient", 180), ("checker", 180), ("noise", 180),
}
EXPECTED_QUADRANTS = {
    255: {"bytes": 2047, "SSE": 1820720, "bits_utilizados": 16376,
          "padding_bits": 0, "uniforme": 5, "interpolado": 0,
          "completo": 0, "detalhado_4x4": 251},
    180: {"bytes": 2048, "SSE": 907200, "bits_utilizados": 16384,
          "padding_bits": 0, "uniforme": 5, "interpolado": 0,
          "completo": 0, "detalhado_4x4": 251},
}

RESULT_FIELDS = (
    "status", "published_final", "partial_file", "decoded_maxval", "maxval_explicit",
    "bytes", "bpp", "SSE", "MSE", "PSNR_dB", "tempo_codificacao_s",
    "orcamento_respeitado", "bits_utilizados", "padding_bits",
    "bits_restantes_ate_teto", "uniforme", "interpolado", "completo",
    "detalhado_4x4", "failure_reason",
)
PREFIXES = ("base", "m01", "v0_ref")
CSV_FIELDS = ["padrao", "maxval", "limite_bytes"] + [
    f"{prefix}_{field}" for prefix in PREFIXES for field in RESULT_FIELDS
] + ["bitstream_identico_base_m01"]


@dataclass(frozen=True)
class PGM:
    width: int
    height: int
    maxval: int
    pixels: tuple[int, ...]


def read_pgm(path: Path) -> PGM:
    """Lê P5 com cabeçalho simples e valida tamanho/faixa de todas as amostras."""
    parts = path.read_bytes().split(b"\n", 3)
    if len(parts) != 4 or parts[0] != b"P5":
        raise ValueError(f"PGM P5/header inválido: {path}")
    try:
        width, height = (int(value) for value in parts[1].split())
        maxval = int(parts[2])
    except (ValueError, TypeError) as exc:
        raise ValueError(f"dimensões/maxval inválidos: {path}") from exc
    if width <= 0 or height <= 0 or not 1 <= maxval <= 65535:
        raise ValueError(f"dimensões/maxval fora da faixa: {path}")
    bytes_per_sample = 1 if maxval < 256 else 2
    raster = parts[3]
    expected_length = width * height * bytes_per_sample
    if len(raster) != expected_length:
        raise ValueError(f"raster tem {len(raster)} bytes; esperado {expected_length}: {path}")
    if bytes_per_sample == 1:
        pixels = tuple(raster)
    else:
        pixels = tuple((raster[i] << 8) | raster[i + 1]
                       for i in range(0, len(raster), 2))
    if any(value > maxval for value in pixels):
        raise ValueError(f"amostra acima de maxval no PGM: {path}")
    return PGM(width, height, maxval, pixels)


def pixels_for(name: str, maxval: int) -> bytes:
    rng = random.Random(20261212 + maxval)
    if name == "uniform":
        values = [73] * (N * N)
    elif name == "white255":
        values = [255] * (N * N)
    elif name == "gradient":
        values = [(x + y) * maxval // 254 for y in range(N) for x in range(N)]
    elif name == "checker":
        values = [maxval if ((x // 4 + y // 4) % 2) else 0
                  for y in range(N) for x in range(N)]
    elif name == "quadrants":
        tones = [maxval // 5, 2 * maxval // 5, 3 * maxval // 5, maxval]
        values = [tones[2 * (y % 8 >= 4) + (x % 8 >= 4)]
                  for y in range(N) for x in range(N)]
    elif name == "noise":
        values = [rng.randrange(maxval + 1) for _ in range(N * N)]
    else:
        raise ValueError(name)
    return bytes(values)


def run(command: list[str], cwd: Path | None = None) -> subprocess.CompletedProcess[str]:
    return subprocess.run(command, cwd=cwd, check=False, capture_output=True, text=True)


def empty_record() -> dict[str, str]:
    return {field: "" for field in RESULT_FIELDS}


def count_modes(root: Path, bitstream: Path, work: Path) -> dict[str, int]:
    identity = hashlib.sha256(str(root.resolve()).encode("utf-8")).hexdigest()[:12]
    utility = work / f"count_modes_v1_{identity}"
    sources = ["src/formato_a1.c", "src/formato_a0.c", "src/formato_v0.c",
               "src/formato_v1.c", "src/interpolacao_mapa.c", "src/volente_btv.c",
               "src/bitstream.c", "src/pgm.c", "src/ambtc.c"]
    if not utility.exists():
        compile_result = run([
            "gcc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-pedantic",
            "-Iinclude", "-Isrc",
            str(Path(__file__).resolve().parent / "tests/count_modes_v1.c"),
            *sources, "-lm", "-o", str(utility),
        ], cwd=root)
        if compile_result.returncode != 0:
            raise RuntimeError(f"falha ao compilar count_modes_v1.c:\n{compile_result.stderr}")
    measured = run([str(utility), str(bitstream)])
    if measured.returncode != 0:
        raise RuntimeError(measured.stderr or measured.stdout or "falha ao ler bitstream")
    result = {key: int(value) for key, value in re.findall(
        r"(maxval|explicit|bytes|bits|padding|uniform|interpolated|complete|detailed)=([0-9]+)",
        measured.stdout,
    )}
    required = {"maxval", "explicit", "bytes", "bits", "padding", "uniform",
                "interpolated", "complete", "detailed"}
    if set(result) != required:
        raise RuntimeError(f"saída inesperada do contador: {measured.stdout!r}")
    return result


def metrics(root: Path, source_path: Path, source: PGM, fmt: str,
            work: Path, label: str) -> tuple[dict[str, str], Path]:
    output = work / f"{label}.bin"
    reconstruction = work / f"{label}.pgm"
    command = [str(root / "encoder"), str(source_path), str(output), "--formato", fmt]
    if fmt == "v0":
        command += ["--volente", "guloso"]
    started = time.perf_counter()
    encoded = run(command)
    elapsed = time.perf_counter() - started
    record = empty_record()
    exists_after_encode = output.is_file()
    record["published_final"] = str(encoded.returncode == 0 and exists_after_encode).lower()
    record["partial_file"] = str(encoded.returncode != 0 and exists_after_encode).lower()
    record["tempo_codificacao_s"] = f"{elapsed:.6f}"
    record["failure_reason"] = encoded.stderr.strip().replace("\n", " ")
    if encoded.returncode != 0:
        record["status"] = "encoder_failed"
        return record, output
    if not exists_after_encode:
        record["status"] = "encoder_output_missing"
        record["failure_reason"] = "encoder retornou sucesso sem publicar o destino"
        return record, output

    decoded = run([str(root / "decoder"), str(output), str(reconstruction)])
    if decoded.returncode != 0:
        record["status"] = "decoder_failed"
        record["failure_reason"] = decoded.stderr.strip().replace("\n", " ")
        return record, output

    try:
        restored = read_pgm(reconstruction)
    except (OSError, ValueError) as exc:
        record["status"] = "reconstruction_invalid"
        record["failure_reason"] = str(exc)
        return record, output
    record["decoded_maxval"] = str(restored.maxval)
    if (restored.width, restored.height) != (source.width, source.height):
        record["status"] = "reconstruction_invalid"
        record["failure_reason"] = "dimensões reconstruídas diferem da entrada"
        return record, output
    if restored.maxval != source.maxval:
        record["status"] = "reconstruction_invalid"
        record["failure_reason"] = "maxval reconstruído difere da entrada"
        return record, output

    delta = (a - b for a, b in zip(source.pixels, restored.pixels))
    sse = sum(value * value for value in delta)
    mse = sse / (source.width * source.height)
    psnr = "inf" if sse == 0 else f"{10 * math.log10(255 ** 2 / mse):.6f}"
    byte_count = output.stat().st_size
    modes: dict[str, int] = {}
    if fmt == "v1":
        try:
            modes = count_modes(root, output, work)
        except RuntimeError as exc:
            record["status"] = "bitstream_measurement_failed"
            record["failure_reason"] = str(exc).replace("\n", " ")
            return record, output
        total_blocks = (source.width // 8) * (source.height // 8)
        if sum(modes[key] for key in ("uniform", "interpolated", "complete", "detailed")) != total_blocks:
            record["status"] = "bitstream_measurement_failed"
            record["failure_reason"] = "contagem de modos não cobre todos os macroblocos"
            return record, output
        if (modes["bytes"] != byte_count or modes["bits"] + modes["padding"] != byte_count * 8
                or not 0 <= modes["padding"] < 8 or (modes["bits"] + 7) // 8 != byte_count):
            record["status"] = "bitstream_measurement_failed"
            record["failure_reason"] = "bits úteis, padding e bytes físicos não conferem"
            return record, output
        if modes["maxval"] != source.maxval or bool(modes["explicit"]) != (source.maxval != 255):
            record["status"] = "bitstream_measurement_failed"
            record["failure_reason"] = "cabeçalho do bitstream diverge do PGM de entrada"
            return record, output
    within = byte_count <= LIMIT_BYTES and (not modes or modes["bits"] <= LIMIT_BITS)
    record.update({
        "status": "ok",
        "maxval_explicit": str(bool(modes["explicit"])).lower() if modes else "",
        "bytes": str(byte_count),
        "bpp": f"{byte_count * 8 / (source.width * source.height):.6f}",
        "SSE": str(sse),
        "MSE": f"{mse:.6f}",
        "PSNR_dB": psnr,
        "orcamento_respeitado": str(within).lower(),
        "bits_utilizados": str(modes["bits"]) if modes else "",
        "padding_bits": str(modes["padding"]) if modes else "",
        "bits_restantes_ate_teto": str(LIMIT_BITS - modes["bits"]) if modes else "",
        "uniforme": str(modes["uniform"]) if modes else "",
        "interpolado": str(modes["interpolated"]) if modes else "",
        "completo": str(modes["complete"]) if modes else "",
        "detalhado_4x4": str(modes["detailed"]) if modes else "",
        "failure_reason": "",
    })
    return record, output


def qualify(prefix: str, record: dict[str, str]) -> dict[str, str]:
    return {f"{prefix}_{field}": record.get(field, "") for field in RESULT_FIELDS}


def generate_rows(baseline: Path, m01: Path, output: Path) -> list[dict[str, str]]:
    inputs = output / "inputs"
    inputs.mkdir(exist_ok=True)
    rows: list[dict[str, str]] = []
    for maxval, names in PATTERNS.items():
        for name in names:
            source_path = inputs / f"{name}_mv{maxval}.pgm"
            source_path.write_bytes(f"P5\n{N} {N}\n{maxval}\n".encode() + pixels_for(name, maxval))
            source = read_pgm(source_path)
            base, base_stream = metrics(baseline, source_path, source, "v1", output,
                                        f"{name}_{maxval}_base")
            fixed, fixed_stream = metrics(m01, source_path, source, "v1", output,
                                          f"{name}_{maxval}_m01")
            v0, _ = metrics(baseline, source_path, source, "v0", output,
                            f"{name}_{maxval}_v0")
            identical = "nao_aplicavel"
            if base["status"] == "ok" and fixed["status"] == "ok":
                identical = "sim" if base_stream.read_bytes() == fixed_stream.read_bytes() else "nao"
            rows.append({
                "padrao": name,
                "maxval": str(maxval),
                "limite_bytes": str(LIMIT_BYTES),
                **qualify("base", base),
                **qualify("m01", fixed),
                **qualify("v0_ref", v0),
                "bitstream_identico_base_m01": identical,
            })
    return rows


def save_and_read_csv(path: Path, rows: list[dict[str, str]]) -> list[dict[str, str]]:
    with path.open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=CSV_FIELDS, extrasaction="raise",
                                lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)
    with path.open(newline="", encoding="utf-8") as stream:
        reader = csv.DictReader(stream)
        if reader.fieldnames != CSV_FIELDS:
            raise RuntimeError("cabeçalho do CSV difere do esquema versionado")
        readback = list(reader)
    if len(readback) != len(rows):
        raise RuntimeError(f"CSV contém {len(readback)} linhas; esperado {len(rows)}")
    return readback


def validate_m01_regression(rows: list[dict[str, str]]) -> list[str]:
    errors: list[str] = []
    indexed = {(row["padrao"], int(row["maxval"])): row for row in rows}
    if len(indexed) != 11:
        errors.append(f"esperados 11 casos únicos; encontrados {len(indexed)}")
    for key, row in indexed.items():
        name, maxval = key
        for prefix in ("m01", "v0_ref"):
            if row[f"{prefix}_status"] != "ok":
                errors.append(f"{prefix} falhou em {name}/{maxval}: {row[f'{prefix}_status']}")
            if row[f"{prefix}_orcamento_respeitado"] != "true":
                errors.append(f"{prefix} excedeu orçamento em {name}/{maxval}")
            if row[f"{prefix}_published_final"] != "true" or row[f"{prefix}_partial_file"] != "false":
                errors.append(f"estado de publicação inválido em {prefix} {name}/{maxval}")
            if row[f"{prefix}_decoded_maxval"] != str(maxval):
                errors.append(f"maxval reconstruído incorreto em {prefix} {name}/{maxval}")
            if int(row[f"{prefix}_bytes"] or 0) > LIMIT_BYTES:
                errors.append(f"saída acima de {LIMIT_BYTES} bytes em {prefix} {name}/{maxval}")

        if key in UNCHANGED_BASELINE_CASES:
            if row["base_status"] != "ok" or row["bitstream_identico_base_m01"] != "sim":
                errors.append(f"bitstream baseline/M01 diverge em {name}/{maxval}")
        elif name == "quadrants":
            if row["base_status"] != "encoder_failed" or row["base_partial_file"] != "false":
                errors.append(f"baseline deixou de reproduzir a recusa histórica em quadrantes/{maxval}")
            expected = EXPECTED_QUADRANTS[maxval]
            for field, value in expected.items():
                if int(row[f"m01_{field}"] or -1) != value:
                    errors.append(f"M01 quadrantes/{maxval}: {field}={row[f'm01_{field}']}, esperado {value}")
    if len([key for key in indexed if key in UNCHANGED_BASELINE_CASES]) != 9:
        errors.append("o conjunto de nove casos baseline não corresponde ao esperado")
    return errors


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--baseline", type=Path, required=True)
    parser.add_argument("--m01", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument(
        "--regression-m01", action="store_true",
        help="ativa expectativas fixas dos commits V1/M01 desta auditoria",
    )
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    if any(args.output.iterdir()):
        parser.error(f"o diretório de saída deve estar vazio: {args.output}")
    try:
        rows = generate_rows(args.baseline, args.m01, args.output)
        csv_path = args.output / "comparison.csv"
        rows = save_and_read_csv(csv_path, rows)
    except (OSError, RuntimeError, ValueError) as exc:
        print(f"ERRO: {exc}", file=sys.stderr)
        return 2
    print(csv_path)
    if args.regression_m01:
        errors = validate_m01_regression(rows)
        if errors:
            for error in errors:
                print(f"REGRESSÃO: {error}", file=sys.stderr)
            return 1
        print("REGRESSION-M01: 11 casos, orçamento/reconstrução/modos validados; 9 bitstreams baseline idênticos.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
