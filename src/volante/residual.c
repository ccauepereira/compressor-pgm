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

#include "volante/residual.h"

/* Base cosseno ortonormal arredondada, escala 256 por eixo.
 * Linha u, coluna x: round(256 * a(u) * cos((2x+1)u*pi/16)).
 * a(0)=1/sqrt(8), a(u>0)=1/2. A leitura só usa os inteiros da tabela. */
static const int16_t base[8][8] = {
    {91, 91, 91, 91, 91, 91, 91, 91},
    {126, 106, 71, 25, -25, -71, -106, -126},
    {118, 49, -49, -118, -118, -49, 49, 118},
    {106, -25, -126, -71, 71, 126, 25, -106},
    {91, -91, -91, 91, 91, -91, -91, 91},
    {71, -126, 25, 106, -106, -25, 126, -71},
    {49, -118, 118, -49, -49, 118, -118, 49},
    {25, -71, 106, -126, 126, -106, 71, -25}
};

static const uint8_t zigzag[64] = {
     0,  1,  8, 16,  9,  2,  3, 10, 17, 24, 32, 25, 18, 11,  4,  5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13,  6,  7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63
};

static int32_t arredondar(int64_t n, int32_t divisor) {
    if (n < 0) return -(int32_t)((-n + divisor / 2) / divisor);
    return (int32_t)((n + divisor / 2) / divisor);
}

static uint8_t reconstruir_pixel(int64_t acumulado, unsigned int centro, unsigned int maxval) {
    int32_t p = (int32_t)centro + arredondar(acumulado, 65536);
    if (p < 0) return 0U;
    return (uint8_t)((unsigned int)p > maxval ? maxval : (unsigned int)p);
}

static void transformar(const uint8_t *pixels, size_t salto, uint8_t centro, int16_t coef[64]) {
    int32_t linhas[8][8] = {{0}};
    for (unsigned int y = 0U; y < 8U; y++) {
        for (unsigned int u = 0U; u < 8U; u++) {
            for (unsigned int x = 0U; x < 8U; x++) {
                linhas[y][u] += ((int32_t)pixels[y * salto + x] - centro) * base[u][x];
            }
        }
    }
    coef[0] = 0;
    for (unsigned int i = 1U; i < 64U; i++) {
        unsigned int v = zigzag[i] / 8U, u = zigzag[i] % 8U;
        int32_t soma = 0;
        for (unsigned int y = 0U; y < 8U; y++) soma += linhas[y][u] * base[v][y];
        coef[i] = (int16_t)arredondar(soma, 65536);
    }
}

static void adicionar(int64_t acumulados[64], unsigned int i, int32_t coef) {
    unsigned int u = zigzag[i] % 8U, v = zigzag[i] / 8U;
    if (coef == 0) return;
    for (unsigned int y = 0U; y < 8U; y++) {
        int32_t fator = base[v][y] * coef;
        for (unsigned int x = 0U; x < 8U; x++) acumulados[y * 8U + x] += fator * base[u][x];
    }
}

static unsigned int ordem_coef(int32_t coef) {
    unsigned int magnitude = (unsigned int)(coef < 0 ? -coef : coef);
    unsigned int ordem = 0U;
    while (magnitude > 1U) {
        magnitude >>= 1U;
        ordem++;
    }
    return ordem;
}

static unsigned int custo_coef(int32_t coef) {
    return coef == 0 ? 1U : 3U + 2U * ordem_coef(coef);
}

static uint32_t medir(const uint8_t *pixels, size_t salto, const int64_t acumulados[64],
                       uint8_t centro, unsigned int maxval) {
    uint32_t sse = 0U;
    for (unsigned int y = 0U; y < 8U; y++) {
        for (unsigned int x = 0U; x < 8U; x++) {
            int32_t d = (int32_t)pixels[y * salto + x] -
                reconstruir_pixel(acumulados[y * 8U + x], centro, maxval);
            sse += (uint32_t)(d * d);
        }
    }
    return sse;
}

static int32_t quantizar_coef(int16_t coef, int32_t passo, unsigned int limiar) {
    int32_t q = arredondar(coef, passo);
    int32_t limite = (int32_t)limiar;
    return q < -limite || q > limite ? q : 0;
}

void residual_analisar(const uint8_t *pixels, size_t salto, uint8_t centro, unsigned int maxval,
                       unsigned int limiar, int16_t coef[64], CandidatoResidual opcoes[VOLANTE_RES_PASSOS * VOLANTE_RES_TRUNCAMENTOS]) {
    static const uint8_t truncamentos[] = {3U, 6U, 10U, 15U, 21U, 28U, 36U, 45U, 55U, 63U};
    if (limiar == 0U) transformar(pixels, salto, centro, coef);
    for (unsigned int q = 0U; q < VOLANTE_RES_PASSOS; q++) {
        int64_t acumulados[64] = {0};
        int32_t passo = 1 << q;
        unsigned int ultimo = 0U, custo_ultimo = 9U, custo = 9U, i = 1U;
        for (unsigned int t = 0U; t < VOLANTE_RES_TRUNCAMENTOS; t++) {
            for (; i <= truncamentos[t]; i++) {
                int32_t quantizado = quantizar_coef(coef[i], passo, limiar);
                adicionar(acumulados, i, quantizado * passo);
                custo += custo_coef(quantizado);
                if (quantizado != 0) {
                    ultimo = i;
                    custo_ultimo = custo;
                }
            }
            uint32_t sse = medir(pixels, salto, acumulados, centro, maxval);
            opcoes[q * VOLANTE_RES_TRUNCAMENTOS + t] =
                (CandidatoResidual){(uint16_t)custo_ultimo, (uint8_t)q, (uint8_t)ultimo, sse};
        }
    }
}

static BitstreamErro escrever_coef(EscritorBits *e, int32_t coef) {
    BitstreamErro erro = escrever_bits(e, coef != 0, 1U);
    if (erro != BITSTREAM_OK || coef == 0) return erro;
    unsigned int ordem = ordem_coef(coef);
    unsigned int magnitude = (unsigned int)(coef < 0 ? -coef : coef);
    if (ordem > 0U) erro = escrever_bits(e, 0U, ordem);
    if (erro == BITSTREAM_OK) erro = escrever_bits(e, magnitude, ordem + 1U);
    if (erro == BITSTREAM_OK) erro = escrever_bits(e, coef < 0, 1U);
    return erro;
}

BitstreamErro residual_escrever(EscritorBits *e, const int16_t coef[64], unsigned int passo,
                                unsigned int ultimo, unsigned int limiar) {
    BitstreamErro erro = escrever_bits(e, passo, 3U);
    if (erro == BITSTREAM_OK) erro = escrever_bits(e, ultimo, 6U);
    for (unsigned int i = 1U; i <= ultimo && erro == BITSTREAM_OK; i++) {
        erro = escrever_coef(e, quantizar_coef(coef[i], 1 << passo, limiar));
    }
    return erro;
}

static BitstreamErro ler_coef(LeitorBits *l, int32_t *coef) {
    uint32_t bit, resto = 0U;
    BitstreamErro erro = ler_bits(l, 1U, &bit);
    *coef = 0;
    if (erro != BITSTREAM_OK || bit == 0U) return erro;
    unsigned int ordem = 0U;
    do {
        erro = ler_bits(l, 1U, &bit);
        if (erro != BITSTREAM_OK) return erro;
        if (bit == 0U && ++ordem > 11U) return BITSTREAM_ERR_VALOR_INVALIDO;
    } while (bit == 0U);
    if (ordem != 0U) {
        erro = ler_bits(l, ordem, &resto);
        if (erro != BITSTREAM_OK) return erro;
    }
    erro = ler_bits(l, 1U, &bit);
    if (erro == BITSTREAM_OK) {
        int32_t valor = (int32_t)((1U << ordem) | resto);
        *coef = bit != 0U ? -valor : valor;
    }
    return erro;
}

VolanteErro residual_ler(LeitorBits *l, unsigned int maxval, uint8_t centro,
                          uint8_t *destino, size_t salto) {
    uint32_t q, ultimo;
    BitstreamErro erro = ler_bits(l, 3U, &q);
    if (erro == BITSTREAM_OK) erro = ler_bits(l, 6U, &ultimo);
    if (erro != BITSTREAM_OK) return volante_erro_leitura_bits(erro, VOLANTE_ERR_PAYLOAD_TRUNCADO);
    if (q >= VOLANTE_RES_PASSOS || ultimo == 0U) return VOLANTE_ERR_MAPA_NAO_CANONICO;
    int64_t acumulados[64] = {0};
    for (unsigned int i = 1U; i <= ultimo; i++) {
        int32_t coef;
        erro = ler_coef(l, &coef);
        if (erro == BITSTREAM_ERR_VALOR_INVALIDO) return VOLANTE_ERR_MAPA_NAO_CANONICO;
        if (erro != BITSTREAM_OK) return volante_erro_leitura_bits(erro, VOLANTE_ERR_PAYLOAD_TRUNCADO);
        coef *= 1 << q;
        if (coef < -2048 || coef > 2048 || (i == ultimo && coef == 0)) return VOLANTE_ERR_MAPA_NAO_CANONICO;
        adicionar(acumulados, i, coef);
    }
    for (unsigned int y = 0U; y < 8U; y++) {
        for (unsigned int x = 0U; x < 8U; x++) {
            destino[y * salto + x] = reconstruir_pixel(acumulados[y * 8U + x], centro, maxval);
        }
    }
    return VOLANTE_OK;
}
