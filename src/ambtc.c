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

/* Soma maxima de 16 pixels de 8 bits: 16 * 255 = 4080 (cabe em uint32_t). */
static uint32_t somar_pixels_bloco_4x4(const uint8_t pixels[AMBTC_PIXELS_BLOCO_4X4]) {
    uint32_t soma = 0U;
    size_t indice;

    for (indice = 0U; indice < AMBTC_PIXELS_BLOCO_4X4; indice++) {
        soma += (uint32_t)pixels[indice];
    }

    return soma;
}

/*
 * Arredonda soma / quantidade para o inteiro mais proximo usando apenas
 * inteiros. Em empate exato (resto == quantidade / 2 com quantidade par),
 * arredonda para cima.
 */
static uint8_t arredondar_media_inteira(uint32_t soma, uint32_t quantidade) {
    return (uint8_t)((soma + (quantidade / 2U)) / quantidade);
}

/* Converte o indice linear (0..15) na mascara do bit correspondente (15..0). */
static uint16_t mascara_bit_posicao_4x4(size_t indice) {
    unsigned int deslocamento = (unsigned int)(AMBTC_PIXELS_BLOCO_4X4 - 1U - indice);
    return (uint16_t)(1U << deslocamento);
}

AmbtcErro ambtc_codificar_bloco_4x4(const uint8_t pixels[AMBTC_PIXELS_BLOCO_4X4], BlocoAMBTC4x4 *bloco_saida) {
    uint32_t soma_total;
    uint32_t soma_altos = 0U;
    uint32_t soma_baixos = 0U;
    uint32_t quantidade_altos = 0U;
    uint32_t quantidade_baixos = 0U;
    uint16_t mapa = 0U;
    uint8_t tom_alto;
    uint8_t tom_baixo;
    size_t indice;

    if (pixels == NULL || bloco_saida == NULL) {
        return AMBTC_ERR_ARGUMENTO;
    }

    soma_total = somar_pixels_bloco_4x4(pixels);

    for (indice = 0U; indice < AMBTC_PIXELS_BLOCO_4X4; indice++) {
        uint32_t pixel = (uint32_t)pixels[indice];

        // Compara os pixels com a media sem usar ponto flutuante (16 * pixel >= soma).
        if (pixel * AMBTC_PIXELS_BLOCO_4X4 >= soma_total) {
            mapa = (uint16_t)(mapa | mascara_bit_posicao_4x4(indice));
            soma_altos += pixel;
            quantidade_altos++;
        } else {
            soma_baixos += pixel;
            quantidade_baixos++;
        }
    }

    // Bloco uniforme: nenhum pixel fica abaixo da media; evita divisao por zero.
    if (quantidade_baixos == 0U) {
        tom_alto = pixels[0];
        tom_baixo = pixels[0];
    } else {
        tom_alto = arredondar_media_inteira(soma_altos, quantidade_altos);
        tom_baixo = arredondar_media_inteira(soma_baixos, quantidade_baixos);
    }

    bloco_saida->tom_alto = tom_alto;
    bloco_saida->tom_baixo = tom_baixo;
    bloco_saida->mapa = mapa;
    return AMBTC_OK;
}

AmbtcErro ambtc_obter_bit_mapa_4x4(uint16_t mapa,
                                   size_t indice,
                                   uint8_t *bit_saida) {
    unsigned int deslocamento;

    if (bit_saida == NULL) {
        return AMBTC_ERR_ARGUMENTO;
    }
    if (indice >= AMBTC_PIXELS_BLOCO_4X4) {
        *bit_saida = 0U;
        return AMBTC_ERR_INDICE;
    }

    // Extrai o bit da posicao (15 - indice) usando deslocamento a direita e mascara.
    deslocamento = (unsigned int)(AMBTC_PIXELS_BLOCO_4X4 - 1U - indice);
    *bit_saida = (uint8_t)(((unsigned int)mapa >> deslocamento) & 1U);
    return AMBTC_OK;
}

AmbtcErro ambtc_decodificar_bloco_4x4(const BlocoAMBTC4x4 *bloco, uint8_t pixels_saida[AMBTC_PIXELS_BLOCO_4X4]) {
    size_t indice;

    if (bloco == NULL || pixels_saida == NULL) {
        return AMBTC_ERR_ARGUMENTO;
    }

    for (indice = 0U; indice < AMBTC_PIXELS_BLOCO_4X4; indice++) {
        uint8_t bit = 0U;

        ambtc_obter_bit_mapa_4x4(bloco->mapa, indice, &bit);
        pixels_saida[indice] = (bit != 0U) ? bloco->tom_alto : bloco->tom_baixo;
    }

    return AMBTC_OK;
}

const char *ambtc_mensagem_erro(AmbtcErro erro) {
    switch (erro) {
        case AMBTC_OK:
            return "sem erro";
        case AMBTC_ERR_ARGUMENTO:
            return "argumento nulo ou invalido";
        case AMBTC_ERR_INDICE:
            return "indice de pixel fora do bloco 4x4 (0 a 15)";
        default:
            return "erro desconhecido de AMBTC";
    }
}
