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
    if (proposta[QUAD_TRES].sse != 0U || proposta[QUAD_TRES].mapa >= UINT32_C(43046721))
        return 1;
    BlocoMisto bloco;
    uint8_t macro[64] = {0};
    memset(&bloco, 0x5A, sizeof(bloco));
    bloco.versao6 = true;
    bloco.ajustar_residuo = false;
    bloco.flags = 31U;
    bloco.ancora = 0U;
    if (gerar_bloco(macro, 8U, 255U, true, true, &bloco) != VOLANTE_OK) return 1;
    int falhou = bloco.quantidade != 1U || bloco.opcoes[0].sse != 0U;
    free(bloco.opcoes);
    return falhou;
}
