/*********************************************************/
/* Aluno: Ana Marcela Lucena Pontes                      */
/* Matricula: [PREENCHER]                                */
/* Aluno: Bruno Vinicius Peregrino Bomfim                */
/* Matricula: [PREENCHER]                                */
/* Aluno: Ruan Fernandes Azevedo                         */
/* Matricula: [PREENCHER]                                */
/* Aluno: Cauê Cavalcante Pereira                        */
/* Matricula: [PREENCHER]                                */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira            */
/* Compilador: gcc versao 13.3.0 [CONFERIR NA ENTREGA]   */
/*********************************************************/

#include "formato_a0.h"
#include "pgm.h"

#include <stdio.h>
#include <stdlib.h>

static void imprimir_uso(const char *programa) {
    fprintf(stderr, "Uso: %s <entrada.pgm> <saida.bin>\n", programa);
}

int main(int argc, char **argv) {
    const char *caminho_entrada;
    const char *caminho_saida;
    ImagemPGM imagem = {0};
    ErroPGM erro_pgm;
    char *caminho_temp = NULL;
    FILE *arquivo_temp = NULL;
    A0Erro erro_a0;

    if (argc != 3) {
        imprimir_uso(argv[0]);
        return 1;
    }

    caminho_entrada = argv[1];
    caminho_saida = argv[2];

    if (caminho_entrada[0] == '\0' || caminho_saida[0] == '\0') {
        fprintf(stderr, "Erro: caminhos de entrada e saida nao podem ser vazios.\n");
        return 1;
    }
    if (a0_caminhos_textualmente_iguais(caminho_entrada, caminho_saida)) {
        fprintf(stderr, "Erro: entrada e saida apontam para o mesmo caminho.\n");
        return 1;
    }

    // Valida integralmente a entrada PGM antes de abrir qualquer arquivo de saida.
    erro_pgm = pgm_ler(caminho_entrada, &imagem);
    if (erro_pgm != PGM_OK) {
        fprintf(stderr, "Erro ao ler PGM '%s': %s.\n",
                caminho_entrada, pgm_mensagem(erro_pgm));
        return 1;
    }

    if (!pgm_dimensoes_trabalho(&imagem)) {
        fprintf(stderr,
                "Erro: dimensoes %zux%zu fora do padrao do trabalho "
                "(apenas quadradas 128, 256, 512 ou 1024).\n",
                imagem.largura, imagem.altura);
        pgm_liberar(&imagem);
        return 1;
    }

    // Grava em temporario proprio para nao destruir um arquivo preexistente em erro.
    erro_a0 = a0_abrir_temporario(caminho_saida, "a0_enc_tmp", &caminho_temp, &arquivo_temp);
    if (erro_a0 != A0_OK) {
        fprintf(stderr, "Erro ao preparar saida temporaria para '%s': %s.\n",
                caminho_saida, a0_mensagem_erro(erro_a0));
        pgm_liberar(&imagem);
        return 1;
    }

    erro_a0 = a0_codificar_imagem(&imagem, arquivo_temp);
    if (fclose(arquivo_temp) != 0 && erro_a0 == A0_OK) {
        erro_a0 = A0_ERR_IO;
    }
    pgm_liberar(&imagem);

    if (erro_a0 != A0_OK) {
        remove(caminho_temp);
        fprintf(stderr, "Erro ao codificar A0 para '%s': %s.\n",
                caminho_saida, a0_mensagem_erro(erro_a0));
        free(caminho_temp);
        return 1;
    }

    erro_a0 = a0_publicar_temporario(caminho_temp, caminho_saida);
    free(caminho_temp);
    if (erro_a0 != A0_OK) {
        fprintf(stderr, "Erro ao publicar (o destino deve ser novo) '%s': %s.\n",
                caminho_saida, a0_mensagem_erro(erro_a0));
        return 1;
    }

    return 0;
}
