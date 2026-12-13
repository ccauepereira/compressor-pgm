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

#include "avaliacao/metricas.h"
#include "imagem/pgm.h"

#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    const char *caminho_original;
    const char *caminho_reconstruida;
    const char *caminho_binario;
    const char *parametros;
    const char *caminho_csv;
} ArgumentosAvaliador;

static void imprimir_uso(const char *programa) {
    fprintf(stderr,
            "Uso: %s <entrada.pgm> <reconstruida.pgm> <saida.bin> "
            "[--parametros TEXTO] [--csv CAMINHO]\n",
            programa);
}

static bool interpretar_argumentos(int argc,
                                   char **argv,
                                   ArgumentosAvaliador *args) {
    bool informou_parametros = false;
    bool informou_csv = false;
    int i;

    if (argc < 4) {
        imprimir_uso(argv[0]);
        return false;
    }

    args->caminho_original = argv[1];
    args->caminho_reconstruida = argv[2];
    args->caminho_binario = argv[3];
    args->parametros = METRICAS_PARAMETROS_PADRAO;
    args->caminho_csv = METRICAS_CSV_PADRAO;

    if (args->caminho_original[0] == '\0' ||
        args->caminho_reconstruida[0] == '\0' ||
        args->caminho_binario[0] == '\0') {
        fprintf(stderr, "Erro: caminhos obrigatorios nao podem ser vazios.\n");
        return false;
    }

    for (i = 4; i < argc; i++) {
        if ((strcmp(argv[i], "--csv") == 0 || strcmp(argv[i], "--parametros") == 0) &&
            (i + 1 >= argc || strncmp(argv[i + 1], "--", 2U) == 0)) {
            fprintf(stderr, "Erro: opcao %s sem valor.\n", argv[i]);
            imprimir_uso(argv[0]);
            return false;
        }
        if (strcmp(argv[i], "--parametros") == 0) {
            if (informou_parametros) {
                fprintf(stderr, "Erro: opcao --parametros invalida ou repetida.\n");
                imprimir_uso(argv[0]);
                return false;
            }
            args->parametros = argv[++i];
            informou_parametros = true;
        } else if (strcmp(argv[i], "--csv") == 0) {
            if (informou_csv) {
                fprintf(stderr, "Erro: opcao --csv invalida ou repetida.\n");
                imprimir_uso(argv[0]);
                return false;
            }
            args->caminho_csv = argv[++i];
            informou_csv = true;
        } else {
            fprintf(stderr, "Erro: opcao desconhecida '%s'.\n", argv[i]);
            imprimir_uso(argv[0]);
            return false;
        }
    }

    if (args->caminho_csv[0] == '\0') {
        fprintf(stderr, "Erro: caminho do CSV nao pode ser vazio.\n");
        return false;
    }

    // Impede gravacao do CSV sobre caminhos textualmente iguais as entradas.
    if (strcmp(args->caminho_csv, args->caminho_original) == 0 ||
        strcmp(args->caminho_csv, args->caminho_reconstruida) == 0 ||
        strcmp(args->caminho_csv, args->caminho_binario) == 0) {
        fprintf(stderr, "Erro: o arquivo CSV nao pode coincidir com um arquivo de entrada.\n");
        return false;
    }

    // Evita troca obvia na CLI entre bitstream e imagens PGM (entrada==reconstruida e permitido).
    if (strcmp(args->caminho_binario, args->caminho_original) == 0 ||
        strcmp(args->caminho_binario, args->caminho_reconstruida) == 0) {
        fprintf(stderr, "Erro: o arquivo binario nao pode coincidir com os caminhos PGM.\n");
        return false;
    }

    return true;
}

int main(int argc, char **argv) {
    ArgumentosAvaliador args;
    const char *nome_imagem;
    struct pgm original = {0};
    struct pgm reconstruida = {0};
    uint64_t bytes_binario = 0U;
    ResultadoMetricas res;
    ErroPGM erro_pgm;
    MetricasErro erro_met;

    if (!interpretar_argumentos(argc, argv, &args)) {
        return 1;
    }

    nome_imagem = metricas_nome_arquivo(args.caminho_original);
    if (!metricas_campo_csv_valido(nome_imagem)) {
        fprintf(stderr, "Erro: nome de imagem invalido para CSV ('%s').\n", nome_imagem);
        return 1;
    }
    if (!metricas_campo_csv_valido(args.parametros)) {
        fprintf(stderr, "Erro: campo --parametros invalido para CSV.\n");
        return 1;
    }

    erro_pgm = pgm_ler(args.caminho_original, &original);
    if (erro_pgm != PGM_OK) {
        fprintf(stderr, "Erro ao ler PGM original '%s': %s.\n",
                args.caminho_original, pgm_mensagem(erro_pgm));
        return 1;
    }

    erro_pgm = pgm_ler(args.caminho_reconstruida, &reconstruida);
    if (erro_pgm != PGM_OK) {
        fprintf(stderr, "Erro ao ler PGM reconstruido '%s': %s.\n",
                args.caminho_reconstruida, pgm_mensagem(erro_pgm));
        pgm_liberar(&original);
        return 1;
    }

    erro_met = metricas_medir_tamanho_arquivo(args.caminho_binario, &bytes_binario);
    if (erro_met != METRICAS_OK) {
        fprintf(stderr, "Erro ao medir binario '%s': %s.\n",
                args.caminho_binario, metricas_mensagem_erro(erro_met));
        pgm_liberar(&original);
        pgm_liberar(&reconstruida);
        return 1;
    }

    erro_met = metricas_calcular(&original, &reconstruida, bytes_binario, &res);
    pgm_liberar(&original);
    pgm_liberar(&reconstruida);
    if (erro_met != METRICAS_OK) {
        fprintf(stderr, "Erro ao calcular metricas: %s.\n",
                metricas_mensagem_erro(erro_met));
        return 1;
    }

    erro_met = metricas_anexar_csv(args.caminho_csv, nome_imagem, &res, args.parametros);
    if (erro_met != METRICAS_OK) {
        fprintf(stderr, "Erro ao atualizar CSV '%s': %s.\n",
                args.caminho_csv, metricas_mensagem_erro(erro_met));
        return 1;
    }

    printf("Imagem: %s (%zux%zu)\n", nome_imagem, res.largura, res.altura);
    printf("Bytes: %" PRIu64 "\n", res.bytes_bitstream);
    printf("MSE: %.4f\n", res.mse);
    if (res.psnr_infinito) {
        printf("PSNR: infinito (MSE = 0)\n");
    } else {
        printf("PSNR: %.6f dB\n", res.psnr);
    }
    printf("bpp: %.6f\n", res.bpp);
    printf("CSV: %s\n", args.caminho_csv);

    return 0;
}
