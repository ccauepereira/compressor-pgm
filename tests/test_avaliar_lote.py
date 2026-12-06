"""Regressões da CLI do lote. Os três processos de teste usam fixtures sintéticas."""
import csv
import hashlib
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).resolve().parents[1] / "scripts" / "avaliar_lote.py"
PROGRAMA = """#!/usr/bin/env python3
import csv
import json
import sys
from pathlib import Path

etapa = Path(sys.argv[0]).name
entrada, saida = map(Path, sys.argv[1:3])
if etapa == "encoder":
    config = json.loads(entrada.read_text())
    saida.write_bytes(bytes(config["bytes"]))
    saida.with_suffix(".json").write_text(json.dumps(config))
elif etapa == "decoder":
    config = json.loads(entrada.with_suffix(".json").read_text())
    if config.get("falhar"):
        sys.exit(23)
    saida.write_bytes(b"reconstrucao")
else:
    config = json.loads(entrada.read_text())
    csv_path = Path(sys.argv[sys.argv.index("--csv") + 1])
    parametros = sys.argv[sys.argv.index("--parametros") + 1]
    novo = not csv_path.exists()
    with csv_path.open("a", newline="") as f:
        w = csv.writer(f, lineterminator="\\n")
        if novo:
            w.writerow("imagem,largura,altura,bytes,bpp,mse,psnr,parametros".split(","))
        w.writerow([config.get("nome_errado", entrada.name), config["lado"], config["lado"],
                    config.get("bytes_errados", config["bytes"]), config["bpp"],
                    config["mse"], config["psnr"], parametros])
"""


class TesteLote(unittest.TestCase):
    def setUp(self):
        pasta = tempfile.TemporaryDirectory()
        self.addCleanup(pasta.cleanup)
        self.raiz = Path(pasta.name)
        self.dados = self.raiz / "dados"
        self.dados.mkdir()
        self.saida = self.raiz / "lote"
        self.args = ["--dados", str(self.dados), "--saida", str(self.saida)]
        for nome in ("encoder", "decoder", "avaliador"):
            caminho = self.raiz / nome
            caminho.write_text(PROGRAMA, encoding="utf-8")
            caminho.chmod(0o700)
            self.args.extend((f"--{nome}", str(caminho)))

    def imagem(self, nome, lado, tamanho, bpp, mse, psnr, **opcoes):
        dados = dict(lado=lado, bpp=bpp, mse=mse, psnr=psnr, **opcoes)
        dados["bytes"] = tamanho
        (self.dados / f"{nome}.pgm").write_text(json.dumps(dados), encoding="utf-8")

    def rodar(self, *extras):
        return subprocess.run([sys.executable, "-B", str(SCRIPT), *self.args,
                               "--esperados", "0", *extras], capture_output=True, text=True)

    def assertSucesso(self, processo):
        self.assertEqual(processo.returncode, 0, processo.stderr)
        self.assertTrue((self.saida / "resultados.csv").exists())
        self.assertFalse((self.saida / "INCOMPLETO").exists())

    def test_1_media_aritmetica_sem_peso(self):
        self.imagem("c", 1024, 131072, "1.000000", 10, "38.130804")
        self.imagem("a", 128, 2048, "1.000000", 1, "48.130804")
        self.imagem("b", 256, 8192, "1.000000", 100, "28.130804")
        p = self.rodar()
        self.assertSucesso(p)
        self.assertIn("PSNR medio (3 imagens, dB): 38.130804", p.stdout)
        with (self.saida / "resultados.csv").open(newline="") as f:
            self.assertEqual([r["imagem"] for r in csv.DictReader(f)],
                             ["a.pgm", "b.pgm", "c.pgm"])

    def test_2_teto_inteiro_da_categoria_a(self):
        self.imagem("exato", 128, 4096, "2.000000", 1, "48.130804")
        self.imagem("cabecalho", 128, 4098, "2.000977", 1, "48.130804")
        self.imagem("grande", 1024, 262146, "2.000015", 1, "48.130804")
        p = self.rodar()
        self.assertSucesso(p)
        self.assertIn("Categoria A (<= 2.0 bpp exato em inteiros): NAO (2/3 excedem)", p.stdout)
        self.assertIn("bpp maximo real: 2.000976562 (cabecalho.pgm)", p.stdout)

    def test_3_mistura_de_psnr_infinito_e_finito(self):
        self.imagem("exata", 128, 2048, "1.000000", 0, "inf")
        self.imagem("finita", 128, 2048, "1.000000", 1, "48.130804")
        p = self.rodar()
        self.assertSucesso(p)
        self.assertIn("PSNR medio (2 imagens, dB): infinito", p.stdout)
        self.assertIn("Media auxiliar apenas das 1 finitas: 48.130804 dB", p.stdout)

    def test_4_falha_intermediaria_preserva_entradas_e_csv_preexistente(self):
        self.imagem("a", 128, 2048, "1.000000", 1, "48.130804")
        self.imagem("b", 128, 2048, "1.000000", 1, "48.130804", falhar=True)
        externo = self.raiz / "preexistente.csv"
        externo.write_bytes(b"preservar")
        originais = {p: p.read_bytes() for p in self.dados.iterdir()}
        p = self.rodar()
        self.assertNotEqual(p.returncode, 0)
        self.assertIn("codigo 23", p.stderr)
        self.assertEqual(externo.read_bytes(), b"preservar")
        self.assertEqual(originais, {p: p.read_bytes() for p in self.dados.iterdir()})
        self.assertTrue((self.saida / "INCOMPLETO").exists())
        self.assertFalse((self.saida / "resultados.csv").exists())
        with (self.saida / "resultados.parcial.csv").open(newline="") as f:
            self.assertEqual([r["imagem"] for r in csv.DictReader(f)], ["a.pgm"])

    def test_todos_infinitos(self):
        self.imagem("exata", 128, 2048, "1.000000", 0, "inf")
        p = self.rodar()
        self.assertSucesso(p)
        self.assertIn("Nenhum PSNR finito para calcular media ou extremos.", p.stdout)

    def test_csv_e_tempos_no_mesmo_caminho(self):
        self.imagem("a", 128, 2048, "1.000000", 1, "48.130804")
        alvo = self.raiz / "mesmo.csv"
        p = self.rodar("--csv", str(alvo), "--tempos", str(alvo))
        self.assertNotEqual(p.returncode, 0)
        self.assertFalse(alvo.exists())
        self.assertFalse(self.saida.exists())

    def test_csv_preexistente_recusado_sem_modificacao(self):
        self.imagem("a", 128, 2048, "1.000000", 1, "48.130804")
        destino = self.raiz / "preexistente.csv"
        destino.write_bytes(b"preservar")
        p = self.rodar("--csv", str(destino))
        self.assertNotEqual(p.returncode, 0)
        self.assertEqual(destino.read_bytes(), b"preservar")
        self.assertFalse(self.saida.exists())

    def test_link_pendente_na_saida(self):
        self.imagem("a", 128, 2048, "1.000000", 1, "48.130804")
        alvo, link = self.raiz / "ausente", self.raiz / "link.csv"
        link.symlink_to(alvo)
        p = self.rodar("--csv", str(link))
        self.assertNotEqual(p.returncode, 0)
        self.assertTrue(link.is_symlink())
        self.assertFalse(alvo.exists())
        self.assertFalse(self.saida.exists())

    def test_csv_com_bytes_diferentes_do_arquivo(self):
        self.imagem("a", 128, 2048, "1.000000", 1, "48.130804", bytes_errados=2049)
        p = self.rodar()
        self.assertNotEqual(p.returncode, 0)
        self.assertIn("metricas inconsistentes", p.stderr)
        self.assertFalse((self.saida / "resultados.csv").exists())

    def test_csv_com_nome_inesperado(self):
        self.imagem("a", 128, 2048, "1.000000", 1, "48.130804", nome_errado="outra.pgm")
        p = self.rodar()
        self.assertNotEqual(p.returncode, 0)
        self.assertIn("ordem esperada", p.stderr)
        self.assertFalse((self.saida / "resultados.csv").exists())

    def test_manifesto_rejeita_origem_divergente(self):
        self.imagem("a", 128, 2048, "1.000000", 1, "48.130804")
        manifesto = self.raiz / "manifesto.sha256"
        manifesto.write_text(f"{hashlib.sha256(b'outro').hexdigest()}  a.pgm\\n",
                             encoding="utf-8")
        p = self.rodar("--manifesto", str(manifesto))
        self.assertNotEqual(p.returncode, 0)
        self.assertIn("divergem do manifesto", p.stderr)
        self.assertFalse(self.saida.exists())


if __name__ == "__main__":
    unittest.main()
