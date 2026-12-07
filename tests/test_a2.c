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

#include "ambtc.h"
#include "bitstream.h"
#include "formato_a0.h"
#include "formato_a1.h"
#include "pgm.h"

#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    unsigned long verificacoes;
    unsigned long falhas;
} ResultadoTestes;

static void verificar(ResultadoTestes *resultado,
                      bool condicao,
                      const char *descricao) {
    resultado->verificacoes++;
    if (!condicao) {
        resultado->falhas++;
        fprintf(stderr, "FALHA: %s\n", descricao);
    }
}

static bool arquivo_existe(const char *caminho) {
    FILE *f = fopen(caminho, "rb");
    if (f == NULL) {
        return false;
    }
    fclose(f);
    return true;
}

static bool ler_arquivo_completo(const char *caminho,
                                 uint8_t **dados_saida,
                                 size_t *tamanho_saida) {
    FILE *f;
    long tam_long;
    uint8_t *buffer;

    *dados_saida = NULL;
    *tamanho_saida = 0U;

    f = fopen(caminho, "rb");
    if (f == NULL) {
        return false;
    }
    if (fseek(f, 0L, SEEK_END) != 0) {
        fclose(f);
        return false;
    }
    tam_long = ftell(f);
    if (tam_long < 0L || fseek(f, 0L, SEEK_SET) != 0) {
        fclose(f);
        return false;
    }

    buffer = malloc((size_t)tam_long + 1U);
    if (buffer == NULL) {
        fclose(f);
        return false;
    }
    if (tam_long > 0L && fread(buffer, 1U, (size_t)tam_long, f) != (size_t)tam_long) {
        free(buffer);
        fclose(f);
        return false;
    }
    if (fclose(f) != 0) {
        free(buffer);
        return false;
    }

    *dados_saida = buffer;
    *tamanho_saida = (size_t)tam_long;
    return true;
}

/* Calcula SSE diretamente entre dois blocos 4x4 sem usar funcoes do modulo AMBTC. */
static uint32_t sse_direto_bloco(const uint8_t orig[16], const uint8_t rec[16]) {
    uint32_t sse = 0U;
    size_t i;

    for (i = 0U; i < 16U; i++) {
        int32_t dif = (int32_t)orig[i] - (int32_t)rec[i];
        sse += (uint32_t)(dif * dif);
    }

    return sse;
}

/*
 * Oraculo independente de otimalidade: percorre todos os pares de tons inteiros
 * 0 <= b <= a <= maxval e associa cada pixel ao tom mais proximo, sem chamar
 * ambtc_codificar_bloco_4x4_otimo.
 */
static uint32_t oraculo_menor_sse(const uint8_t pixels[16], unsigned int maxval) {
    uint32_t melhor = UINT32_MAX;
    unsigned int b;
    unsigned int a;

    for (b = 0U; b <= maxval; b++) {
        for (a = b; a <= maxval; a++) {
            uint32_t sse = 0U;
            size_t i;

            for (i = 0U; i < 16U; i++) {
                int32_t db = (int32_t)pixels[i] - (int32_t)b;
                int32_t da = (int32_t)pixels[i] - (int32_t)a;
                uint32_t eb = (uint32_t)(db * db);
                uint32_t ea = (uint32_t)(da * da);
                sse += (eb <= ea) ? eb : ea;
            }
            if (sse < melhor) {
                melhor = sse;
            }
        }
    }

    return melhor;
}

static void colocar_bloco_na_imagem(struct pgm *imagem,
                                    size_t origem_y,
                                    size_t origem_x,
                                    const uint8_t pixels_bloco[16]) {
    size_t l;
    size_t c;

    for (l = 0U; l < 4U; l++) {
        for (c = 0U; c < 4U; c++) {
            imagem->pData[(origem_y + l) * (size_t)imagem->c + (origem_x + c)] =
                pixels_bloco[l * 4U + c];
        }
    }
}

static uint64_t sse_bloco_na_imagem(const struct pgm *orig,
                                    const struct pgm *rec,
                                    size_t origem_y,
                                    size_t origem_x) {
    uint64_t sse = 0U;
    size_t l;
    size_t c;

    for (l = 0U; l < 4U; l++) {
        size_t base = (origem_y + l) * (size_t)orig->c + origem_x;
        for (c = 0U; c < 4U; c++) {
            int64_t dif = (int64_t)orig->pData[base + c] - (int64_t)rec->pData[base + c];
            sse += (uint64_t)(dif * dif);
        }
    }

    return sse;
}

static uint64_t sse_total_imagem(const struct pgm *orig, const struct pgm *rec) {
    uint64_t sse = 0U;
    size_t total = (size_t)orig->c * (size_t)orig->r;
    size_t i;

    for (i = 0U; i < total; i++) {
        int64_t dif = (int64_t)orig->pData[i] - (int64_t)rec->pData[i];
        sse += (uint64_t)(dif * dif);
    }

    return sse;
}

/* Extrai o campo MSE (coluna 6) da ultima linha de um CSV gerado pelo avaliador. */
static bool ler_mse_ultima_linha_csv(const char *caminho_csv, double *mse_saida) {
    FILE *f = fopen(caminho_csv, "r");
    char linha[512];
    char ultima[512] = "";
    char *p;
    int col = 0;

    if (f == NULL || mse_saida == NULL) {
        if (f != NULL) {
            fclose(f);
        }
        return false;
    }

    while (fgets(linha, (int)sizeof(linha), f) != NULL) {
        if (linha[0] != '\0' && linha[0] != '\n') {
            strncpy(ultima, linha, sizeof(ultima) - 1U);
            ultima[sizeof(ultima) - 1U] = '\0';
        }
    }
    fclose(f);

    if (ultima[0] == '\0') {
        return false;
    }

    p = ultima;
    while (*p != '\0' && col < 5) {
        if (*p == ',') {
            col++;
        }
        p++;
    }
    if (col != 5) {
        return false;
    }

    return sscanf(p, "%lf", mse_saida) == 1;
}

static bool serializar_bloco_a1_isolado(const BlocoAMBTC4x4 *bloco,
                                        unsigned int maxval,
                                        uint8_t bytes_saida[4],
                                        size_t *tam_saida) {
    EscritorBits esc;
    FILE *f = tmpfile();
    size_t lidos;

    if (f == NULL) {
        return false;
    }
    if (iniciar_escritor(&esc, f) != BITSTREAM_OK ||
        a1_escrever_bloco(&esc, bloco, maxval) != A1_OK ||
        finalizar_escritor(&esc) != BITSTREAM_OK) {
        fclose(f);
        return false;
    }

    rewind(f);
    lidos = fread(bytes_saida, 1U, 4U, f);
    fclose(f);
    *tam_saida = lidos;
    return true;
}

static void testar_vetores_unitarios_a2(ResultadoTestes *resultado) {
    /* 1. Uniforme: 100x16 -> tons 100/100, mapa 0xFFFF, SSE 0, 16 bits em A1 (64 64). */
    const uint8_t v1_uniforme[16] = {
        100U, 100U, 100U, 100U,
        100U, 100U, 100U, 100U,
        100U, 100U, 100U, 100U,
        100U, 100U, 100U, 100U
    };
    /* 2. Dois valores exatos: 30x12, 210x4 -> tons 210/30, SSE 0. */
    const uint8_t v2_dois_valores[16] = {
         30U,  30U,  30U,  30U,
         30U,  30U,  30U,  30U,
         30U,  30U,  30U,  30U,
        210U, 210U, 210U, 210U
    };
    /* 3. Media de grupo .5: 10x14, 20, 21 -> (20+21)/2 = 20.5 -> 21, SSE 1. */
    const uint8_t v3_meio[16] = {
        10U, 10U, 10U, 10U,
        10U, 10U, 10U, 10U,
        10U, 10U, 10U, 10U,
        10U, 10U, 20U, 21U
    };
    /* 4. Empate preservando A1: 0x4, 1x8, 2x4 -> A1 (a=1, b=0, 0x0FFF, SSE 4). */
    const uint8_t v4_empate_a1[16] = {
        0U, 0U, 0U, 0U,
        1U, 1U, 1U, 1U,
        1U, 1U, 1U, 1U,
        2U, 2U, 2U, 2U
    };
    /* 5. Cortes empatados melhores que A1: 0x1, 100x7, 102x7, 202x1. */
    const uint8_t v5_cortes_empatados[16] = {
          0U, 100U, 100U, 100U,
        100U, 100U, 100U, 100U,
        102U, 102U, 102U, 102U,
        102U, 102U, 102U, 202U
    };
    /* 6. Valores repetidos: 0x7, 1x2, 2x7 -> SSE otimo 2. */
    const uint8_t v6_repetidos[16] = {
        0U, 0U, 0U, 0U,
        0U, 0U, 0U, 1U,
        1U, 2U, 2U, 2U,
        2U, 2U, 2U, 2U
    };
    /* 7. Matriz espacial oficial da Figura 3 do PDF (p. 3) e de tests/test_ambtc.c. */
    const uint8_t v7_figura3[16] = {
        121U, 114U,  56U,  47U,
         37U, 200U, 247U, 255U,
         16U,   0U,  12U, 169U,
         43U,   5U,   7U, 251U
    };
    const uint8_t v7_rec_a2_esperado[16] = {
         42U,  42U,  42U,  42U,
         42U, 224U, 224U, 224U,
         42U,  42U,  42U, 224U,
         42U,  42U,  42U, 224U
    };
    /* 8. Faixa menor maxval=180: 20x12, 60x2, 180x2 -> A1 120/20 (14400), A2 180/26 (2744). */
    const uint8_t v8_max180[16] = {
         20U,  20U,  20U,  20U,
         20U,  20U,  20U,  20U,
         20U,  20U,  20U,  20U,
         60U,  60U, 180U, 180U
    };

    BlocoAMBTC4x4 b1 = {0U, 0U, 0U};
    BlocoAMBTC4x4 b2 = {0U, 0U, 0U};
    BlocoAMBTC4x4 lido = {0U, 0U, 0U};
    uint8_t rec1[16];
    uint8_t rec2[16];
    uint8_t bytes_a1[4] = {0U};
    size_t tam_a1 = 0U;
    uint32_t sse1 = 0U;
    uint32_t sse2 = 0U;

    /* Vetor 1 */
    verificar(resultado, ambtc_codificar_bloco_4x4_otimo(v1_uniforme, &b2) == AMBTC_OK,
              "Vetor 1 (uniforme): A2 retorna AMBTC_OK");
    verificar(resultado, ambtc_decodificar_bloco_4x4(&b2, rec2) == AMBTC_OK,
              "Vetor 1 (uniforme): decodificar");
    verificar(resultado,
              b2.tom_alto == 100U && b2.tom_baixo == 100U && b2.mapa == 0xFFFFU &&
              sse_direto_bloco(v1_uniforme, rec2) == 0U,
              "Vetor 1 (uniforme): tons 100/100, mapa 0xFFFF e SSE 0");
    verificar(resultado,
              serializar_bloco_a1_isolado(&b2, 255U, bytes_a1, &tam_a1) &&
              tam_a1 == 2U && bytes_a1[0] == 0x64U && bytes_a1[1] == 0x64U,
              "Vetor 1 (uniforme): bloco A1 serializado em 16 bits (64 64)");

    /* Vetor 2 */
    verificar(resultado, ambtc_codificar_bloco_4x4_otimo(v2_dois_valores, &b2) == AMBTC_OK &&
              ambtc_decodificar_bloco_4x4(&b2, rec2) == AMBTC_OK,
              "Vetor 2 (dois valores): codificar e decodificar");
    verificar(resultado,
              b2.tom_alto == 210U && b2.tom_baixo == 30U && b2.mapa == 0x000FU &&
              sse_direto_bloco(v2_dois_valores, rec2) == 0U,
              "Vetor 2 (dois valores): tons 210/30, mapa 0x000F e SSE 0");

    /* Vetor 3 */
    verificar(resultado,
              ambtc_codificar_bloco_4x4(v3_meio, &b1) == AMBTC_OK &&
              ambtc_codificar_bloco_4x4_otimo(v3_meio, &b2) == AMBTC_OK &&
              ambtc_decodificar_bloco_4x4(&b2, rec2) == AMBTC_OK,
              "Vetor 3 (media .5): codificar A1/A2 e decodificar");
    verificar(resultado,
              b2.tom_alto == 21U && b2.tom_baixo == 10U && b2.mapa == 0x0003U &&
              b2.tom_alto == b1.tom_alto && b2.tom_baixo == b1.tom_baixo &&
              sse_direto_bloco(v3_meio, rec2) == 1U,
              "Vetor 3 (media .5): tons 21/10 (empate .5 para cima) e SSE 1");

    /* Vetor 4 */
    verificar(resultado,
              ambtc_codificar_bloco_4x4(v4_empate_a1, &b1) == AMBTC_OK &&
              ambtc_codificar_bloco_4x4_otimo(v4_empate_a1, &b2) == AMBTC_OK &&
              ambtc_decodificar_bloco_4x4(&b1, rec1) == AMBTC_OK &&
              ambtc_decodificar_bloco_4x4(&b2, rec2) == AMBTC_OK,
              "Vetor 4 (empate A1): codificar e decodificar");
    verificar(resultado,
              sse_direto_bloco(v4_empate_a1, rec1) == 4U &&
              sse_direto_bloco(v4_empate_a1, rec2) == 4U &&
              b2.tom_alto == b1.tom_alto && b2.tom_baixo == b1.tom_baixo &&
              b2.mapa == b1.mapa && b2.tom_alto == 1U && b2.tom_baixo == 0U &&
              b2.mapa == 0x0FFFU,
              "Vetor 4 (empate A1): SSE 4 preserva exatamente a representacao A1");

    /* Vetor 5 */
    verificar(resultado,
              ambtc_codificar_bloco_4x4(v5_cortes_empatados, &b1) == AMBTC_OK &&
              ambtc_codificar_bloco_4x4_otimo(v5_cortes_empatados, &b2) == AMBTC_OK &&
              ambtc_decodificar_bloco_4x4(&b1, rec1) == AMBTC_OK &&
              ambtc_decodificar_bloco_4x4(&b2, rec2) == AMBTC_OK,
              "Vetor 5 (cortes empatados): codificar e decodificar");
    sse1 = sse_direto_bloco(v5_cortes_empatados, rec1);
    sse2 = sse_direto_bloco(v5_cortes_empatados, rec2);
    verificar(resultado, sse1 == 17504U, "Vetor 5: A1 SSE == 17504");
    verificar(resultado,
              sse2 == 9536U && b2.tom_alto == 108U && b2.tom_baixo == 0U && b2.mapa == 0x7FFFU,
              "Vetor 5: A2 escolhe deterministicamente k=1 (tons 108/0, mapa 0x7FFF, SSE 9536)");

    /* Vetor 6 */
    verificar(resultado,
              ambtc_codificar_bloco_4x4_otimo(v6_repetidos, &b2) == AMBTC_OK &&
              ambtc_decodificar_bloco_4x4(&b2, rec2) == AMBTC_OK,
              "Vetor 6 (repetidos): codificar e decodificar");
    verificar(resultado,
              sse_direto_bloco(v6_repetidos, rec2) == 2U &&
              b2.tom_alto == 2U && b2.tom_baixo == 0U,
              "Vetor 6 (repetidos): SSE otimo == 2 sem perder otimo ao pular iguais");

    /* Vetor 7: Figura 3 + payload A1 isolado 2A E0 0E 22 + ida e volta pelo leitor A1 */
    verificar(resultado,
              ambtc_codificar_bloco_4x4(v7_figura3, &b1) == AMBTC_OK &&
              ambtc_codificar_bloco_4x4_otimo(v7_figura3, &b2) == AMBTC_OK &&
              ambtc_decodificar_bloco_4x4(&b1, rec1) == AMBTC_OK &&
              ambtc_decodificar_bloco_4x4(&b2, rec2) == AMBTC_OK,
              "Vetor 7 (Figura 3): codificar A1/A2 e decodificar");
    sse1 = sse_direto_bloco(v7_figura3, rec1);
    sse2 = sse_direto_bloco(v7_figura3, rec2);
    verificar(resultado,
              b1.tom_alto == 194U && b1.tom_baixo == 25U && b1.mapa == 0xC711U && sse1 == 25681U,
              "Vetor 7 (Figura 3): candidato A1 com 194/25, 0xC711 e SSE 25681");
    verificar(resultado,
              b2.tom_alto == 224U && b2.tom_baixo == 42U && b2.mapa == 0x0711U && sse2 == 23426U &&
              memcmp(rec2, v7_rec_a2_esperado, 16U) == 0,
              "Vetor 7 (Figura 3): corte k=11 com 224/42, mapa 0x0711 e SSE 23426");
    verificar(resultado,
              serializar_bloco_a1_isolado(&b2, 255U, bytes_a1, &tam_a1) &&
              tam_a1 == 4U &&
              bytes_a1[0] == 0x2AU && bytes_a1[1] == 0xE0U &&
              bytes_a1[2] == 0x0EU && bytes_a1[3] == 0x22U,
              "Vetor 7 (Figura 3): payload A1 isolado 2A E0 0E 22 com padding zero");

    /* Decodifica diretamente os 4 bytes 2A E0 0E 22 pelo leitor A1 existente. */
    {
        FILE *f = tmpfile();
        LeitorBits lei;
        uint8_t rec_lido[16];

        verificar(resultado, f != NULL, "Vetor 7 (Figura 3): criar tmpfile para leitura A1");
        if (f != NULL) {
            verificar(resultado,
                      fwrite(bytes_a1, 1U, 4U, f) == 4U && fflush(f) == 0,
                      "Vetor 7 (Figura 3): gravar bytes 2A E0 0E 22");
            rewind(f);
            verificar(resultado,
                      iniciar_leitor(&lei, f) == BITSTREAM_OK &&
                      a1_ler_bloco(&lei, 255U, &lido) == A1_OK &&
                      finalizar_leitor(&lei, true) == BITSTREAM_OK &&
                      lido.tom_alto == 224U && lido.tom_baixo == 42U && lido.mapa == 0x0711U &&
                      ambtc_decodificar_bloco_4x4(&lido, rec_lido) == AMBTC_OK &&
                      memcmp(rec_lido, v7_rec_a2_esperado, 16U) == 0,
                      "Vetor 7 (Figura 3): leitor A1 existente reconstroi 224/42 e mapa 0x0711");
            fclose(f);
        }
    }

    /* Vetor 8: faixa menor maxval=180 */
    verificar(resultado,
              ambtc_codificar_bloco_4x4(v8_max180, &b1) == AMBTC_OK &&
              ambtc_codificar_bloco_4x4_otimo(v8_max180, &b2) == AMBTC_OK &&
              ambtc_decodificar_bloco_4x4(&b1, rec1) == AMBTC_OK &&
              ambtc_decodificar_bloco_4x4(&b2, rec2) == AMBTC_OK,
              "Vetor 8 (maxval=180): codificar A1/A2 e decodificar");
    verificar(resultado,
              b1.tom_alto == 120U && b1.tom_baixo == 20U &&
              sse_direto_bloco(v8_max180, rec1) == 14400U,
              "Vetor 8 (maxval=180): A1 com tons 120/20 e SSE 14400");
    verificar(resultado,
              b2.tom_alto == 180U && b2.tom_baixo == 26U && b2.mapa == 0x0003U &&
              b2.tom_alto <= 180U && b2.tom_baixo <= 180U &&
              sse_direto_bloco(v8_max180, rec2) == 2744U &&
              a0_validar_bloco(&b2, 180U) == A0_OK,
              "Vetor 8 (maxval=180): A2 com tons 180/26, SSE 2744 e dentro de maxval=180");
}

static void testar_oraculo_independente(ResultadoTestes *resultado) {
    const struct {
        const char *nome;
        unsigned int maxval;
        uint8_t pixels[16];
    } casos[] = {
        {"uniforme_0", 255U,
         {0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U}},
        {"uniforme_100", 255U,
         {100U, 100U, 100U, 100U, 100U, 100U, 100U, 100U,
          100U, 100U, 100U, 100U, 100U, 100U, 100U, 100U}},
        {"dois_valores", 255U,
         {30U, 210U, 30U, 30U, 30U, 210U, 30U, 30U,
          30U, 30U, 210U, 30U, 30U, 30U, 30U, 210U}},
        {"media_meio", 255U,
         {10U, 10U, 10U, 10U, 10U, 10U, 10U, 10U,
          10U, 10U, 10U, 10U, 10U, 10U, 20U, 21U}},
        {"empate_a1", 255U,
         {0U, 1U, 2U, 1U, 0U, 1U, 2U, 1U, 0U, 1U, 2U, 1U, 0U, 1U, 2U, 1U}},
        {"cortes_empatados", 255U,
         {100U, 102U, 0U, 100U, 102U, 100U, 102U, 100U,
          102U, 100U, 102U, 202U, 100U, 102U, 100U, 102U}},
        {"repetidos", 255U,
         {0U, 0U, 0U, 0U, 0U, 0U, 0U, 1U, 1U, 2U, 2U, 2U, 2U, 2U, 2U, 2U}},
        {"figura_3", 255U,
         {121U, 114U, 56U, 47U, 37U, 200U, 247U, 255U,
          16U, 0U, 12U, 169U, 43U, 5U, 7U, 251U}},
        {"rampa_16", 255U,
         {0U, 17U, 34U, 51U, 68U, 85U, 102U, 119U,
          136U, 153U, 170U, 187U, 204U, 221U, 238U, 255U}},
        {"outlier_alto", 255U,
         {10U, 11U, 10U, 12U, 10U, 11U, 10U, 12U,
          10U, 11U, 10U, 12U, 10U, 11U, 10U, 250U}},
        {"outlier_baixo", 255U,
         {5U, 240U, 241U, 242U, 240U, 241U, 242U, 240U,
          241U, 242U, 240U, 241U, 242U, 240U, 241U, 242U}},
        {"trimodal_assimetrico", 255U,
         {10U, 12U, 11U, 13U, 10U, 12U, 80U, 82U,
          81U, 83U, 80U, 250U, 248U, 252U, 255U, 249U}},
        {"extremos_0_255", 255U,
         {0U, 1U, 0U, 1U, 0U, 1U, 254U, 255U,
          254U, 255U, 254U, 255U, 255U, 255U, 255U, 255U}},
        {"faixa_180_assimetrica", 180U,
         {20U, 180U, 20U, 60U, 20U, 20U, 20U, 20U,
          20U, 60U, 20U, 20U, 180U, 20U, 20U, 20U}}
    };
    size_t n_casos = sizeof(casos) / sizeof(casos[0]);
    size_t i;

    for (i = 0U; i < n_casos; i++) {
        BlocoAMBTC4x4 bloco_a1 = {0U, 0U, 0U};
        BlocoAMBTC4x4 bloco_a2 = {0U, 0U, 0U};
        uint8_t rec_a1[16];
        uint8_t rec_a2[16];
        uint32_t sse_a1;
        uint32_t sse_a2;
        uint32_t sse_oraculo;
        uint32_t sse_api = 0U;

        verificar(resultado,
                  ambtc_codificar_bloco_4x4(casos[i].pixels, &bloco_a1) == AMBTC_OK &&
                  ambtc_codificar_bloco_4x4_otimo(casos[i].pixels, &bloco_a2) == AMBTC_OK &&
                  ambtc_decodificar_bloco_4x4(&bloco_a1, rec_a1) == AMBTC_OK &&
                  ambtc_decodificar_bloco_4x4(&bloco_a2, rec_a2) == AMBTC_OK &&
                  ambtc_calcular_sse_bloco_4x4(casos[i].pixels, &bloco_a2, &sse_api) == AMBTC_OK,
                  casos[i].nome);

        sse_a1 = sse_direto_bloco(casos[i].pixels, rec_a1);
        sse_a2 = sse_direto_bloco(casos[i].pixels, rec_a2);
        sse_oraculo = oraculo_menor_sse(casos[i].pixels, casos[i].maxval);

        verificar(resultado,
                  sse_a2 == sse_oraculo && sse_a2 == sse_api && sse_a2 <= sse_a1 &&
                  a0_validar_bloco(&bloco_a2, casos[i].maxval) == A0_OK,
                  casos[i].nome);
    }
}

static void testar_api_erros_a2(ResultadoTestes *resultado) {
    const uint8_t px[16] = {0U};
    BlocoAMBTC4x4 bloco = {77U, 33U, 0x1234U};
    uint32_t sse = 999U;
    struct pgm img = {0};
    uint8_t buf[128U * 128U];
    FILE *f;

    verificar(resultado,
              ambtc_codificar_bloco_4x4_otimo(NULL, &bloco) == AMBTC_ERR_ARGUMENTO &&
              bloco.tom_alto == 77U && bloco.tom_baixo == 33U && bloco.mapa == 0x1234U,
              "API A2: pixels NULL preserva bloco");
    verificar(resultado,
              ambtc_codificar_bloco_4x4_otimo(px, NULL) == AMBTC_ERR_ARGUMENTO,
              "API A2: bloco_saida NULL");
    verificar(resultado,
              ambtc_calcular_sse_bloco_4x4(NULL, &bloco, &sse) == AMBTC_ERR_ARGUMENTO &&
              sse == 999U,
              "API SSE: pixels NULL preserva sse_saida");
    verificar(resultado,
              ambtc_calcular_sse_bloco_4x4(px, NULL, &sse) == AMBTC_ERR_ARGUMENTO &&
              ambtc_calcular_sse_bloco_4x4(px, &bloco, NULL) == AMBTC_ERR_ARGUMENTO,
              "API SSE: bloco ou sse_saida NULL");

    memset(buf, 50, sizeof(buf));
    buf[77] = 181U;
    img.c = 128U;
    img.r = 128U;
    img.mv = 180U;
    img.pData = buf;

    f = tmpfile();
    verificar(resultado, f != NULL, "API imagem A2: criar tmpfile");
    if (f != NULL) {
        verificar(resultado,
                  a1_codificar_imagem_corte_otimo(&img, f) == A1_ERR_TOM_FORA_FAIXA,
                  "API imagem A2: rejeita pixel acima de maxval=180");
        verificar(resultado,
                  a1_codificar_imagem_corte_otimo(NULL, f) == A1_ERR_ARGUMENTO &&
                  a1_codificar_imagem_corte_otimo(&img, NULL) == A1_ERR_ARGUMENTO,
                  "API imagem A2: rejeita ponteiros NULL");
        fclose(f);
    }
}

static void executar_teste_imagem_sintetica(ResultadoTestes *resultado,
                                            const char *rotulo,
                                            unsigned int maxval,
                                            const char *prefixo) {
    char pgm_orig[128];
    char bin_a1[128];
    char bin_a2[128];
    char rec_a1_path[128];
    char rec_a2_path[128];
    char csv_a1[128];
    char csv_a2[128];
    char cmd[1024];

    const uint8_t bloco_fig3[16] = {
        121U, 114U,  56U,  47U,
         37U, 200U, 247U, 255U,
         16U,   0U,  12U, 169U,
         43U,   5U,   7U, 251U
    };
    const uint8_t bloco_v5[16] = {
          0U, 100U, 100U, 100U,
        100U, 100U, 100U, 100U,
        102U, 102U, 102U, 102U,
        102U, 102U, 102U, 202U
    };
    const uint8_t bloco_v5_perm[16] = {
        102U, 100U, 202U, 100U,
        100U, 102U, 100U, 102U,
          0U, 102U, 100U, 102U,
        102U, 100U, 102U, 100U
    };
    const uint8_t bloco_v8[16] = {
         20U,  20U,  20U,  20U,
         20U,  20U,  20U,  20U,
         20U,  20U,  20U,  20U,
         60U,  60U, 180U, 180U
    };
    const uint8_t bloco_v8_perm[16] = {
        180U,  20U,  60U,  20U,
         20U,  20U,  20U,  20U,
         20U,  60U,  20U,  20U,
         20U,  20U,  20U, 180U
    };
    const uint8_t bloco_empate[16] = {
        0U, 0U, 0U, 0U,
        1U, 1U, 1U, 1U,
        1U, 1U, 1U, 1U,
        2U, 2U, 2U, 2U
    };
    const uint8_t bloco_dois_tons[16] = {
         30U, 150U,  30U, 150U,
        150U,  30U, 150U,  30U,
         30U,  30U, 150U, 150U,
        150U, 150U,  30U,  30U
    };

    struct pgm orig = {0};
    struct pgm rec_a1 = {0};
    struct pgm rec_a2 = {0};
    uint8_t *bytes_a1 = NULL;
    uint8_t *bytes_a2 = NULL;
    size_t tam_a1 = 0U;
    size_t tam_a2 = 0U;
    bool esperado_melhorar[1024];
    uint64_t soma_sse_blocos_a1 = 0U;
    uint64_t soma_sse_blocos_a2 = 0U;
    uint64_t sse_total_a1 = 0U;
    uint64_t sse_total_a2 = 0U;
    size_t blocos_melhorados = 0U;
    size_t blocos_melhorados_esperados = 0U;
    size_t by;
    size_t bx;
    double mse_csv_a1 = -1.0;
    double mse_csv_a2 = -1.0;

    snprintf(pgm_orig, sizeof(pgm_orig), "build/%s_orig.pgm", prefixo);
    snprintf(bin_a1, sizeof(bin_a1), "build/%s_a1.bin", prefixo);
    snprintf(bin_a2, sizeof(bin_a2), "build/%s_a2.bin", prefixo);
    snprintf(rec_a1_path, sizeof(rec_a1_path), "build/%s_rec_a1.pgm", prefixo);
    snprintf(rec_a2_path, sizeof(rec_a2_path), "build/%s_rec_a2.pgm", prefixo);
    snprintf(csv_a1, sizeof(csv_a1), "build/%s_a1.csv", prefixo);
    snprintf(csv_a2, sizeof(csv_a2), "build/%s_a2.csv", prefixo);

    remove(pgm_orig);
    remove(bin_a1);
    remove(bin_a2);
    remove(rec_a1_path);
    remove(rec_a2_path);
    remove(csv_a1);
    remove(csv_a2);

    orig.c = 128U;
    orig.r = 128U;
    orig.mv = (int)maxval;
    orig.pData = malloc(128U * 128U);
    verificar(resultado, orig.pData != NULL, "sintetica: alocar imagem 128x128");
    if (orig.pData == NULL) {
        return;
    }

    memset(esperado_melhorar, 0, sizeof(esperado_melhorar));

    /* Preenche grade 32x32 de blocos 4x4 com uniformes, dois tons e empate A1/A2. */
    for (by = 0U; by < 32U; by++) {
        for (bx = 0U; bx < 32U; bx++) {
            size_t idx = by * 32U + bx;
            uint8_t uniforme[16];

            if (idx < 512U) {
                uint8_t v = (uint8_t)((idx % 3U == 0U) ? 0U : ((idx % 3U == 1U) ? 90U : maxval));
                memset(uniforme, v, sizeof(uniforme));
                colocar_bloco_na_imagem(&orig, by * 4U, bx * 4U, uniforme);
            } else if (idx < 768U) {
                colocar_bloco_na_imagem(&orig, by * 4U, bx * 4U, bloco_empate);
            } else {
                colocar_bloco_na_imagem(&orig, by * 4U, bx * 4U, bloco_dois_tons);
            }
        }
    }

    if (maxval == 255U) {
        /* 4 blocos Figura 3, 4 blocos Caso 5 (2 permutados), 4 blocos Caso 8 (2 permutados). */
        const size_t pos_fig3[4][2] = {{0U, 0U}, {5U, 11U}, {17U, 3U}, {31U, 31U}};
        const size_t pos_v5[4][2] = {{1U, 2U}, {9U, 20U}, {18U, 14U}, {27U, 6U}};
        const size_t pos_v8[4][2] = {{2U, 7U}, {12U, 25U}, {21U, 19U}, {30U, 10U}};
        size_t k;

        for (k = 0U; k < 4U; k++) {
            colocar_bloco_na_imagem(&orig, pos_fig3[k][0] * 4U, pos_fig3[k][1] * 4U, bloco_fig3);
            esperado_melhorar[pos_fig3[k][0] * 32U + pos_fig3[k][1]] = true;

            colocar_bloco_na_imagem(&orig, pos_v5[k][0] * 4U, pos_v5[k][1] * 4U,
                                    (k % 2U == 0U) ? bloco_v5 : bloco_v5_perm);
            esperado_melhorar[pos_v5[k][0] * 32U + pos_v5[k][1]] = true;

            colocar_bloco_na_imagem(&orig, pos_v8[k][0] * 4U, pos_v8[k][1] * 4U,
                                    (k % 2U == 0U) ? bloco_v8 : bloco_v8_perm);
            esperado_melhorar[pos_v8[k][0] * 32U + pos_v8[k][1]] = true;
        }
        blocos_melhorados_esperados = 12U;
    } else {
        /* maxval=180: somente amostras 0..180 (sem Figura 3); 8 blocos assimetricos Caso 8. */
        const size_t pos_v8[8][2] = {
            {0U, 0U}, {3U, 9U}, {8U, 15U}, {14U, 2U},
            {19U, 22U}, {24U, 7U}, {28U, 18U}, {31U, 31U}
        };
        size_t k;

        for (k = 0U; k < 8U; k++) {
            colocar_bloco_na_imagem(&orig, pos_v8[k][0] * 4U, pos_v8[k][1] * 4U,
                                    (k % 2U == 0U) ? bloco_v8 : bloco_v8_perm);
            esperado_melhorar[pos_v8[k][0] * 32U + pos_v8[k][1]] = true;
        }
        blocos_melhorados_esperados = 8U;
    }

    verificar(resultado, pgm_escrever(pgm_orig, &orig, PGM_FORMATO_P5) == PGM_OK,
              "sintetica: gravar PGM original");

    snprintf(cmd, sizeof(cmd), "./encoder %s %s --formato a1", pgm_orig, bin_a1);
    verificar(resultado, system(cmd) == 0, "sintetica: executar encoder --formato a1");

    snprintf(cmd, sizeof(cmd), "./encoder %s %s --formato a1 --corte otimo", pgm_orig, bin_a2);
    verificar(resultado, system(cmd) == 0, "sintetica: executar encoder --formato a1 --corte otimo");

    /* Mesmo decoder independente, sem flag de formato. */
    snprintf(cmd, sizeof(cmd), "./decoder %s %s", bin_a1, rec_a1_path);
    verificar(resultado, system(cmd) == 0, "sintetica: decodificar binario A1");

    snprintf(cmd, sizeof(cmd), "./decoder %s %s", bin_a2, rec_a2_path);
    verificar(resultado, system(cmd) == 0, "sintetica: decodificar binario A2 com mesmo decoder");

    verificar(resultado,
              ler_arquivo_completo(bin_a1, &bytes_a1, &tam_a1) &&
              ler_arquivo_completo(bin_a2, &bytes_a2, &tam_a2),
              "sintetica: ler binarios fisicos A1 e A2");

    verificar(resultado,
              tam_a1 > 2U && tam_a2 == tam_a1 &&
              bytes_a1[0] == 0xABU && bytes_a2[0] == 0xABU &&
              (bytes_a1[1] >> 5U) == A1_VERSAO && (bytes_a2[1] >> 5U) == A1_VERSAO &&
              bytes_a1[1] == bytes_a2[1] &&
              (maxval == 255U ? (bytes_a2[1] == 0x40U) : (bytes_a2[1] == 0x41U && bytes_a2[2] == (uint8_t)maxval)),
              "sintetica: bytes_A2 == bytes_A1 e cabecalho A1 identico");

    /* Elegibilidade Categoria A em inteiros: 4 * bytes <= largura * altura. */
    verificar(resultado,
              4U * tam_a1 <= 128U * 128U && 4U * tam_a2 <= 128U * 128U,
              "sintetica: teto Categoria A em inteiros (4 * bytes <= W * H)");

    bool leu_reconstrucoes = pgm_ler(rec_a1_path, &rec_a1) == PGM_OK &&
                             pgm_ler(rec_a2_path, &rec_a2) == PGM_OK;
    verificar(resultado, leu_reconstrucoes, "sintetica: ler PGMs reconstruidos A1 e A2");
    if (!leu_reconstrucoes) {
        goto fim;
    }
    bool metadados_validos =
        rec_a1.c == 128 && rec_a1.r == 128 && rec_a1.mv == (int)maxval &&
        rec_a2.c == 128 && rec_a2.r == 128 && rec_a2.mv == (int)maxval;
    verificar(resultado, metadados_validos, "sintetica: dimensoes e maxval preservados nas duas saidas");
    if (!metadados_validos) {
        goto fim;
    }

    /* Confere SSE bloco a bloco (1024 blocos) e total. */
    {
        bool todos_nao_pioram = true;
        bool melhoria_exata = true;

        for (by = 0U; by < 32U; by++) {
            for (bx = 0U; bx < 32U; bx++) {
                size_t idx = by * 32U + bx;
                uint64_t sb1 = sse_bloco_na_imagem(&orig, &rec_a1, by * 4U, bx * 4U);
                uint64_t sb2 = sse_bloco_na_imagem(&orig, &rec_a2, by * 4U, bx * 4U);

                soma_sse_blocos_a1 += sb1;
                soma_sse_blocos_a2 += sb2;
                if (sb2 > sb1) {
                    todos_nao_pioram = false;
                }
                if (sb2 < sb1) {
                    blocos_melhorados++;
                    if (!esperado_melhorar[idx]) {
                        melhoria_exata = false;
                    }
                } else if (esperado_melhorar[idx]) {
                    melhoria_exata = false;
                }
            }
        }

        sse_total_a1 = sse_total_imagem(&orig, &rec_a1);
        sse_total_a2 = sse_total_imagem(&orig, &rec_a2);

        verificar(resultado, todos_nao_pioram, "sintetica: SSE_A2 <= SSE_A1 em todos os 1024 blocos");
        verificar(resultado,
                  melhoria_exata && blocos_melhorados == blocos_melhorados_esperados,
                  "sintetica: melhoria estrita exatamente nos blocos previstos");
        verificar(resultado,
                  soma_sse_blocos_a1 == sse_total_a1 && soma_sse_blocos_a2 == sse_total_a2 &&
                  sse_total_a2 < sse_total_a1,
                  "sintetica: soma dos SSEs por bloco coincide com SSE total e A2 < A1");
    }

    /* Executa o avaliador existente e confere MSE gravado contra SSE total real. */
    snprintf(cmd, sizeof(cmd),
             "./avaliador %s %s %s --parametros teste_a1 --csv %s > /dev/null",
             pgm_orig, rec_a1_path, bin_a1, csv_a1);
    verificar(resultado, system(cmd) == 0, "sintetica: executar avaliador para A1");

    snprintf(cmd, sizeof(cmd),
             "./avaliador %s %s %s --parametros teste_a2 --csv %s > /dev/null",
             pgm_orig, rec_a2_path, bin_a2, csv_a2);
    verificar(resultado, system(cmd) == 0, "sintetica: executar avaliador para A2");

    verificar(resultado,
              ler_mse_ultima_linha_csv(csv_a1, &mse_csv_a1) &&
              ler_mse_ultima_linha_csv(csv_a2, &mse_csv_a2),
              "sintetica: ler MSE gravado nos CSVs temporarios");

    {
        double mse_real_a1 = (double)sse_total_a1 / 16384.0;
        double mse_real_a2 = (double)sse_total_a2 / 16384.0;
        double diff_a1 = mse_csv_a1 - mse_real_a1;
        double diff_a2 = mse_csv_a2 - mse_real_a2;
        if (diff_a1 < 0.0) {
            diff_a1 = -diff_a1;
        }
        if (diff_a2 < 0.0) {
            diff_a2 = -diff_a2;
        }
        verificar(resultado,
                  diff_a1 <= 0.0000505 && diff_a2 <= 0.0000505,
                  "sintetica: MSE do avaliador coerente com SSE real (arredondamento a 4 casas)");

        printf("SINTETICA;%s;MAXVAL=%u;BYTES_A1=%zu;BYTES_A2=%zu;SSE_A1=%" PRIu64
               ";SSE_A2=%" PRIu64 ";BLOCOS_MELHORADOS=%zu;MSE_A1=%.4f;MSE_A2=%.4f\n",
               rotulo, maxval, tam_a1, tam_a2, sse_total_a1, sse_total_a2,
               blocos_melhorados, mse_csv_a1, mse_csv_a2);
    }

fim:
    pgm_liberar(&orig);
    pgm_liberar(&rec_a1);
    pgm_liberar(&rec_a2);
    free(bytes_a1);
    free(bytes_a2);
    remove(pgm_orig);
    remove(bin_a1);
    remove(bin_a2);
    remove(rec_a1_path);
    remove(rec_a2_path);
    remove(csv_a1);
    remove(csv_a2);
}

static void testar_cli_regressao_e_opcoes_invalidas(ResultadoTestes *resultado) {
    const char *pgm_in = "build/a2_test_cli_in.pgm";
    const char *out_padrao = "build/a2_test_cli_padrao.bin";
    const char *out_a0 = "build/a2_test_cli_a0.bin";
    const char *out_a1 = "build/a2_test_cli_a1.bin";
    const char *out_inv1 = "build/a2_test_cli_inv1.bin";
    const char *out_inv2 = "build/a2_test_cli_inv2.bin";
    const char *out_prot = "build/a2_test_cli_prot.bin";
    const char sentinela[] = "INTACTO_A2";
    struct pgm img = {0};
    uint8_t *buf_padrao = NULL;
    uint8_t *buf_a0 = NULL;
    uint8_t *buf_a1 = NULL;
    uint8_t *buf_prot = NULL;
    size_t tam_padrao = 0U;
    size_t tam_a0 = 0U;
    size_t tam_a1 = 0U;
    size_t tam_prot = 0U;
    FILE *f;

    remove(pgm_in);
    remove(out_padrao);
    remove(out_a0);
    remove(out_a1);
    remove(out_inv1);
    remove(out_inv2);
    remove(out_prot);

    img.c = 128U;
    img.r = 128U;
    img.mv = 255U;
    img.pData = malloc(128U * 128U);
    verificar(resultado, img.pData != NULL, "CLI A2: alocar imagem");
    if (img.pData == NULL) {
        return;
    }
    memset(img.pData, 42, 128U * 128U);
    verificar(resultado, pgm_escrever(pgm_in, &img, PGM_FORMATO_P5) == PGM_OK,
              "CLI A2: gravar PGM");

    /* Regressao: padrao A0, --formato a0, --formato a1, --corte media e ordem invertida. */
    verificar(resultado,
              system("./encoder build/a2_test_cli_in.pgm build/a2_test_cli_padrao.bin") == 0 &&
              system("./encoder build/a2_test_cli_in.pgm build/a2_test_cli_a0.bin --formato a0") == 0 &&
              system("./encoder build/a2_test_cli_in.pgm build/a2_test_cli_a1.bin --formato a1") == 0 &&
              system("./encoder build/a2_test_cli_in.pgm build/a2_test_cli_inv1.bin --corte otimo --formato a1") == 0,
              "CLI A2: padrao A0, --formato a0/a1 e --corte otimo --formato a1 funcionam");
    remove(out_inv1);

    verificar(resultado,
              ler_arquivo_completo(out_padrao, &buf_padrao, &tam_padrao) &&
              ler_arquivo_completo(out_a0, &buf_a0, &tam_a0) &&
              ler_arquivo_completo(out_a1, &buf_a1, &tam_a1) &&
              tam_padrao == 4098U && tam_a0 == 4098U &&
              memcmp(buf_padrao, buf_a0, tam_a0) == 0 &&
              buf_padrao[0] == 0xABU && buf_padrao[1] == 0x20U &&
              buf_a1[0] == 0xABU && buf_a1[1] == 0x40U && tam_a1 == 2050U,
              "CLI A2: cabecalhos e tamanhos A0/A1 preservados");

    /* Opcoes invalidas: erro e nenhuma saida parcial publicada. */
    verificar(resultado,
              system("./encoder build/a2_test_cli_in.pgm build/a2_test_cli_inv1.bin --formato a2 2>/dev/null") != 0 &&
              !arquivo_existe(out_inv1),
              "CLI A2: --formato a2 continua rejeitado sem criar saida");
    verificar(resultado,
              system("./encoder build/a2_test_cli_in.pgm build/a2_test_cli_inv1.bin --corte otimo 2>/dev/null") != 0 &&
              !arquivo_existe(out_inv1),
              "CLI A2: --corte otimo sem --formato a1 retorna erro sem criar saida");
    verificar(resultado,
              system("./encoder build/a2_test_cli_in.pgm build/a2_test_cli_inv1.bin --formato a0 --corte otimo 2>/dev/null") != 0 &&
              !arquivo_existe(out_inv1),
              "CLI A2: --formato a0 --corte otimo retorna erro sem criar saida");
    verificar(resultado,
              system("./encoder build/a2_test_cli_in.pgm build/a2_test_cli_inv2.bin --formato a1 --corte invalido 2>/dev/null") != 0 &&
              !arquivo_existe(out_inv2),
              "CLI A2: --corte invalido retorna erro sem criar saida");
    verificar(resultado,
              system("./encoder build/a2_test_cli_in.pgm build/a2_test_cli_inv2.bin --formato a1 --corte 2>/dev/null") != 0 &&
              !arquivo_existe(out_inv2),
              "CLI A2: --corte sem valor retorna erro sem criar saida");
    verificar(resultado,
              system("./encoder build/a2_test_cli_in.pgm build/a2_test_cli_inv2.bin --estrategia a2 2>/dev/null") != 0 &&
              !arquivo_existe(out_inv2),
              "CLI A2: opcao desconhecida retorna erro sem criar saida");
    verificar(resultado,
              system("./encoder build/a2_test_cli_in.pgm build/a2_test_cli_inv2.bin --formato a1 --corte otimo --corte media 2>/dev/null") != 0 &&
              !arquivo_existe(out_inv2),
              "CLI A2: --corte repetido retorna erro sem criar saida");

    /* Protecao de destino preexistente em --formato a1 --corte otimo. */
    f = fopen(out_prot, "wb");
    verificar(resultado, f != NULL && fwrite(sentinela, 1U, sizeof(sentinela) - 1U, f) == sizeof(sentinela) - 1U,
              "CLI A2: criar arquivo sentinela preexistente");
    if (f != NULL) {
        fclose(f);
    }
    verificar(resultado,
              system("./encoder build/a2_test_cli_in.pgm build/a2_test_cli_prot.bin --formato a1 --corte otimo 2>/dev/null") != 0 &&
              ler_arquivo_completo(out_prot, &buf_prot, &tam_prot) &&
              tam_prot == sizeof(sentinela) - 1U &&
              memcmp(buf_prot, sentinela, tam_prot) == 0,
              "CLI A2: recusa sobrescrever destino preexistente");

    pgm_liberar(&img);
    free(buf_padrao);
    free(buf_a0);
    free(buf_a1);
    free(buf_prot);
    remove(pgm_in);
    remove(out_padrao);
    remove(out_a0);
    remove(out_a1);
    remove(out_inv1);
    remove(out_inv2);
    remove(out_prot);
}

int main(void) {
    ResultadoTestes resultado = {0UL, 0UL};

    testar_vetores_unitarios_a2(&resultado);
    testar_oraculo_independente(&resultado);
    testar_api_erros_a2(&resultado);
    executar_teste_imagem_sintetica(&resultado, "MAXVAL255", 255U, "a2_test_s255");
    executar_teste_imagem_sintetica(&resultado, "MAXVAL180", 180U, "a2_test_s180");
    testar_cli_regressao_e_opcoes_invalidas(&resultado);

    printf("TESTE;MODULO=A2;VERIFICACOES=%lu;FALHAS=%lu\n",
           resultado.verificacoes,
           resultado.falhas);

    return resultado.falhas != 0UL ? 1 : 0;
}
