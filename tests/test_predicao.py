"""Vetores escritos à mão para V6 e round trip para todos os ajustes."""
import math
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
import unittest


def campo(v, n):
    return f"{v:0{n}b}"


def campos(*valores):
    return "".join(campo(v, 8) for v in valores)


def empacotar(bits):
    bits += "0" * (-len(bits) % 8)
    return bytes(int(bits[i:i+8], 2) for i in range(0, len(bits), 8))


def cabecalho(flags, maxval=255):
    if maxval == 255:
        return campos(0xAB, 0xC2, flags)
    return campos(0xAB, 0xC3, maxval, flags)


class PredicaoTest(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.d = Path(tmp.name)

    def decodificar(self, dados, esperado=None):
        binario, rec = (self.d / n for n in ("dados.bin", "saida.pgm"))
        binario.write_bytes(dados)
        if esperado is None:
            rec.write_bytes(b"preservar")
        resultado = run(["./decoder", binario, rec], capture_output=True)
        if esperado is None:
            self.assertNotEqual(resultado.returncode, 0)
            self.assertEqual(rec.read_bytes(), b"preservar")
            rec.unlink()
            return resultado.stderr
        self.assertEqual(resultado.returncode, 0, resultado.stderr)
        self.assertEqual(rec.read_bytes(), esperado)
        rec.unlink()
        return b""

    def test_tons_residuais_e_mapas_em_grupos(self):
        # Âncora 20. 0+110 => +2; 10+11001 => +9; 11+literal => 100.
        # No 4º bloco tons 20 e 30. Mapa interpolado com duas linhas
        # de 0 e duas de 1, escrito como quatro nibbles uniformes.
        bits = cabecalho(5, 100) + campos(*([20] * 16))
        bits += "000" + "0110" + "000" + "1011001" + "000" + "11" + campos(100)
        bits += "001" + "0100" + "01010" + "1" + "00" * 2 + "01" * 2
        bits += ("000" + "0100") * 252
        def pixel(x, y):
            if y < 8 and x < 32:
                return (22, 29, 100, 20 if y < 4 else 30)[x // 8]
            return 20
        esperado = b"P5\n128 128\n100\n" + bytes(pixel(x, y) for y in range(128) for x in range(128))
        self.decodificar(empacotar(bits), esperado)

    def test_borda_deterministica_e_flags(self):
        # Direção 0 é x. A faixa de largura 1 está apenas em x=2.
        borda = "111000" + campo(2, 5) * 2 + campos(17, 80)
        plano = "100" + campos(50, 128, 128)
        normal = "000" + campos(11)
        dados = borda + plano + normal * 254
        esperado = b"P5\n128 128\n255\n" + bytes(
            (80 if x == 2 else 17) if y < 8 and x < 8
            else 50 if y < 8 and x < 16 else 11
            for y in range(128) for x in range(128))
        self.decodificar(empacotar(cabecalho(2) + dados), esperado)
        self.decodificar(empacotar(cabecalho(0) + dados))
        self.decodificar(empacotar(cabecalho(16) + dados))

    def test_teto_exato_excedente_e_padding(self):
        paleta = "110" + campos(0, 0, 0, 0) + "00" * 64
        plano = "100" + campos(0, 128, 128)
        uniforme = "000" + campos(0)
        borda = "111000" + "00001" * 2 + campos(0, 0)
        exato = cabecalho(2) + paleta * 89 + plano + uniforme * 166
        self.assertEqual(len(exato), 16384)
        self.decodificar(empacotar(exato), b"P5\n128 128\n255\n" + bytes(128*128))
        excesso = cabecalho(2) + paleta * 88 + borda * 5 + plano * 4 + uniforme * 159
        self.assertEqual(len(excesso), 16385)
        self.assertIn(b"1 bpp", self.decodificar(empacotar(excesso)))
        com_padding = empacotar(cabecalho(2) + borda + uniforme * 255)
        self.decodificar(com_padding[:-1] + bytes([com_padding[-1] | 1]))
        self.decodificar(com_padding + b"\0")
        self.decodificar(com_padding[:-1])
        self.decodificar(empacotar(cabecalho(1, 100) + campos(101)))
        self.decodificar(empacotar(cabecalho(1, 100) + campos(*([0] * 16)) + "0000000"))

    def test_residuo_frequencia_horizontal(self):
        # Frequência (u=1,v=0), centro 50, q=0, coeficiente +64.
        # Define a magnitude como 0000001000000, depois sinal 0.
        transformado = "111" + campos(50) + "000" + "000001" + "1" + "0000001000000" + "0"
        demais = ("000" + campos(0)) * 255
        bits = cabecalho(8) + transformado + demais
        linha = [61, 59, 56, 52, 48, 44, 41, 39]
        esperado = b"P5\n128 128\n255\n" + bytes(
            linha[x] if x < 8 and y < 8 else 0 for y in range(128) for x in range(128))
        self.decodificar(empacotar(bits), esperado)
        self.decodificar(empacotar(cabecalho(8) + "111" + campos(50) + "111" + "000001"))
        self.decodificar(empacotar(cabecalho(8) + "111" + campos(50) + "000" + "000001" + "0"))
        # Com ambos os recursos, 1 escolhe o resíduo.
        self.decodificar(empacotar(cabecalho(10) + "1111" + transformado[3:] + demais), esperado)

    def test_residuo_com_base_ambtc_passos_e_grupos(self):
        demais = ("000" + campos(0)) * 255
        prefixo_pgm = b"P5\n128 128\n255\n"

        def conferir(flags, primeiro, previsor, amplitude):
            pesos = (126, 106, 71, 25, -25, -71, -106, -126)
            esperado = bytes(
                previsor(y) + ((pesos[x] * 91 * amplitude + 32768) // 65536
                               if pesos[x] >= 0 else -((-pesos[x] * 91 * amplitude + 32768) // 65536))
                if x < 8 and y < 8 else 0
                for y in range(128) for x in range(128))
            self.decodificar(empacotar(cabecalho(flags) + primeiro + demais), prefixo_pgm + esperado)

        # AMBTC 8x8 com mapa reduzido 0x00FF. A faixa alta começa em y=4.
        # magnitude = 64 codificada em Exp-Golomb positivo, seguida de sinal zero.
        mag64 = "0000001000000" + "0"
        conferir(40, "1111" + campos(20, 100, 0, 255) + "0000000011" + mag64,
                 lambda y: 20 if y < 4 else 100, 64)
        # q=6 => passo 12, um único coeficiente de magnitude 1 e sinal zero.
        conferir(72, "111" + campos(50) + "110000001110", lambda y: 50, 12)
        # Fluxo por grupos: q=0, grupos=1, comprimento curto de 1,
        # grupo ocupado e máscara 1.
        conferir(136, "111" + campos(50) + "0001000011" + mag64, lambda y: 50, 64)
        self.decodificar(empacotar(cabecalho(32) + demais))
        self.decodificar(empacotar(cabecalho(136) + "111" + campos(50) + "0001000010"))

    def test_v7_final_literal_e_validacao(self):
        demais = ("000" + campos(0)) * 255
        v7 = campos(0xAB, 0xE2, 8)
        prefixo = "111" + campos(50) + "000000001"
        # +64 horizontal em q=0. O primeiro zero depois de ultimo é da magnitude.
        coef = "00000010000000"
        bits = empacotar(v7 + prefixo + coef + demais)
        linha = [61, 59, 56, 52, 48, 44, 41, 39]
        esperado = b"P5\n128 128\n255\n" + bytes(
            linha[x] if x < 8 and y < 8 else 0 for y in range(128) for x in range(128))
        self.decodificar(bits, esperado)
        self.decodificar(empacotar(cabecalho(8) + prefixo + "1" + coef + demais), esperado)
        self.decodificar(empacotar(campos(0xAB, 0x62, 8) + prefixo + coef + demais))
        self.decodificar(empacotar(campos(0xAB, 0xE2, 0) + demais))
        self.decodificar(empacotar(v7 + "111" + campos(50) + "000000000" + demais))
        self.decodificar(empacotar(v7 + "111" + campos(50) + "111000001" + coef + demais))
        self.decodificar(empacotar(v7 + prefixo + "0000"))
        # 2049 tem prefixo válido, mas ultrapassa a amplitude máxima.
        self.decodificar(empacotar(v7 + prefixo + "0" * 11 + campo(2049, 12) + "0" + demais))
        # O único grupo tem comprimento 1 e sua máscara marca o último como zero.
        v7_grupos = campos(0xAB, 0xE2, 136)
        parcial_invalido = "111" + campos(50) + "000" + "1" + "0000" + "1" + "0"
        self.decodificar(empacotar(v7_grupos + parcial_invalido + demais))
        self.decodificar(bits[:-1])
        self.decodificar(bits + b"\0")
        # O fluxo tem padding; um bit extra aceso deve ser rejeitado.
        self.decodificar(bits[:-1] + bytes([bits[-1] | 1]))

    def test_v7_roundtrip_e_custo_com_e_sem_grupos(self):
        img = self.d / "original.pgm"
        cab = b"P5\n128 128\n255\n"
        pixels = bytes((y*13 + x*x + 8*(y % 5 == 0)) % 256 for y in range(128) for x in range(128))
        img.write_bytes(cab + pixels)
        for flags in (95, 255):
            with self.subTest(flags=flags):
                arqs = [self.d / f"{flags}-{i}.bin" for i in range(2)]
                medidas = []
                for arq in arqs:
                    p = run(["./encoder", img, arq, f"--preditivo={flags}", "--residuo-ajustado",
                             "--omitir-flag-final", "--estatisticas"], capture_output=True, check=True)
                    medidas.append(dict(c.split("=") for c in p.stdout.decode().split()))
                self.assertEqual(arqs[0].read_bytes(), arqs[1].read_bytes())
                self.assertEqual(medidas[0], medidas[1])
                self.assertEqual(arqs[0].read_bytes()[1] >> 5, 7)
                self.assertEqual(arqs[0].read_bytes()[2], flags)
                self.assertEqual(arqs[0].stat().st_size, (int(medidas[0]["bits_depois"]) + 7) // 8)
                self.assertLessEqual(arqs[0].stat().st_size, 2048)
                rec = arqs[0].with_suffix(".pgm")
                run(["./decoder", arqs[0], rec], check=True)
                sse = sum((a - b)**2 for a, b in zip(pixels, rec.read_bytes()[len(cab):], strict=True))
                self.assertEqual(sse, int(medidas[0]["sse_depois"]))
        rejeitado = self.d / "invalido.bin"
        for flags in ([], ["--preditivo=0"]):
            p = run(["./encoder", img, rejeitado, *flags, "--omitir-flag-final"], capture_output=True)
            self.assertNotEqual(p.returncode, 0)
            self.assertFalse(rejeitado.exists())

    def test_busca_por_custo_sem_sintaxe_adicional(self):
        origem = self.d / "ajuste.pgm"
        pixels = bytes((y*13 + x*x + 8*(y % 5 == 0)) % 256 for y in range(128) for x in range(128))
        cab = b"P5\n128 128\n255\n"
        origem.write_bytes(cab + pixels)
        arquivo = self.d / "ajuste.bin"
        p = run(["./encoder", origem, arquivo, "--preditivo=95", "--residuo-ajustado", "--estatisticas"],
                capture_output=True, check=True)
        medido = dict(c.split("=") for c in p.stdout.decode().split())
        rec = self.d / "ajuste.rec"
        run(["./decoder", arquivo, rec], check=True)
        sse = sum((a-b)**2 for a, b in zip(pixels, rec.read_bytes()[len(cab):], strict=True))
        self.assertEqual(sse, int(medido["sse_depois"]))
        self.assertEqual(arquivo.read_bytes()[2], 95)
        self.assertLessEqual(arquivo.stat().st_size, 2048)

    def test_encoder_varia_flags_e_reproduz(self):
        img = self.d / "teste.pgm"
        original = bytes((3*x + 9*y + 41 * (x % 17 == 3)) % 101
                         for y in range(128) for x in range(128))
        cab = b"P5\n128 128\n100\n"
        img.write_bytes(cab + original)
        for flags in (0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 14, 15, 24, 30, 31, 63, 95, 159, 255):
            with self.subTest(flags=flags):
                arquivos = [self.d / f"{flags}-{i}.bin" for i in range(2)]
                for arq in arquivos:
                    p = run(["./encoder", img, arq, f"--preditivo={flags}", "--estatisticas"],
                            capture_output=True, check=True)
                self.assertEqual(arquivos[0].read_bytes(), arquivos[1].read_bytes())
                self.assertLessEqual(arquivos[0].stat().st_size * 8, 128**2)
                stats = dict(c.split("=") for c in p.stdout.decode().split())
                self.assertEqual(math.ceil(int(stats["bits_depois"]) / 8), arquivos[0].stat().st_size)
                rec = self.d / f"{flags}.pgm"
                run(["./decoder", arquivos[0], rec], check=True)
                self.assertTrue(rec.read_bytes().startswith(cab))
                sse = sum((a-b)**2 for a, b in zip(original, rec.read_bytes()[len(cab):], strict=True))
                self.assertEqual(sse, int(stats["sse_depois"]))


if __name__ == "__main__":
    unittest.main()
