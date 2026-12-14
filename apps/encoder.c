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
/* Compilador: gcc versao 13.3.0 [CONFERIR NA ENTREGA]   */
/*********************************************************/

#include "imagem/pgm.h"
#include "volante/volante.h"
#include "volante/misto.h"
#include "volante/predicao.h"

#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
#include <string.h>

static void imprimir_uso(const char *programa) {
    fprintf(stderr, "Uso: %s <entrada.pgm> <saida.bin> [--passarinho] [--mapas] [--estatisticas] | [--misto | --misto-sem-planos | --misto-sem-paletas] [--estatisticas] | --preditivo=0..255 [--residuo-ajustado] [--omitir-flag-final] [--mapa-ambtc=base|residuo|ambos] [--estatisticas]\n", programa);
}

int main(int argc, char **argv) {
    char *caminho_entrada;
    const char *caminho_saida;
    struct pgm imagem = {0};
    char *caminho_temp = NULL;
    FILE *arquivo_temp = NULL;
    VolanteErro erro;
    bool usar_passarinho = false;
    bool otimizar_mapas = false;
    bool misto = false;
    bool preditivo = false;
    bool ajustar_residuo = false;
    bool final_implicito = false;
    VolanteUsoMapa uso_mapa = 0;
    unsigned int recursos = 0U;
    bool usar_planos = false;
    bool usar_paletas = false;
    VolanteMedidaMista medida;
    bool imprimir_estatisticas = false;
    VolanteEstatisticas estatisticas;

    if (argc < 3 || argc > 8) {
        imprimir_uso(argv[0]);
        return 1;
    }

    for (int i = 3; i < argc; i++) {
        if (strcmp(argv[i], "--passarinho") == 0 && !usar_passarinho) {
            usar_passarinho = true;
        } else if (strcmp(argv[i], "--mapas") == 0 && !otimizar_mapas) {
            otimizar_mapas = true;
        } else if (!misto && (strcmp(argv[i], "--misto") == 0 ||
                               strcmp(argv[i], "--misto-sem-planos") == 0 ||
                               strcmp(argv[i], "--misto-sem-paletas") == 0)) {
            misto = true;
            usar_planos = strcmp(argv[i], "--misto-sem-planos") != 0;
            usar_paletas = strcmp(argv[i], "--misto") == 0;
        } else if (!preditivo && strncmp(argv[i], "--preditivo=", 12U) == 0) {
            const char *opcao = argv[i] + 12;
            if (strlen(opcao) < 1U || strlen(opcao) > 3U || strspn(opcao, "0123456789") != strlen(opcao)) {
                imprimir_uso(argv[0]);
                return 1;
            }
            recursos = (unsigned int)strtoul(opcao, NULL, 10);
            if (!predicao_flags_validas(recursos)) {
                imprimir_uso(argv[0]);
                return 1;
            }
            preditivo = true;
        } else if (!ajustar_residuo && strcmp(argv[i], "--residuo-ajustado") == 0) {
            ajustar_residuo = true;
        } else if (!final_implicito && strcmp(argv[i], "--omitir-flag-final") == 0) {
            final_implicito = true;
        } else if (uso_mapa == 0 && strcmp(argv[i], "--mapa-ambtc=base") == 0) {
            uso_mapa = VOLANTE_MAPA_BASE;
        } else if (uso_mapa == 0 && strcmp(argv[i], "--mapa-ambtc=residuo") == 0) {
            uso_mapa = VOLANTE_MAPA_RESIDUO;
        } else if (uso_mapa == 0 && strcmp(argv[i], "--mapa-ambtc=ambos") == 0) {
            uso_mapa = VOLANTE_MAPA_AMBOS;
        } else if (strcmp(argv[i], "--estatisticas") == 0 && !imprimir_estatisticas) {
            imprimir_estatisticas = true;
        } else {
            imprimir_uso(argv[0]);
            return 1;
        }
    }
    if (((misto || preditivo) && (usar_passarinho || otimizar_mapas)) || (misto && preditivo) ||
        (uso_mapa != 0 && (!final_implicito || recursos != VOLANTE_FLAGS_MAPA_AMBTC)) ||
        ((ajustar_residuo || final_implicito) && (!preditivo || !(recursos & VOLANTE_PRED_RESIDUAL)))) {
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

    if (uso_mapa != 0) {
        erro = volante_codificar_mapa_ambtc(&imagem, arquivo_temp, uso_mapa, ajustar_residuo, &medida);
    } else if (preditivo) {
        erro = volante_codificar_preditivo_experimental(&imagem, arquivo_temp, recursos,
                                                        ajustar_residuo, final_implicito, &medida);
    } else if (misto) {
        erro = volante_codificar_misto(&imagem, arquivo_temp, usar_planos, usar_paletas, &medida);
    } else {
        erro = volante_codificar_com_mapas(&imagem, arquivo_temp, usar_passarinho, otimizar_mapas,
                                           imprimir_estatisticas ? &estatisticas : NULL);
    }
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

    if (imprimir_estatisticas && (misto || preditivo)) {
        printf("sse_depois=%" PRIu64 " bits_depois=%" PRIu64 " limite_inferior_sse=%" PRIu64 "\n",
               medida.sse, medida.bits, medida.limite_inferior_sse);
    } else if (imprimir_estatisticas) {
        PassarinhoResultado r = estatisticas.selecao;
        printf("sse_antes=%" PRIu64 " sse_depois=%" PRIu64
               " bits_antes=%" PRIu64 " bits_depois=%" PRIu64
               " trocas_preenchimento=%zu trocas_simples=%zu trocas_duplas=%zu economias=%zu rodadas=%u convergiu=%d"
               " limite_atingido=%d tempo_busca_cpu_s=%.9f\n",
               r.sse_antes, r.sse_depois, r.bits_antes, r.bits_depois,
               estatisticas.trocas_preenchimento, r.trocas_simples, r.trocas_duplas, r.economias,
               r.rodadas, r.convergiu, usar_passarinho && !r.convergiu,
               estatisticas.tempo_busca_cpu_s);
    }
    return 0;
}
