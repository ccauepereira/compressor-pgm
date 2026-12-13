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

#include "ambtc/ambtc.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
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

/* Monta um mapa de 16 bits de forma independente a partir de um vetor de 0/1. */
static uint16_t montar_mapa_independente(const uint8_t bits[AMBTC_PIXELS_BLOCO_4X4]) {
    uint16_t mapa = 0U;
    size_t indice;

    for (indice = 0U; indice < AMBTC_PIXELS_BLOCO_4X4; indice++) {
        mapa = (uint16_t)(((unsigned int)mapa << 1U) | ((unsigned int)bits[indice] & 1U));
    }

    return mapa;
}

/* Confere todos os 16 pixels reconstruidos contra um vetor esperado. */
static bool pixels_iguais(const uint8_t obtido[AMBTC_PIXELS_BLOCO_4X4],
                          const uint8_t esperado[AMBTC_PIXELS_BLOCO_4X4]) {
    return memcmp(obtido, esperado, AMBTC_PIXELS_BLOCO_4X4) == 0;
}

static void testar_figura3_enunciado(ResultadoTestes *resultado) {
    const uint8_t entrada[AMBTC_PIXELS_BLOCO_4X4] = {
        121U, 114U,  56U,  47U,
         37U, 200U, 247U, 255U,
         16U,   0U,  12U, 169U,
         43U,   5U,   7U, 251U
    };
    const uint8_t mapa_bits_esperado[AMBTC_PIXELS_BLOCO_4X4] = {
        1U, 1U, 0U, 0U,
        0U, 1U, 1U, 1U,
        0U, 0U, 0U, 1U,
        0U, 0U, 0U, 1U
    };
    const uint8_t reconstruido_esperado[AMBTC_PIXELS_BLOCO_4X4] = {
        194U, 194U,  25U,  25U,
         25U, 194U, 194U, 194U,
         25U,  25U,  25U, 194U,
         25U,  25U,  25U, 194U
    };
    const BlocoAMBTC4x4 bloco_manual = {194U, 25U, 0xC711U};
    BlocoAMBTC4x4 bloco = {0U, 0U, 0U};
    uint8_t reconstruido[AMBTC_PIXELS_BLOCO_4X4];
    uint32_t soma_verificacao = 0U;
    uint32_t soma_altos = 0U;
    uint32_t soma_baixos = 0U;
    unsigned int qtd_altos = 0U;
    unsigned int qtd_baixos = 0U;
    size_t i;

    // Conferencia independente da soma, da media (1580 / 16 = 98,75) e dos grupos.
    for (i = 0U; i < AMBTC_PIXELS_BLOCO_4X4; i++) {
        soma_verificacao += entrada[i];
        if ((uint32_t)entrada[i] * 16U >= 1580U) {
            soma_altos += entrada[i];
            qtd_altos++;
        } else {
            soma_baixos += entrada[i];
            qtd_baixos++;
        }
    }

    verificar(resultado, soma_verificacao == 1580U, "Figura 3: soma dos 16 pixels == 1580");
    verificar(resultado, qtd_altos == 7U && soma_altos == 1357U, "Figura 3: grupo alto 7 pixels, soma 1357");
    verificar(resultado, qtd_baixos == 9U && soma_baixos == 223U, "Figura 3: grupo baixo 9 pixels, soma 223");
    verificar(resultado,
              montar_mapa_independente(mapa_bits_esperado) == 0xC711U,
              "Figura 3: correspondencia independente dos 16 bits com 0xC711");

    verificar(resultado,
              ambtc_codificar_bloco_4x4(entrada, &bloco) == AMBTC_OK,
              "Figura 3: codificacao retorna AMBTC_OK");
    verificar(resultado, bloco.tom_alto == 194U, "Figura 3: tom alto a == 194");
    verificar(resultado, bloco.tom_baixo == 25U, "Figura 3: tom baixo b == 25");
    verificar(resultado, bloco.tom_alto >= bloco.tom_baixo, "Figura 3: tom alto >= tom baixo");
    verificar(resultado, bloco.mapa == 0xC711U, "Figura 3: mapa hexadecimal == 0xC711");

    // Confere cada um dos 16 bits do mapa individualmente.
    for (i = 0U; i < AMBTC_PIXELS_BLOCO_4X4; i++) {
        uint8_t bit = 2U;
        verificar(resultado,
                  ambtc_obter_bit_mapa_4x4(bloco.mapa, i, &bit) == AMBTC_OK &&
                  bit == mapa_bits_esperado[i],
                  "Figura 3: bit individual do mapa confere");
    }

    // Decodificacao independente usando struct montada diretamente com os valores do PDF.
    memset(reconstruido, 0, sizeof(reconstruido));
    verificar(resultado,
              ambtc_decodificar_bloco_4x4(&bloco_manual, reconstruido) == AMBTC_OK,
              "Figura 3: decodificacao independente retorna AMBTC_OK");
    for (i = 0U; i < AMBTC_PIXELS_BLOCO_4X4; i++) {
        verificar(resultado,
                  reconstruido[i] == reconstruido_esperado[i],
                  "Figura 3: pixel reconstruido independente confere");
    }

    // Decodificacao do bloco retornado pela codificacao.
    memset(reconstruido, 0, sizeof(reconstruido));
    verificar(resultado,
              ambtc_decodificar_bloco_4x4(&bloco, reconstruido) == AMBTC_OK &&
              pixels_iguais(reconstruido, reconstruido_esperado),
              "Figura 3: reconstrucao completa apos codificacao confere");
}

static void testar_blocos_uniformes(ResultadoTestes *resultado) {
    const uint8_t valores[4] = {0U, 42U, 128U, 255U};
    size_t caso;

    for (caso = 0U; caso < 4U; caso++) {
        uint8_t entrada[AMBTC_PIXELS_BLOCO_4X4];
        uint8_t reconstruido[AMBTC_PIXELS_BLOCO_4X4];
        BlocoAMBTC4x4 bloco = {0U, 0U, 0U};

        memset(entrada, valores[caso], sizeof(entrada));
        memset(reconstruido, (uint8_t)(valores[caso] ^ 0xFFU), sizeof(reconstruido));

        verificar(resultado,
                  ambtc_codificar_bloco_4x4(entrada, &bloco) == AMBTC_OK,
                  "bloco uniforme: codificacao retorna AMBTC_OK");
        verificar(resultado,
                  bloco.tom_alto == valores[caso] && bloco.tom_baixo == valores[caso],
                  "bloco uniforme: tons alto e baixo iguais ao valor constante");
        verificar(resultado,
                  bloco.mapa == 0xFFFFU,
                  "bloco uniforme: mapa igual a 0xFFFF");
        verificar(resultado,
                  ambtc_decodificar_bloco_4x4(&bloco, reconstruido) == AMBTC_OK &&
                  pixels_iguais(reconstruido, entrada),
                  "bloco uniforme: reconstrucao exata");
    }
}

static void testar_bloco_dois_tons(ResultadoTestes *resultado) {
    const uint8_t entrada[AMBTC_PIXELS_BLOCO_4X4] = {
        200U,  40U, 200U,  40U,
         40U, 200U,  40U, 200U,
        200U, 200U,  40U,  40U,
         40U,  40U, 200U, 200U
    };
    const uint8_t bits_esperados[AMBTC_PIXELS_BLOCO_4X4] = {
        1U, 0U, 1U, 0U,
        0U, 1U, 0U, 1U,
        1U, 1U, 0U, 0U,
        0U, 0U, 1U, 1U
    };
    BlocoAMBTC4x4 bloco = {0U, 0U, 0U};
    uint8_t reconstruido[AMBTC_PIXELS_BLOCO_4X4];

    verificar(resultado,
              montar_mapa_independente(bits_esperados) == 0xA5C3U,
              "dois tons: mapa independente == 0xA5C3");
    verificar(resultado,
              ambtc_codificar_bloco_4x4(entrada, &bloco) == AMBTC_OK,
              "dois tons: codificacao retorna AMBTC_OK");
    verificar(resultado,
              bloco.tom_alto == 200U && bloco.tom_baixo == 40U,
              "dois tons: tons exatamente 200 e 40");
    verificar(resultado, bloco.tom_alto >= bloco.tom_baixo, "dois tons: tom alto >= tom baixo");
    verificar(resultado, bloco.mapa == 0xA5C3U, "dois tons: mapa == 0xA5C3");
    verificar(resultado,
              ambtc_decodificar_bloco_4x4(&bloco, reconstruido) == AMBTC_OK &&
              pixels_iguais(reconstruido, entrada),
              "dois tons: reconstrucao sem perdas");
}

static void testar_pixel_igual_a_media(ResultadoTestes *resultado) {
    /*
     * 6 pixels de 10, 4 pixels de 20 e 6 pixels de 30:
     * soma = 60 + 80 + 180 = 320, media exata = 20.
     * Pixels iguais a 20 devem ir para o grupo alto (bit 1):
     * alto = (4*20 + 6*30) / 10 = 260 / 10 = 26; baixo = 60 / 6 = 10.
     */
    const uint8_t entrada[AMBTC_PIXELS_BLOCO_4X4] = {
        10U, 20U, 30U, 10U,
        20U, 30U, 10U, 20U,
        30U, 10U, 20U, 30U,
        10U, 30U, 10U, 30U
    };
    const uint8_t reconstruido_esperado[AMBTC_PIXELS_BLOCO_4X4] = {
        10U, 26U, 26U, 10U,
        26U, 26U, 10U, 26U,
        26U, 10U, 26U, 26U,
        10U, 26U, 10U, 26U
    };
    const size_t posicoes_media[4] = {1U, 4U, 7U, 10U};
    BlocoAMBTC4x4 bloco = {0U, 0U, 0U};
    uint8_t reconstruido[AMBTC_PIXELS_BLOCO_4X4];
    size_t i;

    verificar(resultado,
              ambtc_codificar_bloco_4x4(entrada, &bloco) == AMBTC_OK,
              "pixel == media: codificacao retorna AMBTC_OK");
    verificar(resultado,
              bloco.tom_alto == 26U && bloco.tom_baixo == 10U,
              "pixel == media: tons 26 e 10");
    verificar(resultado, bloco.mapa == 0x6DB5U, "pixel == media: mapa == 0x6DB5");

    for (i = 0U; i < 4U; i++) {
        uint8_t bit = 0U;
        verificar(resultado,
                  ambtc_obter_bit_mapa_4x4(bloco.mapa, posicoes_media[i], &bit) == AMBTC_OK &&
                  bit == 1U,
                  "pixel == media: posicao com valor igual a media recebe bit 1");
    }

    verificar(resultado,
              ambtc_decodificar_bloco_4x4(&bloco, reconstruido) == AMBTC_OK &&
              pixels_iguais(reconstruido, reconstruido_esperado),
              "pixel == media: reconstrucao correta");
}

static void testar_um_pixel_por_grupo(ResultadoTestes *resultado) {
    /*
     * Caso A: apenas 1 pixel no grupo alto (indice 15 = 11, demais = 10).
     * Soma = 161, media = 10,0625. Confirma que nao ha truncamento da media.
     */
    const uint8_t um_alto[AMBTC_PIXELS_BLOCO_4X4] = {
        10U, 10U, 10U, 10U,
        10U, 10U, 10U, 10U,
        10U, 10U, 10U, 10U,
        10U, 10U, 10U, 11U
    };
    /*
     * Caso B: apenas 1 pixel no grupo baixo (indice 0 = 9, demais = 10).
     * Soma = 159, media = 9,9375.
     */
    const uint8_t um_baixo[AMBTC_PIXELS_BLOCO_4X4] = {
         9U, 10U, 10U, 10U,
        10U, 10U, 10U, 10U,
        10U, 10U, 10U, 10U,
        10U, 10U, 10U, 10U
    };
    BlocoAMBTC4x4 bloco = {0U, 0U, 0U};
    uint8_t reconstruido[AMBTC_PIXELS_BLOCO_4X4];

    verificar(resultado,
              ambtc_codificar_bloco_4x4(um_alto, &bloco) == AMBTC_OK,
              "um pixel alto: codificacao retorna AMBTC_OK");
    verificar(resultado,
              bloco.tom_alto == 11U && bloco.tom_baixo == 10U && bloco.mapa == 0x0001U,
              "um pixel alto: tons 11/10 e mapa 0x0001");
    verificar(resultado, bloco.tom_alto >= bloco.tom_baixo, "um pixel alto: tom alto >= tom baixo");
    verificar(resultado,
              ambtc_decodificar_bloco_4x4(&bloco, reconstruido) == AMBTC_OK &&
              pixels_iguais(reconstruido, um_alto),
              "um pixel alto: reconstrucao exata");

    verificar(resultado,
              ambtc_codificar_bloco_4x4(um_baixo, &bloco) == AMBTC_OK,
              "um pixel baixo: codificacao retorna AMBTC_OK");
    verificar(resultado,
              bloco.tom_alto == 10U && bloco.tom_baixo == 9U && bloco.mapa == 0x7FFFU,
              "um pixel baixo: tons 10/9 e mapa 0x7FFF");
    verificar(resultado, bloco.tom_alto >= bloco.tom_baixo, "um pixel baixo: tom alto >= tom baixo");
    verificar(resultado,
              ambtc_decodificar_bloco_4x4(&bloco, reconstruido) == AMBTC_OK &&
              pixels_iguais(reconstruido, um_baixo),
              "um pixel baixo: reconstrucao exata");
}

static void testar_arredondamento(ResultadoTestes *resultado) {
    /*
     * Caso A (empate exato em 0,5 nos dois grupos):
     * Baixo: 10, 11 -> 21 / 2 = 10,5 -> 11.
     * Alto: 7x 100 + 7x 101 -> 1407 / 14 = 100,5 -> 101.
     * Soma total = 1428, media = 89,25. Mapa = 0x3FFF.
     */
    const uint8_t empate_meio[AMBTC_PIXELS_BLOCO_4X4] = {
         10U,  11U, 100U, 100U,
        100U, 100U, 100U, 100U,
        100U, 101U, 101U, 101U,
        101U, 101U, 101U, 101U
    };
    /*
     * Caso B (empate exato em 0,5 com 8 pixels por grupo):
     * Baixo: 4x 10 + 4x 11 -> 84 / 8 = 10,5 -> 11.
     * Alto: 4x 250 + 4x 251 -> 2004 / 8 = 250,5 -> 251.
     * Soma total = 2088, media = 130,5. Mapa = 0x00FF.
     */
    const uint8_t empate_oito[AMBTC_PIXELS_BLOCO_4X4] = {
         10U,  10U,  10U,  10U,
         11U,  11U,  11U,  11U,
        250U, 250U, 250U, 250U,
        251U, 251U, 251U, 251U
    };
    /*
     * Caso C (abaixo de 0,5):
     * Baixo (9): 5x 20 + 4x 21 = 184 -> 184 / 9 = 20,444... -> 20.
     * Alto  (7): 4x 200 + 3x 201 = 1403 -> 1403 / 7 = 200,428... -> 200.
     * Soma total = 1587, media = 99,1875. Mapa = 0x007F.
     */
    const uint8_t abaixo_meio[AMBTC_PIXELS_BLOCO_4X4] = {
         20U,  20U,  20U,  20U,
         20U,  21U,  21U,  21U,
         21U, 200U, 200U, 200U,
        200U, 201U, 201U, 201U
    };
    /*
     * Caso D (acima de 0,5):
     * Baixo (9): 4x 20 + 5x 21 = 185 -> 185 / 9 = 20,555... -> 21.
     * Alto  (7): 3x 200 + 4x 201 = 1404 -> 1404 / 7 = 200,571... -> 201.
     * Soma total = 1589, media = 99,3125. Mapa = 0x007F.
     */
    const uint8_t acima_meio[AMBTC_PIXELS_BLOCO_4X4] = {
         20U,  20U,  20U,  20U,
         21U,  21U,  21U,  21U,
         21U, 200U, 200U, 200U,
        201U, 201U, 201U, 201U
    };
    /*
     * Caso E (divisor par 8, abaixo 0,375 e acima 0,625):
     * Baixo (8): 5x 10 + 3x 11 = 83 -> 83 / 8 = 10,375 -> 10.
     * Alto  (8): 3x 250 + 5x 251 = 2005 -> 2005 / 8 = 250,625 -> 251.
     */
    const uint8_t par_vizinhos[AMBTC_PIXELS_BLOCO_4X4] = {
         10U,  10U,  10U,  10U,
         10U,  11U,  11U,  11U,
        250U, 250U, 250U, 251U,
        251U, 251U, 251U, 251U
    };
    BlocoAMBTC4x4 bloco = {0U, 0U, 0U};

    verificar(resultado,
              ambtc_codificar_bloco_4x4(empate_meio, &bloco) == AMBTC_OK &&
              bloco.tom_alto == 101U && bloco.tom_baixo == 11U && bloco.mapa == 0x3FFFU,
              "arredondamento: empate exato em 0,5 (divisores 2 e 14) arredonda para cima");

    verificar(resultado,
              ambtc_codificar_bloco_4x4(empate_oito, &bloco) == AMBTC_OK &&
              bloco.tom_alto == 251U && bloco.tom_baixo == 11U && bloco.mapa == 0x00FFU,
              "arredondamento: empate exato em 0,5 (divisor 8) arredonda para cima");

    verificar(resultado,
              ambtc_codificar_bloco_4x4(abaixo_meio, &bloco) == AMBTC_OK &&
              bloco.tom_alto == 200U && bloco.tom_baixo == 20U && bloco.mapa == 0x007FU,
              "arredondamento: fracoes 0,428 e 0,444 arredondam para baixo");

    verificar(resultado,
              ambtc_codificar_bloco_4x4(acima_meio, &bloco) == AMBTC_OK &&
              bloco.tom_alto == 201U && bloco.tom_baixo == 21U && bloco.mapa == 0x007FU,
              "arredondamento: fracoes 0,555 e 0,571 arredondam para cima");

    verificar(resultado,
              ambtc_codificar_bloco_4x4(par_vizinhos, &bloco) == AMBTC_OK &&
              bloco.tom_alto == 251U && bloco.tom_baixo == 10U && bloco.mapa == 0x00FFU,
              "arredondamento: fracoes 0,375 e 0,625 arredondam para 10 e 251");
}

static void testar_valores_extremos(ResultadoTestes *resultado) {
    /* 15 pixels 255 e 1 pixel 0 no indice 7 (bit 8 -> 0xFEFF). Soma = 3825. */
    const uint8_t quase_todo_255[AMBTC_PIXELS_BLOCO_4X4] = {
        255U, 255U, 255U, 255U,
        255U, 255U, 255U,   0U,
        255U, 255U, 255U, 255U,
        255U, 255U, 255U, 255U
    };
    /* 1 pixel 255 no indice 0 (bit 15 -> 0x8000) e 15 pixels 0. Soma = 255. */
    const uint8_t um_255_em_zeros[AMBTC_PIXELS_BLOCO_4X4] = {
        255U,   0U,   0U,   0U,
          0U,   0U,   0U,   0U,
          0U,   0U,   0U,   0U,
          0U,   0U,   0U,   0U
    };
    /* Alternancia 255 / 0 -> mapa 0xAAAA. Soma = 2040. */
    const uint8_t alternado_extremo[AMBTC_PIXELS_BLOCO_4X4] = {
        255U,   0U, 255U,   0U,
        255U,   0U, 255U,   0U,
        255U,   0U, 255U,   0U,
        255U,   0U, 255U,   0U
    };
    /*
     * Maior soma possivel em bloco nao uniforme: 15x 255 + 254 = 4079.
     * 16 * 255 = 4080 >= 4079 (bit 1); 16 * 254 = 4064 < 4079 (bit 0).
     * Indice 14 tem bit 1 -> mapa 0xFFFD.
     */
    const uint8_t soma_maxima_nao_uniforme[AMBTC_PIXELS_BLOCO_4X4] = {
        255U, 255U, 255U, 255U,
        255U, 255U, 255U, 255U,
        255U, 255U, 255U, 255U,
        255U, 255U, 254U, 255U
    };
    BlocoAMBTC4x4 bloco = {0U, 0U, 0U};
    uint8_t reconstruido[AMBTC_PIXELS_BLOCO_4X4];

    verificar(resultado,
              ambtc_codificar_bloco_4x4(quase_todo_255, &bloco) == AMBTC_OK &&
              bloco.tom_alto == 255U && bloco.tom_baixo == 0U && bloco.mapa == 0xFEFFU,
              "extremos: 15x 255 e 1x 0 sem overflow");
    verificar(resultado,
              ambtc_decodificar_bloco_4x4(&bloco, reconstruido) == AMBTC_OK &&
              pixels_iguais(reconstruido, quase_todo_255),
              "extremos: reconstrucao de 15x 255 e 1x 0");

    verificar(resultado,
              ambtc_codificar_bloco_4x4(um_255_em_zeros, &bloco) == AMBTC_OK &&
              bloco.tom_alto == 255U && bloco.tom_baixo == 0U && bloco.mapa == 0x8000U,
              "extremos: 1x 255 no indice 0 e 15x 0");
    verificar(resultado,
              ambtc_decodificar_bloco_4x4(&bloco, reconstruido) == AMBTC_OK &&
              pixels_iguais(reconstruido, um_255_em_zeros),
              "extremos: reconstrucao de 1x 255 e 15x 0");

    verificar(resultado,
              ambtc_codificar_bloco_4x4(alternado_extremo, &bloco) == AMBTC_OK &&
              bloco.tom_alto == 255U && bloco.tom_baixo == 0U && bloco.mapa == 0xAAAAU,
              "extremos: alternancia 255/0 -> mapa 0xAAAA");
    verificar(resultado,
              ambtc_decodificar_bloco_4x4(&bloco, reconstruido) == AMBTC_OK &&
              pixels_iguais(reconstruido, alternado_extremo),
              "extremos: reconstrucao alternada 255/0");

    verificar(resultado,
              ambtc_codificar_bloco_4x4(soma_maxima_nao_uniforme, &bloco) == AMBTC_OK &&
              bloco.tom_alto == 255U && bloco.tom_baixo == 254U && bloco.mapa == 0xFFFDU,
              "extremos: soma 4079 (15x 255 + 254) sem overflow");
    verificar(resultado,
              ambtc_decodificar_bloco_4x4(&bloco, reconstruido) == AMBTC_OK &&
              pixels_iguais(reconstruido, soma_maxima_nao_uniforme),
              "extremos: reconstrucao de 15x 255 + 254");
}

static void testar_argumentos_invalidos(ResultadoTestes *resultado) {
    const uint8_t entrada[AMBTC_PIXELS_BLOCO_4X4] = {0U};
    BlocoAMBTC4x4 bloco = {77U, 33U, 0x1234U};
    uint8_t saida[AMBTC_PIXELS_BLOCO_4X4];
    uint8_t sentinela[AMBTC_PIXELS_BLOCO_4X4];
    uint8_t bit = 9U;

    memset(saida, 0x5AU, sizeof(saida));
    memset(sentinela, 0x5AU, sizeof(sentinela));

    verificar(resultado,
              ambtc_codificar_bloco_4x4(NULL, &bloco) == AMBTC_ERR_ARGUMENTO &&
              bloco.tom_alto == 77U && bloco.tom_baixo == 33U && bloco.mapa == 0x1234U,
              "argumento invalido: codificar com pixels NULL preserva bloco");
    verificar(resultado,
              ambtc_codificar_bloco_4x4(entrada, NULL) == AMBTC_ERR_ARGUMENTO,
              "argumento invalido: codificar com bloco_saida NULL");
    verificar(resultado,
              ambtc_codificar_bloco_4x4(NULL, NULL) == AMBTC_ERR_ARGUMENTO,
              "argumento invalido: codificar com ambos NULL");

    verificar(resultado,
              ambtc_decodificar_bloco_4x4(NULL, saida) == AMBTC_ERR_ARGUMENTO &&
              pixels_iguais(saida, sentinela),
              "argumento invalido: decodificar com bloco NULL preserva saida");
    verificar(resultado,
              ambtc_decodificar_bloco_4x4(&bloco, NULL) == AMBTC_ERR_ARGUMENTO,
              "argumento invalido: decodificar com pixels_saida NULL");
    verificar(resultado,
              ambtc_decodificar_bloco_4x4(NULL, NULL) == AMBTC_ERR_ARGUMENTO,
              "argumento invalido: decodificar com ambos NULL");

    verificar(resultado,
              ambtc_obter_bit_mapa_4x4(0xFFFFU, 0U, NULL) == AMBTC_ERR_ARGUMENTO,
              "argumento invalido: obter bit com bit_saida NULL");
    verificar(resultado,
              ambtc_obter_bit_mapa_4x4(0xFFFFU, 16U, &bit) == AMBTC_ERR_INDICE && bit == 0U,
              "argumento invalido: indice 16 fora da faixa zera bit_saida");
    bit = 9U;
    verificar(resultado,
              ambtc_obter_bit_mapa_4x4(0xFFFFU, 99U, &bit) == AMBTC_ERR_INDICE && bit == 0U,
              "argumento invalido: indice 99 fora da faixa zera bit_saida");

    verificar(resultado, strlen(ambtc_mensagem_erro(AMBTC_OK)) > 0U, "mensagem AMBTC_OK");
    verificar(resultado, strlen(ambtc_mensagem_erro(AMBTC_ERR_ARGUMENTO)) > 0U, "mensagem AMBTC_ERR_ARGUMENTO");
    verificar(resultado, strlen(ambtc_mensagem_erro(AMBTC_ERR_INDICE)) > 0U, "mensagem AMBTC_ERR_INDICE");
    verificar(resultado, strlen(ambtc_mensagem_erro((AmbtcErro)99)) > 0U, "mensagem codigo desconhecido");
}

static void testar_independencia_entre_blocos(ResultadoTestes *resultado) {
    const uint8_t bloco_fig3[AMBTC_PIXELS_BLOCO_4X4] = {
        121U, 114U,  56U,  47U,
         37U, 200U, 247U, 255U,
         16U,   0U,  12U, 169U,
         43U,   5U,   7U, 251U
    };
    const uint8_t esperado_fig3[AMBTC_PIXELS_BLOCO_4X4] = {
        194U, 194U,  25U,  25U,
         25U, 194U, 194U, 194U,
         25U,  25U,  25U, 194U,
         25U,  25U,  25U, 194U
    };
    const uint8_t bloco_uniforme[AMBTC_PIXELS_BLOCO_4X4] = {
        90U, 90U, 90U, 90U,
        90U, 90U, 90U, 90U,
        90U, 90U, 90U, 90U,
        90U, 90U, 90U, 90U
    };
    const uint8_t bloco_binario[AMBTC_PIXELS_BLOCO_4X4] = {
        255U, 255U, 255U, 255U,
          0U,   0U,   0U,   0U,
        255U, 255U, 255U, 255U,
          0U,   0U,   0U,   0U
    };
    BlocoAMBTC4x4 cod_fig3 = {0U, 0U, 0U};
    BlocoAMBTC4x4 cod_unif = {0U, 0U, 0U};
    BlocoAMBTC4x4 cod_bin = {0U, 0U, 0U};
    uint8_t rec_fig3[AMBTC_PIXELS_BLOCO_4X4];
    uint8_t rec_unif[AMBTC_PIXELS_BLOCO_4X4];
    uint8_t rec_bin[AMBTC_PIXELS_BLOCO_4X4];

    verificar(resultado, ambtc_codificar_bloco_4x4(bloco_fig3, &cod_fig3) == AMBTC_OK, "independencia: codificar fig3");
    verificar(resultado, ambtc_codificar_bloco_4x4(bloco_uniforme, &cod_unif) == AMBTC_OK, "independencia: codificar uniforme");
    verificar(resultado, ambtc_codificar_bloco_4x4(bloco_binario, &cod_bin) == AMBTC_OK, "independencia: codificar binario");

    // Confirma que chamadas subsequentes nao alteraram resultados anteriores.
    verificar(resultado,
              cod_fig3.tom_alto == 194U && cod_fig3.tom_baixo == 25U && cod_fig3.mapa == 0xC711U,
              "independencia: resultado fig3 intacto");
    verificar(resultado,
              cod_unif.tom_alto == 90U && cod_unif.tom_baixo == 90U && cod_unif.mapa == 0xFFFFU,
              "independencia: resultado uniforme intacto");
    verificar(resultado,
              cod_bin.tom_alto == 255U && cod_bin.tom_baixo == 0U && cod_bin.mapa == 0xF0F0U,
              "independencia: resultado binario intacto");

    // Decodifica em ordem inversa para confirmar ausencia de estado oculto.
    verificar(resultado, ambtc_decodificar_bloco_4x4(&cod_bin, rec_bin) == AMBTC_OK, "independencia: decodificar binario");
    verificar(resultado, ambtc_decodificar_bloco_4x4(&cod_unif, rec_unif) == AMBTC_OK, "independencia: decodificar uniforme");
    verificar(resultado, ambtc_decodificar_bloco_4x4(&cod_fig3, rec_fig3) == AMBTC_OK, "independencia: decodificar fig3");

    verificar(resultado, pixels_iguais(rec_bin, bloco_binario), "independencia: reconstrucao binario");
    verificar(resultado, pixels_iguais(rec_unif, bloco_uniforme), "independencia: reconstrucao uniforme");
    verificar(resultado, pixels_iguais(rec_fig3, esperado_fig3), "independencia: reconstrucao fig3");
}

int main(void) {
    ResultadoTestes resultado = {0UL, 0UL};

    testar_figura3_enunciado(&resultado);
    testar_blocos_uniformes(&resultado);
    testar_bloco_dois_tons(&resultado);
    testar_pixel_igual_a_media(&resultado);
    testar_um_pixel_por_grupo(&resultado);
    testar_arredondamento(&resultado);
    testar_valores_extremos(&resultado);
    testar_argumentos_invalidos(&resultado);
    testar_independencia_entre_blocos(&resultado);

    printf("TESTE;MODULO=AMBTC;VERIFICACOES=%lu;FALHAS=%lu\n",
           resultado.verificacoes,
           resultado.falhas);

    return resultado.falhas != 0UL ? 1 : 0;
}
