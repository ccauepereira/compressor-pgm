/*********************************************************/
/* Aluno: Ana Marcela Lucena Pontes                      */
/* Matricula: [PREENCHER]                                */
/* Aluno: Bruno Vinicius Peregrino Bomfim                */
/* Matricula: [PREENCHER]                                */
/* Aluno: Ruan Fernandes Azevedo                         */
/* Matricula: [PREENCHER]                                */
/* Aluno: Cauê Cavalcante Pereira                        */
/* Matricula: [PREENCHER]                                */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira            */
/* Compilador: gcc versao 13.3.0 [CONFERIR NA ENTREGA]   */
/*********************************************************/

#include "formato_v0.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned int verificacoes;

static void conferir(bool condicao, const char *expressao, int linha) {
    verificacoes++;
    if (!condicao) {
        fprintf(stderr, "VOLENTE: linha %d: %s\n", linha, expressao);
        exit(EXIT_FAILURE);
    }
}
#define CONFERE(expr) conferir((expr), #expr, __LINE__)

static uint64_t oraculo_exato(const VolenteCandidato *itens, size_t n, uint64_t folga,
                              uint64_t *ganho_saida, uint64_t *custo_saida) {
    uint64_t melhor = 0U, custo_melhor = 0U;
    uint64_t combinacoes = UINT64_C(1) << n;
    for (uint64_t mascara = 0U; mascara < combinacoes; mascara++) {
        uint64_t custo = 0U, ganho = 0U;
        for (size_t i = 0U; i < n; i++) {
            if ((mascara & (UINT64_C(1) << i)) != 0U) {
                custo += itens[i].bits_adicionais;
                ganho += (uint64_t)itens[i].ganho_sse;
            }
        }
        if (custo <= folga && ganho > melhor) {
            melhor = ganho;
            custo_melhor = custo;
        }
    }
    *ganho_saida = melhor;
    *custo_saida = custo_melhor;
    return melhor;
}

static void testar_oraculos(void) {
    const VolenteCandidato caso1[] = {
        {0U, 230400, 116U}, {1U, 172800, 101U},
        {2U, 172800, 101U}, {3U, 0, 56U}
    };
    bool escolhas[4];
    uint64_t ganho, custo;
    CONFERE(oraculo_exato(caso1, 4U, 204U, &ganho, &custo) == 345600U);
    CONFERE(ganho == 345600U && custo == 202U);
    CONFERE(volente_selecionar_guloso(caso1, 4U, 204U, escolhas) == VOLENTE_OK);
    CONFERE(escolhas[0] && !escolhas[1] && !escolhas[2] && !escolhas[3]);
    CONFERE(576000U - 230400U == 345600U);
    /* Inclui cabeçalho e base: 168 bits no guloso; o ótimo fecha 254 bits. */
    CONFERE((16U + 36U + 116U) == 168U && ((168U + 7U) / 8U) == 21U);
    CONFERE((16U + 36U + 101U + 101U) == 254U && ((254U + 7U) / 8U) == 32U);
    CONFERE((32U * 8U) - 254U == 2U);

    CONFERE(oraculo_exato(caso1, 4U, 196U, &ganho, &custo) == 230400U);
    CONFERE(ganho == 230400U && custo == 116U);
    CONFERE(volente_selecionar_guloso(caso1, 4U, 196U, escolhas) == VOLENTE_OK);
    CONFERE(escolhas[0] && !escolhas[1] && !escolhas[2]);
    CONFERE((24U + 36U + 116U) == 176U && ((176U + 7U) / 8U) == 22U);

    const VolenteCandidato custos_iguais[] = {
        {3U, 12, 10U}, {2U, 9, 10U}, {1U, 7, 10U}, {0U, 0, 10U}
    };
    CONFERE(oraculo_exato(custos_iguais, 4U, 20U, &ganho, &custo) == 21U);
    CONFERE(volente_selecionar_guloso(custos_iguais, 4U, 20U, escolhas) == VOLENTE_OK);
    CONFERE(escolhas[0] && escolhas[1] && !escolhas[2] && !escolhas[3]);
    CONFERE((576000U - 21U) == 575979U);

    const VolenteCandidato u_quatro[] = {{7U, 1000, 56U}};
    CONFERE(oraculo_exato(u_quatro, 1U, 56U, &ganho, &custo) == 1000U);
    CONFERE(volente_selecionar_guloso(u_quatro, 1U, 56U, escolhas) == VOLENTE_OK && escolhas[0]);
}

static void testar_regras_gulosas(void) {
    bool selecionado[4];
    const VolenteCandidato zeros[] = {{0U, 0, 56U}, {1U, 0, 71U}};
    CONFERE(volente_selecionar_guloso(zeros, 2U, 200U, selecionado) == VOLENTE_OK);
    CONFERE(!selecionado[0] && !selecionado[1]);

    const VolenteCandidato cabimento[] = {{0U, 10, 8U}, {1U, 20, 9U}};
    CONFERE(volente_selecionar_guloso(cabimento, 2U, 8U, selecionado) == VOLENTE_OK);
    CONFERE(selecionado[0] && !selecionado[1]);
    CONFERE(volente_selecionar_guloso(cabimento, 2U, 7U, selecionado) == VOLENTE_OK);
    CONFERE(!selecionado[0] && !selecionado[1]);

    /* 100/20 > 30/7: o caro vem primeiro e precisa ser pulado. */
    const VolenteCandidato continuar[] = {{0U, 100, 20U}, {1U, 30, 7U}};
    CONFERE(volente_selecionar_guloso(continuar, 2U, 7U, selecionado) == VOLENTE_OK);
    CONFERE(!selecionado[0] && selecionado[1]);

    /* O caro tem menor indice (2 < 4) para isolar o desempate por menor custo. */
    const VolenteCandidato empate_custo[] = {{2U, 20, 10U}, {4U, 10, 5U}};
    CONFERE(volente_selecionar_guloso(empate_custo, 2U, 10U, selecionado) == VOLENTE_OK);
    CONFERE(!selecionado[0] && selecionado[1]);
    const VolenteCandidato empate_custo_perm[] = {empate_custo[1], empate_custo[0]};
    CONFERE(volente_selecionar_guloso(empate_custo_perm, 2U, 10U, selecionado) == VOLENTE_OK);
    CONFERE(selecionado[0] && !selecionado[1]);
    const VolenteCandidato empate_indice[] = {{8U, 10, 5U}, {3U, 10, 5U}};
    CONFERE(volente_selecionar_guloso(empate_indice, 2U, 5U, selecionado) == VOLENTE_OK);
    CONFERE(!selecionado[0] && selecionado[1]);

    const VolenteCandidato permutado[] = {empate_indice[1], empate_indice[0]};
    CONFERE(volente_selecionar_guloso(permutado, 2U, 5U, selecionado) == VOLENTE_OK);
    CONFERE(selecionado[0] && !selecionado[1]);

    const VolenteCandidato negativo[] = {{0U, -1, 1U}};
    CONFERE(volente_selecionar_guloso(negativo, 1U, 1U, selecionado) == VOLENTE_ERR_GANHO_NEGATIVO);
    const VolenteCandidato custo_zero[] = {{0U, 1, 0U}};
    CONFERE(volente_selecionar_guloso(custo_zero, 1U, 1U, selecionado) == VOLENTE_ERR_ARGUMENTO);
    const VolenteCandidato ganho_alto[] = {{0U, (int64_t)UINT32_MAX + 1, 1U}};
    CONFERE(volente_selecionar_guloso(ganho_alto, 1U, 1U, selecionado) == VOLENTE_ERR_FAIXA);
    CONFERE(volente_selecionar_guloso(NULL, 0U, 0U, NULL) == VOLENTE_OK);
    CONFERE(volente_selecionar_guloso(NULL, 1U, 0U, selecionado) == VOLENTE_ERR_ARGUMENTO);
    CONFERE(volente_selecionar_guloso(empate_indice, 1U, 0U, NULL) == VOLENTE_ERR_ARGUMENTO);
    const VolenteCandidato limite[] = {
        {1U, (int64_t)UINT32_MAX, UINT32_MAX},
        {0U, (int64_t)UINT32_MAX - 1, UINT32_MAX}
    };
    CONFERE(volente_selecionar_guloso(limite, 2U, UINT32_MAX, selecionado) == VOLENTE_OK);
    CONFERE(selecionado[0] && !selecionado[1]);
}

static void testar_orcamento(void) {
    V0Orcamento b = {0};
    CONFERE(v0_calcular_orcamento(1024U, false, &b) == A1_OK);
    CONFERE(b.limite_bytes == UINT64_C(131072));
    CONFERE(b.limite_bits == UINT64_C(1048576));
    CONFERE(b.bits_cabecalho == 16U && b.quantidade_macroblocos == 16384U);
    CONFERE(b.bits_base == 147472U && b.folga_bits == 901104U);
    CONFERE(v0_calcular_orcamento(1024U, true, &b) == A1_OK);
    CONFERE(b.bits_base == 147480U && b.folga_bits == 901096U);
    CONFERE(v0_calcular_orcamento(127U, false, &b) == A1_ERR_ARGUMENTO);
}

static void testar_candidato_real(void) {
    uint8_t pixels[64];
    const uint8_t tons[4] = {20U, 40U, 80U, 120U};
    V0OpcoesMacrobloco opcoes;
    for (size_t y = 0U; y < 8U; y++) {
        for (size_t x = 0U; x < 8U; x++) {
            size_t quadrante = (y / 4U) * 2U + x / 4U;
            pixels[y * 8U + x] = tons[quadrante];
        }
    }
    CONFERE(v0_analisar_macrobloco(pixels, 8U, 255U, &opcoes) == A1_OK);
    CONFERE(opcoes.sse_seguro == UINT64_C(94400));
    CONFERE(opcoes.sse_detalhado == 0U && opcoes.custo_detalhado == 65U);
    CONFERE(opcoes.detalhado.modo == V0_DETALHADO);
    for (size_t q = 0U; q < 4U; q++) {
        CONFERE(opcoes.detalhado.quadrantes[q].tom_alto == tons[q]);
        CONFERE(opcoes.detalhado.quadrantes[q].tom_baixo == tons[q]);
    }
    VolenteCandidato c = {0U, 94400, opcoes.custo_detalhado - 9U};
    bool escolha = false;
    uint64_t ganho, custo;
    CONFERE(oraculo_exato(&c, 1U, 56U, &ganho, &custo) == 94400U);
    CONFERE(ganho == 94400U && custo == 56U);
    CONFERE(volente_selecionar_guloso(&c, 1U, 56U, &escolha) == VOLENTE_OK && escolha);
}

static void testar_vetor_b1(void) {
    const uint8_t quadrantes[4][16] = {
        {40,40,40,40,40,40,40,40,40,40,40,40,40,40,40,40},
        {40,40,200,200,40,40,200,200,40,40,200,200,40,40,200,200},
        {20,20,20,20,20,20,20,20,20,20,20,20,62,62,178,178},
        {195,195,195,195,195,195,195,195,195,195,195,195,195,195,195,195}
    };
    uint8_t pixels[64];
    V0OpcoesMacrobloco opcoes;
    for (size_t q = 0U; q < 4U; q++) {
        for (size_t y = 0U; y < 4U; y++) {
            memcpy(pixels + ((q / 2U) * 4U + y) * 8U + (q % 2U) * 4U,
                   quadrantes[q] + y * 4U, 4U);
        }
    }
    CONFERE(v0_analisar_macrobloco(pixels, 8U, 255U, &opcoes) == A1_OK);
    CONFERE(opcoes.seguro.tom == 100U);
    CONFERE(opcoes.sse_seguro == UINT64_C(402656));
    CONFERE(opcoes.sse_detalhado == UINT64_C(3024));
    CONFERE(opcoes.custo_detalhado == 95U);
    uint8_t reconstruidos[16];
    for (size_t q = 0U; q < 4U; q++) {
        CONFERE(ambtc_decodificar_bloco_4x4(&opcoes.detalhado.quadrantes[q], reconstruidos) == AMBTC_OK);
        for (size_t i = 0U; i < 16U; i++) {
            uint8_t esperado = q == 2U ? (i < 14U ? 26U : 178U) : quadrantes[q][i];
            CONFERE(reconstruidos[i] == esperado);
        }
    }
}

int main(void) {
    testar_orcamento();
    testar_regras_gulosas();
    testar_oraculos();
    testar_candidato_real();
    testar_vetor_b1();
    printf("VOLENTE BTV: %u verificacoes, 0 falhas\n", verificacoes);
    return EXIT_SUCCESS;
}
