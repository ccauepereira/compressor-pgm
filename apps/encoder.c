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
#include "formato_a1.h"
#include "formato_v0.h"
#include "formato_v1.h"
#include "pgm.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    MODO_ENCODER_A0 = 0,
    MODO_ENCODER_A1,
    MODO_ENCODER_A2,
    MODO_ENCODER_V0,
    MODO_ENCODER_V1
} ModoEncoder;

static void imprimir_uso(const char *programa) {
    fprintf(stderr,
            "Uso: %s <entrada.pgm> <saida.bin> [--formato a0|a1|v0|v1] [--corte media|otimo] [--volente guloso]\n",
            programa);
}

static const char *rotulo_modo(ModoEncoder modo, bool usar_volente) {
    switch (modo) {
        case MODO_ENCODER_A1:
            return "A1";
        case MODO_ENCODER_A2:
            return "A2 (formato A1, corte otimo)";
        case MODO_ENCODER_V0:
            return usar_volente ? "V0 (VOLENTE BTV guloso)"
                                : "V0 (Base B, um tom por macrobloco)";
        case MODO_ENCODER_V1:
            return "V1 (VOLENTE com mapas interpolado, completo e 4x4)";
        case MODO_ENCODER_A0:
        default:
            return "A0";
    }
}

static const char *sufixo_temp_modo(ModoEncoder modo) {
    switch (modo) {
        case MODO_ENCODER_A1:
            return "a1_enc_tmp";
        case MODO_ENCODER_A2:
            return "a2_enc_tmp";
        case MODO_ENCODER_V0:
            return "v0_enc_tmp";
        case MODO_ENCODER_V1:
            return "v1_enc_tmp";
        case MODO_ENCODER_A0:
        default:
            return "a0_enc_tmp";
    }
}

int main(int argc, char **argv) {
    char *caminho_entrada;
    const char *caminho_saida;
    bool usar_corte_otimo = false;
    bool informou_formato = false;
    bool informou_corte = false;
    bool usar_volente = false;
    bool informou_volente = false;
    ModoEncoder modo = MODO_ENCODER_A0;
    struct pgm imagem = {0};
    char *caminho_temp = NULL;
    FILE *arquivo_temp = NULL;
    A0Erro erro_a0;
    const char *mensagem_erro = NULL;
    int i;

    if (argc < 3) {
        imprimir_uso(argv[0]);
        return 1;
    }

    caminho_entrada = argv[1];
    caminho_saida = argv[2];

    for (i = 3; i < argc; i++) {
        if (strcmp(argv[i], "--formato") == 0) {
            if (informou_formato || i + 1 >= argc) {
                fprintf(stderr, "Erro: opcao --formato repetida ou sem valor.\n");
                imprimir_uso(argv[0]);
                return 1;
            }
            i++;
            if (strcmp(argv[i], "a0") == 0) {
                modo = MODO_ENCODER_A0;
            } else if (strcmp(argv[i], "a1") == 0) {
                modo = MODO_ENCODER_A1;
            } else if (strcmp(argv[i], "v0") == 0) {
                modo = MODO_ENCODER_V0;
            } else if (strcmp(argv[i], "v1") == 0) {
                modo = MODO_ENCODER_V1;
            } else {
                fprintf(stderr, "Erro: formato desconhecido '%s' (use a0, a1, v0 ou v1).\n", argv[i]);
                imprimir_uso(argv[0]);
                return 1;
            }
            informou_formato = true;
        } else if (strcmp(argv[i], "--corte") == 0) {
            if (informou_corte || i + 1 >= argc) {
                fprintf(stderr, "Erro: opcao --corte repetida ou sem valor.\n");
                imprimir_uso(argv[0]);
                return 1;
            }
            i++;
            if (strcmp(argv[i], "media") == 0) {
                usar_corte_otimo = false;
            } else if (strcmp(argv[i], "otimo") == 0) {
                usar_corte_otimo = true;
            } else {
                fprintf(stderr, "Erro: estrategia de corte desconhecida '%s' (use media ou otimo).\n",
                        argv[i]);
                imprimir_uso(argv[0]);
                return 1;
            }
            informou_corte = true;
        } else if (strcmp(argv[i], "--volente") == 0) {
            if (informou_volente || i + 1 >= argc || strcmp(argv[i + 1], "guloso") != 0) {
                fprintf(stderr, "Erro: --volente aceita uma unica opcao: guloso.\n");
                imprimir_uso(argv[0]);
                return 1;
            }
            i++;
            informou_volente = true;
            usar_volente = true;
        } else {
            fprintf(stderr, "Erro: opcao desconhecida '%s'.\n", argv[i]);
            imprimir_uso(argv[0]);
            return 1;
        }
    }

    if ((modo == MODO_ENCODER_V0 || modo == MODO_ENCODER_V1) && informou_corte) {
        fprintf(stderr, "Erro: V0 e V1 nao aceitam --corte.\n");
        return 1;
    }
    if (usar_volente && modo != MODO_ENCODER_V0 && modo != MODO_ENCODER_V1) {
        fprintf(stderr, "Erro: --volente guloso requer --formato v0 ou v1.\n");
        return 1;
    }
    if (usar_corte_otimo && modo != MODO_ENCODER_A1) {
        fprintf(stderr, "Erro: --corte otimo requer --formato a1 (A2 usa o formato binario A1).\n");
        imprimir_uso(argv[0]);
        return 1;
    }

    if (usar_corte_otimo) {
        modo = MODO_ENCODER_A2;
    }

    if (caminho_entrada[0] == '\0' || caminho_saida[0] == '\0') {
        fprintf(stderr, "Erro: caminhos de entrada e saida nao podem ser vazios.\n");
        return 1;
    }
    if (a0_caminhos_textualmente_iguais(caminho_entrada, caminho_saida)) {
        fprintf(stderr, "Erro: entrada e saida apontam para o mesmo caminho.\n");
        return 1;
    }

    // Valida integralmente a entrada PGM antes de abrir qualquer arquivo de saida.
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

    // Grava em temporario proprio para nao destruir um arquivo preexistente em erro.
    erro_a0 = a0_abrir_temporario(caminho_saida,
                                  sufixo_temp_modo(modo),
                                  &caminho_temp,
                                  &arquivo_temp);
    if (erro_a0 != A0_OK) {
        fprintf(stderr, "Erro ao preparar saida temporaria para '%s': %s.\n",
                caminho_saida, a0_mensagem_erro(erro_a0));
        pgm_liberar(&imagem);
        return 1;
    }

    if (modo == MODO_ENCODER_A1) {
        A1Erro erro_a1 = a1_codificar_imagem(&imagem, arquivo_temp);
        if (erro_a1 != A1_OK) {
            mensagem_erro = a1_mensagem_erro(erro_a1);
        }
    } else if (modo == MODO_ENCODER_A2) {
        A1Erro erro_a1 = a1_codificar_imagem_corte_otimo(&imagem, arquivo_temp);
        if (erro_a1 != A1_OK) {
            mensagem_erro = a1_mensagem_erro(erro_a1);
        }
    } else if (modo == MODO_ENCODER_V0) {
        A1Erro erro_v0 = usar_volente ? v0_codificar_volente(&imagem, arquivo_temp)
                                      : v0_codificar_base(&imagem, arquivo_temp);
        if (erro_v0 != A1_OK) {
            mensagem_erro = a1_mensagem_erro(erro_v0);
        }
    } else if (modo == MODO_ENCODER_V1) {
        A1Erro erro_v1 = v1_codificar_volente(&imagem, arquivo_temp);
        if (erro_v1 != A1_OK) {
            mensagem_erro = a1_mensagem_erro(erro_v1);
        }
    } else {
        erro_a0 = a0_codificar_imagem(&imagem, arquivo_temp);
        if (erro_a0 != A0_OK) {
            mensagem_erro = a0_mensagem_erro(erro_a0);
        }
    }

    // Todos os modos fecham e descartam o temporario da mesma forma.
    if (fclose(arquivo_temp) != 0 && mensagem_erro == NULL) {
        mensagem_erro = a0_mensagem_erro(A0_ERR_IO);
    }
    pgm_liberar(&imagem);
    if (mensagem_erro != NULL) {
        remove(caminho_temp);
        fprintf(stderr, "Erro ao codificar %s para '%s': %s.\n",
                rotulo_modo(modo, usar_volente), caminho_saida, mensagem_erro);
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
