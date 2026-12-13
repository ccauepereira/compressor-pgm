/* Regressão do losango do Agy. Inclui o módulo apenas para inspecionar a fronteira. */
#include "../../src/volante/misto.c"

#include <stdio.h>

static uint32_t melhor_ate(const BlocoMisto *bloco, unsigned int custo) {
    uint32_t menor = UINT32_MAX;
    for (unsigned int i = 0; i < bloco->quantidade; i++) {
        if (bloco->opcoes[i].bits <= custo && bloco->opcoes[i].sse < menor) {
            menor = bloco->opcoes[i].sse;
        }
    }
    return menor;
}

int main(void) {
    uint8_t pixels[64];
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {
            int dx = 2*x - 7, dy = 2*y - 7;
            pixels[8*y + x] = dx*dx + dy*dy <= 22 ? 220U : 20U;
        }
    }
    pixels[0] = 60U;
    int falhas = 0;
    for (unsigned int v = 5; v <= 6; v++) {
        /* V6 literal isola o descarte, sem substituir o losango por uma faixa ou DCT. */
        BlocoMisto bloco = {.versao6 = v == 6U};
        if (gerar_bloco(pixels, 8U, 255U, true, true, &bloco) != VOLANTE_OK) return 1;
        unsigned int limite = v == 5U ? 44U : 35U;
        uint32_t sse = melhor_ate(&bloco, limite);
        printf("V%u teto=%u SSE=%u mapa=%llu detalhado=%llu\n", v, limite, sse,
               (unsigned long long)bloco.v4.sse_interpolado,
               (unsigned long long)bloco.v4.sse_detalhado);
        if (bloco.v4.sse_interpolado <= bloco.v4.sse_detalhado ||
            sse != bloco.v4.sse_interpolado) falhas++;
        free(bloco.opcoes);
    }
    return falhas != 0;
}
