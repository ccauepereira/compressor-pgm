#include "ambtc/ambtc.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>

static void demonstrar(const char *nome, const uint8_t entrada[16], int otimizar) {
    BlocoAMBTC4x4 bloco = {0U, 0U, 0U};
    uint8_t reconstrucao[16];
    uint32_t sse = 0U;
    unsigned int soma = 0U;
    if ((otimizar ? ambtc_codificar_bloco_4x4_otimo(entrada, &bloco) :
                    ambtc_codificar_bloco_4x4(entrada, &bloco)) != AMBTC_OK ||
        ambtc_decodificar_bloco_4x4(&bloco, reconstrucao) != AMBTC_OK ||
        ambtc_calcular_sse_bloco_4x4(entrada, &bloco, &sse) != AMBTC_OK) {
        fputs("Falha na API AMBTC\n", stderr);
        return;
    }
    for (unsigned int i = 0; i < 16U; ++i) soma += entrada[i];
    printf("%s\nMatriz original:\n", nome);
    for (unsigned int y = 0; y < 4U; ++y) {
        for (unsigned int x = 0; x < 4U; ++x) printf("%3u%c", entrada[y * 4U + x], x == 3U ? '\n' : ' ');
    }
    printf("soma=%u media=%.2f mapa=0x%04X tom_alto=%u tom_baixo=%u\n",
           soma, (double)soma / 16.0, bloco.mapa, bloco.tom_alto, bloco.tom_baixo);
    puts("Reconstrucao:");
    for (unsigned int y = 0; y < 4U; ++y) {
        for (unsigned int x = 0; x < 4U; ++x) printf("%3u%c", reconstrucao[y * 4U + x], x == 3U ? '\n' : ' ');
    }
    printf("SSE=%u MSE=%.6f PSNR=", sse, (double)sse / 16.0);
    if (sse == 0U) puts("inf dB\n");
    else printf("%.6f dB\n\n", 10.0 * log10(255.0 * 255.0 * 16.0 / sse));
}

int main(void) {
    const uint8_t figura3[16] = {
        121,114,56,47, 37,200,247,255,
        16,0,12,169, 43,5,7,251
    };
    demonstrar("AMBTC basico A1", figura3, 0);
    demonstrar("AMBTC A2 (limiar otimizado)", figura3, 1);
    return 0;
}
