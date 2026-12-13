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

/* Bancada de caixa branca para o seletor, sem expor a fronteira na API pública.
 * Na linkedição entram os objetos do codec, exceto misto.o. */
#include "../../src/volante/misto.c"
#include <assert.h>
#include <inttypes.h>

static uint64_t enumerar(const BlocoMisto *blocos, size_t n, uint64_t teto) {
    uint64_t menor = UINT64_MAX;
    if (n == 0U) return 0U;
    for (unsigned int j = 0U; j < blocos->quantidade; j++) {
        Alternativa a = blocos->opcoes[j];
        if (a.bits > teto) continue;
        uint64_t resto = enumerar(blocos + 1, n - 1U, teto - a.bits);
        if (resto != UINT64_MAX && a.sse + resto < menor) menor = a.sse + resto;
    }
    return menor;
}

static uint32_t aleatorio(uint32_t *estado) {
    *estado = UINT32_C(1664525) * *estado + UINT32_C(1013904223);
    return *estado >> 16U;
}

int main(void) {
    Alternativa a[] = {{100U, 10U, 0U}, {88U, 16U, 1U}};
    Alternativa b[] = {{100U, 10U, 0U}, {91U, 15U, 1U}, {89U, 17U, 2U}};
    Alternativa c[] = {{100U, 10U, 0U}, {91U, 15U, 1U}};
    BlocoMisto recorte[] = {{.opcoes = a, .quantidade = 2U}, {.opcoes = b, .quantidade = 3U},
                          {.opcoes = c, .quantidade = 2U}};
    VolanteMedidaMista medida;
    assert(selecionar(recorte, 3U, 40U, &medida) == VOLANTE_OK);
    assert(medida.sse == 288U && medida.bits == 36U);
    assert(enumerar(recorte, 3U, 40U) == 282U && medida.limite_inferior_sse <= 282U);
    printf("Contraexemplo: bits=%" PRIu64 ", SSE=%" PRIu64 ", ótimo=282, limite=%" PRIu64 "\n",
           medida.bits, medida.sse, medida.limite_inferior_sse);
    assert(selecionar(recorte, 3U, 41U, &medida) == VOLANTE_OK);
    assert(medida.sse == 279U && medida.bits == 41U);

    uint32_t estado = UINT32_C(0x4D495354);
    unsigned int otimos = 0U, certidos = 0U;
    uint64_t maior_diferenca = 0U;
    for (unsigned int caso = 0U; caso < 30000U; caso++) {
        Alternativa alternativas[4][4];
        BlocoMisto blocos[4] = {0};
        uint64_t teto = 40U + aleatorio(&estado) % 101U;
        for (unsigned int i = 0U; i < 4U; i++) {
            uint16_t bits = 10U;
            uint32_t sse = 400U;
            for (unsigned int j = 0U; j < 4U; j++) {
                alternativas[i][j] = (Alternativa){sse, bits, (uint16_t)j};
                bits += (uint16_t)(1U + aleatorio(&estado) % 16U);
                sse -= 1U + aleatorio(&estado) % 95U;
            }
            blocos[i].opcoes = alternativas[i];
            blocos[i].quantidade = 4U;
        }
        assert(selecionar(blocos, 4U, teto, &medida) == VOLANTE_OK);
        uint64_t otimo = enumerar(blocos, 4U, teto);
        assert(medida.bits <= teto && medida.limite_inferior_sse <= otimo && otimo <= medida.sse);
        uint64_t soma_bits = 0U, soma_sse = 0U;
        for (unsigned int i = 0U; i < 4U; i++) {
            soma_bits += alternativas[i][blocos[i].escolhida].bits;
            soma_sse += alternativas[i][blocos[i].escolhida].sse;
        }
        assert(soma_bits == medida.bits && soma_sse == medida.sse);
        if (medida.sse - otimo > maior_diferenca) maior_diferenca = medida.sse - otimo;
        otimos += medida.sse == otimo;
        certidos += medida.sse == medida.limite_inferior_sse;
    }
    printf("30.000 instâncias: ótimos=%u; certificados=%u; maior lacuna SSE=%" PRIu64 "\n",
           otimos, certidos, maior_diferenca);

    /* Seis padrões reais de 8×8, em recortes com três macroblocos. */
    uint8_t pixels[6][64];
    BlocoMisto padroes[6] = {0};
    for (unsigned int y = 0U; y < 8U; y++) {
        for (unsigned int x = 0U; x < 8U; x++) {
            unsigned int i = y * 8U + x;
            pixels[0][i] = 200U;
            pixels[1][i] = x < 4U ? 20U : 80U;
            pixels[2][i] = (uint8_t)((x / 3U) * 90U);
            pixels[3][i] = x == y ? 255U : 0U;
            pixels[4][i] = (uint8_t)(30U + 8U * x + 11U * y);
            pixels[5][i] = (uint8_t)aleatorio(&estado);
        }
    }
    for (unsigned int i = 0U; i < 6U; i++) {
        assert(gerar_bloco(pixels[i], 8U, 255U, true, true, &padroes[i]) == VOLANTE_OK);
        assert(padroes[i].opcoes[0].bits <= 12U);
    }
    assert(padroes[0].quantidade == 1U && padroes[0].opcoes[0].sse == 0U);
    assert(padroes[4].opcoes[padroes[4].quantidade - 1U].sse == 0U);
    otimos = 0U;
    maior_diferenca = 0U;
    for (uint64_t teto = 30U; teto <= 300U; teto++) {
        for (unsigned int primeiro = 0U; primeiro < 4U; primeiro++) {
            assert(selecionar(padroes + primeiro, 3U, teto, &medida) == VOLANTE_OK);
            uint64_t otimo = enumerar(padroes + primeiro, 3U, teto);
            assert(medida.bits <= teto && medida.limite_inferior_sse <= otimo && otimo <= medida.sse);
            if (medida.sse - otimo > maior_diferenca) maior_diferenca = medida.sse - otimo;
            otimos += medida.sse == otimo;
        }
    }
    for (unsigned int i = 0U; i < 6U; i++) free(padroes[i].opcoes);
    printf("1.084 recortes de pixels: ótimos=%u; maior lacuna SSE=%" PRIu64 "\n",
           otimos, maior_diferenca);
    return 0;
}
