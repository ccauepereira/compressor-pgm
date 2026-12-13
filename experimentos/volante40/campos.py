"""Contagem independente de campos em arquivos VOLANTE V4, V5 e V6."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "pesquisa_b"))
from modos import Bits, QUADS


class Campos(Bits):
    def __init__(self, dados):
        super().__init__(dados)
        self.custos = dict.fromkeys(("bits_" + nome for nome in
            ("cabecalho", "ancoras", "modos", "tons", "mapas", "residuos", "geometria", "padding")), 0)

    def campo(self, nome, n):
        self.custos["bits_" + nome] += n
        return self.ler(n)

    def ton(self, pred=False, crescente=False):
        if pred:
            if not self.campo("tons", 1):
                return self.campo("tons", 4 if crescente else 3)
            if not crescente and not self.campo("tons", 1):
                return self.campo("tons", 5)
        return self.campo("tons", 8)

    def tons(self, n, pred, ordenados):
        for i in range(n):
            self.ton(pred, ordenados and i > 0)

    def mapa(self, n, compactar):
        if compactar and self.campo("mapas", 1):
            for _ in range(n // 4):
                literal = self.campo("mapas", 1)
                self.campo("mapas", 4 if literal else 1)
        else:
            self.campo("mapas", n)

    def indices(self, n, compactar):
        if not compactar or not self.campo("mapas", 1):
            self.campo("mapas", n * 2)
        else:
            for _ in range(n):
                if self.campo("mapas", 1):
                    self.campo("mapas", 2)

    def quadrantes(self, pred, mapas):
        lista = []
        for _ in range(4):
            tipo = 0
            while tipo < 5 and self.campo("modos", 1):
                tipo += 1
            n = (1, 2, 2, 4, 3, 3)[tipo]
            self.tons(n, pred, tipo != 4)
            if tipo in (1, 2, 3, 5):
                self.mapa((0, 16, 8, 32, 0, 26)[tipo], mapas and tipo != 5)
            lista.append(QUADS[tipo])
        return lista

    def v4(self, ler_prefixo=True):
        if ler_prefixo and self.campo("modos", 1):
            quads = []
            for _ in range(4):
                a, b = self.ton(), self.ton()
                quads.append("const" if a == b else "ambtc")
                if a != b:
                    self.campo("mapas", 15)
            return "detalhado", quads
        if self.ton() != 255:
            return "uniforme", []
        modo = self.campo("modos", 2)
        if not modo:
            return "uniforme", []
        if modo > 2:
            raise ValueError("escape inválido")
        # 0xFF é sentinela quando não indica um bloco uniforme branco.
        self.custos["bits_tons"] -= 8
        self.custos["bits_modos"] += 8
        self.tons(2, False, True)
        self.mapa(16 if modo == 1 else 64, False)
        return ("interpolado" if modo == 1 else "completo"), []

    def v5(self):
        prefixo = self.campo("modos", 2)
        if prefixo == 0:
            return self.v4(ler_prefixo=False)
        if prefixo == 1:
            completa = self.campo("modos", 1)
            self.tons(4, False, True)
            self.indices(64 if completa else 16, False)
            return ("paleta64" if completa else "paleta16"), []
        if prefixo == 2:
            return "misto4", self.quadrantes(False, False)
        self.tons(3, False, False)
        return "plano8", []

    def v6(self, flags):
        modo = self.campo("modos", 3)
        pred, mapas = bool(flags & 1), bool(flags & 4)
        if modo == 3:
            return "misto4", self.quadrantes(pred, mapas)
        if modo == 7:
            if not flags & (2 | 8):
                raise ValueError("borda ou residual sem sinalização")
            residual = self.campo("modos", 1) if flags & 2 and flags & 8 else bool(flags & 8)
            if residual:
                base = self.campo("modos", 1) if flags & 32 else 0
                self.tons(2 if base else 1, pred, True)
                if base:
                    self.mapa(16, mapas)
                self.campo("geometria", 3)
                grupos = self.campo("modos", 1) if flags & 128 else 0
                if not grupos:
                    n = self.campo("geometria", 6)
                elif not self.campo("geometria", 1):
                    n = 1 + self.campo("geometria", 3)
                elif not self.campo("geometria", 1):
                    n = 9 + self.campo("geometria", 4)
                else:
                    n = self.campo("geometria", 6)
                i = 0
                while i < n:
                    tamanho = min(4, n - i) if grupos else 1
                    mascara = self.campo("residuos", 1)
                    if grupos and mascara:
                        mascara = self.campo("residuos", tamanho)
                    for _ in range(mascara.bit_count()):
                        ordem = 0
                        while not self.campo("residuos", 1):
                            ordem += 1
                        self.campo("residuos", ordem + 1)
                    i += tamanho
                return ("residual_ambtc" if base else "residual"), []
            self.campo("geometria", 13)
        self.tons((1, 2, 2, 0, 3, 4, 4, 2)[modo], pred, modo not in (4, 7))
        if modo in (1, 2):
            self.mapa(16 if modo == 1 else 64, mapas)
        if modo in (5, 6):
            self.indices(16 if modo == 5 else 64, mapas)
        return ("uniforme", "interpolado", "completo", "misto4",
                "plano8", "paleta16", "paleta64", "borda")[modo], []


def inspecionar(caminho, por_bloco=None):
    bits = Campos(caminho.read_bytes())
    assinatura = bits.campo("cabecalho", 8)
    versao = bits.campo("cabecalho", 3)
    lado = 128 << bits.campo("cabecalho", 2)
    tamanho = bits.campo("cabecalho", 2)
    explicito = bits.campo("cabecalho", 1)
    maxval = bits.campo("cabecalho", 8) if explicito else 255
    assert assinatura == 0xAB and tamanho == 1 and versao in (4, 5, 6)
    flags = bits.campo("cabecalho", 8) if versao == 6 else 0
    if flags & 1:
        bits.campo("ancoras", (lado // 32)**2 * 8)
    modos = []
    for _ in range((lado // 8)**2):
        inicio = bits.pos
        modos.append(bits.v4() if versao == 4 else bits.v5() if versao == 5 else bits.v6(flags))
        if por_bloco is not None:
            por_bloco.append(bits.pos - inicio)
    padding = bits.texto[bits.pos:]
    assert len(padding) <= 7 and "1" not in padding
    bits.custos["bits_padding"] = len(padding)
    assert sum(bits.custos.values()) == 8 * caminho.stat().st_size
    return lado, maxval, bits.pos, modos, bits.custos
