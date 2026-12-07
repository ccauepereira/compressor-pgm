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
PARAMETROS = {
    "a0": "referencia=A0;bloco=4;fora_das_categorias",
    "a1": "variante=A1;bloco=4;um_tom=16bits;dois_tons=31bits",
}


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
        ).rstrip("\r\n")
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
        "formato": args.formato,
        "parametros": args.parametros,
        "corte": args.corte or "media",
        "fontes_c": identificar_fontes_c(args.fontes_c),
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


def identificar_fontes_c(raiz: Path | None) -> dict:
    if raiz is None:
        return {"procedencia": "nao informada; hashes dos binarios registrados separadamente"}
    arquivos = [raiz / "Makefile"]
    for pasta in ("apps", "include", "src"):
        arquivos.extend(sorted((raiz / pasta).rglob("*.[ch]")))
    if len(arquivos) < 4 or any(not p.is_file() for p in arquivos):
        raise ValueError("Informe em --fontes-c a arvore C usada no build isolado.")
    return {
        "raiz": str(raiz.resolve()),
        "commit": consultar_git(raiz, "rev-parse", "HEAD"),
        "estado_local": consultar_git(raiz, "status", "--porcelain", "-uall"),
        "observacao": "Arvore declarada pelo operador; conferir build.log e hashes dos binarios.",
        "sha256": {str(p.relative_to(raiz)): sha256_arquivo(p) for p in arquivos},
    }


def validar_resultados(caminho: Path, imagens: list[Path], bitstreams: Path,
                       parametros: str, formato: str) -> list[list[str]]:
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
        if lado != altura or lado not in (128, 256, 512, 1024):
            raise ValueError(f"Dimensoes invalidas no CSV para {img.name}.")
        bpp, mse, psnr = map(float, r[4:7])
        binario = bitstreams / f"{img.stem}.{formato}.bin"
        psnr_inconsistente = False
        if mse > 0 and math.isfinite(psnr):
            mse_min = max(1.0 / (lado * altura), mse - 0.00005)
            mse_max = mse + 0.00005
            psnr_min = 10.0 * math.log10(65025.0 / mse_max) - 0.000001
            psnr_max = 10.0 * math.log10(65025.0 / mse_min) + 0.000001
            psnr_inconsistente = not (psnr_min <= psnr <= psnr_max)
        if (lado != altura or lado not in (128, 256, 512, 1024)
                or tamanho <= 0 or tamanho != binario.stat().st_size
                or not math.isfinite(bpp) or abs(bpp - 8 * tamanho / (lado * altura)) > 0.000000500001
                or not math.isfinite(mse) or not 0 <= mse <= 65025
                or (r[6] == "inf" and mse != 0)
                or (r[6] != "inf" and (not math.isfinite(psnr) or psnr < 0))
                or (mse == 0 and math.isfinite(psnr) and psnr < 10 * math.log10(65025 / 0.00005) - 0.0000005)
                or psnr_inconsistente):
            # MSE positivo muito pequeno pode aparecer como 0.0000 no CSV.
            raise ValueError(f"Metadados ou metricas inconsistentes para {img.name}.")
        if r[7] != parametros:
            raise ValueError(f"Parametros inesperados no CSV para {img.name}.")
    return registros


def conferir_versao(binario: Path, formato: str) -> None:
    with binario.open("rb") as f:
        cabecalho = f.read(2)
    versao = {"a0": 1, "a1": 2}[formato]
    if len(cabecalho) != 2 or cabecalho[0] != 0xAB or cabecalho[1] >> 5 != versao:
        raise ValueError(f"Cabecalho de {binario} nao corresponde ao formato {formato}.")


def ler_reconstrucao(caminho: Path) -> tuple[tuple[int, int, int], bytes]:
    # Le PGM P2 ou P5 (incluindo comentarios e separadores validos), retornando
    # (largura, altura, maxval) e o raster normalizado de 1 byte por pixel.
    dados = caminho.read_bytes()
    n = len(dados)
    pos = 0
    espacos = (0x20, 0x09, 0x0A, 0x0D, 0x0B, 0x0C)

    def pular_espacos_e_comentarios() -> None:
        nonlocal pos
        while pos < n:
            b = dados[pos]
            if b in espacos:
                pos += 1
            elif b == 0x23:
                while pos < n and dados[pos] not in (0x0A, 0x0D):
                    pos += 1
            else:
                break

    def ler_token() -> bytes:
        nonlocal pos
        pular_espacos_e_comentarios()
        if pos >= n:
            raise ValueError(f"Cabecalho ou amostras PGM incompletos: {caminho}")
        ini = pos
        while pos < n and dados[pos] not in espacos and dados[pos] != 0x23:
            if dados[pos] == 0x00:
                raise ValueError(f"Byte NUL invalido no cabecalho ou texto PGM: {caminho}")
            pos += 1
        return dados[ini:pos]

    formato = ler_token()
    if formato not in (b"P2", b"P5"):
        raise ValueError(f"Reconstrucao PGM sem assinatura P2 ou P5 valida: {caminho}")
    try:
        tokens = [ler_token() for _ in range(3)]
        if not all(t.isdigit() for t in tokens):
            raise ValueError("Campos PGM devem ser inteiros decimais positivos.")
        largura, altura, maxval = map(int, tokens)
    except (UnicodeDecodeError, ValueError) as exc:
        raise ValueError(f"Cabecalho PGM invalido: {caminho}") from exc
    if largura != altura or largura not in (128, 256, 512, 1024) or not 1 <= maxval <= 255:
        raise ValueError(f"Dimensoes ou maxval invalidos: {caminho}")

    total_pixels = largura * altura
    if formato == b"P5":
        # Em P5, apenas um unico caractere de espaco separa maxval do raster binario.
        if pos >= n or dados[pos] not in espacos:
            raise ValueError(f"Separador de raster P5 ausente ou invalido: {caminho}")
        # Reconhece CRLF pela linha da assinatura, como o leitor C.
        if dados.startswith(b"P5\r\n") and dados[pos:pos + 2] == b"\r\n":
            pos += 1
        pos += 1
        raster = dados[pos:pos + total_pixels]
        if dados[pos + total_pixels:] not in (b"", b"\n"):
            raise ValueError(f"Dados extras apos o raster P5: {caminho}")
        if len(raster) != total_pixels or max(raster) > maxval:
            raise ValueError(f"Raster P5 invalido: {caminho}")
        return (largura, altura, maxval), raster

    amostras = bytearray(total_pixels)
    for i in range(total_pixels):
        tok = ler_token()
        if not tok.isdigit():
            raise ValueError(f"Amostra P2 invalida: {caminho}")
        val = int(tok)
        if not 0 <= val <= maxval:
            raise ValueError(f"Amostra P2 fora da faixa 0..{maxval}: {caminho}")
        amostras[i] = val
    pular_espacos_e_comentarios()
    if pos != n:
        raise ValueError(f"Dados extras apos o raster P2: {caminho}")
    return (largura, altura, maxval), bytes(amostras)


def comparar_reconstrucoes(a0: Path, a1: Path, nome: str) -> tuple[int, int, int]:
    metadados_a0, pixels_a0 = ler_reconstrucao(a0)
    metadados_a1, pixels_a1 = ler_reconstrucao(a1)
    if metadados_a0 != metadados_a1:
        raise ValueError(f"{nome}: largura/altura/maxval divergentes "
                         f"(A0={metadados_a0}, A1={metadados_a1}).")
    if pixels_a0 != pixels_a1:
        posicao = next(i for i, (p0, p1) in enumerate(zip(pixels_a0, pixels_a1)) if p0 != p1)
        y, x = divmod(posicao, metadados_a0[0])
        raise ValueError(f"{nome}: pixel divergente em (x={x}, y={y}), "
                         f"A0={pixels_a0[posicao]}, A1={pixels_a1[posicao]}.")
    return metadados_a0


def gravar_comparacao(caminho: Path, registros_a0: list[list[str]],
                     registros_a1: list[list[str]],
                     reconstrucoes: dict[str, tuple[int, int, int]]) -> None:
    with caminho.open("x", encoding="utf-8", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(("imagem", "largura", "altura", "maxval", "pixels_comparados",
                    "pixels_diferentes", "bytes_a0", "bytes_a1", "economia_bytes",
                    "reducao_percentual", "bpp_a0", "bpp_a1", "cat_a_a0", "cat_a_a1",
                    "cat_b_a0", "cat_b_a1", "mse_a0", "mse_a1", "psnr_a0", "psnr_a1",
                    "qualidade"))
        for a0, a1 in zip(registros_a0, registros_a1):
            nome = a1[0]
            largura, altura, maxval = reconstrucoes[nome]
            if a0[1:3] != a1[1:3] or tuple(map(int, a1[1:3])) != (largura, altura) or a0[5:7] != a1[5:7]:
                raise ValueError(f"Dimensoes ou metricas dos CSVs divergem para {nome}.")
            pixels = largura * altura
            bytes_a0, bytes_a1 = int(a0[3]), int(a1[3])
            economia = bytes_a0 - bytes_a1
            w.writerow((nome, largura, altura, maxval, pixels, 0, bytes_a0, bytes_a1,
                        economia, f"{100 * economia / bytes_a0:.6f}", a0[4], a1[4],
                        "sim" if 4 * bytes_a0 <= pixels else "nao",
                        "sim" if 4 * bytes_a1 <= pixels else "nao",
                        "sim" if 8 * bytes_a0 <= pixels else "nao",
                        "sim" if 8 * bytes_a1 <= pixels else "nao",
                        a0[5], a1[5], a0[6], a1[6],
                        "ambas_exatas" if a1[6] == "inf" else "metricas_iguais"))


def publicar_resultados(parcial: Path, destino: Path) -> None:
    # Prepara os bytes no diretorio de destino e publica sem substituir arquivos.
    with tempfile.TemporaryDirectory(prefix=".lote-", dir=destino.parent) as pasta:
        pronto = Path(pasta) / "resultados.csv"
        shutil.copyfile(parcial, pronto)
        os.link(pronto, destino)


def conferir_metricas_pixels(registro: list[str], sse: int, pixels: int) -> None:
    mse = sse / pixels
    if abs(float(registro[5]) - mse) > 0.0000500001:
        raise ValueError(f"MSE do avaliador diverge dos pixels em {registro[0]}.")
    if sse == 0:
        if registro[6] != "inf":
            raise ValueError(f"PSNR deveria ser inf em {registro[0]}.")
    elif (not math.isfinite(float(registro[6])) or
          abs(float(registro[6]) - 10 * math.log10(65025 / mse)) > 0.000000500001):
        raise ValueError(f"PSNR do avaliador diverge dos pixels em {registro[0]}.")


def medir_comparacao(img: Path, saida: Path, registros: dict) -> dict:
    metadados, original = ler_reconstrucao(img)
    largura, altura, maxval = metadados
    erros = {}
    sse = {}
    tamanhos = {}
    for modo in ("a1", "a2"):
        pasta = saida / modo
        info, raster = ler_reconstrucao(pasta / "reconstruidas" / f"{img.stem}_rec.pgm")
        if info != metadados:
            raise ValueError(f"{img.name}: dimensoes/maxval de {modo} divergem do original.")
        registro = registros[modo][img.name]
        if tuple(map(int, registro[1:3])) != metadados[:2]:
            raise ValueError(f"{img.name}: dimensoes do CSV divergem do original.")
        erros[modo] = [(p - r) ** 2 for p, r in zip(original, raster)]
        sse[modo] = sum(erros[modo])
        conferir_metricas_pixels(registro, sse[modo], len(original))
        tamanhos[modo] = (pasta / "bitstreams" / f"{img.stem}.a1.bin").stat().st_size
    contagens = {"melhora": 0, "empata": 0, "piora": 0}
    somas = {"a1": 0, "a2": 0}
    primeira_piora = ""
    for y in range(0, altura, 4):
        for x in range(0, largura, 4):
            blocos = {modo: sum(erros[modo][(y + dy) * largura + x + dx]
                               for dy in range(4) for dx in range(4))
                      for modo in ("a1", "a2")}
            for modo in somas:
                somas[modo] += blocos[modo]
            if blocos["a2"] < blocos["a1"]:
                contagens["melhora"] += 1
            elif blocos["a2"] == blocos["a1"]:
                contagens["empata"] += 1
            else:
                contagens["piora"] += 1
                if not primeira_piora:
                    primeira_piora = f"x={x};y={y};sse_a1={blocos['a1']};sse_a2={blocos['a2']}"
    if somas != sse:
        raise ValueError(f"Soma dos SSEs por bloco diverge do total em {img.name}.")
    linha = dict(imagem=img.name, largura=largura, altura=altura, maxval=maxval,
                 sse_a1=sse["a1"], sse_a2=sse["a2"],
                 soma_blocos_a1=somas["a1"], soma_blocos_a2=somas["a2"],
                 blocos_melhoram=contagens["melhora"], blocos_empatam=contagens["empata"],
                 blocos_pioram=contagens["piora"], primeira_piora=primeira_piora)
    for modo in ("a1", "a2"):
        tamanho = tamanhos[modo]
        linha.update({f"bytes_{modo}": tamanho, f"bpp_{modo}": 8 * tamanho / len(original),
                      f"cat_a_{modo}": 4 * tamanho <= len(original),
                      f"cat_b_{modo}": 8 * tamanho <= len(original),
                      f"psnr_{modo}": registros[modo][img.name][6]})
    return linha


def executar_comparacao_a1_a2(args: argparse.Namespace) -> int:
    if args.csv or args.tempos or args.parametros or args.formato or args.corte or args.comparar_a0:
        raise ValueError("Comparacao A1/A2 define formatos, parametros e CSVs dentro da saida.")
    if args.fontes_c is None:
        raise ValueError("Comparacao A1/A2 requer --fontes-c para identificar a arvore compilada.")
    fontes = identificar_fontes_c(args.fontes_c)
    args.saida.mkdir(parents=True, exist_ok=False)
    marcador = args.saida / "INCOMPLETO"
    marcador.write_text("Comparacao ainda incompleta.\n", encoding="utf-8")
    try:
        registros = {}
        for modo, corte in (("a1", "media"), ("a2", "otimo")):
            cmd = [sys.executable, "-B", str(Path(__file__).resolve()),
                   "--dados", str(args.dados.resolve()), "--esperados", str(args.esperados),
                   "--saida", str((args.saida / modo).resolve()),
                   "--formato", "a1", "--corte", corte, "--fontes-c", str(args.fontes_c.resolve())]
            for opcao in ("encoder", "decoder", "avaliador", "manifesto", "log_build"):
                valor = getattr(args, opcao)
                if valor is not None:
                    cmd.extend(["--" + opcao.replace("_", "-"), str(valor.resolve())])
            executar_etapa(cmd)
            with (args.saida / modo / "resultados.csv").open(newline="") as f:
                registros[modo] = {r[0]: r for r in list(csv.reader(f))[1:]}
        if identificar_fontes_c(args.fontes_c) != fontes:
            raise ValueError("Fontes C alterados durante a comparacao.")
        imagens = sorted(args.dados.glob("*.pgm"), key=lambda p: os.fsencode(p.name))
        metadados = {}
        for modo in ("a1", "a2"):
            pasta = args.saida / modo
            metadados[modo] = json.loads((pasta / "metadados.json").read_text())
            conferir_manifesto(pasta / "entradas.sha256", {p: sha256_arquivo(p) for p in imagens})
        if metadados["a1"]["executaveis"] != metadados["a2"]["executaveis"]:
            raise ValueError("Executaveis divergentes entre A1 e A2.")
        parcial = args.saida / "comparacao.parcial.csv"
        with parcial.open("x", newline="", encoding="utf-8") as f:
            escritor = None
            for img in imagens:
                linha = medir_comparacao(img, args.saida, registros)
                if escritor is None:
                    escritor = csv.DictWriter(f, fieldnames=list(linha), lineterminator="\n")
                    escritor.writeheader()
                escritor.writerow(linha)
                f.flush()
                if linha["blocos_pioram"] or linha["bytes_a1"] != linha["bytes_a2"]:
                    raise ValueError(f"{img.name}: A2 piora bloco ou bytes A1/A2 divergem; "
                                     f"consulte {parcial}.")
        with (args.saida / "metadados.json").open("x", encoding="utf-8") as f:
            json.dump({"fontes_c": fontes, "rodadas": metadados,
                       "script_sha256": sha256_arquivo(Path(__file__))}, f, indent=2)
        publicar_resultados(parcial, args.saida / "comparacao.csv")
        parcial.unlink()
        marcador.unlink()
    except (OSError, ValueError, RuntimeError, csv.Error) as erro:
        (args.saida / "falha.txt").write_text(str(erro) + "\n", encoding="utf-8")
        raise
    print(f"Comparacao A1/A2 concluida: {len(imagens)} imagens; {args.saida}")
    return 0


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
        help="Texto da coluna parametros (sem virgulas).",
    )
    parser.add_argument("--formato", choices=PARAMETROS,
                        help="Formato explicito do encoder (sem a opcao, usa o padrao A0).")
    parser.add_argument("--comparar-a0", type=Path,
                        help="Lote A0 concluido, com CSV padrao e os mesmos executaveis e entradas.")
    parser.add_argument("--comparar-a1-a2", action="store_true",
                        help="Executa A1/media e A1/otimo em subdiretorios novos e confere SSE por bloco.")
    parser.add_argument("--corte", choices=("media", "otimo"),
                        help="Estrategia explicita do encoder atual.")
    parser.add_argument("--fontes-c", type=Path,
                        help="Arvore dos fontes usada no build, para registrar hashes e estado Git.")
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
    if args.comparar_a1_a2:
        return executar_comparacao_a1_a2(args)
    # O encoder historico A0 aceita somente os dois caminhos posicionais.
    opcoes_encoder = ["--formato", args.formato] if args.formato else []
    args.formato = args.formato or "a0"
    if args.corte:
        if args.formato != "a1" or args.comparar_a0:
            raise ValueError("--corte requer --formato a1 sem --comparar-a0.")
        opcoes_encoder.extend(["--corte", args.corte])
    if args.parametros is None:
        args.parametros = PARAMETROS[args.formato]
        if args.corte:
            variante = "A2" if args.corte == "otimo" else "A1"
            args.parametros = f"variante={variante};bloco=4;corte={args.corte};formato=A1"
    if args.comparar_a0 and args.formato != "a1":
        sys.exit("Erro: --comparar-a0 requer --formato a1.")

    for proib in (",", "\n", "\r", '"'):
        if proib in args.parametros or not args.parametros:
            sys.exit("Erro: --parametros invalido para CSV.")

    for exe in (args.encoder, args.decoder, args.avaliador):
        if not exe.is_file():
            sys.exit(f"Erro: executavel nao encontrado: {exe}")

    if not args.dados.is_dir():
        sys.exit(f"Erro: diretorio de dados nao encontrado: {args.dados}")

    imagens = sorted(args.dados.glob("*.pgm"), key=lambda img: os.fsencode(img.name))
    nao_arquivos = [img for img in imagens if not img.is_file()]
    if nao_arquivos:
        sys.exit(f"Erro: entrada .pgm nao e arquivo regular: {nao_arquivos[0]}")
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
    tempos_parcial = args.saida / "tempos.parcial.csv"
    comparacao_parcial = args.saida / "comparacao.parcial.csv"
    comparacao = args.saida / "comparacao.csv"
    reservados = (parcial, tempos_parcial, arquivo_sha, arquivo_resumo,
                  args.saida / "metadados.json", args.saida / "build.log",
                  args.saida / "INCOMPLETO", comparacao_parcial, comparacao)
    saida_resolvida = args.saida.resolve()
    destinos = tuple(c.resolve() for c in (csv_resultados, csv_tempos, *reservados))
    diretorios_reservados = (dir_bitstreams.resolve(), dir_reconstruidas.resolve())
    if len(set(destinos)) != len(destinos) or any(
        destino == saida_resolvida
        or destino in saida_resolvida.parents
        or any(destino == pasta or pasta in destino.parents for pasta in diretorios_reservados)
        or any(outro in destino.parents or destino in outro.parents
               for outro in destinos if outro != destino)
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

    if args.comparar_a0:
        referencia = args.comparar_a0
        if os.path.lexists(referencia / "INCOMPLETO"):
            raise ValueError(f"Lote A0 incompleto: {referencia}")
        conferir_manifesto(referencia / "entradas.sha256", hashes_antes)
        dados_a0 = json.loads((referencia / "metadados.json").read_text(encoding="utf-8"))
        if (not isinstance(dados_a0, dict)
                or dados_a0.get("formato") != "a0"
                or not isinstance(dados_a0.get("parametros"), str)
                or not isinstance(dados_a0.get("executaveis"), dict)
                or any(
                    not isinstance(dados_a0["executaveis"].get(nome), dict)
                    or dados_a0["executaveis"][nome].get("sha256") != dados["sha256"]
                    for nome, dados in metadados["executaveis"].items()
                )):
            raise ValueError("Lote A0 sem formato, parametros ou executaveis correspondentes.")
        registros_a0 = validar_resultados(referencia / "resultados.csv", imagens,
                                           referencia / "bitstreams", dados_a0["parametros"], "a0")

    # 2. Execucao encadeada isolada: encoder -> decoder -> avaliador.
    linhas_tempos = []
    reconstrucoes = {}
    for img in imagens:
        binario = dir_bitstreams / f"{img.stem}.{args.formato}.bin"
        reconstruida = dir_reconstruidas / f"{img.stem}_rec.pgm"

        if os.path.lexists(binario) or os.path.lexists(reconstruida):
            raise ValueError(f"Saida preexistente para {img.name}.")
        t_enc = executar_etapa([encoder_bin, str(img), str(binario), *opcoes_encoder])
        if not binario.is_file() or binario.is_symlink():
            raise ValueError(f"Encoder terminou sem produzir arquivo novo: {binario}.")
        conferir_versao(binario, args.formato)
        t_dec = executar_etapa([decoder_bin, str(binario), str(reconstruida)])
        if not reconstruida.is_file() or reconstruida.is_symlink():
            raise ValueError(f"Decoder terminou sem produzir {reconstruida}.")
        if args.comparar_a0:
            conferir_versao(referencia / "bitstreams" / f"{img.stem}.a0.bin", "a0")
            reconstrucoes[img.name] = comparar_reconstrucoes(
                referencia / "reconstruidas" / reconstruida.name, reconstruida, img.name
            )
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
    registros = validar_resultados(parcial, imagens, dir_bitstreams, args.parametros, args.formato)
    if args.comparar_a0:
        gravar_comparacao(comparacao_parcial, registros_a0, registros, reconstrucoes)

    # 5. Gravacao do CSV separado de tempos em arquivo parcial (LF uniforme).
    dim_por_nome = {r[0]: (int(r[1]), int(r[2])) for r in registros}
    with tempos_parcial.open("x", encoding="utf-8", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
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
    bpp_max_imgs = []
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
            bpp_max_imgs = [nome]
        elif bpp_exato == bpp_max:
            bpp_max_imgs.append(nome)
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
        enquadramento = (
            "Dentro dos tetos de bpp das Categorias A (<= 2,0 bpp) e B (<= 1,0 bpp); "
            "demais regras e tempo no Lab pendentes"
        )
    elif elegivel_a:
        enquadramento = (
            "Dentro do teto de bpp da Categoria A (<= 2,0 bpp); "
            "fora da Categoria B (demais regras e tempo no Lab pendentes)"
        )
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

    if len(bpp_max_imgs) == 1:
        detalhe_bpp_max = bpp_max_imgs[0]
    else:
        detalhe_bpp_max = f"{bpp_max_imgs[0]} e mais {len(bpp_max_imgs) - 1} empates"

    linhas_comparacao_resumo = []
    if args.comparar_a0:
        total_pixels = sum(int(r[1]) * int(r[2]) for r in registros)
        soma_bytes_a0 = sum(int(r[3]) for r in registros_a0)
        soma_bytes_a1 = sum(int(r[3]) for r in registros)
        economia_agregada = soma_bytes_a0 - soma_bytes_a1
        reducao_agregada_pct = 100.0 * economia_agregada / soma_bytes_a0
        reducoes_ind = [
            (100.0 * (int(a0[3]) - int(a1[3])) / int(a0[3]), a1[0])
            for a0, a1 in zip(registros_a0, registros)
        ]
        min_pct, min_nome = min(reducoes_ind)
        max_pct, max_nome = max(reducoes_ind)
        media_reducoes_ind = math.fsum(p for p, _ in reducoes_ind) / len(reducoes_ind)
        cat_a_a0 = sum(1 for r in registros_a0 if int(r[3]) * 4 <= int(r[1]) * int(r[2]))
        cat_b_a0 = sum(1 for r in registros_a0 if int(r[3]) * 8 <= int(r[1]) * int(r[2]))
        linhas_comparacao_resumo = [
            f"Comparacao A0 x A1: {total_pixels} pixels comparados, 0 diferentes",
            (
                f"Bytes totais: A0={soma_bytes_a0}, A1={soma_bytes_a1}, "
                f"economia agregada={economia_agregada} bytes ({reducao_agregada_pct:.6f}%)"
            ),
            (
                f"Reducao individual (distinta da agregada): min={min_pct:.6f}% ({min_nome}), "
                f"max={max_pct:.6f}% ({max_nome}), media simples={media_reducoes_ind:.6f}%"
            ),
            (
                f"Tetos por imagem (inteiros): Cat A A0={cat_a_a0}/{len(registros)} -> "
                f"A1={len(registros) - len(excede_a)}/{len(registros)} | "
                f"Cat B A0={cat_b_a0}/{len(registros)} -> "
                f"A1={len(registros) - len(excede_b)}/{len(registros)}"
            ),
            f"CSV comparacao: {comparacao}",
        ]

    commit = metadados["commit"]
    resumo_linhas = [
        f"Commit Git: {commit}",
        f"Parametros: {args.parametros}",
        f"Imagens processadas: {len(registros)} (SHA-256 conferido antes e depois: OK)",
        f"Enquadramento: {enquadramento}",
        f"Categoria A (<= 2.0 bpp exato em inteiros): {'SIM' if elegivel_a else 'NAO'} ({len(excede_a)}/{len(registros)} excedem)",
        f"Categoria B (<= 1.0 bpp exato em inteiros): {'SIM' if elegivel_b else 'NAO'} ({len(excede_b)}/{len(registros)} excedem)",
        f"bpp maximo real: {float(bpp_max):.9f} ({detalhe_bpp_max})",
        texto_media,
        *extremos,
        *linhas_comparacao_resumo,
        (
            f"Tempo maximo encoder: {t_enc_max['tempo_encoder_s']:.6f} s ({t_enc_max['imagem']}) | "
            f"medicao local ({'<= 60 s' if todas_no_tempo else 'EXCEDEU 60 s'}; verificar no Lab)"
        ),
        f"Tempo total lote: encoder={t_enc_total:.4f} s, decoder={t_dec_total:.4f} s, avaliador={t_ava_total:.4f} s",
        f"CSV resultados: {csv_resultados}",
        f"CSV tempos: {csv_tempos}",
        f"Hashes entradas: {arquivo_sha}",
    ]
    resumo_texto = "\n".join(resumo_linhas) + "\n"
    with arquivo_resumo.open("x", encoding="utf-8") as f:
        f.write(resumo_texto)
    publicar_resultados(parcial, csv_resultados)
    publicar_resultados(tempos_parcial, csv_tempos)
    if args.comparar_a0:
        os.link(comparacao_parcial, comparacao)
        comparacao_parcial.unlink()
    parcial.unlink()
    tempos_parcial.unlink()
    marcador.unlink()
    print(resumo_texto, end="")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, RuntimeError, csv.Error) as erro:
        sys.exit(f"Erro: {erro}")
