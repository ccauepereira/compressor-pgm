"""Verifica a remoção de comentários para apresentação em ferramentas/remover_comentarios.c."""
import subprocess
import tempfile
import unittest
from pathlib import Path

FONTE = Path("ferramentas/remover_comentarios.c")


class RemoverComentariosTest(unittest.TestCase):
    def compilar_ferramenta(self, pasta: Path) -> Path:
        ferramenta = pasta / "remover"
        subprocess.run(
            ["gcc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-pedantic",
             str(FONTE), "-o", str(ferramenta)],
            check=True,
        )
        return ferramenta

    def compilar_e_rodar(self, pasta: Path, fonte: Path, nome: str) -> None:
        exe = pasta / nome
        subprocess.run(
            ["gcc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-Wno-comment", "-pedantic",
             str(fonte), "-o", str(exe)],
            check=True,
        )
        subprocess.run([str(exe)], check=True)

    def test_preserva_literais_macros_e_continuacao(self):
        with tempfile.TemporaryDirectory() as pasta:
            d = Path(pasta)
            ferramenta = self.compilar_ferramenta(d)
            original = d / "original.c"
            saida = d / "saida.c"
            original.write_text(r'''/* Identificacao */
#include <string.h>
#define SOMA(a,b) ((a) + \
    (b)) /* bloco */
#define MULT(a,b) ((a) /* comentario
    em duas linhas */ * (b))
int main(void) {
    const char *s = "https://exemplo/*texto*/\\\"";
    const char *s2 = "parte1\
/*nao_comentario*/parte2";
    const char *s3 = "escape\\
"/*ainda_string*/";
    char c = '\\';
    char q = '\'';
    int x = 1; // continua \
    x = 2;
    int y = 10 / \
2;
    return !(x == 1 && y == 5 && SOMA(1, 2) == 3 && MULT(2, 3) == 6 &&
             c == '\\' && q == '\'' &&
             strcmp(s, "https://exemplo/*texto*/\\\"") == 0 &&
             strcmp(s2, "parte1/*nao_comentario*/parte2") == 0 &&
             strcmp(s3, "escape\"/*ainda_string*/") == 0);
}
''')
            subprocess.run([str(ferramenta), str(original), str(saida)], check=True)
            texto = saida.read_text()
            self.assertTrue(texto.startswith("/* Identificacao */"))
            self.assertNotIn("/* bloco */", texto)
            self.assertNotIn("em duas linhas", texto)
            self.assertNotIn("x = 2;", texto)
            self.assertIn('"https://exemplo/*texto*/', texto)
            self.assertIn("/*nao_comentario*/", texto)
            self.assertIn("/*ainda_string*/", texto)
            self.compilar_e_rodar(d, original, "orig_exe")
            self.compilar_e_rodar(d, saida, "saida_exe")

    def test_marcadores_divididos_por_continuacao(self):
        with tempfile.TemporaryDirectory() as pasta:
            d = Path(pasta)
            ferramenta = self.compilar_ferramenta(d)
            casos = [
                ("bloco_inicio", "int main(void) { int x = 1 /\\\n* comentario */ + 1; return x != 2; }\n"),
                ("bloco_dupla_cont", "int main(void) { int x = 1 /\\\n\\\n* comentario *\\\n/ + 1; return x != 2; }\n"),
                ("bloco_crlf", "int main(void) { int x = 1 /\\\r\n* comentario *\\\r\n/ + 1; return x != 2; }\n"),
                ("linha_inicio", "int main(void) {\n    int x = 2; /\\\n/ comentario \\\n    x = 9;\n    return x != 2;\n}\n"),
                ("linha_barra_dupla", "int main(void) {\n    int x = 2; // comentario \\\\\n    x = 9;\n    return x != 2;\n}\n"),
            ]
            for nome, codigo in casos:
                with self.subTest(caso=nome):
                    entrada = d / f"{nome}_in.c"
                    saida = d / f"{nome}_out.c"
                    entrada.write_bytes(codigo.encode("utf-8"))
                    subprocess.run([str(ferramenta), str(entrada), str(saida)], check=True)
                    texto = saida.read_text()
                    self.assertNotIn("comentario", texto)
                    self.assertNotIn("x = 9", texto)
                    self.compilar_e_rodar(d, entrada, f"{nome}_orig")
                    self.compilar_e_rodar(d, saida, f"{nome}_limpo")

    def test_sem_comentarios_bloco_entre_tokens_e_erros(self):
        with tempfile.TemporaryDirectory() as pasta:
            d = Path(pasta)
            ferramenta = self.compilar_ferramenta(d)
            for idx, texto in enumerate((
                'int main(void) { return 0; }\n',
                'int/**/main(void) { return 0; }\n',
                '/* Cabecalho\n * Equipe\n */\nint main(void) { return 0; } // fim sem quebra',
            )):
                entrada = d / f"ok_{idx}.c"
                saida = d / f"out_{idx}.c"
                entrada.write_text(texto)
                subprocess.run([str(ferramenta), str(entrada), str(saida)], check=True)
                self.assertNotIn("fim sem quebra", saida.read_text())
                self.compilar_e_rodar(d, saida, f"prog_{idx}")

            # Comentario de bloco aberto deve falhar com codigo diferente de zero.
            invalido = d / "invalido.c"
            saida_inv = d / "saida_inv.c"
            invalido.write_text("int main(void) { /* aberto\n")
            res = subprocess.run([str(ferramenta), str(invalido), str(saida_inv)],
                                 capture_output=True)
            self.assertNotEqual(res.returncode, 0)


if __name__ == "__main__":
    unittest.main()
