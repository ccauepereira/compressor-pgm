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

#include "volante/interpolacao_mapa.h"
#include "volante/volante.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned int verificacoes;

static void conferir(int condicao, const char *expressao, int linha) {
    verificacoes++;
    if (!condicao) {
        fprintf(stderr, "VOLANTE: falha na linha %d: %s\n", linha, expressao);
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

static MacroblocoVolante bloco_interpolado(void) {
    MacroblocoVolante bloco = {.modo = VOLANTE_INTERPOLADO,
                               .tom_baixo = 20U, .tom_alto = 200U,
                               .mapa_reduzido = 0x3333U};
    return bloco;
}

static MacroblocoVolante bloco_completo(void) {
    MacroblocoVolante bloco = {.modo = VOLANTE_COMPLETO,
                               .tom_baixo = 20U, .tom_alto = 200U,
                               .mapa_completo = UINT64_C(0xAAAAAAAAAAAAAAAA)};
    return bloco;
}

static MacroblocoVolante bloco_detalhado(void) {
    MacroblocoVolante bloco = {.modo = VOLANTE_DETALHADO_4X4};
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
    MacroblocoVolante blocos[4] = {{.modo = VOLANTE_UM_TOM, .tom = 77U}};
    FILE *arquivo = tmpfile();

    blocos[1] = bloco_interpolado();
    blocos[2] = bloco_completo();
    blocos[3] = bloco_detalhado();

    CONFERE(arquivo != NULL);
    for (size_t i = 0U; i < 4U; i++) {
        EscritorBits escritor;
        LeitorBits leitor;
        MacroblocoVolante lido;
        CONFERE(iniciar_escritor(&escritor, arquivo) == BITSTREAM_OK);
        CONFERE(volante_escrever_macrobloco(&escritor, &blocos[i], 255U) == VOLANTE_OK);
        CONFERE(finalizar_escritor(&escritor) == BITSTREAM_OK);
        rewind(arquivo);
        CONFERE(iniciar_leitor(&leitor, arquivo) == BITSTREAM_OK);
        CONFERE(volante_ler_macrobloco(&leitor, 255U, &lido) == VOLANTE_OK);
        CONFERE(lido.modo == blocos[i].modo);
        if (lido.modo == VOLANTE_UM_TOM) {
            CONFERE(lido.tom == 77U);
        } else if (lido.modo == VOLANTE_INTERPOLADO) {
            CONFERE(lido.mapa_reduzido == 0x3333U && lido.tom_alto == 200U);
        } else if (lido.modo == VOLANTE_COMPLETO) {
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
    long bytes;

    CONFERE(raster != NULL && arquivo != NULL);
    for (size_t y = 0U; y < 128U; y++) {
        for (size_t x = 0U; x < 128U; x++) {
            raster[y * 128U + x] = (uint8_t)((x * 2U + y) & 255U);
        }
    }
    CONFERE(volante_codificar_imagem(&original, arquivo) == VOLANTE_OK);
    bytes = ftell(arquivo);
    CONFERE(bytes > 0L && (uint64_t)bytes <= 128U * 128U / 8U);
    rewind(arquivo);
    CONFERE(volante_decodificar_imagem(arquivo, &reconstruida) == VOLANTE_OK);
    CONFERE(reconstruida.c == 128 && reconstruida.r == 128 && reconstruida.pData != NULL);
    pgm_liberar(&reconstruida);
    fclose(arquivo);
    free(raster);
}

static void testar_cli(void) {
    uint8_t *raster = malloc(128U * 128U);
    struct pgm original = {PGM_FORMATO_P5, 128, 128, 255, raster};
    struct pgm reconstruida = {0};

    CONFERE(raster != NULL);
    for (size_t i = 0U; i < 128U * 128U; i++) {
        raster[i] = (uint8_t)((i * 13U) & 255U);
    }
    remove("build/volante_test_orig.pgm");
    remove("build/volante_test_out.bin");
    remove("build/volante_test_rec.pgm");
    CONFERE(pgm_escrever("build/volante_test_orig.pgm", &original, PGM_FORMATO_P5) == PGM_OK);
    CONFERE(system("./encoder build/volante_test_orig.pgm build/volante_test_out.bin") == 0);
    CONFERE(system("./encoder build/volante_test_orig.pgm build/volante_test_out.bin 2>/dev/null") != 0);
    CONFERE(system("./encoder build/volante_test_orig.pgm build/volante_test_out2.bin --formato v0 2>/dev/null") != 0);
    CONFERE(system("./decoder build/volante_test_out.bin build/volante_test_rec.pgm") == 0);
    CONFERE(pgm_ler("build/volante_test_rec.pgm", &reconstruida) == PGM_OK);
    CONFERE(reconstruida.c == 128 && reconstruida.r == 128 && reconstruida.mv == 255);
    pgm_liberar(&reconstruida);
    remove("build/volante_test_orig.pgm");
    remove("build/volante_test_out.bin");
    remove("build/volante_test_rec.pgm");
    free(raster);
}

int main(void) {
    testar_interpolacao();
    testar_blocos();
    testar_fluxo_imagem();
    testar_cli();
    printf("TESTE;MODULO=VOLANTE;VERIFICACOES=%u;FALHAS=0\n", verificacoes);
    return 0;
}
