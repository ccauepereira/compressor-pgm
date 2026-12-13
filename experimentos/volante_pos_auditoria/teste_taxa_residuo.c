/* Oráculo escalar por enumeração integral para a geração de candidatos. */
#include "../../src/volante/residual.c"

#include <stdio.h>

static unsigned int bits_por_magnitude(unsigned int n) {
    if (n == 0U) return 1U;
    unsigned int largura = 0U;
    for (unsigned int valor = n; valor > 0U; valor /= 2U) largura++;
    return 1U + 2U * largura;
}

static unsigned int objetivo(int coef, unsigned int q, int passo, unsigned int peso) {
    int erro = coef - (int)q * passo;
    return (unsigned int)(4 * erro * erro) + peso * bits_por_magnitude(q);
}

int main(void) {
    unsigned int verificacoes = 0U;
    for (unsigned int passo = 0U; passo < VOLANTE_RES_PASSOS; passo++) {
        int divisor = passo_quantizacao(passo);
        for (unsigned int criterio = 3U; criterio <= 7U; criterio++) {
            unsigned int peso = (unsigned int)(divisor * divisor) << (criterio - 3U);
            for (int coef = 0; coef <= 2048; coef += 7) {
                unsigned int esperado = 0U;
                for (unsigned int q = 1U; q <= (unsigned int)(coef / divisor + 2); q++) {
                    if (objetivo(coef, q, divisor, peso) < objetivo(coef, esperado, divisor, peso)) {
                        esperado = q;
                    }
                }
                int32_t observado = quantizar_coef((int16_t)coef, divisor, criterio);
                int32_t negativo = quantizar_coef((int16_t)-coef, divisor, criterio);
                if (objetivo(coef, (unsigned int)observado, divisor, peso) !=
                    objetivo(coef, esperado, divisor, peso) || negativo != -observado) {
                    fprintf(stderr, "coef=%d passo=%d criterio=%u observado=%d esperado=%u\n",
                            coef, divisor, criterio, (int)observado, esperado);
                    return 1;
                }
                verificacoes++;
            }
        }
    }
    printf("Oráculo escalar: %u casos dos dois sinais, todas as soluções ótimas\n", verificacoes);
    return 0;
}
