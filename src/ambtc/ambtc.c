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

static uint32_t somar_pixels_bloco_4x4(const uint8_t pixels[AMBTC_PIXELS_BLOCO_4X4]) {
    uint32_t soma = 0U;
    size_t indice;

    for (indice = 0U; indice < AMBTC_PIXELS_BLOCO_4X4; indice++) {
        soma += (uint32_t)pixels[indice];
    }

    return soma;
}

static uint8_t arredondar_media_inteira(uint32_t soma, uint32_t quantidade) {
    return (uint8_t)((soma + (quantidade / 2U)) / quantidade);
}

static uint16_t mascara_bit_posicao_4x4(size_t indice) {
    unsigned int deslocamento = (unsigned int)(AMBTC_PIXELS_BLOCO_4X4 - 1U - indice);
    return (uint16_t)(1U << deslocamento);
}

static void ordenar_pixels_bloco_4x4(uint8_t ordenado[AMBTC_PIXELS_BLOCO_4X4]) {
    size_t indice;

    for (indice = 1U; indice < AMBTC_PIXELS_BLOCO_4X4; indice++) {
        uint8_t chave = ordenado[indice];
        size_t posicao = indice;

        while (posicao > 0U && ordenado[posicao - 1U] > chave) {
            ordenado[posicao] = ordenado[posicao - 1U];
            posicao--;
        }
        ordenado[posicao] = chave;
    }
}

static uint32_t calcular_sse_grupo(uint32_t soma,
                                   uint32_t soma_quadrados,
                                   uint32_t quantidade,
                                   uint8_t tom) {
    uint32_t tom_do_grupo = (uint32_t)tom;
    uint32_t termo_positivo = soma_quadrados + (quantidade * tom_do_grupo * tom_do_grupo);
    uint32_t termo_cruzado = 2U * tom_do_grupo * soma;

    return termo_positivo - termo_cruzado;
}

AmbtcErro ambtc_calcular_sse_bloco_4x4(const uint8_t pixels[AMBTC_PIXELS_BLOCO_4X4],
                                       const BlocoAMBTC4x4 *bloco,
                                       uint32_t *sse_saida) {
    uint32_t sse = 0U;
    size_t indice;

    if (pixels == NULL || bloco == NULL || sse_saida == NULL) {
        return AMBTC_ERR_ARGUMENTO;
    }

    for (indice = 0U; indice < AMBTC_PIXELS_BLOCO_4X4; indice++) {
        uint8_t bit = 0U;
        int32_t original = (int32_t)pixels[indice];
        int32_t reconstruido;
        int32_t diferenca;

        ambtc_obter_bit_mapa_4x4(bloco->mapa, indice, &bit);
        reconstruido = (bit != 0U) ? (int32_t)bloco->tom_alto : (int32_t)bloco->tom_baixo;
        diferenca = original - reconstruido;
        sse += (uint32_t)(diferenca * diferenca);
    }

    *sse_saida = sse;
    return AMBTC_OK;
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

        if (pixel * AMBTC_PIXELS_BLOCO_4X4 >= soma_total) {
            mapa = (uint16_t)(mapa | mascara_bit_posicao_4x4(indice));
            soma_altos += pixel;
            quantidade_altos++;
        } else {
            soma_baixos += pixel;
            quantidade_baixos++;
        }
    }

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

AmbtcErro ambtc_codificar_bloco_4x4_otimo(const uint8_t pixels[AMBTC_PIXELS_BLOCO_4X4],
                                          BlocoAMBTC4x4 *bloco_saida) {
    uint8_t ordenado[AMBTC_PIXELS_BLOCO_4X4];
    BlocoAMBTC4x4 melhor_bloco = {0U, 0U, 0U};
    uint32_t melhor_sse = 0U;
    uint32_t soma_total = 0U;
    uint32_t soma_quadrados_total = 0U;
    uint32_t soma_baixo = 0U;
    uint32_t soma_quadrados_baixos = 0U;
    uint8_t melhor_tom_alto = 0U;
    uint8_t melhor_tom_baixo = 0U;
    uint8_t melhor_limiar = 0U;
    int encontrou_corte_melhor = 0;
    int bloco_uniforme = 1;
    size_t indice;
    AmbtcErro erro;

    if (pixels == NULL || bloco_saida == NULL) {
        return AMBTC_ERR_ARGUMENTO;
    }

    for (indice = 0U; indice < AMBTC_PIXELS_BLOCO_4X4; indice++) {
        uint32_t valor = (uint32_t)pixels[indice];
        if (pixels[indice] != pixels[0]) {
            bloco_uniforme = 0;
        }
        ordenado[indice] = pixels[indice];
        soma_total += valor;
        soma_quadrados_total += valor * valor;
    }

    if (bloco_uniforme != 0) {
        bloco_saida->tom_alto = pixels[0];
        bloco_saida->tom_baixo = pixels[0];
        bloco_saida->mapa = 0xFFFFU;
        return AMBTC_OK;
    }

    erro = ambtc_codificar_bloco_4x4(pixels, &melhor_bloco);
    if (erro != AMBTC_OK) {
        return erro;
    }
    erro = ambtc_calcular_sse_bloco_4x4(pixels, &melhor_bloco, &melhor_sse);
    if (erro != AMBTC_OK) {
        return erro;
    }

    ordenar_pixels_bloco_4x4(ordenado);

    for (indice = 1U; indice < AMBTC_PIXELS_BLOCO_4X4; indice++) {
        uint32_t anterior = (uint32_t)ordenado[indice - 1U];
        soma_baixo += anterior;
        soma_quadrados_baixos += anterior * anterior;

        if (ordenado[indice - 1U] < ordenado[indice]) {
            uint32_t quantidade_baixa = (uint32_t)indice;
            uint32_t quantidade_alta = AMBTC_PIXELS_BLOCO_4X4 - quantidade_baixa;
            uint32_t soma_alto = soma_total - soma_baixo;
            uint32_t soma_quadrados_altos = soma_quadrados_total - soma_quadrados_baixos;
            uint8_t tom_baixo = arredondar_media_inteira(soma_baixo, quantidade_baixa);
            uint8_t tom_alto = arredondar_media_inteira(soma_alto, quantidade_alta);
            uint32_t sse_candidato =
                calcular_sse_grupo(soma_baixo, soma_quadrados_baixos, quantidade_baixa, tom_baixo) +
                calcular_sse_grupo(soma_alto, soma_quadrados_altos, quantidade_alta, tom_alto);

            if (sse_candidato < melhor_sse) {
                melhor_sse = sse_candidato;
                melhor_tom_alto = tom_alto;
                melhor_tom_baixo = tom_baixo;
                melhor_limiar = ordenado[indice];
                encontrou_corte_melhor = 1;
            }
        }
    }

    if (encontrou_corte_melhor != 0) {
        uint16_t mapa = 0U;

        for (indice = 0U; indice < AMBTC_PIXELS_BLOCO_4X4; indice++) {
            if (pixels[indice] >= melhor_limiar) {
                mapa = (uint16_t)(mapa | mascara_bit_posicao_4x4(indice));
            }
        }

        melhor_bloco.tom_alto = melhor_tom_alto;
        melhor_bloco.tom_baixo = melhor_tom_baixo;
        melhor_bloco.mapa = mapa;
    }

    *bloco_saida = melhor_bloco;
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
