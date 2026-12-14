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

#include "volante/volante.h"

#include <inttypes.h>
#include <stdlib.h>
#include <string.h>

static unsigned int verificacoes;
static unsigned int falhas;

#define CONFERE(condicao) do { \
    verificacoes++; \
    if (!(condicao)) { \
        fprintf(stderr, "Linha %d: %s\n", __LINE__, #condicao); \
        falhas++; \
    } \
} while (0)

static uint64_t oraculo(const PassarinhoBloco *blocos, size_t quantidade, uint64_t folga) {
    if (quantidade == 0U) {
        return 0U;
    }
    uint64_t melhor = UINT64_MAX;
    for (size_t m = 0U; m < PASSARINHO_MODOS; m++) {
        PassarinhoOpcao o = blocos[0].modo[m];
        if (o.bits == 0U || o.bits > folga) {
            continue;
        }
        uint64_t resto = oraculo(blocos + 1, quantidade - 1U, folga - o.bits);
        if (resto < UINT64_MAX - o.sse && o.sse + resto < melhor) {
            melhor = o.sse + resto;
        }
    }
    return melhor;
}

static void trocas_manuais(void) {
    const PassarinhoBloco blocos[] = {
        {{{100U, 11U}, {75U, 43U}}}, /* modo uniforme com escape */
        {{{100U, 11U}, {40U, 43U}}}
    };
    VolanteModo selecao[] = {VOLANTE_INTERPOLADO, VOLANTE_UM_TOM};
    PassarinhoResultado res = {0};
    /* Cabeçalho de 24 bits + 43 + 11. A promoção custa os 32 bits
     * liberados pelo doador e o SSE total cai de 175 para 140. */
    CONFERE(passarinho_refinar(blocos, 2U, 24U, 78U, 32U, selecao, &res) == VOLANTE_OK);
    CONFERE(res.bits_antes == 78U && res.bits_depois == 78U);
    CONFERE(res.sse_antes == 175U && res.sse_depois == 140U && res.trocas_duplas == 1U);
    CONFERE(selecao[0] == VOLANTE_UM_TOM && selecao[1] == VOLANTE_INTERPOLADO);
    CONFERE(res.convergiu && res.sse_depois == oraculo(blocos, 2U, 54U));

    PassarinhoBloco caro[] = {blocos[0], blocos[1]};
    caro[1].modo[VOLANTE_INTERPOLADO].bits++;
    selecao[0] = VOLANTE_INTERPOLADO;
    selecao[1] = VOLANTE_UM_TOM;
    CONFERE(passarinho_refinar(caro, 2U, 24U, 78U, 32U, selecao, &res) == VOLANTE_OK);
    CONFERE(res.convergiu && res.sse_depois == 175U && res.bits_depois == 78U && res.trocas_duplas == 0U);

    const PassarinhoBloco empate[] = {
        {{{20U, 9U}, {10U, 42U}, {10U, 42U}}},
        {{{20U, 9U}, {10U, 42U}}}
    };
    VolanteModo modos[] = {VOLANTE_UM_TOM, VOLANTE_UM_TOM};
    PassarinhoResultado r = {0};
    CONFERE(passarinho_refinar(empate, 2U, 0U, 51U, 32U, modos, &r) == VOLANTE_OK);
    CONFERE(r.trocas_simples == 1U && r.trocas_duplas == 0U && r.sse_depois == 30U);
    CONFERE(modos[0] == VOLANTE_INTERPOLADO && modos[1] == VOLANTE_UM_TOM);
    CONFERE(r.sse_depois == oraculo(empate, 2U, 51U));
    CONFERE(passarinho_refinar(empate, 2U, 0U, 51U, 32U, modos, &r) == VOLANTE_OK);
    CONFERE(r.convergiu && r.rodadas == 1U && r.sse_antes == r.sse_depois);

    const PassarinhoBloco empate_doador[] = {
        {{{20U, 9U}, {10U, 42U}}}, {{{20U, 9U}, {10U, 42U}}},
        {{{31U, 9U}, {10U, 42U}}}
    };
    VolanteModo trio[] = {VOLANTE_INTERPOLADO, VOLANTE_INTERPOLADO, VOLANTE_UM_TOM};
    CONFERE(passarinho_refinar(empate_doador, 3U, 0U, 93U, 32U, trio, &r) == VOLANTE_OK);
    CONFERE(r.trocas_duplas == 1U && r.sse_depois == 40U);
    CONFERE(trio[0] == VOLANTE_UM_TOM && trio[1] == VOLANTE_INTERPOLADO);
}

static void limites_e_otimo(void) {
    const PassarinhoBloco blocos[] = {
        {{{16U, 9U}, {10U, 14U}}}, {{{16U, 9U}, {10U, 14U}}},
        {{{25U, 9U}, {10U, 19U}}}
    };
    VolanteModo modos[] = {VOLANTE_INTERPOLADO, VOLANTE_INTERPOLADO, VOLANTE_UM_TOM};
    PassarinhoResultado r = {0};
    CONFERE(passarinho_refinar(blocos, 3U, 0U, 37U, 32U, modos, &r) == VOLANTE_OK);
    CONFERE(r.convergiu && r.sse_depois == 45U && oraculo(blocos, 3U, 37U) == 42U);
    CONFERE(passarinho_refinar(blocos, 3U, 0U, 36U, 32U, modos, &r) == VOLANTE_ERR_ARGUMENTO);
    CONFERE(passarinho_refinar(blocos, 3U, UINT64_MAX - 37U, UINT64_MAX,
                              32U, modos, &r) == VOLANTE_OK && r.bits_depois == UINT64_MAX);
    CONFERE(passarinho_refinar(blocos, 3U, UINT64_MAX - 36U, UINT64_MAX,
                              32U, modos, &r) == VOLANTE_ERR_ARGUMENTO);
    const PassarinhoBloco sse[] = {{{{UINT64_MAX, 9U}}}, {{{1U, 9U}}}};
    VolanteModo erro[] = {VOLANTE_UM_TOM, VOLANTE_UM_TOM};
    CONFERE(passarinho_refinar(sse, 2U, 0U, 18U, 32U, erro, &r) == VOLANTE_ERR_ARGUMENTO);
    erro[1] = (VolanteModo)99;
    CONFERE(passarinho_refinar(sse, 2U, 0U, 18U, 32U, erro, &r) == VOLANTE_ERR_ARGUMENTO);

    VolanteModo sem_teto[] = {VOLANTE_UM_TOM, VOLANTE_UM_TOM, VOLANTE_UM_TOM};
    CONFERE(passarinho_refinar(blocos, 3U, 0U, 37U, 1U, sem_teto, &r) == VOLANTE_OK);
    CONFERE(!r.convergiu && r.trocas_simples == 2U);
}

static void candidato_ambtc(void) {
    uint8_t pixels[64];
    VolanteOpcoesMacrobloco o = {0};
    PassarinhoResultado r = {0};
    for (size_t i = 0U; i < sizeof(pixels); i++) {
        size_t q = (i / 32U) * 2U + (i % 8U) / 4U;
        pixels[i] = (uint8_t)(25U*q + 125U*((i+i/8U) % 2U));
    }
    CONFERE(volante_analisar_macrobloco(pixels, 8U, 255U, &o) == VOLANTE_OK);
    CONFERE(o.detalhado_valido && o.sse_detalhado == 0U && o.custo_detalhado == 125U);
    PassarinhoBloco blocos[] = {
        {{{1U, 9U}, {0U, 125U}}},
        {{{o.sse_uniforme, o.custo_uniforme}, {0}, {0}, {o.sse_detalhado, o.custo_detalhado}}}
    };
    VolanteModo modos[] = {VOLANTE_INTERPOLADO, VOLANTE_UM_TOM};
    CONFERE(passarinho_refinar(blocos, 2U, 16U, 150U, 32U, modos, &r) == VOLANTE_OK);
    CONFERE(r.trocas_duplas == 1U && modos[1] == VOLANTE_DETALHADO_4X4);
    CONFERE(r.bits_antes == 150U && r.bits_depois == 150U && r.sse_depois == 1U);
    FILE *f = tmpfile();
    CONFERE(f != NULL);
    if (f != NULL) {
        EscritorBits escritor;
        CONFERE(iniciar_escritor(&escritor, f) == BITSTREAM_OK);
        CONFERE(volante_escrever_macrobloco(&escritor, &o.detalhado, 255U) == VOLANTE_OK);
        CONFERE(finalizar_escritor(&escritor) == BITSTREAM_OK);
        CONFERE(escritor.bits_escritos == 125U && escritor.bytes_escritos == 16U);
        fclose(f);
    }
}

static void fluxo_real(unsigned int maxval) {
    uint8_t pixels[128U * 128U];
    memset(pixels, (int)maxval, sizeof(pixels));
    struct pgm imagem = {.r = 128, .c = 128, .mv = (int)maxval, .pData = pixels};
    struct pgm rec = {0};
    VolanteEstatisticas e = {0};
    FILE *f = tmpfile();
    CONFERE(f != NULL);
    if (f == NULL) {
        return;
    }
    /* Imagem plana: opção uniforme exata. Em 255 usa escape; 180 usa
     * cabeçalho explícito. Em ambos os casos testamos o fluxo real. */
    uint64_t bits = maxval == 255U ? 16U + 256U * 11U : 24U + 256U * 9U;
    CONFERE(volante_codificar_imagem_experimental(&imagem, f, true, &e) == VOLANTE_OK);
    CONFERE(e.selecao.bits_antes == bits && e.selecao.bits_depois == bits && e.selecao.convergiu);
    CONFERE(e.selecao.sse_depois == 0U && ftell(f) == (long)((bits + 7U) / 8U));
    rewind(f);
    CONFERE(volante_decodificar_imagem(f, &rec) == VOLANTE_OK);
    CONFERE(rec.mv == (int)maxval && rec.pData != NULL &&
            memcmp(rec.pData, pixels, sizeof(pixels)) == 0);
    pgm_liberar(&rec);
    fclose(f);
}

static uint32_t proximo(uint32_t *estado) {
    *estado = UINT32_C(1664525) * *estado + UINT32_C(1013904223);
    return *estado >> 16U;
}

static void campanha(void) {
    uint32_t estado = UINT32_C(0x50534731);
    unsigned int exatos = 0U;
    for (unsigned int teste = 0U; teste < 512U; teste++) {
        PassarinhoBloco blocos[4] = {0};
        VolanteModo modos[4] = {0};
        PassarinhoResultado r = {0};
        uint64_t teto = 36U + proximo(&estado) % 31U;
        for (size_t i = 0U; i < 4U; i++) {
            blocos[i].modo[0] = (PassarinhoOpcao){35U, 9U};
            for (size_t j = 1U; j < PASSARINHO_MODOS; j++) {
                uint32_t sse = proximo(&estado) % 40U;
                uint32_t bits = 9U + proximo(&estado) % 23U;
                blocos[i].modo[j] = (PassarinhoOpcao){sse, bits};
            }
        }
        CONFERE(passarinho_refinar(blocos, 4U, 0U, teto, 32U, modos, &r) == VOLANTE_OK);
        uint64_t exato = oraculo(blocos, 4U, teto);
        exatos += r.sse_depois == exato;
        uint64_t sse = 0U;
        uint64_t custo = 0U;
        for (size_t i = 0U; i < 4U; i++) {
            sse += blocos[i].modo[modos[i]].sse;
            custo += blocos[i].modo[modos[i]].bits;
        }
        CONFERE(r.convergiu && sse == r.sse_depois && custo == r.bits_depois);
        CONFERE(exato <= sse && sse <= 140U && custo <= teto);
        /* Enumeração independente de qualquer mudança de até dois blocos. */
        for (size_t i = 0U; i < 4U; i++) {
            for (size_t j = i + 1U; j < 4U; j++) {
                uint64_t outros_bits = custo - blocos[i].modo[modos[i]].bits -
                                               blocos[j].modo[modos[j]].bits;
                uint64_t outros_sse = sse - blocos[i].modo[modos[i]].sse -
                                            blocos[j].modo[modos[j]].sse;
                for (size_t a = 0U; a < PASSARINHO_MODOS; a++) {
                    for (size_t b = 0U; b < PASSARINHO_MODOS; b++) {
                        CONFERE(outros_bits + blocos[i].modo[a].bits + blocos[j].modo[b].bits > teto ||
                                outros_sse + blocos[i].modo[a].sse + blocos[j].modo[b].sse >= sse);
                    }
                }
            }
        }
    }
    printf("Oraculo: %u/512 otimos; LCG32 semente 0x50534731\n", exatos);
}

static void economias_da_auditoria(void) {
    const PassarinhoBloco b1[] = {
        {{{0U, 40U}, {0U, 50U}}},
        {{{20U, 20U}, {10U, 30U}}},
        {{{100U, 10U}, {50U, 30U}}}
    };
    VolanteModo inicial[] = {VOLANTE_INTERPOLADO, VOLANTE_INTERPOLADO, VOLANTE_UM_TOM};
    VolanteModo modos[3];
    PassarinhoResultado r;
    memcpy(modos, inicial, sizeof(modos));
    CONFERE(passarinho_refinar(b1, 3U, 0U, 90U, 32U, modos, &r) == VOLANTE_OK);
    CONFERE(r.sse_antes == 110U && r.bits_antes == 90U);
    CONFERE(r.sse_depois == 70U && r.bits_depois == 90U && r.convergiu);
    CONFERE(r.economias == 1U && r.trocas_simples == 1U && r.trocas_duplas == 1U);
    CONFERE(r.sse_depois == oraculo(b1, 3U, 90U));

    const PassarinhoBloco b2[] = {
        {{{100U, 10U}, {50U, 20U}}},
        {{{40U, 10U}, {10U, 20U}}},
        {{{5U, 10U}, {10U, 20U}}}
    };
    /* O terceiro bloco libera a folga antes de o primeiro pedir bits. */
    modos[0] = VOLANTE_UM_TOM;
    modos[1] = modos[2] = VOLANTE_INTERPOLADO;
    CONFERE(passarinho_refinar(b2, 3U, 0U, 50U, 1U, modos, &r) == VOLANTE_OK);
    CONFERE(r.sse_antes == 120U && r.sse_depois == 65U && r.bits_depois == 50U);
    CONFERE(r.economias == 1U && r.trocas_simples == 2U && r.trocas_duplas == 0U);
    CONFERE(!r.convergiu && r.rodadas == 1U && r.sse_depois == oraculo(b2, 3U, 50U));
}

static void cascata_raster(void) {
    PassarinhoBloco blocos[36] = {0};
    VolanteModo modos[36] = {0};
    PassarinhoResultado r;
    for (size_t i = 0U; i < 36U; i++) {
        blocos[i].modo[VOLANTE_UM_TOM] = (PassarinhoOpcao){1000U, 9U};
        blocos[i].modo[VOLANTE_INTERPOLADO] = (PassarinhoOpcao){1000U - 10U * (i + 1U), 43U};
    }
    modos[0] = VOLANTE_INTERPOLADO;
    /* Cabe uma única promoção. A escolha avança só um bloco por rodada. */
    CONFERE(passarinho_refinar(blocos, 36U, 0U, 358U, 32U, modos, &r) == VOLANTE_OK);
    CONFERE(!r.convergiu && r.rodadas == 32U && r.trocas_duplas == 32U);
    CONFERE(r.sse_depois == 35670U && r.bits_depois == 358U && modos[32] == VOLANTE_INTERPOLADO);
    CONFERE(passarinho_refinar(blocos, 36U, 0U, 358U, 32U, modos, &r) == VOLANTE_OK);
    CONFERE(r.convergiu && r.rodadas == 4U && r.sse_depois == 35640U &&
            modos[35] == VOLANTE_INTERPOLADO);
}

int main(void) {
    economias_da_auditoria();
    cascata_raster();
    trocas_manuais();
    limites_e_otimo();
    candidato_ambtc();
    fluxo_real(255U);
    fluxo_real(180U);
    campanha();
    printf("TESTE;MODULO=PASSARINHO;VERIFICACOES=%u;FALHAS=%u\n", verificacoes, falhas);
    return falhas == 0U ? EXIT_SUCCESS : EXIT_FAILURE;
}
