/*********************************************************/
/* Aluno: Ana Marcela Lucena Pontes                      */
/* Matricula: 20261045050426                             */
/* Aluno: Bruno Vinicius Peregrino Bomfim                */
/* Matricula: 20261045050043                             */
/* Aluno: Ruan Fernandes Azevedo                         */
/* Matricula: 20261045050353                             */
/* Aluno: Cauê Cavalcante Pereira                        */
/* Matricula: 20261045050612                             */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira            */
/* Compilador: gcc versao 13.3.0                         */
/*********************************************************/

#include "imagem/pgm.h"
#include "volante/volante.h"

#include <stdio.h>
#include <stdlib.h>

static void imprimir_uso(const char *programa) {
    fprintf(stderr, "Uso: %s <entrada.pgm> <saida.bin>\n", programa);
}

static int destino_ja_existe(const char *caminho) {
    FILE *arquivo = fopen(caminho, "rb");

    if (arquivo == NULL) {
        return 0;
    }
    fclose(arquivo);
    return 1;
}

int main(int argc, char **argv) {
    char *caminho_entrada;
    const char *caminho_saida;
    struct pgm imagem = {0};
    char *caminho_temp = NULL;
    FILE *arquivo_temp = NULL;
    VolanteErro erro;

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
    if (volante_caminhos_textualmente_iguais(caminho_entrada, caminho_saida)) {
        fprintf(stderr, "Erro: entrada e saida apontam para o mesmo caminho.\n");
        return 1;
    }
    if (destino_ja_existe(caminho_saida)) {
        fprintf(stderr,
                "Erro: o arquivo de saida '%s' ja existe. "
                "Apague-o ou escolha outro nome.\n",
                caminho_saida);
        return 1;
    }

    /* Valida integralmente a entrada PGM antes de abrir qualquer arquivo de saida. */
    readPGMImage(&imagem, caminho_entrada);
    if (imagem.pData == NULL) {
        return 1;
    }

    if (!pgm_dimensoes_trabalho(&imagem)) {
        fprintf(stderr,
                "Erro: dimensoes %dx%d fora do padrao do trabalho "
                "(apenas quadradas 128, 256, 512 ou 1024).\n",
                imagem.c, imagem.r);
        pgm_liberar(&imagem);
        return 1;
    }

    /* Grava em temporario proprio para nao destruir um arquivo preexistente em erro. */
    erro = volante_abrir_temporario(caminho_saida,
                                    "volante_enc_tmp",
                                    &caminho_temp,
                                    &arquivo_temp);
    if (erro != VOLANTE_OK) {
        fprintf(stderr, "Erro ao preparar saida temporaria para '%s': %s.\n",
                caminho_saida, volante_mensagem_erro(erro));
        pgm_liberar(&imagem);
        return 1;
    }

    erro = volante_codificar_imagem(&imagem, arquivo_temp);
    if (fclose(arquivo_temp) != 0 && erro == VOLANTE_OK) {
        erro = VOLANTE_ERR_IO;
    }
    pgm_liberar(&imagem);

    if (erro != VOLANTE_OK) {
        remove(caminho_temp);
        fprintf(stderr, "Erro ao codificar VOLANTE para '%s': %s.\n",
                caminho_saida, volante_mensagem_erro(erro));
        free(caminho_temp);
        return 1;
    }

    erro = volante_publicar_temporario(caminho_temp, caminho_saida);
    free(caminho_temp);
    if (erro != VOLANTE_OK) {
        fprintf(stderr, "Erro ao publicar (o destino deve ser novo) '%s': %s.\n",
                caminho_saida, volante_mensagem_erro(erro));
        return 1;
    }

    return 0;
}
