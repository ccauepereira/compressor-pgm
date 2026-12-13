#include "bancada_m2.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned int verificacoes;

static void conferir(bool ok, const char *expr, int linha) {
    verificacoes++;
    if (!ok) {
        fprintf(stderr, "M2 falha na linha %d: %s\n", linha, expr);
        exit(EXIT_FAILURE);
    }
}

#define CONFERE(expr) conferir((expr), #expr, __LINE__)

static M2Macrobloco macro2(uint32_t id, uint32_t base_sse,
                           uint32_t alt_sse, uint32_t alt_bits) {
    M2Macrobloco m = {0};
    m.quantidade = 2U;
    m.opcoes[0] = (M2Opcao){id, V1_UM_TOM, 9U, base_sse};
    m.opcoes[1] = (M2Opcao){id, V1_DETALHADO_4X4, alt_bits, alt_sse};
    return m;
}

static uint64_t brute_force(const M2Instancia *x, uint64_t bits, size_t b,
                            uint64_t sse, uint64_t *visitas) {
    if (++*visitas > UINT64_C(1000000)) {
        return UINT64_MAX;
    }
    if (bits > x->limite_bits) return UINT64_MAX;
    if (b == x->quantidade_macroblocos) return sse;
    uint64_t best = UINT64_MAX;
    for (size_t i = 0U; i < x->macroblocos[b].quantidade; i++) {
        M2Opcao o = x->macroblocos[b].opcoes[i];
        uint64_t candidate = brute_force(x, bits + o.custo_bits, b + 1U,
                                         sse + o.sse, visitas);
        if (candidate < best) best = candidate;
    }
    return best;
}

static void testar_oraculo_independente(void) {
    M2Instancia x = {0};
    x.quantidade_macroblocos = 3U;
    x.bits_cabecalho = 16U;
    x.limite_bits = 128U;
    x.macroblocos[0] = macro2(0U, 100U, 20U, 65U);
    x.macroblocos[1] = macro2(1U, 90U, 10U, 65U);
    x.macroblocos[2] = macro2(2U, 80U, 30U, 65U);
    M2Resultado exact;
    uint64_t visits = 0U;
    CONFERE(m2_oraculo_exato(&x, &exact));
    CONFERE(exact.sse == brute_force(&x, x.bits_cabecalho, 0U, 0U, &visits));
    CONFERE(exact.viavel && exact.bits_uteis <= x.limite_bits);
    CONFERE(exact.sse == 190U);
    CONFERE(exact.modos[0] == V1_UM_TOM);
    CONFERE(exact.modos[1] == V1_DETALHADO_4X4);
    CONFERE(exact.modos[2] == V1_UM_TOM);
}

static void testar_orcamento_sem_folga_e_exato(void) {
    M2Instancia x = {0};
    M2Resultado r;
    x.quantidade_macroblocos = 1U;
    x.bits_cabecalho = 8U;
    x.limite_bits = 16U;
    x.macroblocos[0] = macro2(0U, 100U, 0U, 64U);
    x.macroblocos[0].opcoes[0].custo_bits = 8U;
    CONFERE(m2_selecionar(&x, M2_SELETOR_MULTI, &r));
    CONFERE(r.bits_uteis == 16U && r.bytes_previstos == 2U && r.padding_bits == 0U);
    CONFERE(r.bits_ociosos == 0U && r.modos[0] == V1_UM_TOM);

    x.limite_bits = 72U;
    CONFERE(m2_selecionar(&x, M2_SELETOR_MULTI, &r));
    CONFERE(r.bits_uteis == 72U && r.modos[0] == V1_DETALHADO_4X4);
    CONFERE(r.bits_ociosos == 0U);
}

static void testar_inviavel(void) {
    M2Instancia x = {0};
    M2Resultado r;
    x.quantidade_macroblocos = 1U;
    x.bits_cabecalho = 16U;
    x.limite_bits = 16U;
    x.macroblocos[0] = macro2(0U, 100U, 0U, 65U);
    CONFERE(!m2_validar(&x, (uint8_t[]){V1_UM_TOM}, &r));
    CONFERE(!m2_oraculo_exato(&x, &r));
}

static void testar_grupo_a_guloso_v0_e_multi(void) {
    M2Instancia x = {0};
    M2Resultado r, exact;
    x.quantidade_macroblocos = 4U;
    x.bits_cabecalho = 16U;
    x.limite_bits = 256U;
    x.macroblocos[0] = macro2(0U, 230400U, 0U, 125U);
    x.macroblocos[1] = macro2(1U, 172800U, 0U, 110U);
    x.macroblocos[2] = macro2(2U, 172800U, 0U, 110U);
    x.macroblocos[3] = macro2(3U, 0U, 0U, 65U);
    x.macroblocos[0].opcoes[0].sse = 230400U;
    x.macroblocos[0].opcoes[1].sse = 0U;
    x.macroblocos[0].opcoes[1].custo_bits = 125U;
    x.macroblocos[1].opcoes[0].sse = 172800U;
    x.macroblocos[1].opcoes[1].sse = 0U;
    x.macroblocos[1].opcoes[1].custo_bits = 110U;
    x.macroblocos[2] = x.macroblocos[1];
    x.macroblocos[2].opcoes[0].id_macrobloco = 2U;
    x.macroblocos[3].opcoes[0].sse = 0U;
    x.macroblocos[3].opcoes[1].sse = 0U;
    x.macroblocos[3].opcoes[1].custo_bits = 65U;
    x.limite_bits = 256U;
    CONFERE(m2_oraculo_exato(&x, &exact));
    CONFERE(exact.sse == 230400U);
    CONFERE(m2_selecionar(&x, M2_SELETOR_V0, &r));
    CONFERE(r.viavel && r.sse >= exact.sse);
    CONFERE(m2_selecionar(&x, M2_SELETOR_MULTI, &r));
    CONFERE(r.viavel && r.sse >= exact.sse);
}

static void testar_empates_e_ganhos_zero(void) {
    M2Instancia x = {0};
    M2Resultado r;
    x.quantidade_macroblocos = 2U;
    x.bits_cabecalho = 16U;
    x.limite_bits = 128U;
    x.macroblocos[0] = macro2(0U, 1000U, 900U, 65U);
    x.macroblocos[1] = macro2(1U, 1000U, 900U, 65U);
    CONFERE(m2_selecionar(&x, M2_SELETOR_V0, &r));
    CONFERE(r.modos[0] == V1_DETALHADO_4X4 && r.modos[1] == V1_UM_TOM);
    x.macroblocos[0].opcoes[1].sse = 1000U;
    x.macroblocos[0].opcoes[1].custo_bits = 65U;
    CONFERE(m2_selecionar(&x, M2_SELETOR_V0, &r));
    CONFERE(r.modos[0] == V1_UM_TOM);
    x.macroblocos[0].opcoes[1].sse = 800U;
    x.macroblocos[1].opcoes[1].sse = 800U;
    CONFERE(m2_selecionar(&x, M2_SELETOR_LAMBDA_HELPER, &r));
    CONFERE(r.viavel);
}

static M2Instancia caso_multimodo(void) {
    M2Instancia x = {0};
    x.quantidade_macroblocos = 2U;
    x.bits_cabecalho = 14U;
    x.limite_bits = 40U;
    x.macroblocos[0].quantidade = 3U;
    x.macroblocos[0].opcoes[0] = (M2Opcao){0U,0U,9U,20U};
    x.macroblocos[0].opcoes[1] = (M2Opcao){0U,1U,13U,12U};
    x.macroblocos[0].opcoes[2] = (M2Opcao){0U,3U,14U,9U};
    x.macroblocos[1].quantidade = 2U;
    x.macroblocos[1].opcoes[0] = (M2Opcao){1U,0U,9U,20U};
    x.macroblocos[1].opcoes[1] = (M2Opcao){1U,1U,13U,12U};
    return x;
}

static void testar_contraexemplo_multiopcao(void) {
    M2Instancia x = caso_multimodo();
    M2Resultado r, exact, etapas[5], repaired, lambda;
    CONFERE(m2_selecionar(&x, M2_SELETOR_MULTI, &r));
    CONFERE(m2_oraculo_exato(&x, &exact));
    CONFERE(r.sse == 29U && exact.sse == 24U);
    CONFERE(r.sse - exact.sse == 5U);
    CONFERE(r.viavel && exact.bits_uteis == 40U);
    CONFERE(m2_selecionar_lambda_etapas(&x, etapas));
    for (size_t i = 0U; i < 5U; i++) {
        CONFERE(etapas[i].viavel && etapas[i].bits_uteis <= x.limite_bits);
    }
    CONFERE(m2_selecionar(&x, M2_SELETOR_LAMBDA_HELPER, &lambda));
    CONFERE(etapas[0].sse == lambda.sse);
    CONFERE(m2_selecionar_lambda_reparos(&x, &repaired));
    CONFERE(etapas[4].sse == repaired.sse);
}

static void testar_dominancia(void) {
    M2Instancia x = {0}, original, pareto;
    x.quantidade_macroblocos = 1U;
    x.bits_cabecalho = 16U;
    x.limite_bits = 128U;
    x.macroblocos[0].quantidade = 4U;
    x.macroblocos[0].opcoes[0] = (M2Opcao){0U,0U,9U,364144U};
    x.macroblocos[0].opcoes[1] = (M2Opcao){0U,1U,43U,104048U};
    x.macroblocos[0].opcoes[2] = (M2Opcao){0U,2U,91U,104048U};
    x.macroblocos[0].opcoes[3] = (M2Opcao){0U,3U,65U,0U};
    CONFERE(m2_filtrar(&x, M2_CANDIDATOS_ORIGINAIS, &original));
    CONFERE(m2_filtrar(&x, M2_CANDIDATOS_PARETO, &pareto));
    CONFERE(original.macroblocos[0].quantidade == 2U);
    CONFERE(pareto.macroblocos[0].quantidade == 3U);
    bool tem_interpolado = false, tem_completo = false;
    for (size_t i = 0U; i < pareto.macroblocos[0].quantidade; i++) {
        tem_interpolado |= pareto.macroblocos[0].opcoes[i].id_modo == V1_INTERPOLADO;
        tem_completo |= pareto.macroblocos[0].opcoes[i].id_modo == V1_COMPLETO;
    }
    CONFERE(tem_interpolado && !tem_completo);
}

static void testar_div002_por_distribuicao(void) {
    uint32_t modos[3] = {0U};
    uint64_t bits = 0U;
    CONFERE(m2_oraculo_distribuicao_div002(255U, modos, &bits) == 1352624U);
    CONFERE(modos[0] == 0U && modos[1] == 13U && modos[2] == 243U);
    CONFERE(bits == 16370U && (bits + 7U) / 8U == 2047U);
    CONFERE(m2_oraculo_distribuicao_div002(180U, modos, &bits) == 673920U);
    CONFERE(modos[0] == 0U && modos[1] == 13U && modos[2] == 243U);
    CONFERE(bits == 16378U && (bits + 7U) / 8U == 2048U);
}

static void testar_case_m01_salto_lambda(void) {
    uint64_t best_sse = UINT64_MAX, best_bits = 0U;
    uint32_t best_detailed = 0U;
    for (uint32_t detailed = 0U; detailed <= 256U; detailed++) {
        uint64_t bits = 16U + (uint64_t)(256U - detailed) * 9U +
                        (uint64_t)detailed * 65U;
        uint64_t sse = (uint64_t)(256U - detailed) * 364144U;
        if (bits <= 16384U && sse < best_sse) {
            best_sse = sse;
            best_bits = bits;
            best_detailed = detailed;
        }
    }
    CONFERE(best_detailed == 251U && best_sse == 1820720U);
    CONFERE(best_bits == 16376U && (best_bits + 7U) / 8U == 2047U);
}

int main(void) {
    testar_oraculo_independente();
    testar_orcamento_sem_folga_e_exato();
    testar_inviavel();
    testar_grupo_a_guloso_v0_e_multi();
    testar_empates_e_ganhos_zero();
    testar_contraexemplo_multiopcao();
    testar_dominancia();
    testar_div002_por_distribuicao();
    testar_case_m01_salto_lambda();
    printf("M2: %u verificacoes, 0 falhas\n", verificacoes);
    return EXIT_SUCCESS;
}
