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

#include "volante/residual.h"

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

static int32_t arredondar(int64_t valor_ponderado, int32_t divisor) {
    if (valor_ponderado < 0) return -(int32_t)((-valor_ponderado + divisor / 2) / divisor);
    return (int32_t)((valor_ponderado + divisor / 2) / divisor);
}

static uint8_t reconstruir_pixel(int64_t acumulado_coeficientes, unsigned int pixel_base,
                                unsigned int maxval) {
    int32_t pixel_reconstruido = (int32_t)pixel_base + arredondar(acumulado_coeficientes, 65536);
    if (pixel_reconstruido < 0) return 0U;
    return (uint8_t)((unsigned int)pixel_reconstruido > maxval
                         ? maxval
                         : (unsigned int)pixel_reconstruido);
}

void residual_transformar(const uint8_t *pixels, size_t salto, const uint8_t previsao[64],
                           int16_t coef[64]) {
    int32_t linhas[8][8] = {{0}};
    for (unsigned int y = 0U; y < 8U; y++) {
        for (unsigned int u = 0U; u < 8U; u++) {
            for (unsigned int x = 0U; x < 8U; x++) {
                linhas[y][u] += ((int32_t)pixels[y * salto + x] - previsao[y * 8U + x]) * base[u][x];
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

static unsigned int ordem_coef(int32_t coeficiente) {
    unsigned int magnitude = (unsigned int)(coeficiente < 0 ? -coeficiente : coeficiente);
    unsigned int ordem_magnitude = 0U;
    while (magnitude > 1U) {
        magnitude >>= 1U;
        ordem_magnitude++;
    }
    return ordem_magnitude;
}

static unsigned int custo_coef(int32_t coeficiente) {
    return coeficiente == 0 ? 1U : 3U + 2U * ordem_coef(coeficiente);
}

static uint32_t medir(const uint8_t *pixels, size_t salto, const int64_t acumulados[64],
                       const uint8_t previsao[64], unsigned int maxval) {
    uint32_t sse = 0U;
    for (unsigned int y = 0U; y < 8U; y++) {
        for (unsigned int x = 0U; x < 8U; x++) {
            int32_t d = (int32_t)pixels[y * salto + x] -
                reconstruir_pixel(acumulados[y * 8U + x], previsao[y * 8U + x], maxval);
            sse += (uint32_t)(d * d);
        }
    }
    return sse;
}

static uint32_t custo_lagrangiano(unsigned int magnitude_coeficiente, unsigned int indice_quantizado,
                                  int32_t passo, unsigned int peso) {
    int32_t erro_quantizacao = (int32_t)magnitude_coeficiente -
                               (int32_t)indice_quantizado * passo;
    return 4U * (uint32_t)(erro_quantizacao * erro_quantizacao) +
           peso * custo_coef((int32_t)indice_quantizado);
}

static int32_t quantizar_coef(int16_t coef, int32_t passo, unsigned int criterio) {
    int32_t q = arredondar(coef, passo);
    if (criterio <= 2U) {
        int32_t limite = (int32_t)criterio;
        return q < -limite || q > limite ? q : 0;
    }

    unsigned int magnitude = (unsigned int)(coef < 0 ? -coef : coef);
    unsigned int teto = (unsigned int)(q < 0 ? -q : q);
    unsigned int peso = (unsigned int)(passo * passo) << (criterio - 3U);
    unsigned int melhor = 0U;
    uint32_t custo = custo_lagrangiano(magnitude, 0U, passo, peso);
    for (unsigned int candidato = 1U; candidato < teto; candidato = 2U * candidato + 1U) {
        uint32_t novo = custo_lagrangiano(magnitude, candidato, passo, peso);
        if (novo < custo) {
            custo = novo;
            melhor = candidato;
        }
    }
    if (custo_lagrangiano(magnitude, teto, passo, peso) < custo) melhor = teto;
    return coef < 0 ? -(int32_t)melhor : (int32_t)melhor;
}

typedef struct {
    unsigned int quantidade_bits;
    bool grupos;
} CustoFluxo;

static int32_t passo_quantizacao(unsigned int indice_passo) {
    static const int32_t passos[VOLANTE_RES_PASSOS] = {1, 2, 4, 8, 16, 32, 12, 24};
    return passos[indice_passo];
}

static unsigned int custo_comprimento(unsigned int n) {
    if (n <= 8U) return 4U;
    return n <= 24U ? 6U : 8U;
}

static CustoFluxo escolher_fluxo(const int32_t coef[64], unsigned int n,
                                 unsigned int simbolos, bool testar_grupos,
                                 bool final_implicito) {

    unsigned int literal = 6U + simbolos - (final_implicito && n != 0U);
    if (!testar_grupos) return (CustoFluxo){literal, false};
    unsigned int quantidade_bits = custo_comprimento(n);
    for (unsigned int i = 1U; i <= n; i += 4U) {
        unsigned int fim = n - i < 4U ? n + 1U : i + 4U;
        unsigned int custo = 0U;
        for (unsigned int j = i; j < fim; j++) {
            if (coef[j] != 0) custo += custo_coef(coef[j]) - 1U;
        }
        quantidade_bits += 1U + (custo != 0U ? fim - i + custo : 0U);
    }
    if (quantidade_bits < literal) return (CustoFluxo){1U + quantidade_bits, true};
    return (CustoFluxo){1U + literal, false};
}

size_t residual_analisar_sintaxe(
    const uint8_t *pixels, size_t salto, const uint8_t previsao[64],
    unsigned int maxval, unsigned int limiar, unsigned int flags, bool final_implicito,
    const int16_t coef[64],
    CandidatoResidual opcoes[VOLANTE_RES_PASSOS * VOLANTE_RES_TRUNCAMENTOS]) {
    static const uint8_t truncamentos[] = {3U, 6U, 10U, 15U, 21U, 28U, 36U, 45U, 55U, 63U};
    unsigned int passos = flags & VOLANTE_PRED_PASSOS_INTERMEDIARIOS ? VOLANTE_RES_PASSOS : 6U;
    bool testar_grupos = (flags & VOLANTE_PRED_COMPACTAR_RESIDUO) != 0U;
    for (unsigned int q = 0U; q < passos; q++) {
        int64_t acumulados[64] = {0};
        int32_t quantizados[64];
        int32_t passo = passo_quantizacao(q);
        unsigned int ultimo = 0U, custo_ultimo = 0U, custo_acumulado = 0U, i = 1U;
        for (unsigned int t = 0U; t < VOLANTE_RES_TRUNCAMENTOS; t++) {
            for (; i <= truncamentos[t]; i++) {
                int32_t quantizado = quantizar_coef(coef[i], passo, limiar);
                quantizados[i] = quantizado;
                adicionar(acumulados, i, quantizado * passo);
                custo_acumulado += custo_coef(quantizado);
                if (quantizado != 0) {
                    ultimo = i;
                    custo_ultimo = custo_acumulado;
                }
            }
            CustoFluxo fluxo = escolher_fluxo(quantizados, ultimo, custo_ultimo, testar_grupos,
                                             final_implicito);
            uint32_t sse = medir(pixels, salto, acumulados, previsao, maxval);
            opcoes[q * VOLANTE_RES_TRUNCAMENTOS + t] =
                (CandidatoResidual){(uint16_t)(3U + fluxo.quantidade_bits), (uint8_t)q,
                                    (uint8_t)ultimo, sse};
        }
    }
    return passos * VOLANTE_RES_TRUNCAMENTOS;
}

size_t residual_analisar(const uint8_t *pixels, size_t salto, const uint8_t previsao[64],
                          unsigned int maxval, unsigned int limiar, unsigned int flags,
                          const int16_t coef[64],
                          CandidatoResidual opcoes[VOLANTE_RES_PASSOS * VOLANTE_RES_TRUNCAMENTOS]) {
    return residual_analisar_sintaxe(pixels, salto, previsao, maxval, limiar, flags,
                                     false, coef, opcoes);
}

static BitstreamErro escrever_magnitude(EscritorBits *e, int32_t coef) {
    unsigned int ordem = ordem_coef(coef);
    unsigned int magnitude = (unsigned int)(coef < 0 ? -coef : coef);
    BitstreamErro erro = BITSTREAM_OK;
    if (ordem > 0U) erro = escrever_bits(e, 0U, ordem);
    if (erro == BITSTREAM_OK) erro = escrever_bits(e, magnitude, ordem + 1U);
    if (erro == BITSTREAM_OK) erro = escrever_bits(e, coef < 0, 1U);
    return erro;
}

static BitstreamErro escrever_blocos(EscritorBits *e, const int32_t quantizados[64], unsigned int n) {
    for (unsigned int i = 1U; i <= n; i += 4U) {
        unsigned int fim = n - i < 4U ? n + 1U : i + 4U;
        unsigned int mascara = 0U;
        for (unsigned int j = i; j < fim; j++) {
            mascara = (mascara << 1U) | (quantizados[j] != 0);
        }
        BitstreamErro erro = escrever_bits(e, mascara != 0U, 1U);
        if (erro != BITSTREAM_OK) return erro;
        if (mascara == 0U) continue;
        erro = escrever_bits(e, mascara, fim - i);
        if (erro != BITSTREAM_OK) return erro;
        for (unsigned int j = i; j < fim; j++) {
            if (quantizados[j] == 0) continue;
            erro = escrever_magnitude(e, quantizados[j]);
            if (erro != BITSTREAM_OK) return erro;
        }
    }
    return BITSTREAM_OK;
}

static BitstreamErro escrever_comprimento(EscritorBits *e, unsigned int n, bool grupos) {
    if (!grupos) return escrever_bits(e, n, 6U);
    if (n <= 8U) return escrever_bits(e, n - 1U, 4U);
    if (n <= 24U) return escrever_bits(e, 32U + n - 9U, 6U);
    return escrever_bits(e, 192U + n, 8U);
}

BitstreamErro residual_escrever_sintaxe(
    EscritorBits *e, const int16_t coef[64], unsigned int passo,
    unsigned int ultimo, unsigned int limiar, unsigned int flags, bool final_implicito) {
    if (coef == NULL || ultimo == 0U || ultimo > 63U || passo >= VOLANTE_RES_PASSOS ||
        (passo >= 6U && !(flags & VOLANTE_PRED_PASSOS_INTERMEDIARIOS)))
        return BITSTREAM_ERR_VALOR_INVALIDO;
    int32_t quantizados[64];
    unsigned int simbolos = 0U;
    for (unsigned int i = 1U; i <= ultimo; i++) {
        quantizados[i] = quantizar_coef(coef[i], passo_quantizacao(passo), limiar);
        simbolos += custo_coef(quantizados[i]);
    }
    bool testar_grupos = (flags & VOLANTE_PRED_COMPACTAR_RESIDUO) != 0U;
    if (quantizados[ultimo] == 0) return BITSTREAM_ERR_VALOR_INVALIDO;
    CustoFluxo fluxo = escolher_fluxo(quantizados, ultimo, simbolos, testar_grupos, final_implicito);
    BitstreamErro erro = escrever_bits(e, passo, 3U);
    if (erro == BITSTREAM_OK && testar_grupos) erro = escrever_bits(e, fluxo.grupos, 1U);
    if (erro == BITSTREAM_OK) erro = escrever_comprimento(e, ultimo, fluxo.grupos);
    if (erro != BITSTREAM_OK) return erro;
    if (fluxo.grupos) return escrever_blocos(e, quantizados, ultimo);
    for (unsigned int i = 1U; i <= ultimo && erro == BITSTREAM_OK; i++) {
        if (!final_implicito || i != ultimo) {
            erro = escrever_bits(e, quantizados[i] != 0, 1U);
        }
        if (erro == BITSTREAM_OK && quantizados[i] != 0) erro = escrever_magnitude(e, quantizados[i]);
    }
    return erro;
}

BitstreamErro residual_escrever(EscritorBits *e, const int16_t coef[64], unsigned int passo,
                                unsigned int ultimo, unsigned int limiar, unsigned int flags) {
    return residual_escrever_sintaxe(e, coef, passo, ultimo, limiar, flags, false);
}

static BitstreamErro ler_magnitude(LeitorBits *l, int32_t *coef) {
    uint32_t bit, resto = 0U;
    BitstreamErro erro;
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

static BitstreamErro ler_comprimento(LeitorBits *l, uint32_t *n, bool grupos) {
    if (!grupos) return ler_bits(l, 6U, n);
    uint32_t bit;
    BitstreamErro erro = ler_bits(l, 1U, &bit);
    if (erro != BITSTREAM_OK) return erro;
    if (bit == 0U) {
        erro = ler_bits(l, 3U, n);
        if (erro == BITSTREAM_OK) *n += 1U;
        return erro;
    }
    erro = ler_bits(l, 1U, &bit);
    if (erro != BITSTREAM_OK) return erro;
    erro = ler_bits(l, bit == 0U ? 4U : 6U, n);
    if (erro == BITSTREAM_OK && bit == 0U) *n += 9U;
    if (erro == BITSTREAM_OK && bit != 0U && *n < 25U) return BITSTREAM_ERR_VALOR_INVALIDO;
    return erro;
}

VolanteErro residual_ler_sintaxe(
    LeitorBits *l, unsigned int maxval, const uint8_t previsao[64],
    uint8_t *destino, size_t salto, unsigned int flags, bool final_implicito) {
    if (l == NULL || previsao == NULL || destino == NULL || maxval == 0U || maxval > 255U ||
        salto < 8U || salto > (SIZE_MAX - 7U) / 7U || !predicao_flags_validas(flags))
        return VOLANTE_ERR_ARGUMENTO;
    uint32_t q, ultimo, grupos = 0U;
    BitstreamErro erro = ler_bits(l, 3U, &q);
    if (erro == BITSTREAM_OK && (flags & VOLANTE_PRED_COMPACTAR_RESIDUO) != 0U) {
        erro = ler_bits(l, 1U, &grupos);
    }
    if (erro == BITSTREAM_OK) erro = ler_comprimento(l, &ultimo, grupos != 0U);
    if (erro == BITSTREAM_ERR_VALOR_INVALIDO) return VOLANTE_ERR_MAPA_NAO_CANONICO;
    if (erro != BITSTREAM_OK) return volante_erro_leitura_bits(erro, VOLANTE_ERR_PAYLOAD_TRUNCADO);
    if ((q >= 6U && !(flags & VOLANTE_PRED_PASSOS_INTERMEDIARIOS)) || ultimo == 0U)
        return VOLANTE_ERR_MAPA_NAO_CANONICO;
    int64_t acumulados[64] = {0};
    for (unsigned int i = 1U; i <= ultimo;) {
        unsigned int faltam = ultimo - i + 1U;
        unsigned int n = grupos ? (faltam < 4U ? faltam : 4U) : 1U;
        uint32_t mascara = 1U;
        if (grupos != 0U || !final_implicito || i != ultimo) {
            erro = ler_bits(l, 1U, &mascara);
        }
        if (erro == BITSTREAM_OK && grupos != 0U && mascara != 0U) {
            erro = ler_bits(l, n, &mascara);
            if (erro == BITSTREAM_OK && mascara == 0U) return VOLANTE_ERR_MAPA_NAO_CANONICO;
        }
        if (erro != BITSTREAM_OK) return volante_erro_leitura_bits(erro, VOLANTE_ERR_PAYLOAD_TRUNCADO);
        for (unsigned int p = n; p > 0U; p--, i++) {
            int32_t coef = 0;
            if ((mascara >> (p - 1U)) & 1U) {
                erro = ler_magnitude(l, &coef);
                if (erro == BITSTREAM_ERR_VALOR_INVALIDO) return VOLANTE_ERR_MAPA_NAO_CANONICO;
                if (erro != BITSTREAM_OK) return volante_erro_leitura_bits(erro, VOLANTE_ERR_PAYLOAD_TRUNCADO);
            }
            coef *= passo_quantizacao(q);
            if (coef < -2048 || coef > 2048 || (i == ultimo && coef == 0)) return VOLANTE_ERR_MAPA_NAO_CANONICO;
            adicionar(acumulados, i, coef);
        }
    }
    for (unsigned int y = 0U; y < 8U; y++) {
        for (unsigned int x = 0U; x < 8U; x++) {
            destino[y * salto + x] = reconstruir_pixel(acumulados[y * 8U + x], previsao[y * 8U + x], maxval);
        }
    }
    return VOLANTE_OK;
}

VolanteErro residual_ler(LeitorBits *l, unsigned int maxval, const uint8_t previsao[64],
                          uint8_t *destino, size_t salto, unsigned int flags) {
    return residual_ler_sintaxe(l, maxval, previsao, destino, salto, flags, false);
}
