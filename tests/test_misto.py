"""Teste independente do protocolo V5. Execute com os três binários na raiz."""
import unittest
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory


def empacotar(bits):
    bits += "0" * (-len(bits) % 8)
    return bytes(int(bits[i:i+8], 2) for i in range(0, len(bits), 8))


def campos(*bytes_):
    return "".join(f"{b:08b}" for b in bytes_)


def cabecalho(maxval=255):
    return campos(0xAB, 0xA2) if maxval == 255 else campos(0xAB, 0xA3, maxval)


def quad_pixel(mosaico, x, y):
    return mosaico[(y // 4) * 2 + x // 4][(y % 4) * 4 + x % 4]


class TestMisto(unittest.TestCase):
    def setUp(self):
        self.pasta = TemporaryDirectory()
        self.addCleanup(self.pasta.cleanup)
        self.d = Path(self.pasta.name)

    def decodificar(self, bits, pixel=None, maxval=255, erro=False):
        origem = self.d / "entrada.bin"
        saida = self.d / "saida.pgm"
        origem.write_bytes(bits)
        if erro:
            saida.write_bytes(b"preservar")
        p = run(["./decoder", origem, saida], capture_output=True)
        if erro:
            self.assertNotEqual(p.returncode, 0, p.stdout)
            self.assertEqual(saida.read_bytes(), b"preservar")
            return p.stderr
        self.assertEqual(p.returncode, 0, p.stderr)
        esperado = bytes(pixel(x, y) for y in range(128) for x in range(128))
        self.assertEqual(saida.read_bytes(), f"P5\n128 128\n{maxval}\n".encode() + esperado)
        saida.unlink()

    def test_todos_modos_quadrantes(self):
        primeiro = "10" + "0" + campos(5) + "10" + campos(10, 90, 0xAA, 0xAA)
        primeiro += "110" + campos(0, 100, 0xFF) + "1110" + campos(0, 25, 75, 100) + "00011011" * 4
        segundo = "10" + "11110" + campos(20, 136, 128)
        segundo += "11111" + campos(10, 20, 30) + f"{int('012' * 5 + '0', 3):026b}"
        segundo += ("0" + campos(0)) * 2
        dados = empacotar(cabecalho(100) + primeiro + segundo + ("00" + campos(0)) * 254)
        esperados = [
            [[5] * 16, [90, 10] * 8, [100] * 16, [0, 25, 75, 100] * 4],
            [[17, 19, 21, 23] * 4, [10, 20, 30] * 5 + [10], [0] * 16, [0] * 16],
        ]
        self.decodificar(dados, lambda x, y: quad_pixel(esperados[x // 8], x % 8, y)
                         if x < 16 and y < 8 else 0, maxval=100)

    def test_planos_paletas_e_escape(self):
        rampa = "11" + campos(35, 136, 128)
        planos = cabecalho() + rampa + ("00" + campos(255) + "00") * 255
        self.decodificar(empacotar(planos), lambda x, y: 28 + 2 * x if x < 8 and y < 8 else 255)
        baixa = "010" + campos(10, 80, 150, 220) + "00011011" * 4
        alta = "011" + campos(10, 20, 30, 40) + "00011011" * 16
        self.decodificar(empacotar(cabecalho() + baixa + alta + ("00" + campos(0)) * 254),
                         lambda x, y: (10 + 30 * x if x < 8 else 10 * (1 + x % 4))
                         if x < 16 and y < 8 else 0)

    def test_teto_exato_e_um_bit_acima(self):
        # 24 + 102*138 + 43*26 + 2*38 + 109*10 = 16.384 bits.
        uniforme = "00" + campos(0)
        plano = "11" + campos(0, 128, 128)
        dois = "10" + campos(0, 1, 0, 0)
        const = "0" + campos(0)
        misto = "10" + dois * 4
        exato = cabecalho(100) + misto * 102 + plano * 43 + ("10" + const * 4) * 2 + uniforme * 109
        self.assertEqual(len(exato), 16384)
        self.decodificar(empacotar(exato), lambda *_: 0, maxval=100)
        # Substitui dois mistos uniformes (76 bits) por paleta e uniforme
        # (67 + 10). A quantidade de blocos continua em 256.
        paleta = "010" + campos(0, 0, 0, 0) + "0" * 32
        acima = cabecalho(100) + misto * 102 + plano * 43 + paleta + uniforme * 110
        self.assertEqual(len(acima), 16385)
        mensagem = self.decodificar(empacotar(acima), erro=True)
        self.assertIn(b"1 bpp", mensagem)

    def test_truncamento_padding_maxval_e_mapa_invalido(self):
        bits = cabecalho() + "11" + campos(1, 128, 128) + ("00" + campos(2)) * 254 + ("00" + campos(255) + "00")
        dados = empacotar(bits)
        self.decodificar(dados[:-1], erro=True)
        self.decodificar(dados + b"\0", erro=True)
        self.decodificar(dados[:1], erro=True)
        self.assertNotEqual(len(bits) % 8, 0)
        self.decodificar(dados[:-1] + bytes([dados[-1] | 1]), erro=True)
        self.decodificar(empacotar(cabecalho(7) + "11" + campos(8, 128, 128)), erro=True)
        ternario = "10" + "11111" + campos(0, 1, 2) + f"{3**16:026b}"
        self.decodificar(empacotar(cabecalho() + ternario), erro=True)

    def test_encoder_determinista_com_imagens_pequenas(self):
        for maxval in (100, 255):
            for nome, funcao in {
                "constante": lambda x, y: maxval,
                "dois": lambda x, y: maxval if (x+y) % 2 else 0,
                "tres": lambda x, y: min(maxval, 100 * (x % 3)),
                "borda": lambda x, y: maxval if x == y else 0,
                "rampa": lambda x, y: (x + 2*y) % (maxval + 1),
                "textura": lambda x, y: (x * y + x * x + 17 * y) % (maxval + 1),
            }.items():
                with self.subTest(maxval=maxval, nome=nome):
                    origem = self.d / f"{nome}-{maxval}.pgm"
                    pixels = bytes(funcao(x, y) for y in range(128) for x in range(128))
                    origem.write_bytes(f"P5\n128 128\n{maxval}\n".encode() + pixels)
                    bins = [origem.with_suffix(s) for s in (".bin", ".again")]
                    for arq in bins:
                        p = run(["./encoder", origem, arq, "--misto", "--estatisticas"], capture_output=True)
                        self.assertEqual(p.returncode, 0, p.stderr)
                    self.assertEqual(bins[0].read_bytes(), bins[1].read_bytes())
                    self.assertLessEqual(bins[0].stat().st_size, 2048)
                    reconstruida = origem.with_suffix(".rec")
                    p_dec = run(["./decoder", bins[1], reconstruida], capture_output=True)
                    self.assertEqual(p_dec.returncode, 0, p_dec.stderr)
                    rec = reconstruida.read_bytes().split(b"\n", 3)
                    self.assertEqual(int(rec[2]), maxval)
                    sse = sum((a-b)**2 for a, b in zip(rec[3], pixels, strict=True))
                    stats = dict(c.split("=") for c in p.stdout.decode().split())
                    self.assertEqual(sse, int(stats["sse_depois"]))
                    self.assertLessEqual(int(stats["limite_inferior_sse"]), sse)
                    if nome == "constante":
                        self.assertEqual(sse, 0)


if __name__ == "__main__":
    unittest.main()
