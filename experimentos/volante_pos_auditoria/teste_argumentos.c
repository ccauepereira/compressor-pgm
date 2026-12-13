/* Chamadas diretas de biblioteca, sem depender de arquivos malformados. */
#include "volante/misto.h"
#include "volante/predicao.h"
#include "volante/residual.h"

#include <stdio.h>
#include <string.h>

int main(void) {
    FILE *f = tmpfile();
    if (f == NULL) return 1;
    /* 11 + centro 0, inclinações 128. No V6, 100 + os mesmos campos. */
    const unsigned char v5[] = {0xC0, 0x20, 0x20, 0};
    const unsigned char v6[] = {0x80, 0x10, 0x10, 0};
    int falhas = 0;
    for (unsigned int v = 5U; v <= 6U; v++) {
        const unsigned char *dados = v == 5U ? v5 : v6;
        rewind(f);
        if (fwrite(dados, 1, 4, f) != 4) return 1;
        const size_t passos[] = {4U, 8U, 8U, SIZE_MAX, 8U};
        const unsigned int maxvals[] = {255U, 0U, 256U, 255U, 255U};
        for (unsigned int i = 0U; i < 5U; i++) {
            /* O teste anterior à correção usa apenas entradas que não
             * arriscam acessar memória inválida. */
            if (i >= 3U && falhas != 0) continue;
            rewind(f);
            LeitorBits l;
            unsigned char destino[128];
            memset(destino, 0xE7, sizeof(destino));
            if (iniciar_leitor(&l, f) != BITSTREAM_OK) return 1;
            uint8_t *saida = i == 4U ? NULL : destino;
            VolanteErro erro = v == 5U ? volante_ler_misto(&l, maxvals[i], saida, passos[i]) :
                volante_ler_preditivo(&l, maxvals[i], 0U, 0U, saida, passos[i]);
            if (erro != VOLANTE_ERR_ARGUMENTO || l.bits_lidos != 0U ||
                destino[0] != 0xE7U || destino[32] != 0xE7U) falhas++;
        }
    }
    uint8_t pixels[64] = {0};
    if (volante_ler_misto(NULL, 255U, pixels, 8U) != VOLANTE_ERR_ARGUMENTO) falhas++;
    if (volante_ler_preditivo(NULL, 255U, 0U, 0U, pixels, 8U) != VOLANTE_ERR_ARGUMENTO) falhas++;
    LeitorBits l;
    if (iniciar_leitor(&l, f) != BITSTREAM_OK) return 1;
    CabecalhoVolante c = {6U, 129U, 8U, 255U, false};
    struct pgm imagem = {0};
    if (volante_decodificar_payload(&l, &c, &imagem) != VOLANTE_ERR_DIMENSOES ||
        imagem.pData != NULL || l.bits_lidos != 0U) falhas++;
    if (predicao_ler_borda(&l, 0U, 0U, false, pixels, 8U) != VOLANTE_ERR_ARGUMENTO ||
        predicao_ler_borda(&l, 255U, 0U, false, pixels, 4U) != VOLANTE_ERR_ARGUMENTO ||
        residual_ler(&l, 256U, pixels, pixels, 8U, 8U) != VOLANTE_ERR_ARGUMENTO ||
        residual_ler(&l, 255U, pixels, pixels, 4U, 8U) != VOLANTE_ERR_ARGUMENTO ||
        l.bits_lidos != 0U) falhas++;
    fclose(f);
    printf("Leitores V5/V6, argumentos inválidos: %d falhas\n", falhas);
    return falhas != 0;
}
