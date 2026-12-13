#include "formato_v1.h"
#include "formato_interno.h"

#include <inttypes.h>
#include <stdio.h>

int main(int argc, char **argv) {
    FILE *arquivo;
    LeitorBits leitor;
    CabecalhoA1 cabecalho;
    uint64_t modos[4] = {0U, 0U, 0U, 0U};
    uint64_t bits_uteis;
    uint64_t padding;
    uint64_t quantidade_blocos;
    long bytes_long;
    uint64_t bytes;

    if (argc != 2 || (arquivo = fopen(argv[1], "rb")) == NULL) {
        return 2;
    }
    if (fseek(arquivo, 0L, SEEK_END) != 0 ||
        (bytes_long = ftell(arquivo)) < 0L ||
        fseek(arquivo, 0L, SEEK_SET) != 0) {
        (void)fclose(arquivo);
        return 3;
    }
    bytes = (uint64_t)bytes_long;
    if (iniciar_leitor(&leitor, arquivo) != BITSTREAM_OK ||
        formato_ler_cabecalho(&leitor, true, true, true, &cabecalho) != A1_OK ||
        cabecalho.lado_bloco != 8U || cabecalho.lado_imagem % 8U != 0U) {
        (void)fclose(arquivo);
        return 4;
    }

    quantidade_blocos = (uint64_t)(cabecalho.lado_imagem / 8U) *
                        (uint64_t)(cabecalho.lado_imagem / 8U);
    for (uint64_t i = 0U; i < quantidade_blocos; i++) {
        MacroblocoV1 bloco;
        if (v1_ler_macrobloco(&leitor, cabecalho.maxval, &bloco) != A1_OK ||
            (unsigned int)bloco.modo >= 4U) {
            (void)fclose(arquivo);
            return 5;
        }
        modos[bloco.modo]++;
    }

    /* bits_lidos reflete os bits realmente consumidos pelo parser do decoder. */
    bits_uteis = leitor.bits_lidos;
    if (finalizar_leitor(&leitor, true) != BITSTREAM_OK) {
        (void)fclose(arquivo);
        return 6;
    }
    padding = leitor.bits_padding_lidos;
    if (bits_uteis > UINT64_MAX - padding ||
        bits_uteis + padding != bytes * 8U || padding >= 8U ||
        (bits_uteis + 7U) / 8U != bytes ||
        modos[0] + modos[1] + modos[2] + modos[3] != quantidade_blocos) {
        (void)fclose(arquivo);
        return 7;
    }

    printf("maxval=%u explicit=%u bytes=%" PRIu64 " bits=%" PRIu64
           " padding=%" PRIu64 " uniform=%" PRIu64 " interpolated=%" PRIu64
           " complete=%" PRIu64 " detailed=%" PRIu64 "\n",
           cabecalho.maxval, cabecalho.maxval_explicito ? 1U : 0U, bytes,
           bits_uteis, padding, modos[V1_UM_TOM], modos[V1_INTERPOLADO],
           modos[V1_COMPLETO], modos[V1_DETALHADO_4X4]);
    return fclose(arquivo) == 0 ? 0 : 8;
}
