"""Lê os campos necessários para auditar custos e localizar os modos."""
from collections import Counter


class Bits:
    def __init__(self, dados):
        self.dados = dados
        self.texto = "".join(f"{byte:08b}" for byte in dados)
        self.pos = 0

    def ler(self, n):
        trecho = self.texto[self.pos:self.pos + n]
        if len(trecho) != n:
            raise ValueError("campo truncado")
        self.pos += n
        return int(trecho, 2)

    def pular(self, n):
        self.ler(n)


QUADS = ("const", "ambtc", "hibrido", "quatro", "plano4", "tres")


def modo_v4(bits, ler_prefixo=True):
    if ler_prefixo and bits.ler(1):
        modos = []
        for _ in range(4):
            a, b = bits.ler(8), bits.ler(8)
            modos.append("const" if a == b else "ambtc")
            if a != b:
                bits.pular(15)
        return "detalhado", modos
    if bits.ler(8) != 255:
        return "uniforme", []
    tag = bits.ler(2)
    if tag == 0:
        return "uniforme", []
    if tag in (1, 2):
        bits.pular(32 if tag == 1 else 80)
        return ("interpolado" if tag == 1 else "completo"), []
    raise ValueError("escape inválido")


def modo_v5(bits):
    prefixo = bits.ler(2)
    if prefixo == 0:
        return modo_v4(bits, ler_prefixo=False)
    if prefixo == 1:
        completa = bits.ler(1)
        bits.pular(160 if completa else 64)
        return ("paleta64" if completa else "paleta16"), []
    if prefixo == 3:
        bits.pular(24)
        return "plano8", []
    modos = []
    for _ in range(4):
        tipo = 0
        while tipo < 5 and bits.ler(1):
            tipo += 1
        bits.pular((8, 32, 24, 64, 24, 50)[tipo])
        modos.append(QUADS[tipo])
    return "misto4", modos


def ler_modos(caminho):
    bits = Bits(caminho.read_bytes())
    assinatura, versao = bits.ler(8), bits.ler(3)
    lado = 128 << bits.ler(2)
    tamanho_bloco, tem_maxval = bits.ler(2), bits.ler(1)
    if assinatura != 0xAB or tamanho_bloco != 1 or versao not in (4, 5):
        raise ValueError("cabeçalho VOLANTE inválido")
    maxval = bits.ler(8) if tem_maxval else 255
    modos = [(modo_v4 if versao == 4 else modo_v5)(bits) for _ in range((lado // 8)**2)]
    tamanho = bits.pos
    padding = bits.texto[tamanho:]
    if len(padding) > 7 or "1" in padding:
        raise ValueError("padding ou bytes extras")
    return lado, maxval, tamanho, modos


def contagens(modos):
    macros, quads = Counter(), Counter()
    for macro, quadrantes in modos:
        macros[macro] += 1
        quads.update(quadrantes)
    return dict(sorted(macros.items())), dict(sorted(quads.items()))
