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

#include "ambtc/ambtc.h"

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

/* Ordena uma copia local de 16 pixels em ordem crescente sem alterar a entrada. */
static void ordenar_pixels_bloco_4x4(uint8_t ordenado[AMBTC_PIXELS_BLOCO_4X4]) {
    size_t i;

    for (i = 1U; i < AMBTC_PIXELS_BLOCO_4X4; i++) {
        uint8_t chave = ordenado[i];
        size_t j = i;

        while (j > 0U && ordenado[j - 1U] > chave) {
            ordenado[j] = ordenado[j - 1U];
            j--;
        }
        ordenado[j] = chave;
    }
}

/*
 * Calcula SSE exato de um grupo com soma S, soma de quadrados Q, quantidade n
 * e tom inteiro c:
 *   SSE = (Q + n * c * c) - (2 * c * S)
 * Em 4x4 com amostras em 0..255, Q + n*c*c <= 2.080.800 (cabe em uint32_t) e
 * Q + n*c*c >= 2*c*S sempre, evitando subtracao negativa em inteiros sem sinal.
 */
static uint32_t calcular_sse_grupo(uint32_t soma,
                                   uint32_t soma_quadrados,
                                   uint32_t quantidade,
                                   uint8_t tom) {
    uint32_t c = (uint32_t)tom;
    uint32_t termo_positivo = soma_quadrados + (quantidade * c * c);
    uint32_t termo_cruzado = 2U * c * soma;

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
        int32_t dif;

        ambtc_obter_bit_mapa_4x4(bloco->mapa, indice, &bit);
        reconstruido = (bit != 0U) ? (int32_t)bloco->tom_alto : (int32_t)bloco->tom_baixo;
        dif = original - reconstruido;
        sse += (uint32_t)(dif * dif);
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

AmbtcErro ambtc_codificar_bloco_4x4_otimo(const uint8_t pixels[AMBTC_PIXELS_BLOCO_4X4],
                                          BlocoAMBTC4x4 *bloco_saida) {
    uint8_t ordenado[AMBTC_PIXELS_BLOCO_4X4];
    BlocoAMBTC4x4 melhor_bloco = {0U, 0U, 0U};
    uint32_t melhor_sse = 0U;
    uint32_t soma_total = 0U;
    uint32_t soma_quad_total = 0U;
    uint32_t soma_baixo = 0U;
    uint32_t soma_quad_baixo = 0U;
    uint8_t melhor_tom_alto = 0U;
    uint8_t melhor_tom_baixo = 0U;
    uint8_t melhor_limiar = 0U;
    int encontrou_corte_melhor = 0;
    int uniforme = 1;
    size_t i;
    AmbtcErro erro;

    if (pixels == NULL || bloco_saida == NULL) {
        return AMBTC_ERR_ARGUMENTO;
    }

    for (i = 0U; i < AMBTC_PIXELS_BLOCO_4X4; i++) {
        uint32_t valor = (uint32_t)pixels[i];
        if (pixels[i] != pixels[0]) {
            uniforme = 0;
        }
        ordenado[i] = pixels[i];
        soma_total += valor;
        soma_quad_total += valor * valor;
    }

    // Bloco uniforme: representacao canonica com mapa 0xFFFF e SSE zero (16 bits em A1).
    if (uniforme != 0) {
        bloco_saida->tom_alto = pixels[0];
        bloco_saida->tom_baixo = pixels[0];
        bloco_saida->mapa = 0xFFFFU;
        return AMBTC_OK;
    }

    // Inicializa com o candidato classico A1 para garantir SSE_A2 <= SSE_A1 e preservar empates.
    erro = ambtc_codificar_bloco_4x4(pixels, &melhor_bloco);
    if (erro != AMBTC_OK) {
        return erro;
    }
    erro = ambtc_calcular_sse_bloco_4x4(pixels, &melhor_bloco, &melhor_sse);
    if (erro != AMBTC_OK) {
        return erro;
    }

    ordenar_pixels_bloco_4x4(ordenado);

    // Avalia somente cortes entre intensidades distintas em ordem crescente de k (1..15).
    for (i = 1U; i < AMBTC_PIXELS_BLOCO_4X4; i++) {
        uint32_t anterior = (uint32_t)ordenado[i - 1U];
        soma_baixo += anterior;
        soma_quad_baixo += anterior * anterior;

        if (ordenado[i - 1U] < ordenado[i]) {
            uint32_t qtd_baixo = (uint32_t)i;
            uint32_t qtd_alto = AMBTC_PIXELS_BLOCO_4X4 - qtd_baixo;
            uint32_t soma_alto = soma_total - soma_baixo;
            uint32_t soma_quad_alto = soma_quad_total - soma_quad_baixo;
            uint8_t tom_baixo = arredondar_media_inteira(soma_baixo, qtd_baixo);
            uint8_t tom_alto = arredondar_media_inteira(soma_alto, qtd_alto);
            uint32_t sse_candidato =
                calcular_sse_grupo(soma_baixo, soma_quad_baixo, qtd_baixo, tom_baixo) +
                calcular_sse_grupo(soma_alto, soma_quad_alto, qtd_alto, tom_alto);

            // Substitui apenas em melhoria estrita: empates preservam A1 ou o menor k vencedor.
            if (sse_candidato < melhor_sse) {
                melhor_sse = sse_candidato;
                melhor_tom_alto = tom_alto;
                melhor_tom_baixo = tom_baixo;
                melhor_limiar = ordenado[i];
                encontrou_corte_melhor = 1;
            }
        }
    }

    if (encontrou_corte_melhor != 0) {
        uint16_t mapa = 0U;

        // Reconstroi o mapa na ordem espacial original: pixel >= limiar -> bit 1 (tom alto).
        for (i = 0U; i < AMBTC_PIXELS_BLOCO_4X4; i++) {
            if (pixels[i] >= melhor_limiar) {
                mapa = (uint16_t)(mapa | mascara_bit_posicao_4x4(i));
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
