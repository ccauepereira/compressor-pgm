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

#include "formato_v1.h"
#include "formato_v0.h"
#include "interpolacao_mapa.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned int verificacoes;

static void conferir(int condicao, const char *expressao, int linha) {
    verificacoes++;
    if (!condicao) {
        fprintf(stderr, "V1: falha na linha %d: %s\n", linha, expressao);
        exit(EXIT_FAILURE);
    }
}

#define CONFERE(expr) conferir((expr), #expr, __LINE__)

static void testar_interpolacao(void) {
    uint8_t reduzido[16] = {0};
    uint8_t completo[64];

    mapa_interpolar_4x4_para_8x8(reduzido, completo);
    for (size_t i = 0U; i < 64U; i++) {
        CONFERE(completo[i] == 0U);
    }
    memset(reduzido, 1, sizeof reduzido);
    mapa_interpolar_4x4_para_8x8(reduzido, completo);
    for (size_t i = 0U; i < 64U; i++) {
        CONFERE(completo[i] == 1U);
    }
    for (size_t y = 0U; y < 4U; y++) {
        reduzido[y * 4U + 2U] = 1U;
        reduzido[y * 4U + 3U] = 1U;
        reduzido[y * 4U] = 0U;
        reduzido[y * 4U + 1U] = 0U;
    }
    mapa_interpolar_4x4_para_8x8(reduzido, completo);
    for (size_t y = 0U; y < 8U; y++) {
        CONFERE(completo[y * 8U] == 0U);
        CONFERE(completo[y * 8U + 7U] == 1U);
    }
}

static MacroblocoV1 bloco_interpolado(void) {
    MacroblocoV1 bloco = {.modo = V1_INTERPOLADO,
                          .tom_baixo = 20U, .tom_alto = 200U,
                          .mapa_reduzido = 0x3333U};
    return bloco;
}

static MacroblocoV1 bloco_completo(void) {
    MacroblocoV1 bloco = {.modo = V1_COMPLETO,
                          .tom_baixo = 20U, .tom_alto = 200U,
                          .mapa_completo = UINT64_C(0xAAAAAAAAAAAAAAAA)};
    return bloco;
}

static MacroblocoV1 bloco_detalhado(void) {
    MacroblocoV1 bloco = {.modo = V1_DETALHADO_4X4};
    for (size_t q = 0U; q < 4U; q++) {
        uint8_t pixels[16];
        for (size_t i = 0U; i < 16U; i++) {
            pixels[i] = (uint8_t)(q * 30U + (i < 8U ? 10U : 200U));
        }
        CONFERE(ambtc_codificar_bloco_4x4_otimo(pixels, &bloco.quadrantes[q]) == AMBTC_OK);
    }
    return bloco;
}

static void testar_blocos(void) {
    MacroblocoV1 blocos[4] = {{.modo = V1_UM_TOM, .tom = 77U}};
    FILE *arquivo = tmpfile();

    blocos[1] = bloco_interpolado();
    blocos[2] = bloco_completo();
    blocos[3] = bloco_detalhado();

    CONFERE(arquivo != NULL);
    for (size_t i = 0U; i < 4U; i++) {
        EscritorBits escritor;
        LeitorBits leitor;
        MacroblocoV1 lido;
        CONFERE(iniciar_escritor(&escritor, arquivo) == BITSTREAM_OK);
        CONFERE(v1_escrever_macrobloco(&escritor, &blocos[i], 255U) == A1_OK);
        CONFERE(finalizar_escritor(&escritor) == BITSTREAM_OK);
        rewind(arquivo);
        CONFERE(iniciar_leitor(&leitor, arquivo) == BITSTREAM_OK);
        CONFERE(v1_ler_macrobloco(&leitor, 255U, &lido) == A1_OK);
        CONFERE(lido.modo == blocos[i].modo);
        if (lido.modo == V1_UM_TOM) {
            CONFERE(lido.tom == 77U);
        } else if (lido.modo == V1_INTERPOLADO) {
            CONFERE(lido.mapa_reduzido == 0x3333U && lido.tom_alto == 200U);
        } else if (lido.modo == V1_COMPLETO) {
            CONFERE(lido.mapa_completo == UINT64_C(0xAAAAAAAAAAAAAAAA));
        }
        CONFERE(finalizar_leitor(&leitor, true) == BITSTREAM_OK);
        rewind(arquivo);
    }
    fclose(arquivo);
}

static void testar_fluxo_imagem(void) {
    uint8_t *raster = malloc(128U * 128U);
    struct pgm original = {PGM_FORMATO_P5, 128, 128, 255, raster};
    struct pgm reconstruida = {0};
    FILE *arquivo = tmpfile();

    CONFERE(raster != NULL && arquivo != NULL);
    for (size_t y = 0U; y < 128U; y++) {
        for (size_t x = 0U; x < 128U; x++) {
            raster[y * 128U + x] = (uint8_t)((x * 2U + y) & 255U);
        }
    }
    CONFERE(v1_codificar_volente(&original, arquivo) == A1_OK);
    rewind(arquivo);
    CONFERE(formato_decodificar_imagem(arquivo, &reconstruida) == A1_OK);
    CONFERE(reconstruida.c == 128 && reconstruida.r == 128 && reconstruida.pData != NULL);
    pgm_liberar(&reconstruida);
    fclose(arquivo);
    free(raster);
}

int main(void) {
    testar_interpolacao();
    testar_blocos();
    testar_fluxo_imagem();
    printf("V1: %u verificacoes, 0 falhas\n", verificacoes);
    return 0;
}
