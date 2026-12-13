#include "modelo.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CONFERE(condicao) do { \
    if (!(condicao)) { \
        fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condicao); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

static uint64_t oraculo(const Lista *listas, size_t n, uint64_t bits, uint64_t teto) {
    if (bits > teto) {
        return UINT64_MAX;
    }
    if (n == 0) {
        return 0;
    }
    uint64_t melhor = UINT64_MAX;
    for (size_t i = 0; i < listas[0].quantidade; i++) {
        const Opcao *opcao = &listas[0].opcoes[i];
        uint64_t resto = oraculo(listas + 1, n - 1, bits + opcao->bits, teto);
        if (resto != UINT64_MAX && resto + opcao->sse < melhor) {
            melhor = resto + opcao->sse;
        }
    }
    return melhor;
}

static uint64_t verificar_selecao(const Lista *listas, size_t n, uint64_t cabecalho, uint64_t teto,
                                 size_t *escolhas) {
    CONFERE(selecionar(listas, n, cabecalho, teto, escolhas));
    uint64_t bits = cabecalho, sse = 0;
    for (size_t i = 0; i < n; i++) {
        CONFERE(escolhas[i] < listas[i].quantidade);
        bits += listas[i].opcoes[escolhas[i]].bits;
        sse += listas[i].opcoes[escolhas[i]].sse;
    }
    CONFERE((bits + 7) / 8 <= teto);
    CONFERE(sse >= oraculo(listas, n, cabecalho, teto * 8U));
    return sse;
}

static void testes_dirigidos(void) {
    size_t escolhas[3];
    const Opcao a[] = {{.bits=9,.sse=20}, {.bits=13,.sse=12}, {.bits=14,.sse=9}};
    const Opcao b[] = {{.bits=9,.sse=20}, {.bits=13,.sse=12}};
    Lista ref[] = {{a, 2}, {b, 2}};
    Lista ampliada[] = {{a, 3}, {b, 2}};
    CONFERE(verificar_selecao(ref, 2, 14, 5, escolhas) == 24U);
    CONFERE(verificar_selecao(ampliada, 2, 14, 5, escolhas) == 29U);
    CONFERE(oraculo(ampliada, 2, 14, 40) == 24U);
    CONFERE(escolhas[0] == 2 && escolhas[1] == 0);
    CONFERE(verificar_selecao(ampliada, 2, 17, 5, escolhas) == 29U);
    CONFERE(verificar_selecao(ampliada, 2, 18, 5, escolhas) == 32U);
    CONFERE(escolhas[0] == 1 && escolhas[1] == 0);
    CONFERE(verificar_selecao(ampliada, 2, 19, 5, escolhas) == 40U);
    CONFERE(!selecionar(ampliada, 2, 23, 5, escolhas));
    CONFERE(verificar_selecao(ampliada, 2, 13, 5, escolhas) == 21U);

    const Opcao c[] = {{.bits=9,.sse=20}, {.bits=12,.sse=14}};
    Lista empate[] = {{b, 2}, {c, 2}};
    CONFERE(verificar_selecao(empate, 2, 17, 5, escolhas) == 34U);
    CONFERE(escolhas[0] == 0 && escolhas[1] == 1);

    /* A primeira promoção é válida. Após outra consumir mais bits, a alternativa
       que estava no topo da fila deixa de caber e dá lugar a uma menor. */
    const Opcao d[] = {{.bits=9,.sse=90}, {.bits=11,.sse=80}, {.bits=15,.sse=49}};
    const Opcao e[] = {{.bits=9,.sse=90}, {.bits=14,.sse=50}};
    Lista reavaliar[] = {{d, 3}, {e, 2}};
    CONFERE(verificar_selecao(reavaliar, 2, 14, 5, escolhas) == 130U);
    CONFERE(escolhas[0] == 1 && escolhas[1] == 1);

    /* Promoções sucessivas dentro do mesmo macrobloco. */
    const Opcao f[] = {{.bits=9,.sse=30}, {.bits=11,.sse=18}, {.bits=15,.sse=8}};
    Lista sucessivas[] = {{f, 3}, {c, 2}};
    CONFERE(verificar_selecao(sucessivas, 2, 16, 5, escolhas) == 28U);
    CONFERE(escolhas[0] == 2 && escolhas[1] == 0);

    CONFERE(bytes_previstos(40) == 5 && bytes_previstos(41) == 6);
    CONFERE(bytes_previstos(UINT64_MAX) == UINT64_MAX / 8U + 1U);
    V0Orcamento orc;
    CONFERE(v0_calcular_orcamento(128, false, &orc) == A1_OK);
    CONFERE(orc.limite_bytes == 2048 && orc.bits_cabecalho == 16);
    CONFERE(v0_calcular_orcamento(128, true, &orc) == A1_OK && orc.bits_cabecalho == 24);
}

static uint32_t proximo(uint32_t *estado) {
    *estado = *estado * UINT32_C(1664525) + UINT32_C(1013904223);
    return *estado >> 16;
}

static void testes_pixels(void) {
    Candidato4 c = {.tons={20, 80}, .mapa=1U};
    const uint8_t esperado_b[16] = {80,20,20,20, 20,20,20,20, 20,20,20,20, 20,20,20,20};
    const uint8_t esperado_i[16] = {80,40,20,20, 40,20,20,20, 20,20,20,20, 20,20,20,20};
    uint8_t ras[16];
    reconstruir4(BINARIO, &c, ras);
    CONFERE(memcmp(ras, esperado_b, 16) == 0);
    reconstruir4(INTERPOLADO, &c, ras);
    CONFERE(memcmp(ras, esperado_i, 16) == 0);
    reconstruir4(HIBRIDO, &c, ras);
    CONFERE(memcmp(ras, esperado_b, 16) == 0);
    c.mapa = 2U; /* O canto superior direito tem duas âncoras, uma alta. */
    reconstruir4(BINARIO, &c, ras);
    CONFERE(ras[3] == 20);
    reconstruir4(HIBRIDO, &c, ras);
    CONFERE(ras[3] == 50 && ras[1] == 20);

    unsigned int todos = HABILITA(BINARIO) | HABILITA(INTERPOLADO) | HABILITA(HIBRIDO) | HABILITA(QUATRO);
    Analise analise;
    uint8_t pixels[64], rec[64];
    Opcao refs[2];
    uint8_t mistura[] = {A2, A2, BINARIO, A2};
    for (size_t i = 0; i < 64; i++) {
        pixels[i] = (uint8_t)(20 * (1 + i / 32 * 2 + i % 8 / 4));
    }
    CONFERE(analisar8(pixels, 8, 180, todos, &analise));
    montar_referencias(&analise, 0, refs);
    CONFERE(refs[0].bits == 9U && refs[0].sse == 32000U);
    CONFERE(refs[1].bits == 65U && refs[1].sse == 0U);
    montar_referencias(&analise, todos, refs);
    CONFERE(refs[1].bits == 66U && refs[1].sse == 0U);
    CONFERE(calcular_custo_misto(&analise, HABILITA(BINARIO), mistura) == 78U);
    CONFERE(calcular_custo_misto(&analise, HABILITA(BINARIO) | HABILITA(QUATRO), mistura) == 82U);
    CONFERE(calcular_custo_misto(&analise, todos, mistura) == 86U);
    reconstruir8(&analise, &refs[1], rec);
    CONFERE(memcmp(rec, pixels, 64) == 0);
    Opcao misto = {.modo=MISTO,.quadrantes={A2,A2,BINARIO,QUATRO}};
    CONFERE(calcular_custo_misto(&analise, todos, misto.quadrantes) == 134U);
    reconstruir8(&analise, &misto, rec);
    CONFERE(memcmp(rec, pixels, 64) == 0);
    for (size_t i = 0; i < 64; i++) {
        pixels[i] = (uint8_t)(20 * (1 + i % 4));
    }
    CONFERE(analisar8(pixels, 8, 180, todos, &analise));
    CONFERE(analise.quadrantes[0][QUATRO].mapa == UINT32_C(0x1b1b1b1b));
    CONFERE(analise.quadrantes[0][QUATRO].sse == 0U);
    CONFERE(calcular_custo_misto(&analise, todos, misto.quadrantes) == 164U);
    Opcao so_quatro = {.modo=MISTO,.quadrantes={QUATRO,QUATRO,QUATRO,QUATRO}};
    CONFERE(calcular_custo_misto(&analise, todos, so_quatro.quadrantes) == CUSTO_MAXIMO);
    reconstruir8(&analise, &so_quatro, rec);
    CONFERE(memcmp(rec, pixels, 64) == 0);
    CONFERE(!analisar8(pixels, 8, 79, todos, &analise));
}

static void testes_oraculo(void) {
    uint32_t estado = 71289;
    unsigned int subotimos = 0;
    uint64_t maior_lacuna = 0;
    for (size_t rodada = 0; rodada < 1000; rodada++) {
        Opcao opcoes[5][4];
        Lista listas[5];
        size_t escolhas[5];
        uint64_t cabecalho = 16U + proximo(&estado) % 17U;
        uint64_t teto = (cabecalho + 45U + 7U) / 8U + proximo(&estado) % 12U;
        for (size_t i = 0; i < 5; i++) {
            opcoes[i][0] = (Opcao){.bits=9,.sse=300};
            for (size_t j = 1; j < 4; j++) {
                unsigned int custo = 1U + proximo(&estado) % 20U;
                uint32_t ganho = 1U + proximo(&estado) % 100U;
                opcoes[i][j] = (Opcao){.bits=opcoes[i][j - 1].bits + custo,
                                       .sse=opcoes[i][j - 1].sse - ganho};
            }
            listas[i] = (Lista){opcoes[i], 4};
        }
        uint64_t sse = verificar_selecao(listas, 5, cabecalho, teto, escolhas);
        uint64_t lacuna = sse - oraculo(listas, 5, cabecalho, teto * 8U);
        if (lacuna) {
            subotimos++;
        }
        if (lacuna > maior_lacuna) {
            maior_lacuna = lacuna;
        }
    }
    CONFERE(subotimos > 0U && subotimos < 1000U);
    printf("Oráculo (1.000 instâncias): %u ótimas, %u subótimas, maior lacuna de SSE %" PRIu64 "\n",
           1000U - subotimos, subotimos, maior_lacuna);
}

static void testar_macroblocos_com_oraculo(void) {
    uint32_t estado = 72;
    size_t escolhas[4];
    unsigned int modos = HABILITA(INTERPOLADO) | HABILITA(QUATRO);
    unsigned int subotimos = 0;
    uint64_t maior_lacuna = 0;
    for (size_t rodada = 0; rodada < 40; rodada++) {
        Opcao opcoes[4][CUSTO_MAXIMO + 1];
        Lista listas[4];
        for (size_t i = 0; i < 4; i++) {
            uint8_t pixels[64];
            Analise analise;
            for (size_t j = 0; j < 64; j++) {
                pixels[j] = (uint8_t)(proximo(&estado) % 181U);
            }
            CONFERE(analisar8(pixels, 8, 180, modos, &analise));
            listas[i] = (Lista){opcoes[i], montar_lista(&analise, modos, opcoes[i])};
            for (size_t j = 0; j < listas[i].quantidade; j++) {
                uint8_t reconstruido[64];
                reconstruir8(&analise, &opcoes[i][j], reconstruido);
                uint32_t sse = 0;
                for (size_t k = 0; k < 64; k++) {
                    CONFERE(reconstruido[k] <= 180);
                    int d = pixels[k] - reconstruido[k];
                    sse += (uint32_t)(d * d);
                }
                CONFERE(sse == opcoes[i][j].sse);
                if (opcoes[i][j].modo == MISTO) {
                    CONFERE(opcoes[i][j].bits == calcular_custo_misto(&analise, modos, opcoes[i][j].quadrantes));
                }
            }
        }
        uint64_t teto = 13U + proximo(&estado) % 60U;
        uint64_t sse = verificar_selecao(listas, 4, 32, teto, escolhas);
        uint64_t lacuna = sse - oraculo(listas, 4, 32, teto * 8U);
        if (lacuna) {
            subotimos++;
        }
        if (lacuna > maior_lacuna) {
            maior_lacuna = lacuna;
        }
    }
    printf("Oráculo (40 instâncias de pixels): %u ótimas, %u subótimas, maior lacuna de SSE %" PRIu64 "\n",
           40U - subotimos, subotimos, maior_lacuna);
}

int main(void) {
    testes_dirigidos();
    testes_pixels();
    testes_oraculo();
    testar_macroblocos_com_oraculo();
    puts("Custos, reconstrução, teto e desempates conferidos.");
    return EXIT_SUCCESS;
}
