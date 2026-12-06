#!/usr/bin/env python3
"""Executa o fluxo encoder -> decoder -> avaliador em lote isolado.

Projetado para a avaliacao reproduzivel das 39 imagens oficiais em PGM:
- confere a quantidade esperada de entradas e o SHA-256 antes e depois;
- exige diretorio/CSVs novos para nao misturar rodadas nem sobrescrever dados;
- grava os tempos de execucao em um CSV separado do resultados.csv oficial;
- verifica elegibilidade exata em inteiros para Categorias A (<= 2.0 bpp) e
  B (<= 1.0 bpp), identificando explicitamente quando a versao e referencia
  fora das categorias (como a A0, que ultrapassa 2.0 bpp pelo cabecalho).
"""

import argparse
import csv
import hashlib
import io
import json
import os
import platform
import shutil
import math
import subprocess
import sys
import tempfile
import time
from pathlib import Path
from fractions import Fraction

CABECALHO_RESULTADOS = [
    "imagem",
    "largura",
    "altura",
    "bytes",
    "bpp",
    "mse",
    "psnr",
    "parametros",
]
LIMITE_TEMPO_ENCODER_S = 60.0


def sha256_arquivo(caminho: Path) -> str:
    h = hashlib.sha256()
    with caminho.open("rb") as f:
        while True:
            bloco = f.read(65536)
            if not bloco:
                break
            h.update(bloco)
    return h.hexdigest()


def consultar_git(raiz: Path, *argumentos: str) -> str:
    try:
        out = subprocess.check_output(
            ["git", "--no-optional-locks", *argumentos],
            cwd=str(raiz),
            stderr=subprocess.DEVNULL,
            text=True,
        ).strip()
        return out
    except (OSError, subprocess.CalledProcessError):
        return "desconhecido"


def executar_etapa(cmd: list[str]) -> float:
    inicio = time.perf_counter()
    proc = subprocess.run(cmd, capture_output=True, text=True)
    duracao = time.perf_counter() - inicio
    if proc.returncode != 0:
        raise RuntimeError(
            f"Falha ao executar {' '.join(cmd)} (codigo {proc.returncode}):\n"
            f"stdout: {proc.stdout}\nstderr: {proc.stderr}"
        )
    return duracao


def conferir_manifesto(caminho: Path, hashes: dict[Path, str]) -> None:
    linhas = caminho.read_text(encoding="utf-8").splitlines()
    esperadas = [f"{digest}  {img.name}" for img, digest in hashes.items()]
    if sorted(linhas) != sorted(esperadas):
        raise ValueError("Nomes ou SHA-256 das entradas divergem do manifesto de origem.")


def registrar_metadados(args: argparse.Namespace, executaveis: dict[str, Path]) -> dict:
    raiz = Path(__file__).resolve().parent.parent
    cpu = platform.processor()
    proc_cpu = Path("/proc/cpuinfo")
    if proc_cpu.is_file():
        for linha in proc_cpu.read_text().splitlines():
            if linha.startswith("model name"):
                cpu = linha.partition(":")[2].strip()
                break
    relogio = time.get_clock_info("perf_counter")
    dados = {
        "commit": consultar_git(raiz, "rev-parse", "HEAD"),
        "git_status": consultar_git(raiz, "status", "--porcelain", "--untracked-files=all"),
        "script_sha256": sha256_arquivo(Path(__file__)),
        "argv": sys.argv,
        "cwd": str(Path.cwd()),
        "maquina": platform.node(),
        "cpu": cpu,
        "sistema": platform.platform(),
        "python": sys.version,
        "relogio": {"nome": "perf_counter", "implementacao": relogio.implementation,
                    "monotonico": relogio.monotonic, "resolucao_s": relogio.resolution},
        "executaveis": {nome: {"caminho": str(c), "sha256": sha256_arquivo(c)}
                        for nome, c in executaveis.items()},
        "manifesto_sha256": sha256_arquivo(args.manifesto) if args.manifesto else None,
        "entradas_sha256": sha256_arquivo(args.saida / "entradas.sha256"),
        "log_build": None,
    }
    if args.log_build:
        copia_log = args.saida / "build.log"
        with args.log_build.open("rb") as origem, copia_log.open("xb") as destino:
            shutil.copyfileobj(origem, destino)
        dados["log_build"] = {"arquivo": copia_log.name, "sha256": sha256_arquivo(copia_log)}
    with (args.saida / "metadados.json").open("x", encoding="utf-8") as f:
        json.dump(dados, f, ensure_ascii=False, indent=2)
        f.write("\n")
    return dados


def validar_resultados(caminho: Path, imagens: list[Path], bitstreams: Path,
                       parametros: str) -> list[list[str]]:
    with caminho.open("r", encoding="utf-8", newline="") as f:
        conteudo = f.read()
    linhas = list(csv.reader(io.StringIO(conteudo, newline=""), strict=True))
    if not conteudo.endswith("\n") or not linhas or linhas[0] != CABECALHO_RESULTADOS:
        raise ValueError("CSV com cabecalho invalido ou linha incompleta.")
    registros = linhas[1:]
    if (any(len(r) != 8 or not all(r) for r in registros)
            or [r[0] for r in registros] != [img.name for img in imagens]):
        raise ValueError("CSV deve ter oito campos e uma linha por imagem na ordem esperada.")
    for img, r in zip(imagens, registros):
        lado, altura, tamanho = map(int, r[1:4])
        bpp, mse, psnr = map(float, r[4:7])
        binario = bitstreams / f"{img.stem}.a0.bin"
        if (lado != altura or lado not in (128, 256, 512, 1024)
                or tamanho <= 0 or tamanho != binario.stat().st_size
                or not math.isfinite(bpp) or abs(bpp - 8 * tamanho / (lado * altura)) > 0.000000500001
                or not math.isfinite(mse) or not 0 <= mse <= 65025
                or (r[6] == "inf" and mse != 0)
                or (r[6] != "inf" and (not math.isfinite(psnr) or psnr < 0))
                or (mse == 0 and math.isfinite(psnr) and psnr < 10 * math.log10(65025 / 0.00005) - 0.0000005)):
            # MSE positivo muito pequeno pode aparecer como 0.0000 no CSV.
            raise ValueError(f"Metadados ou metricas inconsistentes para {img.name}.")
        if r[7] != parametros:
            raise ValueError(f"Parametros inesperados no CSV para {img.name}.")
    return registros


def publicar_resultados(parcial: Path, destino: Path) -> None:
    # Prepara os bytes no diretorio de destino e publica sem substituir arquivos.
    with tempfile.TemporaryDirectory(prefix=".lote-", dir=destino.parent) as pasta:
        pronto = Path(pasta) / "resultados.csv"
        shutil.copyfile(parcial, pronto)
        os.link(pronto, destino)


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Executa avaliacao isolada em lote de imagens PGM."
    )
    parser.add_argument(
        "--dados",
        type=Path,
        default=Path("dados/oficiais"),
        help="Diretorio com os PGMs de entrada (padrao: dados/oficiais).",
    )
    parser.add_argument(
        "--esperados",
        type=int,
        default=39,
        help="Quantidade exata de PGMs esperada (padrao: 39; 0 para nao fixar).",
    )
    parser.add_argument(
        "--manifesto", type=Path,
        help="Manifesto SHA-256 derivado do ZIP oficial (obrigatorio para um lote de 39).",
    )
    parser.add_argument(
        "--log-build", type=Path,
        help="Log do build com comando, compilador e flags para registrar a procedencia.",
    )
    parser.add_argument(
        "--saida",
        type=Path,
        required=True,
        help="Diretorio novo de saida isolada para bitstreams, reconstrucoes e CSVs.",
    )
    parser.add_argument(
        "--csv",
        type=Path,
        default=None,
        help="Caminho novo para o CSV de resultados (padrao: <saida>/resultados.csv).",
    )
    parser.add_argument(
        "--tempos",
        type=Path,
        default=None,
        help="Caminho novo para o CSV de tempos (padrao: <saida>/tempos.csv).",
    )
    parser.add_argument(
        "--parametros",
        type=str,
        default="referencia=A0;bloco=4;fora_das_categorias",
        help="Texto da coluna parametros (sem virgulas).",
    )
    parser.add_argument(
        "--encoder",
        type=Path,
        default=Path("./encoder"),
        help="Executavel do encoder (padrao: ./encoder).",
    )
    parser.add_argument(
        "--decoder",
        type=Path,
        default=Path("./decoder"),
        help="Executavel do decoder (padrao: ./decoder).",
    )
    parser.add_argument(
        "--avaliador",
        type=Path,
        default=Path("./avaliador"),
        help="Executavel do avaliador (padrao: ./avaliador).",
    )
    return parser.parse_args()


def main() -> int:
    args = parse_args()

    for proib in (",", "\n", "\r", '"'):
        if proib in args.parametros or not args.parametros:
            sys.exit("Erro: --parametros invalido para CSV.")

    for exe in (args.encoder, args.decoder, args.avaliador):
        if not exe.is_file():
            sys.exit(f"Erro: executavel nao encontrado: {exe}")

    if not args.dados.is_dir():
        sys.exit(f"Erro: diretorio de dados nao encontrado: {args.dados}")

    imagens = sorted(args.dados.glob("*.pgm"), key=lambda img: os.fsencode(img.name))
    if not imagens:
        sys.exit(f"Erro: nenhum arquivo .pgm encontrado em {args.dados}")
    if args.esperados > 0 and len(imagens) != args.esperados:
        sys.exit(
            f"Erro: esperados {args.esperados} PGMs em {args.dados}, encontrados {len(imagens)}."
        )

    csv_resultados = args.csv if args.csv is not None else args.saida / "resultados.csv"
    csv_tempos = args.tempos if args.tempos is not None else args.saida / "tempos.csv"
    dir_bitstreams = args.saida / "bitstreams"
    dir_reconstruidas = args.saida / "reconstruidas"
    arquivo_sha = args.saida / "entradas.sha256"
    arquivo_resumo = args.saida / "resumo.txt"

    parcial = args.saida / "resultados.parcial.csv"
    reservados = (parcial, arquivo_sha, arquivo_resumo, args.saida / "metadados.json",
                  args.saida / "build.log", args.saida / "INCOMPLETO")
    destinos = tuple(c.resolve() for c in (csv_resultados, csv_tempos, *reservados))
    diretorios_reservados = (dir_bitstreams.resolve(), dir_reconstruidas.resolve())
    if len(set(destinos)) != len(destinos) or any(
        destino == args.saida.resolve()
        or any(destino == pasta or pasta in destino.parents for pasta in diretorios_reservados)
        or any(outro in destino.parents for outro in destinos if outro != destino)
        for destino in destinos[:2]
    ):
        sys.exit("Erro: caminhos de saida coincidentes ou reservados.")
    for caminho in (args.saida, csv_resultados, csv_tempos):
        if os.path.lexists(caminho):
            sys.exit(f"Erro: destino ja existe ({caminho}). Informe caminhos novos.")

    hashes_antes = {img: sha256_arquivo(img) for img in imagens}
    if len(imagens) == 39 and args.manifesto is None:
        sys.exit("Erro: informe --manifesto para validar a origem dos 39 PGMs.")
    if args.manifesto:
        conferir_manifesto(args.manifesto, hashes_antes)

    args.saida.mkdir(parents=True, exist_ok=False)
    marcador = args.saida / "INCOMPLETO"
    with marcador.open("x", encoding="utf-8") as f:
        f.write("Rodada ainda nao publicada. O CSV parcial serve apenas para diagnostico.\n")
    dir_bitstreams.mkdir()
    dir_reconstruidas.mkdir()
    csv_resultados.parent.mkdir(parents=True, exist_ok=True)
    csv_tempos.parent.mkdir(parents=True, exist_ok=True)

    with arquivo_sha.open("x", encoding="utf-8") as f:
        for img in imagens:
            f.write(f"{hashes_antes[img]}  {img.name}\n")

    executaveis = {nome: getattr(args, nome).resolve()
                   for nome in ("encoder", "decoder", "avaliador")}
    metadados = registrar_metadados(args, executaveis)
    encoder_bin, decoder_bin, avaliador_bin = map(str, executaveis.values())

    # 2. Execucao encadeada isolada: encoder -> decoder -> avaliador.
    linhas_tempos = []
    for img in imagens:
        binario = dir_bitstreams / f"{img.stem}.a0.bin"
        reconstruida = dir_reconstruidas / f"{img.stem}_rec.pgm"

        t_enc = executar_etapa([encoder_bin, str(img), str(binario)])
        t_dec = executar_etapa([decoder_bin, str(binario), str(reconstruida)])
        t_ava = executar_etapa(
            [
                avaliador_bin,
                str(img),
                str(reconstruida),
                str(binario),
                "--parametros",
                args.parametros,
                "--csv",
                str(parcial),
            ]
        )
        linhas_tempos.append(
            {
                "imagem": img.name,
                "tempo_encoder_s": t_enc,
                "tempo_decoder_s": t_dec,
                "tempo_avaliador_s": t_ava,
                "respeita_60s": t_enc <= LIMITE_TEMPO_ENCODER_S,
            }
        )

    # 3. Conferencia final de integridade das entradas (SHA-256 depois).
    for img in imagens:
        if sha256_arquivo(img) != hashes_antes[img]:
            sys.exit(f"Erro critico: arquivo de entrada alterado durante a execucao: {img}")

    for nome, caminho in executaveis.items():
        if sha256_arquivo(caminho) != metadados["executaveis"][nome]["sha256"]:
            sys.exit(f"Erro: executavel alterado durante o lote: {caminho}")

    # 4. Leitura e validacao do resultados.csv gerado pelo avaliador.
    registros = validar_resultados(parcial, imagens, dir_bitstreams, args.parametros)

    # 5. Gravacao do CSV separado de tempos (enriquecido com dimensoes).
    dim_por_nome = {r[0]: (int(r[1]), int(r[2])) for r in registros}
    with csv_tempos.open("x", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        w.writerow(
            [
                "imagem",
                "largura",
                "altura",
                "tempo_encoder_s",
                "tempo_decoder_s",
                "tempo_avaliador_s",
                "respeita_60s",
            ]
        )
        for t in linhas_tempos:
            largura, altura = dim_por_nome[t["imagem"]]
            w.writerow(
                [
                    t["imagem"],
                    largura,
                    altura,
                    f"{t['tempo_encoder_s']:.6f}",
                    f"{t['tempo_decoder_s']:.6f}",
                    f"{t['tempo_avaliador_s']:.6f}",
                    "sim" if t["respeita_60s"] else "nao",
                ]
            )

    # 6. Consolidacao numerica e checagem exata em inteiros das categorias A e B.
    bpp_max = Fraction(-1)
    bpp_max_img = ""
    excede_a = []
    excede_b = []
    psnrs = []
    psnr_infinitos = []

    for r in registros:
        nome = r[0]
        largura = int(r[1])
        altura = int(r[2])
        n_bytes = int(r[3])
        pixels = largura * altura
        bpp_exato = Fraction(8 * n_bytes, pixels)

        if bpp_exato > bpp_max:
            bpp_max = bpp_exato
            bpp_max_img = nome
        if n_bytes * 4 > pixels:
            excede_a.append((nome, n_bytes, pixels, bpp_exato))
        if n_bytes * 8 > pixels:
            excede_b.append((nome, n_bytes, pixels, bpp_exato))

        if r[6] == "inf":
            psnr_infinitos.append(nome)
        else:
            val = float(r[6])
            if not math.isfinite(val):
                sys.exit(f"Erro: PSNR nao finito inesperado em {nome}: {r[6]}")
            psnrs.append((nome, val))

    elegivel_a = len(excede_a) == 0
    elegivel_b = len(excede_b) == 0
    if elegivel_b:
        enquadramento = "Elegivel nas Categorias A (<= 2,0 bpp) e B (<= 1,0 bpp)"
    elif elegivel_a:
        enquadramento = "Elegivel na Categoria A (<= 2,0 bpp); fora da Categoria B"
    else:
        enquadramento = "Fora das Categorias A e B (limites de bpp excedidos)"

    extremos = []
    if psnrs:
        psnr_min_val, psnr_min_nome = min((v, n) for n, v in psnrs)
        psnr_max_val, psnr_max_nome = max((v, n) for n, v in psnrs)
        psnr_medio_finitos = math.fsum(v for _, v in psnrs) / len(psnrs)
        extremos = [
            f"PSNR minimo finito (dB): {psnr_min_val:.6f} ({psnr_min_nome})",
            f"PSNR maximo finito (dB): {psnr_max_val:.6f} ({psnr_max_nome})",
        ]
    texto_media = (
        f"PSNR medio ({len(registros)} imagens, dB): infinito "
        f"({len(psnr_infinitos)} com MSE = 0: {', '.join(psnr_infinitos)}). "
        "Regra oficial da planilha a confirmar com o professor."
        if psnr_infinitos else
        f"PSNR medio ({len(registros)} imagens, dB): {psnr_medio_finitos:.6f}"
    )
    if psnr_infinitos:
        extremos.append(f"Media auxiliar apenas das {len(psnrs)} finitas: {psnr_medio_finitos:.6f} dB"
                        if psnrs else "Nenhum PSNR finito para calcular media ou extremos.")

    t_enc_max = max(linhas_tempos, key=lambda x: x["tempo_encoder_s"])
    t_enc_total = sum(x["tempo_encoder_s"] for x in linhas_tempos)
    t_dec_total = sum(x["tempo_decoder_s"] for x in linhas_tempos)
    t_ava_total = sum(x["tempo_avaliador_s"] for x in linhas_tempos)
    todas_no_tempo = all(x["respeita_60s"] for x in linhas_tempos)

    commit = metadados["commit"]
    resumo_linhas = [
        f"Commit Git: {commit}",
        f"Parametros: {args.parametros}",
        f"Imagens processadas: {len(registros)} (SHA-256 conferido antes e depois: OK)",
        f"Enquadramento: {enquadramento}",
        f"Categoria A (<= 2.0 bpp exato em inteiros): {'SIM' if elegivel_a else 'NAO'} ({len(excede_a)}/{len(registros)} excedem)",
        f"Categoria B (<= 1.0 bpp exato em inteiros): {'SIM' if elegivel_b else 'NAO'} ({len(excede_b)}/{len(registros)} excedem)",
        f"bpp maximo real: {float(bpp_max):.9f} ({bpp_max_img})",
        texto_media,
        *extremos,
        f"Tempo maximo encoder: {t_enc_max['tempo_encoder_s']:.6f} s ({t_enc_max['imagem']}) | limite 60 s: {'OK' if todas_no_tempo else 'EXCEDEU'}",
        f"Tempo total lote: encoder={t_enc_total:.4f} s, decoder={t_dec_total:.4f} s, avaliador={t_ava_total:.4f} s",
        f"CSV resultados: {csv_resultados}",
        f"CSV tempos: {csv_tempos}",
        f"Hashes entradas: {arquivo_sha}",
    ]
    resumo_texto = "\n".join(resumo_linhas) + "\n"
    with arquivo_resumo.open("x", encoding="utf-8") as f:
        f.write(resumo_texto)
    publicar_resultados(parcial, csv_resultados)
    parcial.unlink()
    marcador.unlink()
    print(resumo_texto, end="")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, RuntimeError, csv.Error) as erro:
        sys.exit(f"Erro: {erro}")
