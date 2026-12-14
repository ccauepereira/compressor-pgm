"""Verifica exemplos de comentários na ferramenta de apresentação do Bruno."""
import subprocess
import tempfile
import unittest
from pathlib import Path

FONTE = Path("docs/entrega_bruno/docs/equipe/bruno/arquivos_prontos_main/ferramentas/remover_comentarios.c")


class RemoverComentariosTest(unittest.TestCase):
    def test_preserva_literais_macros_e_continuacao(self):
        with tempfile.TemporaryDirectory() as pasta:
            d = Path(pasta)
            ferramenta = d / "remover"
            subprocess.run(["gcc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-Wno-comment", "-pedantic",
                            FONTE, "-o", ferramenta], check=True)
            original = d / "original.c"
            saida = d / "saida.c"
            original.write_text(r'''/* Identificacao */
#include <string.h>
#define SOMA(a,b) ((a) + \
    (b)) /* bloco */
int main(void) {
    const char *s = "https://exemplo/*texto*/\\\"";
    char c = '\\';
    int x = 1; // continua \
    x = 2;
    return !(x == 1 && SOMA(1, 2) == 3 && c == '\\' &&
             strcmp(s, "https://exemplo/*texto*/\\\"") == 0);
}
''')
            subprocess.run([ferramenta, original, saida], check=True)
            texto = saida.read_text()
            self.assertTrue(texto.startswith("/* Identificacao */"))
            self.assertNotIn("/* bloco */", texto)
            self.assertNotIn("x = 2;", texto)
            self.assertIn('"https://exemplo/*texto*/', texto)
            for fonte in (original, saida):
                exe = d / (fonte.stem + ".exe")
                subprocess.run(["gcc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-Wno-comment", "-pedantic",
                                fonte, "-o", exe], check=True)
                subprocess.run([exe], check=True)

    @unittest.expectedFailure
    def test_marcador_dividido_por_continuacao(self):
        with tempfile.TemporaryDirectory() as pasta:
            d = Path(pasta)
            ferramenta = d / "remover"
            subprocess.run(["gcc", "-std=c11", FONTE, "-o", ferramenta], check=True)
            entrada, saida = d / "in.c", d / "out.c"
            entrada.write_text("int x = 1 /\\\n* comentario */ + 1;\n")
            subprocess.run([ferramenta, entrada, saida], check=True)
            self.assertNotIn("comentario", saida.read_text())

    def test_sem_comentarios_e_bloco_entre_tokens(self):
        with tempfile.TemporaryDirectory() as pasta:
            d = Path(pasta)
            ferramenta = d / "remover"
            subprocess.run(["gcc", "-std=c11", FONTE, "-o", ferramenta], check=True)
            for texto in ('int main(void) { return 0; }\n',
                          'int/**/main(void) { return 0; }\n'):
                entrada, saida = d / "in.c", d / "out.c"
                entrada.write_text(texto)
                subprocess.run([ferramenta, entrada, saida], check=True)
                subprocess.run(["gcc", "-std=c11", saida, "-o", d / "programa"], check=True)
                subprocess.run([d / "programa"], check=True)


if __name__ == "__main__":
    unittest.main()
