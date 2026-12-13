/* O mapa ternário deve ser produzido a partir dos pixels, não do valor anterior. */
#include "../../src/volante/misto.c"

#include <stdio.h>

int main(void) {
    uint8_t pixels[16];
    for (unsigned int i = 0; i < 16U; i++) pixels[i] = (uint8_t)(20U + (i % 3U) * 100U);
    Quadrante proposta[QUAD_TOTAL] = {0};
    proposta[QUAD_TRES].mapa = 1U;
    proposta[QUAD_QUATRO].mapa = 1U;
    gerar_quantizados(pixels, proposta, 255);
    printf("Mapa ternário = %u, SSE = %u\n", proposta[QUAD_TRES].mapa,
           proposta[QUAD_TRES].sse);
    return proposta[QUAD_TRES].sse != 0U || proposta[QUAD_TRES].mapa >= UINT32_C(43046721);
}
