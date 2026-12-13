import argparse
import sys
from pathlib import Path


def ler_pgm(caminho):
    dados = Path(caminho).read_bytes()
    tokens = []
    i = 0
    while len(tokens) < 4:
        while i < len(dados) and dados[i:i + 1].isspace():
            i += 1
        if dados[i:i + 1] == b"#":
            while i < len(dados) and dados[i:i + 1] not in (b"\n", b"\r"):
                i += 1
            continue
        inicio = i
        while i < len(dados) and not dados[i:i + 1].isspace():
            i += 1
        tokens.append(dados[inicio:i])
    tipo, largura, altura, maxval = tokens[0], int(tokens[1]), int(tokens[2]), int(tokens[3])
    if tipo == b"P5":
        raster = list(dados[i + 1:i + 1 + largura * altura])
    elif tipo == b"P2":
        raster = [int(v) for v in dados[i:].split()[:largura * altura]]
    else:
        raise ValueError(f"{caminho}: formato {tipo!r} nao suportado")
    if len(raster) != largura * altura:
        raise ValueError(f"{caminho}: raster truncado")
    return largura, altura, maxval, raster


def gravar_pgm(caminho, largura, altura, raster):
    caminho = Path(caminho)
    if caminho.exists():
        raise FileExistsError(f"{caminho} ja existe")
    cabecalho = f"P5\n{largura} {altura}\n255\n".encode("ascii")
    caminho.write_bytes(cabecalho + bytes(raster))


def recorte_pior(largura, altura, original, reconstruida, janela):
    melhor = (-1, 0, 0)
    for y0 in range(0, altura - janela + 1, janela // 2):
        for x0 in range(0, largura - janela + 1, janela // 2):
            sse = 0
            for y in range(y0, y0 + janela):
                base = y * largura
                for x in range(x0, x0 + janela):
                    d = original[base + x] - reconstruida[base + x]
                    sse += d * d
            if sse > melhor[0]:
                melhor = (sse, x0, y0)
    return melhor


def montar(blocos, largura, altura, separador=4):
    total = largura * len(blocos) + separador * (len(blocos) - 1)
    saida = []
    for y in range(altura):
        linha = []
        for k, bloco in enumerate(blocos):
            if k:
                linha.extend([255] * separador)
            linha.extend(bloco[y * largura:(y + 1) * largura])
        saida.extend(linha)
    return total, altura, saida


def ampliar(raster, largura, x0, y0, janela, fator):
    saida = []
    for y in range(janela * fator):
        linha = raster[(y0 + y // fator) * largura + x0:(y0 + y // fator) * largura + x0 + janela]
        for v in linha:
            saida.extend([v] * fator)
    return saida


def main():
    parser = argparse.ArgumentParser(description="Painel original | reconstruida | diferenca")
    parser.add_argument("original")
    parser.add_argument("reconstruida")
    parser.add_argument("saida_dir")
    parser.add_argument("--origem", choices=["v0_fisico", "simulacao_memoria"], required=True)
    parser.add_argument("--ganho", type=int, default=4)
    parser.add_argument("--janela", type=int, default=32)
    parser.add_argument("--fator", type=int, default=4)
    args = parser.parse_args()

    lo, ao, mo, original = ler_pgm(args.original)
    lr, ar, mr, reconstruida = ler_pgm(args.reconstruida)
    if (lo, ao, mo) != (lr, ar, mr):
        print("dimensoes ou maxval diferentes", file=sys.stderr)
        return 1

    escala = 255.0 / mo
    orig_vis = [round(v * escala) for v in original]
    rec_vis = [round(v * escala) for v in reconstruida]
    diff = [min(255, abs(a - b) * args.ganho) for a, b in zip(original, reconstruida)]
    sse = sum((a - b) * (a - b) for a, b in zip(original, reconstruida))

    nome = Path(args.original).stem
    saida = Path(args.saida_dir)
    saida.mkdir(parents=True, exist_ok=True)
    painel = saida / f"{nome}_{args.origem}_painel.pgm"
    zoom = saida / f"{nome}_{args.origem}_zoom.pgm"
    info = saida / f"{nome}_{args.origem}_painel.txt"

    largura, altura, raster = montar([orig_vis, rec_vis, diff], lo, ao)
    gravar_pgm(painel, largura, altura, raster)

    janela = min(args.janela, lo, ao)
    pior_sse, x0, y0 = recorte_pior(lo, ao, original, reconstruida, janela)
    lado = janela * args.fator
    partes = [ampliar(v, lo, x0, y0, janela, args.fator) for v in (orig_vis, rec_vis, diff)]
    largura_z, altura_z, raster_z = montar(partes, lado, lado)
    gravar_pgm(zoom, largura_z, altura_z, raster_z)

    if info.exists():
        raise FileExistsError(f"{info} ja existe")
    info.write_text(
        f"imagem={nome}\norigem={args.origem}\nlado={lo}x{ao}\nmaxval={mo}\nsse={sse}\n"
        f"ganho_diferenca={args.ganho}\nrecorte_x={x0}\nrecorte_y={y0}\nrecorte_janela={janela}\n"
        f"recorte_sse={pior_sse}\nordem=original|reconstruida|diferenca\n",
        encoding="utf-8",
    )
    print(f"PAINEL;{nome};ORIGEM={args.origem};SSE={sse};RECORTE=({x0},{y0});{painel}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
