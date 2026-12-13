#!/usr/bin/env python3
"""Compara bitstreams V1 E0/E1/E2 e uma proteção externa E3 no corpus oficial."""
from __future__ import annotations

import argparse
import csv
import hashlib
import math
import re
import shutil
import subprocess
import time
from pathlib import Path


FIELDS = [
    "imagem", "versao", "protegida_por", "status_codificacao", "status_decodificacao",
    "dimensoes_validas", "maxval_validado", "sse", "mse", "psnr_db", "bytes_fisicos",
    "bpp_fisico", "bits_uteis", "padding_bits", "folga_bits", "orcamento_bytes",
    "orcamento_respeitado", "uniforme", "interpolado", "completo", "detalhado_4x4",
    "tempo_codificacao_s", "tempo_decodificacao_s", "tempo_selecao_protegida_s",
    "candidatos_validos_gerados", "candidatos_elegiveis_E1", "candidatos_elegiveis_E2",
    "candidatos_descartados_por_E1", "candidatos_adicionais_E2",
    "candidatos_removidos_por_Pareto_E2", "sha256_bitstream",
    "motivo_falha",
]
MODES = {"uniform": "uniforme", "interpolated": "interpolado",
         "complete": "completo", "detailed": "detalhado_4x4"}


def command(args: list[str], cwd: Path | None = None) -> subprocess.CompletedProcess[str]:
    return subprocess.run(args, cwd=cwd, check=False, capture_output=True, text=True)


def read_pgm(path: Path) -> tuple[int, int, int, bytes]:
    data = path.read_bytes()
    pos = 0
    tokens = []
    while len(tokens) < 4:
        while pos < len(data) and data[pos] in b" \t\r\n\v\f":
            pos += 1
        if pos < len(data) and data[pos] == ord("#"):
            while pos < len(data) and data[pos] not in b"\r\n":
                pos += 1
            continue
        start = pos
        while pos < len(data) and data[pos] not in b" \t\r\n\v\f#":
            pos += 1
        if start == pos:
            raise ValueError(f"cabeçalho PGM truncado: {path}")
        tokens.append(data[start:pos])
    if tokens[0] != b"P5" or pos >= len(data) or data[pos] not in b" \t\r\n\v\f":
        raise ValueError(f"PGM P5 inválido: {path}")
    width, height, maxval = map(int, tokens[1:])
    # Consumir apenas o delimitador que separa maxval do raster.
    if data[pos:pos + 2] == b"\r\n":
        pos += 2
    else:
        pos += 1
    if not (0 < width and 0 < height and 0 < maxval <= 255):
        raise ValueError(f"dimensões/maxval não suportados: {path}")
    pixels = data[pos:]
    if len(pixels) == width * height + 1 and pixels.endswith(b"\n"):
        pixels = pixels[:-1]
    if len(pixels) != width * height or any(v > maxval for v in pixels):
        raise ValueError(f"raster PGM inválido: {path}")
    return width, height, maxval, pixels


def counter_values(root: Path, stream: Path, utility: Path) -> dict[str, int]:
    measured = command([str(utility), str(stream)])
    if measured.returncode:
        raise RuntimeError(measured.stderr or measured.stdout)
    values = {k: int(v) for k, v in re.findall(
        r"(maxval|explicit|bytes|bits|padding|uniform|interpolated|complete|detailed)=([0-9]+)",
        measured.stdout)}
    if len(values) != 9:
        raise RuntimeError(f"contador V1 retornou saída inválida: {measured.stdout}")
    return values


def candidate_values(utility: Path, image: Path) -> dict[str, int]:
    measured = command([str(utility), str(image)])
    if measured.returncode:
        raise RuntimeError(measured.stderr or measured.stdout)
    return {k: int(v) for k, v in re.findall(
        r"([a-zA-Z0-9_]+)=([0-9]+)", measured.stdout)}


def fresh_record(name: str, version: str) -> dict[str, str]:
    row = {field: "" for field in FIELDS}
    row.update(imagem=name, versao=version, status_codificacao="not_run",
               status_decodificacao="not_run")
    return row


def measure(root: Path, image_path: Path, source: tuple[int, int, int, bytes],
            stream: Path, recon: Path, utility: Path,
            counts: dict[str, int], version: str) -> dict[str, str]:
    name = image_path.name
    row = fresh_record(name, version)
    row.update({
        "candidatos_validos_gerados": str(counts.get("opcoes_validas", "")),
        "candidatos_elegiveis_E1": str(counts.get("elegiveis_E1", "")),
        "candidatos_elegiveis_E2": str(counts.get("elegiveis_E2", "")),
        "candidatos_descartados_por_E1": str(counts.get("descartados_corte_detalhado", "")),
        "candidatos_adicionais_E2": str(counts.get("descartados_corte_detalhado", "")),
        "candidatos_removidos_por_Pareto_E2": str(counts.get("removidos_dominancia_E2", "")),
    })
    if not stream.is_file():
        row["status_codificacao"] = "encoder_failed"
        row["motivo_falha"] = "bitstream ausente"
        return row
    row["status_codificacao"] = "ok"
    try:
        decode_start = time.perf_counter()
        result = command([str(root / "decoder"), str(stream), str(recon)])
        row["tempo_decodificacao_s"] = f"{time.perf_counter() - decode_start:.6f}"
        if result.returncode:
            row["status_decodificacao"] = "decoder_failed"
            row["motivo_falha"] = result.stderr.strip().replace("\n", " ")
            return row
        row["status_decodificacao"] = "ok"
        restored = read_pgm(recon)
        w, h, maxval, pixels = source
        rw, rh, rmax, rpixels = restored
        dims_ok = (w, h) == (rw, rh)
        max_ok = maxval == rmax
        row["dimensoes_validas"] = str(dims_ok).lower()
        row["maxval_validado"] = str(max_ok).lower()
        if not dims_ok or not max_ok:
            raise ValueError("dimensões ou maxval reconstruído divergentes")
        sse = sum((a - b) ** 2 for a, b in zip(pixels, rpixels))
        mse = sse / (w * h)
        psnr = "inf" if sse == 0 else f"{10.0 * math.log10(255.0 ** 2 / mse):.9f}"
        physical_bytes = stream.stat().st_size
        bpp = physical_bytes * 8.0 / (w * h)
        budget_bytes = w * h // 8
        bits = counter_values(root, stream, utility)
        total_modes = sum(bits[k] for k in ("uniform", "interpolated", "complete", "detailed"))
        if total_modes != (w // 8) * (h // 8):
            raise ValueError("distribuição de modos não cobre todos os macroblocos")
        if bits["bytes"] != physical_bytes or bits["bits"] + bits["padding"] != 8 * physical_bytes:
            raise ValueError("bits úteis/padding não conferem com o tamanho físico")
        if bits["maxval"] != maxval or bool(bits["explicit"]) != (maxval != 255):
            raise ValueError("maxval ou cabeçalho do bitstream divergente")
        budget_ok = physical_bytes <= budget_bytes and bits["bits"] <= budget_bytes * 8
        row.update({
            "sse": str(sse), "mse": f"{mse:.9f}", "psnr_db": psnr,
            "bytes_fisicos": str(physical_bytes), "bpp_fisico": f"{bpp:.9f}",
            "bits_uteis": str(bits["bits"]), "padding_bits": str(bits["padding"]),
            "folga_bits": str(budget_bytes * 8 - bits["bits"]),
            "orcamento_bytes": str(budget_bytes), "orcamento_respeitado": str(budget_ok).lower(),
            "sha256_bitstream": hashlib.sha256(stream.read_bytes()).hexdigest(),
        })
        for source_name, target_name in MODES.items():
            row[target_name] = str(bits[source_name])
        if not budget_ok:
            row["motivo_falha"] = "orçamento físico excedido"
    except (OSError, ValueError, RuntimeError) as exc:
        row["status_decodificacao"] = "measurement_failed"
        row["motivo_falha"] = str(exc).replace("\n", " ")
    return row


def write_panel(artifact_root: Path, image_path: Path, recon_dir: Path,
                rows: dict[str, dict[str, str]]) -> None:
    from PIL import Image, ImageDraw

    w, h, _, original = read_pgm(image_path)
    versions = ["E0", "E1", "E2", "E3"]
    labels = ["Original", *versions]
    ims: dict[str, Image.Image] = {"Original": Image.frombytes("L", (w, h), original)}
    errors: dict[str, Image.Image] = {}
    for version in versions:
        recon = recon_dir / version / f"{image_path.stem}.pgm"
        if not recon.is_file():
            ims[version] = Image.new("L", (w, h), 255)
            continue
        _, _, _, raster = read_pgm(recon)
        ims[version] = Image.frombytes("L", (w, h), raster)
        errors[version] = Image.frombytes(
            "L", (w, h), bytes(abs(a - b) for a, b in zip(original, raster)))
    cell_w, cell_h, label_h = 320, 320, 48
    gutter = 12
    canvas = Image.new("RGB", (gutter + 5 * (cell_w + gutter), 2 * (cell_h + label_h + gutter)), "white")
    draw = ImageDraw.Draw(canvas)
    for col, label in enumerate(labels):
        x = gutter + col * (cell_w + gutter)
        title = label
        if label != "Original" and label in rows:
            rr = rows[label]
            title += f"  PSNR {rr.get('psnr_db','?')} dB  bpp {rr.get('bpp_fisico','?')}"
        draw.text((x, 4), title, fill="black")
        view = ims[label].resize((cell_w, cell_h), Image.Resampling.LANCZOS)
        canvas.paste(view.convert("RGB"), (x, label_h))
        if label != "Original" and label not in errors:
            draw.text((x + 8, label_h + 8), "reconstrução indisponível", fill="red")
        if label in errors:
            error_view = errors[label].resize((cell_w, cell_h), Image.Resampling.NEAREST)
            canvas.paste(error_view.convert("RGB"), (x, cell_h + label_h + 2 * gutter))
            draw.text((x, cell_h + label_h + gutter), f"|erro| escala fixa: 0–255 (branco=255)", fill="black")
    canvas.save(artifact_root / "ponte_painel.png")

    # Seleciona a mesma janela 128x128 para todas as versões, pela maior soma
    # de erros absolutos agregados, e a amplia por vizinho mais próximo.
    crop = min(128, w, h)
    score_best = -1
    x_best = y_best = 0
    step = 16
    error_bytes = {key: img.tobytes() for key, img in errors.items()}
    for y in range(0, h - crop + 1, step):
        for x in range(0, w - crop + 1, step):
            score = 0
            for er in error_bytes.values():
                for yy in range(y, y + crop):
                    start = yy * w + x
                    score += sum(er[start:start + crop])
            if score > score_best:
                score_best, x_best, y_best = score, x, y
    enlarged = 3
    crop_w, crop_h = crop * enlarged, crop * enlarged
    crop_canvas = Image.new("RGB", (gutter + 5 * (crop_w + gutter), 2 * (crop_h + label_h + gutter)), "white")
    crop_draw = ImageDraw.Draw(crop_canvas)
    for col, label in enumerate(labels):
        x = gutter + col * (crop_w + gutter)
        crop_draw.text((x, 4), f"{label} · região ({x_best},{y_best}) {crop}×{crop}", fill="black")
        piece = ims[label].crop((x_best, y_best, x_best + crop, y_best + crop))
        crop_canvas.paste(piece.resize((crop_w, crop_h), Image.Resampling.NEAREST).convert("RGB"), (x, label_h))
        if label != "Original" and label not in errors:
            crop_draw.text((x + 8, label_h + 8), "indisponível", fill="red")
        if label in errors:
            piece_error = errors[label].crop((x_best, y_best, x_best + crop, y_best + crop))
            crop_canvas.paste(piece_error.resize((crop_w, crop_h), Image.Resampling.NEAREST).convert("RGB"),
                              (x, crop_h + label_h + 2 * gutter))
    crop_canvas.save(artifact_root / "ponte_recortes.png")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--e0", type=Path, required=True)
    parser.add_argument("--e1", type=Path, required=True)
    parser.add_argument("--e2", type=Path, required=True)
    parser.add_argument("--images", type=Path, required=True)
    parser.add_argument("--csv", type=Path, required=True)
    parser.add_argument("--artifacts", type=Path, required=True)
    parser.add_argument("--names", nargs="*", default=None)
    parser.add_argument("--bridge-panel", action="store_true")
    args = parser.parse_args()
    roots = {"E0": args.e0.resolve(), "E1": args.e1.resolve(), "E2": args.e2.resolve()}
    args.csv.parent.mkdir(parents=True, exist_ok=True)
    args.artifacts.mkdir(parents=True, exist_ok=True)
    stream_root = args.artifacts / "bitstreams"
    recon_root = args.artifacts / "reconstrucoes"
    for version in ("E0", "E1", "E2", "E3"):
        (stream_root / version).mkdir(parents=True, exist_ok=True)
        (recon_root / version).mkdir(parents=True, exist_ok=True)

    counters: dict[str, Path] = {}
    for version, root in roots.items():
        utility = args.artifacts / f"contar_modos_{version}"
        sources = ["src/formato_a1.c", "src/formato_a0.c", "src/formato_v0.c", "src/formato_v1.c",
                   "src/interpolacao_mapa.c", "src/volente_btv.c", "src/bitstream.c", "src/pgm.c", "src/ambtc.c"]
        compiled = command(["gcc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-pedantic",
                           "-Iinclude", "-Isrc", str(Path(__file__).resolve().parent.parent / "tests/count_modes_v1.c"),
                           *sources, "-lm", "-o", str(utility)], cwd=root)
        if compiled.returncode:
            raise SystemExit(f"falha ao compilar contador {version}:\n{compiled.stderr}")
        counters[version] = utility
    e2_candidates = args.artifacts / "contar_candidatos_E2"
    candidate_src = Path(__file__).resolve().parent / "contar_candidatos_v1.c"
    sources = ["src/formato_a1.c", "src/formato_a0.c", "src/formato_v0.c", "src/formato_v1.c",
               "src/interpolacao_mapa.c", "src/volente_btv.c", "src/bitstream.c", "src/pgm.c", "src/ambtc.c"]
    compiled = command(["gcc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-pedantic",
                       "-Iinclude", "-Isrc", str(candidate_src), *sources, "-lm", "-o", str(e2_candidates)],
                      cwd=roots["E2"])
    if compiled.returncode:
        raise SystemExit(f"falha ao compilar contador de candidatos:\n{compiled.stderr}")

    names = args.names or sorted(p.name for p in args.images.glob("*.pgm"))
    rows: list[dict[str, str]] = []
    bridge_rows: dict[str, dict[str, str]] = {}
    for name in names:
        image_path = args.images / name
        source = read_pgm(image_path)
        cand = candidate_values(e2_candidates, image_path)
        candidate_counts = {
            "opcoes_validas": cand.get("opcoes_validas", 0),
            "elegiveis_E1": cand.get("elegiveis_E1", 0),
            "elegiveis_E2": cand.get("elegiveis_E2", 0),
            "descartados_corte_detalhado": cand.get("descartados_corte_detalhado", 0),
            "removidos_dominancia_E2": cand.get("removidos_dominancia_E2", 0),
        }
        image_rows = {}
        for version in ("E0", "E1", "E2"):
            root = roots[version]
            stream = stream_root / version / f"{Path(name).stem}.bin"
            recon = recon_root / version / f"{Path(name).stem}.pgm"
            start = time.perf_counter()
            encoded = command([str(root / "encoder"), str(image_path), str(stream), "--formato", "v1"])
            elapsed = time.perf_counter() - start
            row = measure(root, image_path, source, stream, recon, counters[version], candidate_counts, version)
            row["tempo_codificacao_s"] = f"{elapsed:.6f}"
            if encoded.returncode:
                row["status_codificacao"] = "encoder_failed"
                row["motivo_falha"] = encoded.stderr.strip().replace("\n", " ")
            image_rows[version] = row
            rows.append(row)

        viable = [v for v in ("E1", "E2")
                  if image_rows[v]["status_codificacao"] == "ok"
                  and image_rows[v]["status_decodificacao"] == "ok"
                  and image_rows[v].get("orcamento_respeitado") == "true"]
        start = time.perf_counter()
        if viable:
            protected = min(viable, key=lambda v: (int(image_rows[v]["sse"]), v != "E1"))
            src_stream = stream_root / protected / f"{Path(name).stem}.bin"
            dst_stream = stream_root / "E3" / f"{Path(name).stem}.bin"
            shutil.copyfile(src_stream, dst_stream)
        else:
            protected = ""
        select_time = time.perf_counter() - start
        if protected:
            row = measure(roots[protected], image_path, source,
                          stream_root / "E3" / f"{Path(name).stem}.bin",
                          recon_root / "E3" / f"{Path(name).stem}.pgm",
                          counters[protected], candidate_counts, "E3")
            row["protegida_por"] = protected
            row["status_codificacao"] = "external_bitstream_protection"
            row["tempo_codificacao_s"] = "nao_aplicavel_externa"
            row["tempo_selecao_protegida_s"] = f"{select_time:.9f}"
        else:
            row = fresh_record(name, "E3")
            row["protegida_por"] = "nenhuma_viavel"
            row["status_codificacao"] = "no_viable_stream"
        rows.append(row)
        if name == "5.2.10.pgm":
            bridge_rows = {**image_rows, "E3": row}
        print(f"{name}: " + ", ".join(
            f"{v}={image_rows[v]['status_codificacao']}/{image_rows[v].get('sse','-')}"
            for v in ("E0", "E1", "E2")) + f", E3={row.get('protegida_por','')}:{row.get('sse','-')}")

    with args.csv.open("w", newline="", encoding="utf-8") as fp:
        writer = csv.DictWriter(fp, fieldnames=FIELDS)
        writer.writeheader(); writer.writerows(rows)
    if args.bridge_panel:
        bridge_path = args.images / "5.2.10.pgm"
        if not bridge_rows:
            raise SystemExit("o conjunto --names precisa incluir 5.2.10.pgm para gerar o painel")
        write_panel(args.artifacts, bridge_path, recon_root, bridge_rows)
    print(f"CSV: {args.csv}; linhas={len(rows)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
