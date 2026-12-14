import csv
import math
import unittest
from pathlib import Path


class ResultadosOficiais(unittest.TestCase):
    def test_csv_categoria_b(self):
        raiz = Path(__file__).resolve().parents[1]
        arquivo = raiz / "resultados/categoria_b/resultados.csv"
        if not arquivo.exists() and raiz.name == "apresentacao":
            raiz = raiz.parents[1]
            arquivo = raiz / "resultados/categoria_b/resultados.csv"
        imagens = {p.name for p in (raiz / "dados/oficiais").glob("*.pgm")}
        self.assertEqual(len(imagens), 37)
        self.assertFalse(imagens & {"ruler.512.pgm", "gray21.512.pgm"})
        with arquivo.open(encoding="utf-8", newline="") as entrada:
            leitor = csv.reader(entrada)
            self.assertEqual(next(leitor), "imagem,largura,altura,bytes,bpp,mse,psnr,parametros".split(","))
            linhas = list(leitor)
        self.assertEqual(len(linhas), 37)
        self.assertEqual({linha[0] for linha in linhas}, imagens)
        for nome, largura, altura, tamanho, bpp, mse, psnr, parametros in linhas:
            pixels = int(largura) * int(altura)
            bits = 8 * int(tamanho)
            self.assertLessEqual(bits, pixels, nome)
            self.assertAlmostEqual(float(bpp), bits / pixels, delta=0.00000051)
            self.assertAlmostEqual(float(mse), 255**2 * 10**(-float(psnr)/10), delta=0.0001)
            self.assertNotIn(",", parametros)
            self.assertTrue(parametros)
        media = math.fsum(float(linha[6]) for linha in linhas) / len(linhas)
        self.assertEqual(round(media, 6), 36.647659)
