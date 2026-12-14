"""Vetores independentes da extensão AC, com tamanhos contados à mão."""
from collections import Counter
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
import unittest

from test_predicao import campos, empacotar


CAB = b"P5\n128 128\n255\n"
ANCORAS = campos(*([40] * 16))
CAB_AC = campos(0xAC, 0x02, 95) + ANCORAS
UNIFORME = "000" + "0100"
TONS = "0100" + "1" + campos(120)
CORTE_X = "1110" + "000" + "111" + "100"


class TestMapaAmbtc(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.pasta = Path(tmp.name)
        self.binario = self.pasta / "quadro.bin"
        self.imagem = self.pasta / "quadro.pgm"

    def decodificar(self, bits, esperado=None):
        self.binario.write_bytes(empacotar(bits))
        p = run(["./decoder", self.binario, self.imagem], capture_output=True)
        if esperado is None:
            self.assertNotEqual(p.returncode, 0)
            self.assertFalse(self.imagem.exists())
            return p.stderr
        self.assertEqual(p.returncode, 0, p.stderr)
        self.assertEqual(self.imagem.read_bytes(), esperado)
        self.imagem.unlink()
        return b""

    @staticmethod
    def quadro(bloco):
        return CAB + bytes(bloco(x, y) if x < 8 and y < 8 else 40
                           for y in range(128) for x in range(128))

    def test_base_e_residuo_da_borda(self):
        linhas = [11, 9, 6, 2, -2, -6, -9, -11]
        base = CORTE_X + "0" + TONS
        # Passo 1 (q=0), n=2. Primeiro coeficiente zero. Segundo +64 (vertical).
        simbolos = "000" + "000010" + "0" + "0000001000000" + "0"
        residual = CORTE_X + "1" + TONS + simbolos
        self.assertEqual((len(base), len(residual)), (27, 51))
        original = self.quadro(lambda x, y: (40 if x < 4 else 120) + linhas[y])
        previsao = self.quadro(lambda x, y: 40 if x < 4 else 120)
        self.assertEqual(sum((a - b)**2 for a, b in zip(original, previsao, strict=True)), 3872)
        self.decodificar(CAB_AC + base + UNIFORME * 255, previsao)
        self.decodificar(CAB_AC + residual + UNIFORME * 255, original)
        # AC +1 no índice 1 arredonda para zero em todos os pixels.
        fraco = CORTE_X + "1" + TONS + "000" + "000001" + "10"
        self.assertEqual(len(fraco), len(base) + 11)
        self.decodificar(CAB_AC + fraco + UNIFORME * 255, previsao)
        # Com a assinatura de uma V7 antiga, o escape é uma borda inválida.
        self.decodificar(campos(0xAB, 0xE2, 95) + ANCORAS + base + UNIFORME * 255)

    def test_polaridade_diagonal_e_maxval(self):
        # direção/polaridade 101 = x+y, meio alto para x+y < 7.
        prefixo = "1110" + "101" + "111" + "0111" + "0"
        self.decodificar(CAB_AC + prefixo + TONS + UNIFORME * 255,
                         self.quadro(lambda x, y: 120 if x+y < 7 else 40))
        # maxval=180. Base com diferença de 178 tons e âncora=1.
        cab = campos(0xAC, 0x03, 180, 95) + campos(*([1] * 16))
        campo = CORTE_X + "0" + "0100" + "1" + campos(179)
        esperado = b"P5\n128 128\n180\n" + bytes(
            179 if 4 <= x < 8 and y < 8 else 1 for y in range(128) for x in range(128))
        self.decodificar(cab + campo + UNIFORME * 255, esperado)
        self.decodificar(cab + CORTE_X + "0" + "0100" + "1" + campos(181) + UNIFORME * 255)

    def test_assinatura_invalida_informa_formatos_aceitos(self):
        erro = self.decodificar(campos(0xAD, 0x02, 95) + ANCORAS + UNIFORME * 256)
        self.assertIn(b"0xAB ou 0xAC", erro)

    def test_invalido_e_truncado(self):
        for h in (campos(0xAC, 0x22, 95), campos(0xAC, 0x02, 127)):
            self.decodificar(h + ANCORAS + UNIFORME * 256)
        for invalido in (
            "1110" + "000" + "111" + "000" + "0" + TONS,
            "1110" + "100" + "111" + "1111" + "0" + TONS,
            CORTE_X + "0" + "0100" + "00000",
            CORTE_X + "1" + TONS + "000000000",
        ):
            self.decodificar(CAB_AC + invalido + UNIFORME * 255)
        self.decodificar(CAB_AC + CORTE_X + "1" + TONS + "0000000010000")
        self.decodificar(CAB_AC + CORTE_X + "0" + TONS + UNIFORME * 254)
        dados = CAB_AC + CORTE_X + "0" + TONS + UNIFORME * 255
        self.assertNotEqual(len(dados) % 8, 0)
        self.decodificar(dados + "1")

    def test_teto_fisico_exato(self):
        paleta = "110" + "0100" + "00001" * 3 + "0" + "00" * 64
        mapa = CORTE_X + "0" + TONS
        corpo = paleta * 100 + mapa * 2 + UNIFORME * 154
        bits = CAB_AC + corpo
        self.assertEqual(len(bits), 128**2)
        em_mapa = {100, 101}
        esperado = CAB + bytes(120 if (y//8)*16 + x//8 in em_mapa and x % 8 >= 4 else 40
                                for y in range(128) for x in range(128))
        self.decodificar(bits, esperado)
        diagonal = "1110" + "100" + "111" + "0111" + "0" + TONS
        excedente = CAB_AC + paleta * 100 + diagonal + mapa + UNIFORME * 154
        self.assertEqual(len(excedente), 128**2 + 1)
        self.decodificar(excedente)

    def test_encoder_deterministico_em_textura_e_borda(self):
        img = self.pasta / "img.pgm"
        pixels = bytes(10 + (150 if x % 8 >= 4 else 0) + ((y * 7 + x * 3) % 31)
                       if y < 96 else 10 + 200*((x+y) % 2) for y in range(128) for x in range(128))
        img.write_bytes(CAB + pixels)
        argumentos = ["--preditivo=95", "--residuo-ajustado", "--omitir-flag-final", "--estatisticas"]
        hashes = Counter()
        for nome in ("base", "residuo", "ambos"):
            for i in range(2):
                binario = self.pasta / f"{nome}-{i}.bin"
                p = run(["./encoder", img, binario, *argumentos, f"--mapa-ambtc={nome}"],
                        check=True, capture_output=True)
                stats = dict(c.split(b"=") for c in p.stdout.split())
                dados = binario.read_bytes()
                hashes[nome, dados] += 1
                self.assertEqual(dados[:3], bytes((0xAC, 2, 95)))
                self.assertEqual(len(dados), (int(stats[b"bits_depois"]) + 7) // 8)
                self.assertLessEqual(len(dados), 2048)
                run(["./decoder", binario, self.imagem], check=True)
                reconstruido = self.imagem.read_bytes()
                self.assertTrue(reconstruido.startswith(CAB))
                self.assertEqual(sum((a-b)**2 for a, b in zip(pixels, reconstruido[len(CAB):], strict=True)),
                                 int(stats[b"sse_depois"]))
                self.imagem.unlink()
        self.assertEqual(sorted(hashes.values()), [2, 2, 2])
        p = run(["./encoder", img, self.binario, "--preditivo=127", "--omitir-flag-final",
                 "--mapa-ambtc=ambos"], capture_output=True)
        self.assertNotEqual(p.returncode, 0)
        self.assertFalse(self.binario.exists())


if __name__ == "__main__":
    unittest.main()
