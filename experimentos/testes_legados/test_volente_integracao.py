#!/usr/bin/env python3
"""Bancada independente da CLI V0. Os artefatos ficam fora do checkout."""

import argparse
import csv
import hashlib
import math
from fractions import Fraction
from itertools import combinations
from pathlib import Path
import re
import signal
import subprocess
import tempfile
import time


V0 = ("--formato", "v0")
VOLENTE = (*V0, "--volente", "guloso")


def executar(programa, *argumentos, falha=None, **opcoes):
    comando = [str(programa), *map(str, argumentos)]
    inicio = time.perf_counter()
    processo = subprocess.run(comando, capture_output=True, text=True,
                              timeout=60, **opcoes)
    tempo = time.perf_counter() - inicio
    if falha is None:
        assert processo.returncode == 0, (comando, processo.stderr)
    else:
        assert processo.returncode == 1 and falha in processo.stderr, (
            comando, processo.returncode, processo.stderr)
    return tempo


def sintetica(caminho, maxval):
    def amostra(x, y):
        if y < 32:
            if x < 64:
                return maxval // 5
            if (x, y) == (64, 0):
                return maxval  # Um quadrante muda de custo e o fluxo ganha padding.
            return maxval * (1 + 2 * (y % 8 // 4) + x % 8 // 4) // 5
        if y < 64:
            return x * maxval // 127
        if y < 96:
            return maxval if x == 61 + y % 3 else maxval // 7
        return (17 * x + 29 * y + x * y % 47) % (maxval + 1)

    raster = bytes(amostra(x, y) for y in range(128) for x in range(128))
    caminho.write_bytes(f"P5\n128 128\n{maxval}\n".encode() + raster)


def ler_p5(caminho):
    dados = caminho.read_bytes()
    # Apenas o perfil P5 sem comentários usado pelas fixtures e pelo decoder.
    cab = re.match(rb"P5\n([0-9]+) ([0-9]+)\n([0-9]+)\n", dados)
    assert cab is not None, caminho
    largura, altura, maxval = map(int, cab.groups())
    fim = cab.end() + altura * largura
    raster = dados[cab.end():fim]
    assert len(raster) == largura * altura and dados[fim:] in (b"", b"\n")
    assert max(raster) <= maxval
    return (largura, altura, maxval), raster


def sse(original, reconstruido):
    return sum((a - b) ** 2 for a, b in zip(original, reconstruido, strict=True))


def tom(amostras):
    return math.floor(Fraction(sum(amostras), len(amostras)) + Fraction(1, 2))


def a2_referencia(pixels):
    if min(pixels) == max(pixels):
        return pixels
    # Avalia grupos diretamente em ordem espacial. Em empate conserva o corte
    # pela média e depois o primeiro limiar distinto que melhora o resultado.
    limiares = [math.ceil(Fraction(sum(pixels), 16)), *sorted(set(pixels))[1:]]
    melhor = None
    melhor_erro = math.inf
    for limiar in limiares:
        baixos = [p for p in pixels if p < limiar]
        altos = [p for p in pixels if p >= limiar]
        baixo, alto = tom(baixos), tom(altos)
        rec = bytes(baixo if p < limiar else alto for p in pixels)
        erro = sse(pixels, rec)
        if erro < melhor_erro:
            melhor, melhor_erro = rec, erro
    return melhor


def payload_a1(pixels):
    t0 = pixels[0]
    t1 = next((p for p in pixels if p != t0), t0)
    mapa = "" if t0 == t1 else "".join("1" if p == t1 else "0" for p in pixels[1:])
    return f"{t0:08b}{t1:08b}" + mapa


def coordenadas(lado):
    for y in range(0, lado, 8):
        for x in range(0, lado, 8):
            yield [(y + dy) * lado + x + dx for dy in range(8) for dx in range(8)]


def simular(lado, maxval, raster, promover):
    controle = 0x62 + 8 * (128, 256, 512, 1024).index(lado)
    cabecalho = (bytes((0xAB, controle)) if maxval == 255
                 else bytes((0xAB, controle + 1, maxval)))
    opcoes, candidatos = [], []
    for indice, posicoes in enumerate(coordenadas(lado)):
        original = bytes(raster[i] for i in posicoes)
        seguro = bytes([tom(original)]) * 64
        base = f"{seguro[0]:09b}"
        detalhado = bytearray(64)
        segmentos = ["1"]
        for y, x in ((0, 0), (0, 4), (4, 0), (4, 4)):
            q = [8 * (y + dy) + x + dx for dy in range(4) for dx in range(4)]
            rec = a2_referencia(bytes(original[i] for i in q))
            for i, pixel in zip(q, rec, strict=True):
                detalhado[i] = pixel
            segmentos.append(payload_a1(rec))
        detalhe = "".join(segmentos)
        ganho = sse(original, seguro) - sse(original, detalhado)
        custo = len(detalhe) - len(base)
        assert ganho >= 0 and custo in (56, 71, 86, 101, 116)
        if promover and ganho:
            candidatos.append((-Fraction(ganho, custo), custo, indice))
        opcoes.append(((base, seguro), (detalhe, detalhado)))

    folga = lado ** 2 - 8 * len(cabecalho) - 9 * len(opcoes)
    promovidos = set()
    for _, custo, indice in sorted(candidatos):
        if custo <= folga:
            promovidos.add(indice)
            folga -= custo
    raster_simulado = bytearray(len(raster))
    payload = []
    for indice, posicoes in enumerate(coordenadas(lado)):
        bits, pixels = opcoes[indice][indice in promovidos]
        payload.append(bits)
        for pos, pixel in zip(posicoes, pixels, strict=True):
            raster_simulado[pos] = pixel
    bits = "".join(payload)
    padding = -len(bits) % 8
    dados = cabecalho + (int(bits, 2) << padding).to_bytes((len(bits) + 7) // 8, "big")
    return dados, raster_simulado, promovidos, padding


def medir(programas, origem, pasta, nome, promover):
    encoder, decoder, avaliador = programas
    dimensoes, original = ler_p5(origem)
    largura, altura, maxval = dimensoes
    binario, pgm, csv_path = (pasta / f"{nome}.{ext}" for ext in ("bin", "pgm", "csv"))
    segundos = executar(encoder, origem, binario, *(VOLENTE if promover else V0))
    executar(decoder, binario, pgm)
    executar(avaliador, origem, pgm, binario, "--csv", csv_path, "--parametros", nome)
    assert pgm.is_file() and binario.is_file()
    dims_rec, raster_rec = ler_p5(pgm)
    esperado, simulado, promovidos, padding = simular(largura, maxval, original, promover)
    assert dimensoes == dims_rec and len(original) == len(raster_rec)
    assert raster_rec == simulado, (origem, nome, "raster diferente da simulação")
    dados = binario.read_bytes()
    assert dados == esperado, (origem, nome, "bitstream diferente da simulação")
    assert len(dados) == len(esperado) == binario.stat().st_size
    assert 8 * len(dados) <= largura * altura
    if promover:
        assert promovidos
    total = sse(original, raster_rec)
    por_bloco = [sum((original[i] - raster_rec[i]) ** 2 for i in pos)
                 for pos in coordenadas(largura)]
    assert total == sum(por_bloco) == sse(original, simulado)
    mse = total / len(original)
    bpp = len(dados) * 8 / len(original)
    psnr = 10 * math.log10(255 ** 2 / mse) if mse else math.inf
    with csv_path.open(newline="") as arquivo:
        linha, = csv.DictReader(arquivo)
    assert linha == dict(imagem=origem.name, largura=str(largura), altura=str(altura),
                         bytes=str(len(dados)), bpp=f"{bpp:.6f}", mse=f"{mse:.4f}",
                         psnr=f"{psnr:.6f}", parametros=nome), linha
    print(f"{origem.name} {nome}: {largura}x{altura} maxval={maxval} "
          f"bytes={len(dados)} bpp={bpp:.9f} sse={total} mse={mse:.4f} "
          f"psnr={psnr:.6f} promocoes={len(promovidos)} padding={padding} "
          f"encoder={segundos:.6f}s")
    return dados, padding, por_bloco


def comparar(programas, origem, pasta):
    pasta.mkdir()
    base = medir(programas, origem, pasta, "base", False)
    volente = medir(programas, origem, pasta, "volente", True)
    assert all(b >= v for b, v in zip(base[2], volente[2], strict=True))
    assert sum(base[2]) > sum(volente[2])
    return volente[0], volente[1]


def testar_oraculos():
    itens = ((230400, 116), (172800, 101), (172800, 101), (0, 56))

    def melhor(opcoes, folga):
        return max(sum(g for g, _ in grupo)
                   for n in range(len(opcoes) + 1)
                   for grupo in combinations(opcoes, n)
                   if sum(c for _, c in grupo) <= folga)

    assert sum(ganho for ganho, _ in itens) == 576000
    assert Fraction(230400, 116) > Fraction(172800, 101)
    assert 204 - 116 < 101 and 576000 - 230400 == 345600
    assert 576000 - melhor(itens, 204) == 230400
    assert 576000 - melhor(itens, 196) == 345600
    assert melhor(((12, 10), (9, 10), (7, 10), (0, 10)), 20) == 21
    print("Oráculos independentes: 204 bits, 196 bits e custos iguais conferidos")


def testar_compatibilidade(programas, anterior, origem, pasta):
    encoder, decoder, _ = programas
    pasta.mkdir()
    for nome, flags in (("a0", ()), ("a1", ("--formato", "a1")),
                        ("a2", ("--formato", "a1", "--corte", "otimo")),
                        ("base", V0)):
        novo, velho = (pasta / f"{nome}-{sufixo}.bin" for sufixo in ("novo", "velho"))
        executar(encoder, origem, novo, *flags)
        executar(anterior / "encoder", origem, velho, *flags)
        assert novo.read_bytes() == velho.read_bytes(), nome
        rec_novo, rec_velho = novo.with_suffix(".pgm"), velho.with_suffix(".pgm")
        executar(decoder, velho, rec_novo)
        executar(anterior / "decoder", novo, rec_velho)
        assert ler_p5(rec_novo) == ler_p5(rec_velho), nome
    print("Compatibilidade B1: A0, A1, A2 e V0 Base B idênticos em bytes e raster")


def testar_erros(programas, origem, dados, padding, pasta):
    encoder, decoder, avaliador = programas
    pasta.mkdir()
    destino = pasta / "saida.bin"
    executar(encoder, origem, falha="Uso:")
    executar(decoder, falha="Uso:")
    executar(avaliador, falha="Uso:")
    for flags in ((*V0, "--volente"), (*V0, "--volente", "invalido"),
                  (*VOLENTE, "--volente", "guloso"), (*VOLENTE, "--formato", "v0"),
                  (*VOLENTE, "--corte", "otimo"), ("--volente", "guloso")):
        executar(encoder, origem, destino, *flags, falha="Erro:")
    assert not list(pasta.iterdir())
    destino.write_bytes(b"preservar")
    executar(encoder, origem, destino, *VOLENTE, falha="Erro ao publicar")
    assert destino.read_bytes() == b"preservar"
    destino.unlink()
    executar(encoder, origem, pasta / "inexistente" / "saida.bin", *VOLENTE,
             falha="Erro ao preparar saida")
    invalida = pasta / "invalida.pgm"
    invalida.write_bytes(b"P5\n128 128\n180\n" + bytes([181]) * 16384)
    executar(encoder, invalida, destino, *VOLENTE, falha="Erro ao ler PGM")
    invalida.unlink()
    assert not list(pasta.iterdir())

    assert padding > 0
    casos = {
        "truncado": (dados[:-1], "truncado"),
        "padding": (dados[:-1] + bytes([dados[-1] | 1]), "preenchimento"),
        "extra": (dados + b"\x00", "bytes extras"),
        # Cabeçalho 128x128 maxval=180, seguido do modo seguro com tom=181.
        "tom": (bytes.fromhex("AB 63 B4 5A 80"), "excede"),
        # Modo 1, tons 1 e 2, mapa zero. O segundo tom ficaria sem uso.
        "a1": (bytes.fromhex("AB 62 80 81 00 00"), "nao canonica"),
    }
    for nome, (conteudo, erro) in casos.items():
        arquivo = pasta / f"{nome}.bin"
        saida = pasta / f"{nome}.pgm"
        arquivo.write_bytes(conteudo)
        executar(decoder, arquivo, saida, falha=erro)
        assert not list(pasta.glob(f"{saida.name}*"))
    print("CLI, destino existente, entrada inválida e cinco bitstreams inválidos: OK")


def testar_escrita(programas, origem, pasta):
    try:
        import resource
    except ImportError:
        print("Limite de escrita não disponível: teste exige resource.RLIMIT_FSIZE")
        return

    def limitar():
        signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
        resource.setrlimit(resource.RLIMIT_FSIZE, (128, 128))

    pasta.mkdir()
    encoder, decoder, _ = programas
    for flags, rotulo in ((V0, "Base B"), (VOLENTE, "VOLENTE BTV guloso")):
        executar(encoder, origem, pasta / "saida.bin", *flags,
                 falha=rotulo, preexec_fn=limitar)
        assert not list(pasta.iterdir())
    volente_valido = pasta.parent / "sintetica255" / "volente.bin"
    executar(decoder, volente_valido, pasta / "saida.pgm",
             falha="Erro ao gravar PGM", preexec_fn=limitar)
    assert not list(pasta.iterdir())
    print("Falhas de escrita/flush com limite de 128 bytes: nenhum parcial publicado")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binarios", type=Path, default=Path.cwd())
    parser.add_argument("--anterior", type=Path, help="build isolado da B1")
    parser.add_argument("--house", type=Path, help="PGM P5 opcional, acesso só leitura")
    args = parser.parse_args()
    programas = tuple(args.binarios.resolve() / nome for nome in ("encoder", "decoder", "avaliador"))
    with tempfile.TemporaryDirectory(prefix="volente-integracao-") as tmp:
        pasta = Path(tmp)
        teste_padding = None
        for maxval in (255, 180):
            origem = pasta / f"sintetica{maxval}.pgm"
            sintetica(origem, maxval)
            dados, padding = comparar(programas, origem, pasta / origem.stem)
            if padding:
                teste_padding = dados, padding
        assert teste_padding is not None
        origem = pasta / "sintetica255.pgm"
        testar_oraculos()
        if args.anterior:
            testar_compatibilidade(programas, args.anterior.resolve(), origem, pasta / "regressao")
        testar_erros(programas, origem, *teste_padding, pasta / "erros")
        testar_escrita(programas, origem, pasta / "escrita")
        if args.house:
            house = args.house.resolve()
            antes = hashlib.sha256(house.read_bytes()).hexdigest()
            comparar(programas, house, pasta / "house")
            assert antes == hashlib.sha256(house.read_bytes()).hexdigest()
            print(f"house.pgm (teste isolado): SHA-256 preservado {antes}")
    print("Integração VOLENTE: OK")


if __name__ == "__main__":
    main()
