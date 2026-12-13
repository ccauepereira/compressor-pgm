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
#include <string.h>

static void imprimir_uso(const char *programa) {
    fprintf(stderr, "Uso: %s <entrada.bin> <reconstruida.pgm> [--p2|--p5]\n", programa);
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
    const char *caminho_entrada;
    const char *caminho_saida;
    int formato_saida = PGM_FORMATO_P5;
    FILE *arquivo_entrada = NULL;
    struct pgm imagem = {0};
    VolanteErro erro_dec;
    ErroPGM erro_pgm;
    char *caminho_temp = NULL;
    FILE *arquivo_temp = NULL;

    if (argc != 3 && argc != 4) {
        imprimir_uso(argv[0]);
        return 1;
    }

    caminho_entrada = argv[1];
    caminho_saida = argv[2];

    if (argc == 4) {
        if (strcmp(argv[3], "--p2") == 0) {
            formato_saida = PGM_FORMATO_P2;
        } else if (strcmp(argv[3], "--p5") == 0) {
            formato_saida = PGM_FORMATO_P5;
        } else {
            fprintf(stderr, "Erro: opcao desconhecida '%s'.\n", argv[3]);
            imprimir_uso(argv[0]);
            return 1;
        }
    }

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

    /* Valida e decodifica o bitstream inteiro antes de tocar no destino PGM. */
    arquivo_entrada = fopen(caminho_entrada, "rb");
    if (arquivo_entrada == NULL) {
        fprintf(stderr, "Erro ao abrir bitstream '%s' para leitura.\n", caminho_entrada);
        return 1;
    }

    erro_dec = volante_decodificar_imagem(arquivo_entrada, &imagem);
    if (fclose(arquivo_entrada) != 0 && erro_dec == VOLANTE_OK) {
        erro_dec = VOLANTE_ERR_IO;
    }
    if (erro_dec != VOLANTE_OK) {
        pgm_liberar(&imagem);
        fprintf(stderr, "Erro ao decodificar '%s': %s.\n",
                caminho_entrada, volante_mensagem_erro(erro_dec));
        return 1;
    }

    /* Grava o PGM em temporario proprio para preservar eventual destino preexistente. */
    erro_dec = volante_abrir_temporario(caminho_saida, "volante_dec_tmp",
                                        &caminho_temp, &arquivo_temp);
    if (erro_dec != VOLANTE_OK) {
        pgm_liberar(&imagem);
        fprintf(stderr, "Erro ao preparar saida temporaria para '%s': %s.\n",
                caminho_saida, volante_mensagem_erro(erro_dec));
        return 1;
    }

    erro_pgm = pgm_escrever_fluxo(arquivo_temp, &imagem, formato_saida);
    if (fclose(arquivo_temp) != 0 && erro_pgm == PGM_OK) {
        erro_pgm = PGM_IO;
    }
    pgm_liberar(&imagem);
    if (erro_pgm != PGM_OK) {
        remove(caminho_temp);
        fprintf(stderr, "Erro ao gravar PGM '%s': %s.\n",
                caminho_saida, pgm_mensagem(erro_pgm));
        free(caminho_temp);
        return 1;
    }

    erro_dec = volante_publicar_temporario(caminho_temp, caminho_saida);
    free(caminho_temp);
    if (erro_dec != VOLANTE_OK) {
        fprintf(stderr, "Erro ao publicar PGM (o destino deve ser novo) '%s': %s.\n",
                caminho_saida, volante_mensagem_erro(erro_dec));
        return 1;
    }

    return 0;
}
