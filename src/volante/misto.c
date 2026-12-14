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

#include "volante/misto.h"
#include "volante/predicao.h"
#include "volante/residual.h"
#include "volante/volante.h"

#include <stdlib.h>
#include <string.h>

enum {
    QUAD_UNIFORME, QUAD_AMBTC, QUAD_HIBRIDO, QUAD_QUATRO, QUAD_PLANO, QUAD_TRES,
    QUAD_TOTAL
};

/* Os códigos 0, 10, 110, 1110, 11110 e 11111 formam uma árvore completa. */
static const unsigned int tamanho_prefixo[] = {1U, 2U, 3U, 4U, 5U, 5U};
static const unsigned int codigo_prefixo[] = {0U, 2U, 6U, 14U, 30U, 31U};
static const unsigned int bits_mapa[] = {0U, 16U, 8U, 32U, 0U, 26U};
static const unsigned int numero_tons[] = {1U, 2U, 2U, 4U, 3U, 3U};

typedef struct {
    uint8_t tons[4];
    uint32_t mapa;
    uint32_t sse;
} Quadrante;

typedef enum { MISTO_UNIFORME, MISTO_INTERPOLADO, MISTO_COMPLETO,
               MISTO_QUADRANTES, MISTO_PLANO, MISTO_PALETA_16, MISTO_PALETA_64, MISTO_BORDA } ModoMisto;

typedef struct {
    uint32_t sse;
    uint16_t bits;
    uint16_t codigo;
} Alternativa;

#define CUSTO_MAXIMO (3U + 4U * (4U + 4U * 10U + 33U))
#define ESCALA_LAMBDA UINT64_C(4096)
/* Identificador interno. No bitstream o mapa usa o escape da borda. */
#define CODIGO_MAPA_AMBTC 8U

typedef struct {
    VolanteOpcoesMacrobloco v4;
    Quadrante quadrantes[4][QUAD_TOTAL];
    uint8_t custos[4][QUAD_TOTAL];
    uint8_t plano[4];
    BordaVolante borda;
    MapaAmbtc mapa_ambtc;
    unsigned int uso_mapa;
    int16_t coeficientes[2][64];
    uint8_t ancora;
    uint8_t flags;
    bool preditivo;
    bool final_implicito;
    bool ajustar_residuo;
    uint8_t paleta_tons[2][4];
    uint8_t paleta_indices[2][64];
    Alternativa *opcoes;
    unsigned int quantidade;
    unsigned int escolhida;
} BlocoMisto;

static uint32_t erro_quadratico(unsigned int a, unsigned int b) {
    int d = (int)a - (int)b;
    return (uint32_t)(d * d);
}

static int dividir_arredondado(int n, int d) {
    return n < 0 ? -((-n + d / 2) / d) : (n + d / 2) / d;
}

static int limitar(int x, int inferior, int superior) {
    if (x < inferior) return inferior;
    return x > superior ? superior : x;
}

/* Plano centrado: duas inclinações em quartos de tom por pixel.
 * Os três bytes representam centro, inclinação horizontal e vertical. */
static uint8_t pixel_plano(const uint8_t tons[4], int lado, int x, int y, int maxval) {
    int sx = 2 * x + 1 - lado;
    int sy = 2 * y + 1 - lado;
    int numerador = 8 * (int)tons[0] + sx * ((int)tons[1] - 128) +
                   sy * ((int)tons[2] - 128);
    return (uint8_t)limitar(dividir_arredondado(numerador, 8), 0, maxval);
}

static uint32_t erro_plano(const uint8_t *pixels, size_t passo, int lado,
                            int maxval, const uint8_t tons[4]) {
    uint32_t erro = 0U;
    for (int y = 0; y < lado; y++) {
        for (int x = 0; x < lado; x++) {
            erro += erro_quadratico(pixels[(size_t)y * passo + (size_t)x],
                                     pixel_plano(tons, lado, x, y, maxval));
        }
    }
    return erro;
}

static uint32_t ajustar_plano(const uint8_t *pixels, size_t passo, int lado,
                              int maxval, uint8_t tons[4]) {
    int soma = 0, sx = 0, sy = 0, peso = 0;
    for (int y = 0; y < lado; y++) {
        for (int x = 0; x < lado; x++) {
            int p = pixels[(size_t)y * passo + (size_t)x];
            int dx = 2 * x + 1 - lado;
            int dy = 2 * y + 1 - lado;
            soma += p;
            sx += dx * p;
            sy += dy * p;
            peso += dx * dx;
        }
    }
    tons[0] = (uint8_t)dividir_arredondado(soma, lado * lado);
    tons[1] = (uint8_t)(128 + limitar(dividir_arredondado(8 * sx, peso), -128, 127));
    tons[2] = (uint8_t)(128 + limitar(dividir_arredondado(8 * sy, peso), -128, 127));
    uint32_t erro = erro_plano(pixels, passo, lado, maxval, tons);
    for (unsigned int i = 0U; i < 3U && erro != 0U; i++) {
        uint8_t inicial = tons[i], melhor = inicial;
        int superior = i == 0U ? maxval : 255;
        for (int delta = -1; delta <= 1; delta += 2) {
            int tom = (int)inicial + delta;
            if (tom < 0 || tom > superior) continue;
            tons[i] = (uint8_t)tom;
            uint32_t novo = erro_plano(pixels, passo, lado, maxval, tons);
            if (novo >= erro) continue;
            erro = novo;
            melhor = tons[i];
        }
        tons[i] = melhor;
    }
    return erro;
}

/* Âncoras pares no tabuleiro. Nas demais posições, maioria dos vizinhos
 * ortogonais. Em empate o pixel usa a média arredondada dos dois tons. */
static unsigned int grupo_hibrido(uint32_t mapa, unsigned int x, unsigned int y) {
    unsigned int pos = y * 4U + x;
    if ((x + y) % 2U == 0U) return (mapa >> (7U - pos / 2U)) & 1U;
    unsigned int altos = 0U, total = 0U;
    if (x > 0U) { altos += (mapa >> (7U - (pos - 1U) / 2U)) & 1U; total++; }
    if (x < 3U) { altos += (mapa >> (7U - (pos + 1U) / 2U)) & 1U; total++; }
    if (y > 0U) { altos += (mapa >> (7U - (pos - 4U) / 2U)) & 1U; total++; }
    if (y < 3U) { altos += (mapa >> (7U - (pos + 4U) / 2U)) & 1U; total++; }
    if (2U * altos == total) return 2U;
    return 2U * altos > total;
}

static void reconstruir_quadrante(const Quadrante *q, unsigned int tipo,
                                   uint8_t pixels[16], int maxval) {
    uint32_t ternario = q->mapa;
    for (unsigned int i = 0U; i < 16U; i++) {
        switch (tipo) {
            case QUAD_UNIFORME:
                pixels[i] = q->tons[0];
                break;
            case QUAD_AMBTC:
                pixels[i] = q->tons[(q->mapa >> (15U - i)) & 1U];
                break;
            case QUAD_HIBRIDO: {
                unsigned int grupo = grupo_hibrido(q->mapa, i % 4U, i / 4U);
                pixels[i] = grupo == 2U ? (uint8_t)((q->tons[0] + q->tons[1] + 1U) / 2U)
                                       : q->tons[grupo];
                break;
            }
            case QUAD_QUATRO:
                pixels[i] = q->tons[(q->mapa >> (30U - 2U * i)) & 3U];
                break;
            case QUAD_PLANO:
                pixels[i] = pixel_plano(q->tons, 4, (int)(i % 4U), (int)(i / 4U), maxval);
                break;
            case QUAD_TRES:
                pixels[15U - i] = q->tons[ternario % 3U];
                ternario /= 3U;
                break;
        }
    }
}

static void medir_quadrante(const uint8_t pixels[16], Quadrante *q,
                             unsigned int tipo, int maxval) {
    uint8_t reconstruidos[16];
    reconstruir_quadrante(q, tipo, reconstruidos, maxval);
    q->sse = 0U;
    for (unsigned int i = 0U; i < 16U; i++) {
        q->sse += erro_quadratico(pixels[i], reconstruidos[i]);
    }
}

static void gerar_hibrido(const uint8_t pixels[16], const Quadrante *ambtc,
                           Quadrante *melhor, int maxval) {
    Quadrante q = *ambtc;
    melhor->sse = UINT32_MAX;
    /* Uma máscara por limiar distinto das âncoras. Os tons vêm do A2. */
    for (unsigned int corte = 0U; corte < 17U; corte++) {
        if (corte < 16U && ((corte + corte / 4U) % 2U != 0U)) continue;
        q.mapa = 0U;
        for (unsigned int i = 0U; i < 16U; i++) {
            if ((i + i / 4U) % 2U == 0U) {
                q.mapa = (q.mapa << 1U) | (corte < 16U && pixels[i] >= pixels[corte]);
            }
        }
        medir_quadrante(pixels, &q, QUAD_HIBRIDO, maxval);
        if (q.sse < melhor->sse) *melhor = q;
    }
}

static void montar_quantisacao(const uint8_t *pixels, const uint8_t *ordem,
                              unsigned int cortes[5][65], unsigned int k,
                              unsigned int fim, uint8_t tons[4], uint8_t *grupos) {
    for (unsigned int g = k; g > 0U; g--) {
        unsigned int inicio = cortes[g][fim];
        unsigned int soma = 0U;
        for (unsigned int i = inicio; i < fim; i++) {
            soma += pixels[ordem[i]];
            grupos[ordem[i]] = (uint8_t)(g - 1U);
        }
        tons[g - 1U] = (uint8_t)((soma + (fim - inicio) / 2U) / (fim - inicio));
        fim = inicio;
    }
}

/* DP dos grupos contíguos em ordem tonal. Cada grupo usa o inteiro
 * mais próximo da média. Separar amostras iguais também é permitido. */
static void quantizar(const uint8_t *pixels, unsigned int n, uint8_t tons3[4],
                      uint8_t *grupos3, uint8_t tons4[4], uint8_t *grupos4) {
    uint8_t ordem[64];
    uint32_t soma[65] = {0}, quadrados[65] = {0}, erro_intervalo[64][65];
    uint32_t dp[5][65];
    unsigned int cortes[5][65];

    for (unsigned int i = 0U; i < n; i++) {
        unsigned int j = i;
        while (j > 0U && pixels[ordem[j - 1U]] > pixels[i]) {
            ordem[j] = ordem[j - 1U];
            j--;
        }
        ordem[j] = (uint8_t)i;
    }
    for (unsigned int i = 0U; i < n; i++) {
        uint32_t p = pixels[ordem[i]];
        soma[i + 1U] = soma[i] + p;
        quadrados[i + 1U] = quadrados[i] + p * p;
    }
    for (unsigned int i = 0U; i < n; i++) {
        for (unsigned int j = i + 1U; j <= n; j++) {
            uint32_t soma_tons = soma[j] - soma[i];
            uint32_t count = j - i;
            uint32_t tom = (soma_tons + count / 2U) / count;
            erro_intervalo[i][j] = quadrados[j] - quadrados[i] + count * tom * tom - 2U * tom * soma_tons;
        }
    }
    for (unsigned int j = 1U; j <= n; j++) {
        dp[1][j] = erro_intervalo[0][j];
        cortes[1][j] = 0U;
    }
    for (unsigned int k = 2U; k <= 4U; k++) {
        for (unsigned int j = k; j <= n; j++) {
            dp[k][j] = UINT32_MAX;
            for (unsigned int i = k - 1U; i < j; i++) {
                uint32_t erro = dp[k - 1U][i] + erro_intervalo[i][j];
                if (erro >= dp[k][j]) continue;
                dp[k][j] = erro;
                cortes[k][j] = i;
            }
        }
    }
    if (tons3 != NULL) montar_quantisacao(pixels, ordem, cortes, 3U, n, tons3, grupos3);
    montar_quantisacao(pixels, ordem, cortes, 4U, n, tons4, grupos4);
}

static void gerar_quantizados(const uint8_t pixels[16], Quadrante opcoes[QUAD_TOTAL],
                               int maxval) {
    uint8_t grupos3[16], grupos4[16];
    Quadrante *tres = &opcoes[QUAD_TRES], *quatro = &opcoes[QUAD_QUATRO];
    quantizar(pixels, 16U, tres->tons, grupos3, quatro->tons, grupos4);
    tres->mapa = quatro->mapa = 0U;
    for (unsigned int i = 0U; i < 16U; i++) {
        tres->mapa = tres->mapa * 3U + grupos3[i];
        quatro->mapa = quatro->mapa * 4U + grupos4[i];
    }
    medir_quadrante(pixels, tres, QUAD_TRES, maxval);
    medir_quadrante(pixels, quatro, QUAD_QUATRO, maxval);
}

static uint8_t pixel_paleta(const uint8_t tons[4], const uint8_t *indices,
                            bool reduzida, unsigned int x, unsigned int y) {
    if (!reduzida) return tons[indices[y * 8U + x]];
    unsigned int x0 = 3U * x / 7U, y0 = 3U * y / 7U;
    unsigned int dx = 3U * x % 7U, dy = 3U * y % 7U;
    unsigned int x1 = x0 < 3U ? x0 + 1U : x0;
    unsigned int y1 = y0 < 3U ? y0 + 1U : y0;
    unsigned int a = (7U - dx) * tons[indices[4U * y0 + x0]] + dx * tons[indices[4U * y0 + x1]];
    unsigned int b = (7U - dx) * tons[indices[4U * y1 + x0]] + dx * tons[indices[4U * y1 + x1]];
    return (uint8_t)(((7U - dy) * a + dy * b + 24U) / 49U);
}

static uint32_t gerar_paleta(const uint8_t *pixels, size_t passo, bool reduzida,
                              uint8_t tons[4], uint8_t indices[64]) {
    uint8_t amostras[64];
    unsigned int lado = reduzida ? 4U : 8U;
    uint32_t erro = 0U;
    for (unsigned int y = 0U; y < lado; y++) {
        for (unsigned int x = 0U; x < lado; x++) {
            amostras[y * lado + x] = pixels[(reduzida ? (7U * y + 1U) / 3U : y) * passo +
                                             (reduzida ? (7U * x + 1U) / 3U : x)];
        }
    }
    quantizar(amostras, lado * lado, NULL, NULL, tons, indices);
    for (unsigned int y = 0U; y < 8U; y++) {
        for (unsigned int x = 0U; x < 8U; x++) {
            erro += erro_quadratico(pixels[y * passo + x], pixel_paleta(tons, indices, reduzida, x, y));
        }
    }
    return erro;
}

static bool tons_preditivos(const BlocoMisto *bloco) {
    return (bloco->flags & VOLANTE_PRED_TONS) != 0U;
}

static bool mapas_compactos(const BlocoMisto *bloco) {
    return (bloco->flags & VOLANTE_PRED_MAPAS) != 0U;
}

static unsigned int custo_quadrante(const BlocoMisto *bloco, unsigned int q, unsigned int tipo) {
    const Quadrante *quad = &bloco->quadrantes[q][tipo];
    unsigned int mapa = bits_mapa[tipo];
    if (mapa != 0U && tipo != QUAD_TRES) {
        mapa = predicao_custo_mapa(quad->mapa, mapa, mapas_compactos(bloco));
    }
    return tamanho_prefixo[tipo] + mapa +
        predicao_custo_tons(quad->tons, numero_tons[tipo], bloco->ancora,
                           tons_preditivos(bloco), tipo != QUAD_PLANO);
}

static void gerar_quadrante(const uint8_t pixels[16], const BlocoAMBTC4x4 *ambtc,
                             Quadrante opcoes[QUAD_TOTAL], int maxval, bool usar_planos) {
    unsigned int soma = 0U;
    for (unsigned int i = 0U; i < 16U; i++) soma += pixels[i];
    opcoes[QUAD_UNIFORME].tons[0] = (uint8_t)((soma + 8U) / 16U);
    medir_quadrante(pixels, &opcoes[QUAD_UNIFORME], QUAD_UNIFORME, maxval);
    opcoes[QUAD_AMBTC].tons[0] = ambtc->tom_baixo;
    opcoes[QUAD_AMBTC].tons[1] = ambtc->tom_alto;
    opcoes[QUAD_AMBTC].mapa = ambtc->mapa;
    medir_quadrante(pixels, &opcoes[QUAD_AMBTC], QUAD_AMBTC, maxval);
    if (opcoes[QUAD_UNIFORME].sse == 0U) return;
    gerar_hibrido(pixels, &opcoes[QUAD_AMBTC], &opcoes[QUAD_HIBRIDO], maxval);
    if (usar_planos) opcoes[QUAD_PLANO].sse = ajustar_plano(pixels, 4U, 4, maxval,
                                                           opcoes[QUAD_PLANO].tons);
    gerar_quantizados(pixels, opcoes, maxval);
}

static void registrar(Alternativa grade[CUSTO_MAXIMO + 1U], unsigned int bits,
                       uint32_t sse, unsigned int codigo) {
    if (sse < grade[bits].sse) grade[bits] = (Alternativa){sse, (uint16_t)bits, (uint16_t)codigo};
}

static bool dominado(const BlocoMisto *bloco, unsigned int q, unsigned int tipo,
                      unsigned int custo) {
    const Quadrante *opcoes = bloco->quadrantes[q];
    for (unsigned int i = 0U; i < QUAD_TOTAL; i++) {
        if (opcoes[i].sse <= opcoes[tipo].sse && bloco->custos[q][i] < custo) return true;
    }
    return false;
}

static void combinar_quadrantes(const BlocoMisto *bloco, unsigned int q, unsigned int codigo,
                                 unsigned int bits, uint32_t sse,
                                 Alternativa grade[CUSTO_MAXIMO + 1U]) {
    if (q == 4U) {
        registrar(grade, bits, sse, codigo);
        return;
    }
    const Quadrante *opcoes = bloco->quadrantes[q];
    for (unsigned int tipo = 0U; tipo < QUAD_TOTAL; tipo++) {
        if (opcoes[tipo].sse == UINT32_MAX) continue;
        unsigned int custo = bloco->custos[q][tipo];
        if (dominado(bloco, q, tipo, custo)) continue;
        combinar_quadrantes(bloco, q + 1U, codigo | (tipo << (3U * (q + 1U))),
                             bits + custo, sse + opcoes[tipo].sse, grade);
    }
}

static unsigned int custo_tons_bloco(const BlocoMisto *bloco, const uint8_t *t,
                                      unsigned int n, bool ordenados) {
    return predicao_custo_tons(t, n, bloco->ancora, tons_preditivos(bloco), ordenados);
}

static unsigned int custo_binario(const BlocoMisto *bloco, const MacroblocoVolante *mb,
                                  bool reduzido) {
    uint8_t tons[2] = {mb->tom_baixo, mb->tom_alto};
    return 3U + custo_tons_bloco(bloco, tons, 2U, true) +
        predicao_custo_mapa(reduzido ? mb->mapa_reduzido : mb->mapa_completo,
                            reduzido ? 16U : 64U, mapas_compactos(bloco));
}

static void gerar_residuo_base(const uint8_t *pixels, size_t passo, unsigned int maxval,
                               const uint8_t previsao[64], unsigned int prefixo, unsigned int base,
                               BlocoMisto *bloco, Alternativa grade[CUSTO_MAXIMO + 1U]) {
    bool esparso = (bloco->flags & VOLANTE_PRED_ESPARSO) != 0U;
    unsigned int ultimo_criterio = bloco->ajustar_residuo ? 7U : esparso ? 2U : 0U;
    residual_transformar(pixels, passo, previsao, bloco->coeficientes[base]);
    for (unsigned int l = 0U; l <= ultimo_criterio; l++) {
        if (!esparso && (l == 1U || l == 2U)) continue;
        CandidatoResidual opcoes[VOLANTE_RES_PASSOS * VOLANTE_RES_TRUNCAMENTOS];
        size_t n = residual_analisar_sintaxe(
            pixels, passo, previsao, maxval, l, bloco->flags, bloco->final_implicito,
            bloco->coeficientes[base], opcoes);
        for (size_t i = 0U; i < n; i++) {
            CandidatoResidual r = opcoes[i];
            if (r.ultimo == 0U || prefixo + r.bits > CUSTO_MAXIMO) continue;
            unsigned int grupo = VOLANTE_RES_PASSOS * (8U * base + l) + r.passo;
            unsigned int codigo = ((64U * grupo + r.ultimo) << 3U) | MISTO_BORDA;
            registrar(grade, prefixo + r.bits, r.sse, codigo);
        }
    }
}

static void gerar_residuais(const uint8_t *pixels, size_t passo, unsigned int maxval,
                            unsigned int custo_uniforme, BlocoMisto *bloco,
                            Alternativa grade[CUSTO_MAXIMO + 1U]) {
    uint8_t previsao[64];
    bool base_interpolada = (bloco->flags & VOLANTE_PRED_BASE_AMBTC) != 0U;
    unsigned int seletores = (unsigned int)base_interpolada +
                             ((bloco->flags & VOLANTE_PRED_BORDAS) != 0U);
    memset(previsao, bloco->v4.uniforme.tom, sizeof(previsao));
    gerar_residuo_base(pixels, passo, maxval, previsao, custo_uniforme + seletores, 0U, bloco, grade);
    if (base_interpolada && bloco->v4.interpolado_valido &&
        volante_reconstruir_macrobloco(&bloco->v4.interpolado, previsao, 8U) == VOLANTE_OK) {
        unsigned int custo = custo_binario(bloco, &bloco->v4.interpolado, true);
        gerar_residuo_base(pixels, passo, maxval, previsao, custo + seletores, 1U, bloco, grade);
    }
}

static void gerar_mapa_ambtc(const uint8_t *pixels, size_t passo, unsigned int maxval,
                            BlocoMisto *bloco, Alternativa grade[CUSTO_MAXIMO + 1U]) {
    MapaAmbtc *mapa = &bloco->mapa_ambtc;
    if (!predicao_analisar_mapa_ambtc(pixels, passo, mapa)) return;
    unsigned int prefixo = 4U + predicao_custo_mapa_ambtc(mapa, bloco->ancora);
    if ((bloco->uso_mapa & VOLANTE_MAPA_BASE) != 0U)
        registrar(grade, prefixo, mapa->sse, CODIGO_MAPA_AMBTC);
    if ((bloco->uso_mapa & VOLANTE_MAPA_RESIDUO) != 0U && mapa->sse != 0U) {
        uint8_t previsao[64];
        predicao_reconstruir_mapa_ambtc(mapa, previsao, 8U);
        // Neste perfil o segundo vetor residual fica livre, pois a flag 32 está desligada.
        gerar_residuo_base(pixels, passo, maxval, previsao, prefixo, 1U, bloco, grade);
    }
}

static VolanteErro gerar_bloco(const uint8_t *pixels, size_t passo, unsigned int maxval,
                                bool planos, bool paletas, BlocoMisto *bloco) {
    Alternativa grade[CUSTO_MAXIMO + 1U];
    bloco->quantidade = 0U;
    bloco->opcoes = NULL;
    uint32_t melhor = UINT32_MAX;
    VolanteErro erro = volante_gerar_macrobloco_com_mapas(pixels, passo, maxval,
                                                              &bloco->v4, true);
    if (erro != VOLANTE_OK) return erro;
    for (unsigned int i = 0U; i <= CUSTO_MAXIMO; i++) grade[i].sse = UINT32_MAX;
    const VolanteOpcoesMacrobloco *v4 = &bloco->v4;
    unsigned int custo_uniforme = bloco->preditivo ? 3U + custo_tons_bloco(bloco, &v4->uniforme.tom, 1U, true) :
                                                    1U + v4->custo_uniforme;
    registrar(grade, custo_uniforme, (uint32_t)v4->sse_uniforme, MISTO_UNIFORME);
    if (v4->sse_uniforme != 0U) {
        if (v4->interpolado_valido) registrar(grade, bloco->preditivo ? custo_binario(bloco, &v4->interpolado, true) :
                                                                           1U + v4->custo_interpolado,
                                               (uint32_t)v4->sse_interpolado, MISTO_INTERPOLADO);
        if (v4->completo_valido) registrar(grade, bloco->preditivo ? custo_binario(bloco, &v4->completo, false) :
                                                                        1U + v4->custo_completo,
                                            (uint32_t)v4->sse_completo, MISTO_COMPLETO);
        if (planos) {
            uint32_t sse = ajustar_plano(pixels, passo, 8, (int)maxval, bloco->plano);
            unsigned int custo = bloco->preditivo ? 3U + custo_tons_bloco(bloco, bloco->plano, 3U, false) : 26U;
            registrar(grade, custo, sse, MISTO_PLANO);
        }
        if ((bloco->flags & VOLANTE_PRED_BORDAS) != 0U) {
            bloco->borda = predicao_analisar_borda(pixels, passo);
            unsigned int subtipo = (bloco->flags & VOLANTE_PRED_RESIDUAL) != 0U;
            registrar(grade, 16U + subtipo + custo_tons_bloco(bloco, bloco->borda.tom, 2U, false),
                      bloco->borda.sse, MISTO_BORDA);
        }
        if ((bloco->flags & VOLANTE_PRED_RESIDUAL) != 0U) {
            gerar_residuais(pixels, passo, maxval, custo_uniforme, bloco, grade);
        }
        if (paletas) {
            for (unsigned int p = 0U; p < 2U; p++) {
                uint32_t sse = gerar_paleta(pixels, passo, p == 0U,
                                            bloco->paleta_tons[p], bloco->paleta_indices[p]);
                unsigned int n = p == 0U ? 16U : 64U;
                unsigned int custo = 3U + custo_tons_bloco(bloco, bloco->paleta_tons[p], 4U, true) +
                    predicao_custo_indices(bloco->paleta_indices[p], n, mapas_compactos(bloco));
                registrar(grade, custo, sse, MISTO_PALETA_16 + p);
            }
        }
        for (unsigned int q = 0U; q < 4U; q++) {
            uint8_t quad[16];
            for (unsigned int y = 0U; y < 4U; y++) {
                memcpy(quad + 4U * y, pixels + (4U * (q / 2U) + y) * passo +
                        4U * (q % 2U), 4U);
            }
            for (unsigned int t = 0U; t < QUAD_TOTAL; t++) bloco->quadrantes[q][t].sse = UINT32_MAX;
            gerar_quadrante(quad, &v4->detalhado.quadrantes[q], bloco->quadrantes[q], (int)maxval, planos);
            for (unsigned int t = 0U; t < QUAD_TOTAL; t++) {
                if (bloco->quadrantes[q][t].sse != UINT32_MAX)
                    bloco->custos[q][t] = (uint8_t)custo_quadrante(bloco, q, t);
            }
        }
        combinar_quadrantes(bloco, 0U, MISTO_QUADRANTES, bloco->preditivo ? 3U : 2U, 0U, grade);
        if (bloco->uso_mapa != 0U) gerar_mapa_ambtc(pixels, passo, maxval, bloco, grade);
    }
    /* A fronteira conserva só o menor SSE de cada custo e retira dominados. */
    for (unsigned int i = 0U; i <= CUSTO_MAXIMO; i++) {
        if (grade[i].sse >= melhor) continue;
        melhor = grade[i].sse;
        grade[bloco->quantidade++] = grade[i];
    }
    bloco->opcoes = malloc(bloco->quantidade * sizeof(*bloco->opcoes));
    if (bloco->opcoes == NULL) return VOLANTE_ERR_MEMORIA;
    memcpy(bloco->opcoes, grade, bloco->quantidade * sizeof(*bloco->opcoes));
    return VOLANTE_OK;
}

static uint64_t escolher_lambda(BlocoMisto *blocos, size_t n, uint64_t lambda,
                                 uint64_t *sse) {
    uint64_t usados = 0U;
    *sse = 0U;
    for (size_t i = 0U; i < n; i++) {
        BlocoMisto *bloco = &blocos[i];
        uint64_t melhor = UINT64_MAX;
        for (unsigned int j = 0U; j < bloco->quantidade; j++) {
            Alternativa a = bloco->opcoes[j];
            uint64_t valor = ESCALA_LAMBDA * a.sse + lambda * a.bits;
            if (valor >= melhor) continue;
            bloco->escolhida = j;
            melhor = valor;
        }
        Alternativa a = bloco->opcoes[bloco->escolhida];
        usados += a.bits;
        *sse += a.sse;
    }
    return usados;
}

static uint64_t limite_dual(uint64_t sse, uint64_t bits, uint64_t teto, uint64_t lambda) {
    /* Divisão inteira com teto: o ótimo tem SSE inteiro. A expressão abaixo
     * evita valores negativos e mantém a garantia do limite inferior. */
    uint64_t valor = ESCALA_LAMBDA * sse + lambda * bits;
    uint64_t penalidade = lambda * teto;
    if (valor <= penalidade) return 0U;
    return (valor - penalidade + ESCALA_LAMBDA - 1U) / ESCALA_LAMBDA;
}

typedef struct {
    size_t bloco;
    unsigned int escolha;
    uint32_t ganho, custo;
} MelhoriaMista;

static bool precede(MelhoriaMista a, MelhoriaMista b) {
    uint32_t ganho_a = a.ganho * b.custo;
    uint32_t ganho_b = b.ganho * a.custo;
    return ganho_a != ganho_b ? ganho_a > ganho_b : a.bloco < b.bloco;
}

static MelhoriaMista melhor_melhoria(const BlocoMisto *bloco, size_t i, uint64_t folga) {
    MelhoriaMista melhor = {.bloco = i, .custo = 1U};
    Alternativa atual = bloco->opcoes[bloco->escolhida];
    for (unsigned int j = bloco->escolhida + 1U; j < bloco->quantidade; j++) {
        Alternativa a = bloco->opcoes[j];
        MelhoriaMista candidata = {i, j, atual.sse - a.sse, a.bits - atual.bits};
        if (candidata.custo > folga) break;
        if (precede(candidata, melhor)) melhor = candidata;
    }
    return melhor;
}

static void inserir_melhoria(MelhoriaMista *fila, size_t *n, MelhoriaMista item) {
    size_t i = (*n)++;
    while (i > 0U) {
        size_t pai = (i - 1U) / 2U;
        if (!precede(item, fila[pai])) break;
        fila[i] = fila[pai];
        i = pai;
    }
    fila[i] = item;
}

static MelhoriaMista retirar_melhoria(MelhoriaMista *fila, size_t *n) {
    MelhoriaMista topo = fila[0], ultimo = fila[--(*n)];
    size_t i = 0U;
    while (2U * i + 1U < *n) {
        size_t filho = 2U * i + 1U;
        if (filho + 1U < *n && precede(fila[filho + 1U], fila[filho])) filho++;
        if (!precede(fila[filho], ultimo)) break;
        fila[i] = fila[filho];
        i = filho;
    }
    fila[i] = ultimo;
    return topo;
}

static VolanteErro preencher(BlocoMisto *blocos, size_t n, uint64_t teto,
                              uint64_t *bits, uint64_t *sse) {
    if (*bits == teto) return VOLANTE_OK;
    MelhoriaMista *fila = malloc(n * sizeof(*fila));
    if (fila == NULL) return VOLANTE_ERR_MEMORIA;
    size_t tamanho = 0U;
    for (size_t i = 0U; i < n; i++) {
        MelhoriaMista m = melhor_melhoria(&blocos[i], i, teto - *bits);
        if (m.ganho != 0U) inserir_melhoria(fila, &tamanho, m);
    }
    /* Cada bloco tem no máximo uma entrada. Se a folga caiu, uma entrada
     * que não cabe volta à fila apenas se houver uma promoção menor. */
    while (tamanho > 0U && *bits < teto) {
        MelhoriaMista m = retirar_melhoria(fila, &tamanho);
        BlocoMisto *bloco = &blocos[m.bloco];
        if (m.custo <= teto - *bits) {
            bloco->escolhida = m.escolha;
            *bits += m.custo;
            *sse -= m.ganho;
        }
        m = melhor_melhoria(bloco, m.bloco, teto - *bits);
        if (m.ganho != 0U) inserir_melhoria(fila, &tamanho, m);
    }
    free(fila);
    return VOLANTE_OK;
}

static VolanteErro selecionar(BlocoMisto *blocos, size_t n, uint64_t teto, VolanteMedidaMista *medida) {
    uint64_t sse;
    uint64_t bits = escolher_lambda(blocos, n, 0U, &sse);
    uint64_t limite = sse;
    if (bits > teto) {
        uint64_t baixo = 0U, alto = ESCALA_LAMBDA * (64U * 255U * 255U + 1U);
        limite = 0U;
        while (alto - baixo > 1U) {
            uint64_t meio = baixo + (alto - baixo) / 2U;
            bits = escolher_lambda(blocos, n, meio, &sse);
            uint64_t dual = limite_dual(sse, bits, teto, meio);
            if (dual > limite) limite = dual;
            if (bits > teto) baixo = meio;
            else alto = meio;
        }
        bits = escolher_lambda(blocos, n, alto, &sse);
        uint64_t dual = limite_dual(sse, bits, teto, alto);
        if (dual > limite) limite = dual;
    }
    if (bits > teto) return VOLANTE_ERR_ORCAMENTO;
    VolanteErro erro = preencher(blocos, n, teto, &bits, &sse);
    if (erro != VOLANTE_OK) return erro;
    *medida = (VolanteMedidaMista){bits, sse, limite};
    return VOLANTE_OK;
}

static BitstreamErro escrever_tons(EscritorBits *escritor, const uint8_t *tons, unsigned int n) {
    for (unsigned int i = 0U; i < n; i++) {
        BitstreamErro erro = escrever_byte(escritor, tons[i]);
        if (erro != BITSTREAM_OK) return erro;
    }
    return BITSTREAM_OK;
}

static VolanteErro escrever_misto(EscritorBits *escritor, const BlocoMisto *bloco,
                                   unsigned int maxval) {
    unsigned int codigo = bloco->opcoes[bloco->escolhida].codigo;
    unsigned int modo = codigo & 7U;
    BitstreamErro erro;
    if (modo <= MISTO_COMPLETO) {
        const MacroblocoVolante *v4[] = {&bloco->v4.uniforme, &bloco->v4.interpolado,
                                        &bloco->v4.completo};
        erro = escrever_bits(escritor, 0U, 1U);
        if (erro != BITSTREAM_OK) return volante_erro_escrita_bits(erro);
        return volante_escrever_macrobloco(escritor, v4[modo], maxval);
    }
    if (modo >= MISTO_PALETA_16) {
        unsigned int p = modo - MISTO_PALETA_16;
        unsigned int n = p == 0U ? 16U : 64U;
        erro = escrever_bits(escritor, 2U + p, 3U); /* 010 ou 011 */
        if (erro == BITSTREAM_OK) erro = escrever_tons(escritor, bloco->paleta_tons[p], 4U);
        for (unsigned int i = 0U; erro == BITSTREAM_OK && i < n; i++) {
            erro = escrever_bits(escritor, bloco->paleta_indices[p][i], 2U);
        }
        return volante_erro_escrita_bits(erro);
    }
    erro = escrever_bits(escritor, modo == MISTO_PLANO ? 3U : 2U, 2U);
    if (erro != BITSTREAM_OK) return volante_erro_escrita_bits(erro);
    if (modo == MISTO_PLANO) return volante_erro_escrita_bits(escrever_tons(escritor, bloco->plano, 3U));
    for (unsigned int q = 0U; q < 4U; q++) {
        unsigned int tipo = (codigo >> (3U * (q + 1U))) & 7U;
        const Quadrante *quad = &bloco->quadrantes[q][tipo];
        erro = escrever_bits(escritor, codigo_prefixo[tipo], tamanho_prefixo[tipo]);
        if (erro == BITSTREAM_OK) erro = escrever_tons(escritor, quad->tons, numero_tons[tipo]);
        if (erro == BITSTREAM_OK && bits_mapa[tipo] != 0U) {
            erro = escrever_bits(escritor, quad->mapa, bits_mapa[tipo]);
        }
        if (erro != BITSTREAM_OK) return volante_erro_escrita_bits(erro);
    }
    return VOLANTE_OK;
}

static BitstreamErro escrever_binario_pred(EscritorBits *e, const BlocoMisto *bloco,
                                             bool reduzido) {
    const MacroblocoVolante *mb = reduzido ? &bloco->v4.interpolado : &bloco->v4.completo;
    uint8_t tons[2] = {mb->tom_baixo, mb->tom_alto};
    BitstreamErro erro = predicao_escrever_tons(e, tons, 2U, bloco->ancora,
                                                tons_preditivos(bloco), true);
    if (erro != BITSTREAM_OK) return erro;
    return predicao_escrever_mapa(e, reduzido ? mb->mapa_reduzido : mb->mapa_completo,
                                 reduzido ? 16U : 64U, mapas_compactos(bloco));
}

static BitstreamErro escrever_predicao(EscritorBits *e, const BlocoMisto *bloco) {
    unsigned int codigo = bloco->opcoes[bloco->escolhida].codigo;
    bool mapa_sem_residuo = codigo == CODIGO_MAPA_AMBTC;
    unsigned int modo = mapa_sem_residuo ? MISTO_BORDA : codigo & 7U;
    bool pred = tons_preditivos(bloco), mapas = mapas_compactos(bloco);
    uint8_t ancora = bloco->ancora;
    BitstreamErro erro = escrever_bits(e, modo, 3U);
    if (erro != BITSTREAM_OK) return erro;
    if (modo == MISTO_UNIFORME) {
        return predicao_escrever_tons(e, &bloco->v4.uniforme.tom, 1U, ancora, pred, true);
    }
    if (modo == MISTO_INTERPOLADO || modo == MISTO_COMPLETO) {
        return escrever_binario_pred(e, bloco, modo == MISTO_INTERPOLADO);
    }
    if (modo == MISTO_PLANO) {
        return predicao_escrever_tons(e, bloco->plano, 3U, ancora, pred, false);
    }
    if (modo == MISTO_BORDA) {
        unsigned int parametros = codigo >> 3U;
        bool residual = parametros != 0U && !mapa_sem_residuo;
        unsigned int grupo = parametros / 64U;
        unsigned int base = grupo / (8U * VOLANTE_RES_PASSOS);
        bool mapa_compacto = mapa_sem_residuo || (bloco->uso_mapa != 0U && base != 0U);
        if (bloco->flags & VOLANTE_PRED_BORDAS && bloco->flags & VOLANTE_PRED_RESIDUAL) {
            erro = escrever_bits(e, residual && !mapa_compacto, 1U);
            if (erro != BITSTREAM_OK) return erro;
        }
        if (mapa_compacto) {
            erro = predicao_escrever_mapa_ambtc(e, &bloco->mapa_ambtc, ancora, residual);
            if (!residual) return erro;
        } else {
            if (!residual) return predicao_escrever_borda(e, &bloco->borda, ancora, pred);
            if ((bloco->flags & VOLANTE_PRED_BASE_AMBTC) != 0U) {
                erro = escrever_bits(e, base, 1U);
                if (erro != BITSTREAM_OK) return erro;
            }
            if (base != 0U) erro = escrever_binario_pred(e, bloco, true);
            else erro = predicao_escrever_tons(e, &bloco->v4.uniforme.tom, 1U, ancora, pred, true);
        }
        if (erro != BITSTREAM_OK) return erro;
        return residual_escrever_sintaxe(
            e, bloco->coeficientes[base], grupo % VOLANTE_RES_PASSOS, parametros % 64U,
            (grupo / VOLANTE_RES_PASSOS) % 8U, bloco->flags, bloco->final_implicito);
    }
    if (modo == MISTO_PALETA_16 || modo == MISTO_PALETA_64) {
        unsigned int p = modo - MISTO_PALETA_16;
        erro = predicao_escrever_tons(e, bloco->paleta_tons[p], 4U, ancora, pred, true);
        if (erro != BITSTREAM_OK) return erro;
        return predicao_escrever_indices(e, bloco->paleta_indices[p], p == 0U ? 16U : 64U, mapas);
    }
    for (unsigned int q = 0U; q < 4U; q++) {
        unsigned int tipo = (codigo >> (3U * (q + 1U))) & 7U;
        const Quadrante *quad = &bloco->quadrantes[q][tipo];
        erro = escrever_bits(e, codigo_prefixo[tipo], tamanho_prefixo[tipo]);
        if (erro == BITSTREAM_OK) {
            erro = predicao_escrever_tons(e, quad->tons, numero_tons[tipo], ancora, pred,
                                          tipo != QUAD_PLANO);
        }
        if (erro == BITSTREAM_OK && bits_mapa[tipo] != 0U) {
            erro = predicao_escrever_mapa(e, quad->mapa, bits_mapa[tipo], mapas && tipo != QUAD_TRES);
        }
        if (erro != BITSTREAM_OK) return erro;
    }
    return BITSTREAM_OK;
}

static void calcular_ancoras(const struct pgm *imagem, uint8_t ancoras[VOLANTE_PRED_MAX_ANCORAS]) {
    size_t lado = (size_t)imagem->c, grade = lado / VOLANTE_PRED_LADO;
    for (size_t y = 0U; y < grade; y++) {
        for (size_t x = 0U; x < grade; x++) {
            unsigned int soma = 0U;
            for (size_t dy = 0U; dy < VOLANTE_PRED_LADO; dy++) {
                for (size_t dx = 0U; dx < VOLANTE_PRED_LADO; dx++) {
                    soma += imagem->pData[(y * VOLANTE_PRED_LADO + dy) * lado +
                                           x * VOLANTE_PRED_LADO + dx];
                }
            }
            ancoras[y * grade + x] = (uint8_t)((soma + 512U) / 1024U);
        }
    }
}

static VolanteErro codificar(const struct pgm *imagem, FILE *saida, bool usar_planos,
                              bool usar_paletas, unsigned int versao, unsigned int flags, bool ajustar_residuo,
                              unsigned int uso_mapa, VolanteMedidaMista *medida) {
    VolanteMedidaMista resultado;
    OrcamentoVolante orcamento;
    EscritorBits escritor;
    CabecalhoVolante cabecalho;
    VolanteErro erro;
    BlocoMisto *blocos;
    size_t lado, n, grade;
    uint8_t ancoras[VOLANTE_PRED_MAX_ANCORAS] = {0};
    uint64_t bits_fixos;
    bool preditivo = versao != VOLANTE_VERSAO_MISTA;

    if (imagem == NULL || imagem->pData == NULL || saida == NULL ||
        !pgm_dimensoes_trabalho(imagem)) return VOLANTE_ERR_ARGUMENTO;
    if (imagem->mv < 1 || imagem->mv > 255) return VOLANTE_ERR_MAXVAL;
    lado = (size_t)imagem->c;
    erro = volante_calcular_orcamento(lado, imagem->mv != 255, &orcamento);
    if (erro != VOLANTE_OK) return erro;
    grade = lado / VOLANTE_PRED_LADO;
    bits_fixos = orcamento.bits_cabecalho + (preditivo ? 8U : 0U);
    if ((flags & VOLANTE_PRED_TONS) != 0U) {
        calcular_ancoras(imagem, ancoras);
        bits_fixos += 8U * grade * grade;
    }
    cabecalho = (CabecalhoVolante){versao,
                                   lado, 8U, (unsigned int)imagem->mv,
                                   imagem->mv != 255};
    n = (size_t)orcamento.quantidade_macroblocos;
    blocos = calloc(n, sizeof(*blocos));
    if (blocos == NULL) return VOLANTE_ERR_MEMORIA;

    for (size_t i = 0U; i < n; i++) {
        size_t y = (i / (lado / 8U)) * 8U, x = (i % (lado / 8U)) * 8U;
        blocos[i].preditivo = preditivo;
        blocos[i].final_implicito = versao >= VOLANTE_VERSAO_FINAL_IMPLICITO;
        blocos[i].uso_mapa = uso_mapa;
        blocos[i].ajustar_residuo = ajustar_residuo;
        blocos[i].flags = (uint8_t)flags;
        blocos[i].ancora = ancoras[(y / VOLANTE_PRED_LADO) * grade + x / VOLANTE_PRED_LADO];
        erro = gerar_bloco(imagem->pData + y * lado + x, lado, cabecalho.maxval,
                           usar_planos, usar_paletas, &blocos[i]);
        if (erro != VOLANTE_OK) goto liberar;
    }
    erro = selecionar(blocos, n, orcamento.limite_bits - bits_fixos, &resultado);
    if (erro != VOLANTE_OK) goto liberar;
    resultado.bits += bits_fixos;
    erro = volante_erro_escrita_bits(iniciar_escritor(&escritor, saida));
    if (erro == VOLANTE_OK) erro = volante_escrever_cabecalho(&escritor, &cabecalho);
    if (erro == VOLANTE_OK && preditivo) {
        erro = volante_erro_escrita_bits(escrever_byte(&escritor, (uint8_t)flags));
        if (erro == VOLANTE_OK && (flags & VOLANTE_PRED_TONS) != 0U) {
            erro = volante_erro_escrita_bits(escrever_tons(&escritor, ancoras, (unsigned int)(grade * grade)));
        }
    }
    for (size_t i = 0U; erro == VOLANTE_OK && i < n; i++) {
        erro = preditivo ? volante_erro_escrita_bits(escrever_predicao(&escritor, &blocos[i])) :
                         escrever_misto(&escritor, &blocos[i], cabecalho.maxval);
    }
    if (erro == VOLANTE_OK) erro = volante_erro_escrita_bits(finalizar_escritor(&escritor));
    if (erro == VOLANTE_OK &&
        (escritor.bits_escritos != resultado.bits ||
         escritor.bytes_escritos != (resultado.bits + 7U) / 8U ||
         escritor.bytes_escritos > orcamento.limite_bytes)) erro = VOLANTE_ERR_INTERNO;
    if (erro == VOLANTE_OK && fflush(saida) != 0) erro = VOLANTE_ERR_IO;
    if (erro == VOLANTE_OK && medida != NULL) *medida = resultado;

liberar:
    for (size_t i = 0U; i < n; i++) free(blocos[i].opcoes);
    free(blocos);
    return erro;
}

VolanteErro volante_codificar_misto(const struct pgm *imagem, FILE *saida,
                                    bool usar_planos, bool usar_paletas, VolanteMedidaMista *medida) {
    return codificar(imagem, saida, usar_planos, usar_paletas,
                     VOLANTE_VERSAO_MISTA, 0U, false, 0U, medida);
}

VolanteErro volante_codificar_preditivo(const struct pgm *imagem, FILE *saida,
                                        unsigned int flags, VolanteMedidaMista *medida) {
    return volante_codificar_preditivo_ajustado(imagem, saida, flags, false, medida);
}

VolanteErro volante_codificar_preditivo_ajustado(const struct pgm *imagem, FILE *saida,
                                                unsigned int flags, bool ajustar_residuo,
                                                VolanteMedidaMista *medida) {
    return volante_codificar_preditivo_experimental(imagem, saida, flags, ajustar_residuo,
                                                    false, medida);
}

VolanteErro volante_codificar_preditivo_experimental(
    const struct pgm *imagem, FILE *saida, unsigned int flags, bool ajustar_residuo,
    bool final_implicito, VolanteMedidaMista *medida) {
    if (!predicao_flags_validas(flags) ||
        ((ajustar_residuo || final_implicito) && (flags & VOLANTE_PRED_RESIDUAL) == 0U))
        return VOLANTE_ERR_ARGUMENTO;
    unsigned int versao = final_implicito ? VOLANTE_VERSAO_FINAL_IMPLICITO : VOLANTE_VERSAO_PREDITIVA;
    return codificar(imagem, saida, true, true, versao, flags, ajustar_residuo, 0U, medida);
}

VolanteErro volante_codificar_mapa_ambtc(const struct pgm *imagem, FILE *saida,
                                         VolanteUsoMapa uso, bool ajustar_residuo,
                                         VolanteMedidaMista *medida) {
    if (uso != VOLANTE_MAPA_BASE && uso != VOLANTE_MAPA_RESIDUO && uso != VOLANTE_MAPA_AMBOS)
        return VOLANTE_ERR_ARGUMENTO;
    return codificar(imagem, saida, true, true, VOLANTE_VERSAO_MAPA_AMBTC, VOLANTE_FLAGS_MAPA_AMBTC,
                     ajustar_residuo, (unsigned int)uso, medida);
}

static VolanteErro ler_tons(LeitorBits *leitor, uint8_t *tons, unsigned int n,
                             unsigned int maxval, bool plano) {
    for (unsigned int i = 0U; i < n; i++) {
        BitstreamErro erro = ler_byte(leitor, &tons[i]);
        if (erro != BITSTREAM_OK) return volante_erro_leitura_bits(erro, VOLANTE_ERR_PAYLOAD_TRUNCADO);
        if ((!plano || i == 0U) && tons[i] > maxval) return VOLANTE_ERR_TOM_FORA_FAIXA;
        if (!plano && i > 0U && tons[i] < tons[i - 1U]) return VOLANTE_ERR_MAPA_NAO_CANONICO;
    }
    return VOLANTE_OK;
}

static VolanteErro ler_quadrante(LeitorBits *leitor, unsigned int maxval, uint8_t pixels[16],
                                  unsigned int flags, uint8_t ancora) {
    Quadrante q = {0};
    unsigned int tipo = 0U;
    uint32_t bit;
    for (; tipo < QUAD_TOTAL - 1U; tipo++) {
        BitstreamErro erro = ler_bits(leitor, 1U, &bit);
        if (erro != BITSTREAM_OK) return volante_erro_leitura_bits(erro, VOLANTE_ERR_PAYLOAD_TRUNCADO);
        if (bit == 0U) break;
    }
    VolanteErro erro = predicao_ler_tons(leitor, q.tons, numero_tons[tipo], ancora,
                                         (flags & VOLANTE_PRED_TONS) != 0U, tipo != QUAD_PLANO,
                                         maxval, tipo == QUAD_PLANO);
    if (erro != VOLANTE_OK) return erro;
    if (bits_mapa[tipo] != 0U) {
        uint64_t mapa;
        BitstreamErro bs = predicao_ler_mapa(leitor, &mapa, bits_mapa[tipo],
                                             (flags & VOLANTE_PRED_MAPAS) != 0U && tipo != QUAD_TRES);
        q.mapa = (uint32_t)mapa;
        if (bs != BITSTREAM_OK) return volante_erro_leitura_bits(bs, VOLANTE_ERR_PAYLOAD_TRUNCADO);
        if (tipo == QUAD_TRES && q.mapa >= UINT32_C(43046721)) return VOLANTE_ERR_MAPA_NAO_CANONICO;
    }
    reconstruir_quadrante(&q, tipo, pixels, (int)maxval);
    return VOLANTE_OK;
}

static VolanteErro ler_paleta(LeitorBits *leitor, unsigned int maxval,
                              uint8_t *destino, size_t passo) {
    uint8_t tons[4], indices[64];
    uint32_t completa;
    BitstreamErro bs = ler_bits(leitor, 1U, &completa);
    if (bs != BITSTREAM_OK) return volante_erro_leitura_bits(bs, VOLANTE_ERR_PAYLOAD_TRUNCADO);
    VolanteErro erro = ler_tons(leitor, tons, 4U, maxval, false);
    if (erro != VOLANTE_OK) return erro;
    unsigned int n = completa ? 64U : 16U;
    for (unsigned int i = 0U; i < n; i++) {
        uint32_t indice;
        bs = ler_bits(leitor, 2U, &indice);
        if (bs != BITSTREAM_OK) return volante_erro_leitura_bits(bs, VOLANTE_ERR_PAYLOAD_TRUNCADO);
        indices[i] = (uint8_t)indice;
    }
    for (unsigned int y = 0U; y < 8U; y++) {
        for (unsigned int x = 0U; x < 8U; x++) {
            destino[y * passo + x] = pixel_paleta(tons, indices, !completa, x, y);
        }
    }
    return VOLANTE_OK;
}

static bool argumentos_leitura_validos(const LeitorBits *leitor, unsigned int maxval,
                                      const uint8_t *destino, size_t passo) {
    return leitor != NULL && destino != NULL && maxval >= 1U && maxval <= 255U &&
           passo >= 8U && passo <= (SIZE_MAX - 7U) / 7U;
}

VolanteErro volante_ler_misto(LeitorBits *leitor, unsigned int maxval,
                             uint8_t *destino, size_t passo_linha) {
    if (!argumentos_leitura_validos(leitor, maxval, destino, passo_linha))
        return VOLANTE_ERR_ARGUMENTO;
    uint32_t prefixo;
    BitstreamErro bs = ler_bits(leitor, 2U, &prefixo);
    if (bs != BITSTREAM_OK) return volante_erro_leitura_bits(bs, VOLANTE_ERR_PAYLOAD_TRUNCADO);
    if (prefixo == 0U) {
        MacroblocoVolante bloco;
        VolanteErro erro = volante_ler_macrobloco_sem_detalhado(leitor, maxval, &bloco);
        if (erro != VOLANTE_OK) return erro;
        return volante_reconstruir_macrobloco(&bloco, destino, passo_linha);
    }
    if (prefixo == 1U) return ler_paleta(leitor, maxval, destino, passo_linha);
    if (prefixo == 3U) {
        uint8_t tons[4];
        VolanteErro erro = ler_tons(leitor, tons, 3U, maxval, true);
        if (erro != VOLANTE_OK) return erro;
        for (unsigned int y = 0U; y < 8U; y++) {
            for (unsigned int x = 0U; x < 8U; x++) {
                destino[y * passo_linha + x] = pixel_plano(tons, 8, (int)x, (int)y, (int)maxval);
            }
        }
        return VOLANTE_OK;
    }
    for (unsigned int q = 0U; q < 4U; q++) {
        uint8_t pixels[16];
        VolanteErro erro = ler_quadrante(leitor, maxval, pixels, 0U, 0U);
        if (erro != VOLANTE_OK) return erro;
        for (unsigned int y = 0U; y < 4U; y++) {
            memcpy(destino + (4U * (q / 2U) + y) * passo_linha + 4U * (q % 2U), pixels + 4U * y, 4U);
        }
    }
    return VOLANTE_OK;
}

static VolanteErro ler_binario_pred(LeitorBits *l, unsigned int maxval, unsigned int flags,
                                    uint8_t ancora, bool reduzido, uint8_t *destino, size_t passo) {
    uint8_t tons[2];
    VolanteErro erro = predicao_ler_tons(l, tons, 2U, ancora,
        (flags & VOLANTE_PRED_TONS) != 0U, true, maxval, false);
    if (erro != VOLANTE_OK) return erro;
    uint64_t mapa;
    BitstreamErro bs = predicao_ler_mapa(l, &mapa, reduzido ? 16U : 64U,
                                          (flags & VOLANTE_PRED_MAPAS) != 0U);
    if (bs != BITSTREAM_OK) return volante_erro_leitura_bits(bs, VOLANTE_ERR_PAYLOAD_TRUNCADO);
    if (tons[0] == tons[1] || mapa == 0U || mapa == (reduzido ? UINT16_MAX : UINT64_MAX)) {
        return VOLANTE_ERR_MAPA_NAO_CANONICO;
    }
    MacroblocoVolante bloco = {
        .modo = reduzido ? VOLANTE_INTERPOLADO : VOLANTE_COMPLETO,
        .tom_baixo = tons[0], .tom_alto = tons[1], .mapa_reduzido = (uint16_t)mapa,
        .mapa_completo = mapa
    };
    return volante_reconstruir_macrobloco(&bloco, destino, passo);
}

VolanteErro volante_ler_preditivo(LeitorBits *l, unsigned int maxval, unsigned int flags,
                                  uint8_t ancora, uint8_t *destino, size_t passo) {
    return volante_ler_preditivo_sintaxe(l, maxval, flags, false, ancora, destino, passo);
}

VolanteErro volante_ler_preditivo_sintaxe(
    LeitorBits *l, unsigned int maxval, unsigned int flags, bool final_implicito,
    uint8_t ancora, uint8_t *destino, size_t passo) {
    unsigned int versao = final_implicito ? VOLANTE_VERSAO_FINAL_IMPLICITO : VOLANTE_VERSAO_PREDITIVA;
    return volante_ler_preditivo_versao(l, maxval, flags, versao, ancora, destino, passo);
}

VolanteErro volante_ler_preditivo_versao(
    LeitorBits *l, unsigned int maxval, unsigned int flags, unsigned int versao,
    uint8_t ancora, uint8_t *destino, size_t passo) {
    bool final_implicito = versao >= VOLANTE_VERSAO_FINAL_IMPLICITO;
    if (!argumentos_leitura_validos(l, maxval, destino, passo) ||
        !predicao_flags_validas(flags) || (flags & VOLANTE_PRED_TONS && ancora > maxval))
        return VOLANTE_ERR_ARGUMENTO;
    uint32_t modo;
    BitstreamErro bs = ler_bits(l, 3U, &modo);
    if (bs != BITSTREAM_OK) return volante_erro_leitura_bits(bs, VOLANTE_ERR_PAYLOAD_TRUNCADO);
    bool pred = (flags & VOLANTE_PRED_TONS) != 0U, mapas = (flags & VOLANTE_PRED_MAPAS) != 0U;
    uint8_t t[4];
    VolanteErro erro;
    if (modo == MISTO_BORDA) {
        uint32_t residual = (flags & VOLANTE_PRED_RESIDUAL) != 0U;
        bool borda = (flags & VOLANTE_PRED_BORDAS) != 0U;
        if (borda && residual != 0U) {
            bs = ler_bits(l, 1U, &residual);
            if (bs != BITSTREAM_OK) return volante_erro_leitura_bits(bs, VOLANTE_ERR_PAYLOAD_TRUNCADO);
        }
        if (residual == 0U) {
            if (!borda) return VOLANTE_ERR_MAPA_NAO_CANONICO;
            if (versao != VOLANTE_VERSAO_MAPA_AMBTC)
                return predicao_ler_borda(l, maxval, ancora, pred, destino, passo);
            bool mapa_residual;
            erro = predicao_ler_borda_mapa(l, maxval, ancora, destino, passo, &mapa_residual);
            if (erro != VOLANTE_OK || !mapa_residual) return erro;
            uint8_t previsao[64];
            for (size_t y = 0U; y < 8U; y++) memcpy(previsao + y * 8U, destino + y * passo, 8U);
            return residual_ler_sintaxe(l, maxval, previsao, destino, passo, flags, true);
        }
        uint32_t base = 0U;
        uint8_t previsao[64];
        if ((flags & VOLANTE_PRED_BASE_AMBTC) != 0U) {
            bs = ler_bits(l, 1U, &base);
            if (bs != BITSTREAM_OK) return volante_erro_leitura_bits(bs, VOLANTE_ERR_PAYLOAD_TRUNCADO);
        }
        if (base != 0U) erro = ler_binario_pred(l, maxval, flags, ancora, true, previsao, 8U);
        else {
            erro = predicao_ler_tons(l, t, 1U, ancora, pred, true, maxval, false);
            if (erro == VOLANTE_OK) memset(previsao, t[0], sizeof(previsao));
        }
        if (erro != VOLANTE_OK) return erro;
        return residual_ler_sintaxe(l, maxval, previsao, destino, passo, flags, final_implicito);
    }
    if (modo == MISTO_QUADRANTES) {
        for (unsigned int q = 0U; q < 4U; q++) {
            uint8_t pixels[16];
            erro = ler_quadrante(l, maxval, pixels, flags, ancora);
            if (erro != VOLANTE_OK) return erro;
            for (unsigned int y = 0U; y < 4U; y++) {
                memcpy(destino + (4U * (q / 2U) + y) * passo + 4U * (q % 2U), pixels + 4U * y, 4U);
            }
        }
        return VOLANTE_OK;
    }
    if (modo == MISTO_PLANO) {
        erro = predicao_ler_tons(l, t, 3U, ancora, pred, false, maxval, true);
        if (erro != VOLANTE_OK) return erro;
        for (unsigned int y = 0U; y < 8U; y++)
            for (unsigned int x = 0U; x < 8U; x++)
                destino[y * passo + x] = pixel_plano(t, 8, (int)x, (int)y, (int)maxval);
        return VOLANTE_OK;
    }
    if (modo >= MISTO_PALETA_16) {
        bool reduzida = modo == MISTO_PALETA_16;
        uint8_t indices[64];
        erro = predicao_ler_tons(l, t, 4U, ancora, pred, true, maxval, false);
        if (erro != VOLANTE_OK) return erro;
        bs = predicao_ler_indices(l, indices, reduzida ? 16U : 64U, mapas);
        if (bs != BITSTREAM_OK) return volante_erro_leitura_bits(bs, VOLANTE_ERR_PAYLOAD_TRUNCADO);
        for (unsigned int y = 0U; y < 8U; y++)
            for (unsigned int x = 0U; x < 8U; x++)
                destino[y * passo + x] = pixel_paleta(t, indices, reduzida, x, y);
        return VOLANTE_OK;
    }
    if (modo != MISTO_UNIFORME) {
        return ler_binario_pred(l, maxval, flags, ancora, modo == MISTO_INTERPOLADO, destino, passo);
    }
    erro = predicao_ler_tons(l, t, 1U, ancora, pred, true, maxval, false);
    if (erro != VOLANTE_OK) return erro;
    MacroblocoVolante bloco = {.modo = VOLANTE_UM_TOM, .tom = t[0]};
    return volante_reconstruir_macrobloco(&bloco, destino, passo);
}
