"""Regressões da CLI do lote. Os três processos de teste usam fixtures sintéticas."""
import csv
import hashlib
import json
import runpy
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
    if config.get("encoder_a0_antigo") and len(sys.argv) != 3:
        sys.exit(19)
    formato = sys.argv[sys.argv.index("--formato") + 1] if "--formato" in sys.argv else "a0"
    if formato == "a1" and config.get("falhar_encoder_a1"):
        sys.exit(17)
    versao = 0x20 if (formato == "a1" and config.get("versao_errada_a1")) else (0x40 if formato == "a1" else 0x20)
    tamanho = config.get("bytes_a1", config["bytes"]) if formato == "a1" else config["bytes"]
    saida.write_bytes(bytes([0xAB, versao]) + bytes(tamanho - 2))
    saida.with_suffix(".json").write_text(json.dumps(config))
elif etapa == "decoder":
    config = json.loads(entrada.with_suffix(".json").read_text())
    if config.get("falhar"):
        sys.exit(23)
    a1 = entrada.read_bytes()[1] == 0x40
    if a1 and config.get("omitir_pgm_a1"):
        sys.exit(0)
    lado = config["lado"]
    raster = bytearray(lado * lado)
    if a1 and config.get("divergir_a1"):
        raster[2 * lado + 3] = 9
    maxval = 254 if a1 and config.get("divergir_maxval_a1") else 255
    if a1 and config.get("p2_a1"):
        corpo = " ".join(str(v) for v in raster)
        saida.write_text(f"P2\\n# comentario a1\\n{lado} {lado}\\n{maxval}\\n{corpo}\\n", encoding="ascii")
    elif not a1 and config.get("p5_comentario_a0"):
        saida.write_bytes(f"P5\\n# comentario a0\\n{lado} {lado}\\n{maxval}\\n".encode() + raster)
    else:
        saida.write_bytes(f"P5\\n{lado} {lado}\\n{maxval}\\n".encode() + raster)
else:
    config = json.loads(entrada.read_text())
    csv_path = Path(sys.argv[sys.argv.index("--csv") + 1])
    parametros = sys.argv[sys.argv.index("--parametros") + 1]
    a1 = Path(sys.argv[3]).name.endswith(".a1.bin")
    tamanho = config.get("bytes_a1", config["bytes"]) if a1 else config["bytes"]
    bpp = config.get("bpp_a1", config["bpp"]) if a1 else config["bpp"]
    novo = not csv_path.exists()
    with csv_path.open("a", newline="") as f:
        w = csv.writer(f, lineterminator="\\n")
        if novo:
            w.writerow("imagem,largura,altura,bytes,bpp,mse,psnr,parametros".split(","))
        w.writerow([config.get("nome_errado", entrada.name), config["lado"], config["lado"],
                    config.get("bytes_errados", tamanho), bpp,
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

    def preparar_comparacao(self):
        referencia = self.saida
        self.assertSucesso(self.rodar("--formato", "a0"))
        self.saida = self.raiz / "variante"
        self.args[3] = str(self.saida)
        return "--formato", "a1", "--comparar-a0", str(referencia)

    def assertComparacaoIncompleta(self, resultado, mensagem):
        self.assertNotEqual(resultado.returncode, 0)
        self.assertIn(mensagem, resultado.stderr)
        self.assertTrue((self.saida / "INCOMPLETO").exists())
        self.assertFalse((self.saida / "resultados.csv").exists())
        self.assertFalse((self.saida / "comparacao.csv").exists())

    def test_a1_selecao_explicita_comparacao_e_inf(self):
        self.imagem("exata", 128, 2048, "1.000000", 0, "inf")
        self.imagem("limite_a", 128, 4096, "2.000000", 1, "48.130804")
        self.imagem("acima_a", 128, 4097, "2.000488", 1, "48.130804")
        self.assertSucesso(self.rodar(*self.preparar_comparacao()))
        self.assertEqual((self.saida / "bitstreams" / "exata.a1.bin").read_bytes()[:2],
                         b"\xab\x40")
        with (self.saida / "comparacao.csv").open(newline="") as f:
            linhas = {r["imagem"]: r for r in csv.DictReader(f)}
        exata = linhas["exata.pgm"]
        self.assertEqual((exata["psnr_a0"], exata["psnr_a1"], exata["qualidade"],
                          exata["pixels_comparados"], exata["pixels_diferentes"], exata["cat_b_a1"]),
                         ("inf", "inf", "ambas_exatas", "16384", "0", "sim"))
        self.assertEqual(linhas["limite_a.pgm"]["cat_a_a1"], "sim")
        self.assertEqual(linhas["acima_a.pgm"]["cat_a_a1"], "nao")
        self.assertIn("variante=A1;bloco=4;um_tom=16bits;dois_tons=31bits",
                      (self.saida / "resultados.csv").read_text())

    def test_a1_detecta_pixel_divergente(self):
        self.imagem("diverge", 128, 2048, "1.000000", 1, "48.130804", divergir_a1=True)
        self.assertComparacaoIncompleta(self.rodar(*self.preparar_comparacao()),
                                       "diverge.pgm: pixel divergente em (x=3, y=2), A0=0, A1=9")

    def test_a1_detecta_maxval_divergente(self):
        self.imagem("diverge", 128, 2048, "1.000000", 1, "48.130804", divergir_maxval_a1=True)
        self.assertComparacaoIncompleta(self.rodar(*self.preparar_comparacao()),
                                       "largura/altura/maxval divergentes")

    def test_a1_falha_encoder_preserva_lote_a0(self):
        self.imagem("falha", 128, 2048, "1.000000", 1, "48.130804", falhar_encoder_a1=True)
        extras = self.preparar_comparacao()
        pgm_a0 = Path(extras[-1]) / "reconstruidas" / "falha_rec.pgm"
        original = pgm_a0.read_bytes()
        self.assertComparacaoIncompleta(self.rodar(*extras), "--formato a1 (codigo 17)")
        self.assertFalse(any((self.saida / "reconstruidas").iterdir()))
        self.assertEqual(pgm_a0.read_bytes(), original)

    def test_a1_nao_reutiliza_pgm_anterior_se_decoder_omitir_saida(self):
        self.imagem("falha", 128, 2048, "1.000000", 1, "48.130804", omitir_pgm_a1=True)
        extras = self.preparar_comparacao()
        self.assertComparacaoIncompleta(self.rodar(*extras), "Decoder terminou sem produzir")
        self.assertFalse((self.saida / "resultados.parcial.csv").exists())
        preexistente = self.saida / "reconstruidas" / "falha_rec.pgm"
        preexistente.write_bytes(b"preservar")
        self.assertComparacaoIncompleta(self.rodar(*extras), "destino ja existe")
        self.assertEqual(preexistente.read_bytes(), b"preservar")

    def test_a1_recusa_referencia_com_entradas_diferentes(self):
        self.imagem("a", 128, 2048, "1.000000", 1, "48.130804")
        extras = self.preparar_comparacao()
        self.imagem("a", 128, 2048, "1.000000", 1, "48.130804", alterada=True)
        self.assertComparacaoIncompleta(self.rodar(*extras), "divergem do manifesto")

    def test_quantidade_inesperada_de_imagens_impede_lote(self):
        self.imagem("a", 128, 2048, "1.000000", 1, "48.130804")
        p = self.rodar("--esperados", "2")
        self.assertNotEqual(p.returncode, 0)
        self.assertIn("esperados 2 PGMs", p.stderr)
        self.assertFalse(self.saida.exists())

    def test_pode_rodar_com_encoder_a0_antigo(self):
        self.imagem("a", 128, 2048, "1.000000", 1, "48.130804", encoder_a0_antigo=True)
        self.assertSucesso(self.rodar())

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
        manifesto.write_text(f"{hashlib.sha256(b'outro').hexdigest()}  a.pgm\n",
                             encoding="utf-8")
        p = self.rodar("--manifesto", str(manifesto))
        self.assertNotEqual(p.returncode, 0)
        self.assertIn("divergem do manifesto", p.stderr)
        self.assertFalse(self.saida.exists())

    def test_compara_p5_com_comentario_e_p2_por_pixels(self):
        self.imagem("mista", 128, 4098, "2.000977", 1, "48.130804",
                    bytes_a1=3842, bpp_a1="1.875977",
                    p5_comentario_a0=True, p2_a1=True)
        p = self.rodar(*self.preparar_comparacao())
        self.assertSucesso(p)
        self.assertIn("Comparacao A0 x A1: 16384 pixels comparados, 0 diferentes", p.stdout)

    def test_detecta_pixel_divergente_em_p2(self):
        self.imagem("div_p2", 128, 2048, "1.000000", 1, "48.130804",
                    p2_a1=True, divergir_a1=True)
        self.assertComparacaoIncompleta(self.rodar(*self.preparar_comparacao()),
                                        "div_p2.pgm: pixel divergente em (x=3, y=2), A0=0, A1=9")

    def test_economia_agregada_difere_da_media_de_percentuais(self):
        # pequena: 4000 -> 2000 (50%); grande: 16000 -> 14400 (10%)
        # agregada: (2000 + 1600) / 20000 = 18.000000%; media simples: 30.000000%
        self.imagem("pequena", 128, 4000, "1.953125", 1, "48.130804",
                    bytes_a1=2000, bpp_a1="0.976562")
        self.imagem("grande", 256, 16000, "1.953125", 1, "48.130804",
                    bytes_a1=14400, bpp_a1="1.757812")
        p = self.rodar(*self.preparar_comparacao())
        self.assertSucesso(p)
        self.assertIn("Bytes totais: A0=20000, A1=16400, economia agregada=3600 bytes (18.000000%)",
                      p.stdout)
        self.assertIn("media simples=30.000000%", p.stdout)
        self.assertIn("medicao local (<= 60 s; verificar no Lab)", p.stdout)
        self.assertNotIn(b"\r\n", (self.saida / "tempos.csv").read_bytes())

    def test_csv_ancestral_de_saida_com_tempos_externo_e_recusado(self):
        self.imagem("a", 128, 2048, "1.000000", 1, "48.130804")
        ancestral = self.raiz / "pai_csv"
        self.saida = ancestral / "lote_filho"
        self.args[3] = str(self.saida)
        tempos_fora = self.raiz / "tempos_fora.csv"
        p = self.rodar("--csv", str(ancestral), "--tempos", str(tempos_fora))
        self.assertNotEqual(p.returncode, 0)
        self.assertIn("coincidentes ou reservados", p.stderr)
        self.assertFalse(ancestral.exists())
        self.assertFalse(tempos_fora.exists())

    def test_rejeita_versao_errada_no_binario_a1(self):
        self.imagem("errada", 128, 2048, "1.000000", 1, "48.130804", versao_errada_a1=True)
        self.assertComparacaoIncompleta(self.rodar(*self.preparar_comparacao()),
                                        "nao corresponde ao formato a1")

    def test_rejeita_psnr_inconsistente_com_mse(self):
        self.imagem("inconsistente", 128, 2048, "1.000000", 10, "99.000000")
        p = self.rodar()
        self.assertNotEqual(p.returncode, 0)
        self.assertIn("metricas inconsistentes", p.stderr)
        self.assertFalse((self.saida / "resultados.csv").exists())

    def test_caminhos_com_espacos_e_comparacao(self):
        dados_esp = self.raiz / "pasta com espacos"
        dados_esp.mkdir()
        (dados_esp / "img teste.pgm").write_text(
            json.dumps(dict(lado=128, bytes=4098, bpp="2.000977",
                            bytes_a1=3842, bpp_a1="1.875977", mse=1, psnr="48.130804")),
            encoding="utf-8",
        )
        self.dados = dados_esp
        self.args[1] = str(self.dados)
        self.saida = self.raiz / "saida a0 com espacos"
        self.args[3] = str(self.saida)
        self.assertSucesso(self.rodar("--formato", "a0"))
        ref = self.saida
        self.saida = self.raiz / "saida a1 com espacos"
        self.args[3] = str(self.saida)
        p = self.rodar("--formato", "a1", "--comparar-a0", str(ref))
        self.assertSucesso(p)
        self.assertIn("economia agregada=256 bytes", p.stdout)

    def test_consultar_git_preserva_espaco_inicial_porcelain(self):
        checkout = self.raiz / "git"
        checkout.mkdir()
        subprocess.run(["git", "init", "-q"], cwd=checkout, check=True)
        (checkout / "arquivo.txt").write_text("entrada", encoding="utf-8")
        subprocess.run(["git", "add", "-N", "arquivo.txt"], cwd=checkout, check=True)
        consultar_git = runpy.run_path(str(SCRIPT))["consultar_git"]
        self.assertEqual(consultar_git(checkout, "status", "--porcelain=v1"),
                         " A arquivo.txt")


# As fixtures deste grupo sao PGMs reais. O avaliador de teste calcula as
# metricas por uma implementacao pequena, independente da rotina de lote.
PROGRAMA_COMPARATIVO = r"""#!/usr/bin/env python3
import csv, json, math, sys
from pathlib import Path
etapa = Path(sys.argv[0]).name
entrada, saida = map(Path, sys.argv[1:3])
if etapa == "encoder":
    cfg = json.loads(entrada.with_suffix(".json").read_text())
    assert sys.argv[3:5] == ["--formato", "a1"]
    assert sys.argv[5:7] in (["--corte", "media"], ["--corte", "otimo"])
    cfg["modo"] = "a2" if sys.argv[6] == "otimo" else "a1"
    if cfg.get("falha") == etapa:
        sys.exit(21)
    if cfg.get("omitir") == etapa:
        sys.exit(0)
    tamanho = cfg.get("bytes", 4096) + (1 if cfg.get("bytes_divergem") and cfg["modo"] == "a2" else 0)
    saida.write_bytes(b"\xab\x40" + bytes(tamanho - 2))
    saida.with_suffix(".json").write_text(json.dumps(cfg))
elif etapa == "decoder":
    cfg = json.loads(entrada.with_suffix(".json").read_text())
    if cfg.get("falha") == etapa:
        sys.exit(22)
    if cfg.get("omitir") == etapa:
        sys.exit(0)
    lado = cfg.get("lado", 128)
    modo = cfg["modo"]
    valor = cfg.get(modo, 10 if modo == "a2" else 9)
    pixel = bytes([valor])
    largura = 256 if cfg.get("dimensao") and modo == "a2" else lado
    maxval = 180 if cfg.get("maxval") and modo == "a2" else 255
    saida.write_bytes(f"P5\n{largura} {largura}\n{maxval}\n".encode() + pixel * largura**2)
else:
    cfg = json.loads(entrada.with_suffix(".json").read_text())
    if cfg.get("falha") == etapa:
        sys.exit(23)
    if cfg.get("omitir") == etapa:
        sys.exit(0)
    raster = saida.read_bytes().split(b"\n", 3)[3]
    n = len(raster)
    mse = sum((10 - p)**2 for p in raster) / n
    psnr = "inf" if mse == 0 else f"{10*math.log10(255**2/mse):.6f}"
    tamanho = Path(sys.argv[3]).stat().st_size
    caminho = Path(sys.argv[sys.argv.index("--csv")+1])
    parametros = sys.argv[sys.argv.index("--parametros")+1]
    novo = not caminho.exists()
    with caminho.open("a", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        if novo:
            w.writerow("imagem,largura,altura,bytes,bpp,mse,psnr,parametros".split(","))
        lado = cfg.get("lado", 128)
        r = [entrada.name, lado, lado, tamanho, f"{8*tamanho/lado**2:.6f}",
             f"{mse:.4f}", psnr, parametros]
        if cfg.get("mse_errado"):
            r[5], r[6] = "4.0000", "42.110204"
        w.writerow(r)
        if cfg.get("duplicar"):
            w.writerow(r)
"""


class TesteComparacaoA2(unittest.TestCase):
    def setUp(self):
        pasta = tempfile.TemporaryDirectory(prefix="lote a2 ")
        self.addCleanup(pasta.cleanup)
        self.raiz = Path(pasta.name)
        self.dados = self.raiz / "dados"
        self.dados.mkdir()
        self.saida = self.raiz / "saida nova"
        self.args = ["--comparar-a1-a2", "--dados", str(self.dados),
                     "--saida", str(self.saida), "--esperados", "0",
                     "--fontes-c", str(SCRIPT.parents[1])]
        for nome in ("encoder", "decoder", "avaliador"):
            exe = self.raiz / nome
            exe.write_text(PROGRAMA_COMPARATIVO)
            exe.chmod(0o700)
            self.args.extend(("--" + nome, str(exe)))

    def imagem(self, nome="imagem com espacos", **cfg):
        lado = cfg.get("lado", 128)
        self.dados.joinpath(nome + ".pgm").write_bytes(
            f"P5\n{lado} {lado}\n255\n".encode() + bytes([10])*lado**2)
        self.dados.joinpath(nome + ".json").write_text(json.dumps(cfg))

    def rodar(self):
        return subprocess.run([sys.executable, "-B", str(SCRIPT), *self.args],
                              capture_output=True, text=True)

    def linhas(self):
        with (self.saida / "comparacao.csv").open() as f:
            return list(csv.DictReader(f))

    def incompleta(self, p):
        self.assertNotEqual(p.returncode, 0)
        self.assertTrue((self.saida / "INCOMPLETO").exists())
        self.assertFalse((self.saida / "comparacao.csv").exists())
        self.assertTrue((self.saida / "falha.txt").exists())

    def test_selecao_sse_somas_tetos_e_inf_uma_versao(self):
        self.imagem()
        p = self.rodar()
        self.assertEqual(p.returncode, 0, p.stderr)
        r = self.linhas()[0]
        self.assertEqual([r[k] for k in ("sse_a1", "sse_a2", "soma_blocos_a1",
                         "soma_blocos_a2", "blocos_melhoram", "blocos_empatam",
                         "blocos_pioram")], ["16384", "0", "16384", "0", "1024", "0", "0"])
        self.assertEqual((r["bytes_a1"], r["bytes_a2"], r["cat_a_a1"], r["cat_b_a1"]),
                         ("4096", "4096", "True", "False"))
        self.assertEqual(r["psnr_a2"], "inf")
        self.assertEqual(r["psnr_a1"], "48.130804")
        for modo, corte in (("a1", "media"), ("a2", "otimo")):
            dados = json.loads((self.saida / modo / "metadados.json").read_text())
            self.assertEqual(dados["corte"], corte)
            self.assertIn("variante=" + modo.upper(), dados["parametros"])
            with (self.saida / modo / "resultados.csv").open() as f:
                self.assertTrue(all(len(r) == 8 for r in csv.reader(f)))

    def test_falhas_e_ausencias_nas_tres_etapas(self):
        for tipo in ("falha", "omitir"):
            for etapa in ("encoder", "decoder", "avaliador"):
                with self.subTest(tipo=tipo, etapa=etapa):
                    self.saida = self.raiz / (tipo + etapa)
                    self.args[4] = str(self.saida)
                    self.imagem(**{tipo: etapa})
                    self.incompleta(self.rodar())

    def test_dimensoes_e_maxval_divergentes(self):
        for chave in ("dimensao", "maxval"):
            with self.subTest(chave=chave):
                self.saida = self.raiz / chave
                self.args[4] = str(self.saida)
                self.imagem(**{chave: True})
                self.incompleta(self.rodar())

    def test_a2_pior_e_evidencia_do_bloco(self):
        self.imagem(a2=8)
        self.incompleta(self.rodar())
        texto = (self.saida / "comparacao.parcial.csv").read_text()
        self.assertIn("x=0;y=0;sse_a1=16;sse_a2=64", texto)

    def test_tamanho_divergente(self):
        self.imagem(bytes_divergem=True)
        self.incompleta(self.rodar())
        self.assertIn("4097", (self.saida / "comparacao.parcial.csv").read_text())

    def test_inf_duplo_ordem_identidade_e_limites_inteiros(self):
        self.imagem("z", a1=10, bytes=4097)
        self.imagem("a", a1=10, bytes=2048)
        p = self.rodar()
        self.assertEqual(p.returncode, 0, p.stderr)
        a, z = self.linhas()
        self.assertEqual((a["imagem"], z["imagem"]), ("a.pgm", "z.pgm"))
        self.assertEqual((a["psnr_a1"], a["psnr_a2"], a["blocos_empatam"]), ("inf", "inf", "1024"))
        self.assertEqual((a["cat_b_a2"], z["cat_a_a2"]), ("True", "False"))
        self.assertIn("Nenhum PSNR finito", (self.saida / "a2/resumo.txt").read_text())

    def test_media_aritmetica_dimensoes_distintas(self):
        # Erros constantes de 1, 10 e 3: MSE 1, 100 e 9.
        # A media correta e (48.130804 + 28.130804 + 38.588379) / 3.
        for nome, lado, rec in (("a", 128, 9), ("b", 256, 0), ("c", 1024, 7)):
            self.imagem(nome, lado=lado, a1=rec, a2=rec)
        p = self.rodar()
        self.assertEqual(p.returncode, 0, p.stderr)
        for modo in ("a1", "a2"):
            self.assertIn("38.283329", (self.saida / modo / "resumo.txt").read_text())

    def test_preserva_diretorio_e_pgm_antigo(self):
        self.imagem()
        self.saida.mkdir()
        antigo = self.saida / "antigo.pgm"
        antigo.write_bytes(b"preservar")
        self.assertNotEqual(self.rodar().returncode, 0)
        self.assertEqual(antigo.read_bytes(), b"preservar")
        self.assertEqual(list(self.saida.iterdir()), [antigo])

    def test_csv_duplicado_e_metricas_falsas(self):
        for chave in ("duplicar", "mse_errado"):
            with self.subTest(chave=chave):
                self.saida = self.raiz / chave
                self.args[4] = str(self.saida)
                self.imagem(**{chave: True})
                self.incompleta(self.rodar())

    def test_pixel_pior_em_um_bloco_mesmo_com_sse_total_menor(self):
        modulo = runpy.run_path(str(SCRIPT))
        # Original todo 10. A1 todo 9 (SSE 16384).
        # A2 exata exceto primeiro bloco todo 8 (SSE total 64).
        self.imagem()
        for modo in ("a1", "a2"):
            pasta = self.saida / modo
            (pasta / "reconstruidas").mkdir(parents=True)
            (pasta / "bitstreams").mkdir()
            raster = bytearray([9 if modo == "a1" else 10])*16384
            if modo == "a2":
                for y in range(4):
                    raster[y*128:y*128+4] = bytes([8])*4
            (pasta / "reconstruidas/imagem com espacos_rec.pgm").write_bytes(b"P5\n128 128\n255\n" + raster)
            (pasta / "bitstreams/imagem com espacos.a1.bin").write_bytes(bytes(4096))
        r = {"a1": {"imagem com espacos.pgm": ["imagem com espacos.pgm","128","128","4096","2","1","48.130804","a1"]},
             "a2": {"imagem com espacos.pgm": ["imagem com espacos.pgm","128","128","4096","2","0.0039","72.213203","a2"]}}
        linha = modulo["medir_comparacao"](self.dados / "imagem com espacos.pgm", self.saida, r)
        self.assertEqual((linha["sse_a1"], linha["sse_a2"], linha["blocos_pioram"],
                          linha["blocos_melhoram"]), (16384, 64, 1, 1023))



if __name__ == "__main__":
    unittest.main()
