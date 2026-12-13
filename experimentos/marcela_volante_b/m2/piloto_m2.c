#include "bancada_m2.h"

#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static uint32_t random_next(uint32_t *state) {
    *state = *state * UINT32_C(1664525) + UINT32_C(1013904223);
    return *state >> 8;
}

static uint32_t between(uint32_t *state, uint32_t low, uint32_t high) {
    return low + random_next(state) % (high - low + 1U);
}

static uint64_t bytes_ceil(uint64_t bits) {
    return bits / 8U + (bits % 8U != 0U);
}

static const char *profile_name(unsigned int profile) {
    static const char *names[] = {"apertado", "intermediario", "abundante",
                                  "custos_e_ganhos_heterogeneos", "empates"};
    return names[profile % 5U];
}

static uint64_t budget_for(uint32_t *rng, unsigned int profile,
                           uint64_t base, uint64_t extras) {
    uint64_t extra;
    if (profile == 0U) {
        extra = extras * between(rng, 0U, 15U) / 100U;
    } else if (profile == 1U) {
        extra = extras * between(rng, 25U, 60U) / 100U;
    } else if (profile == 2U) {
        extra = extras * between(rng, 70U, 100U) / 100U;
    } else if (profile == 3U) {
        extra = extras * between(rng, 10U, 85U) / 100U;
    } else {
        extra = extras * between(rng, 30U, 70U) / 100U;
    }
    return bytes_ceil(base + extra) * 8U;
}

static bool generate_instance(uint32_t *rng, size_t case_id, bool multi,
                              unsigned int profile, M2Instancia *x) {
    size_t n = 5U + random_next(rng) % 4U;
    uint64_t base, maxcost = 0U;
    *x = (M2Instancia){0};
    x->quantidade_macroblocos = n;
    x->bits_cabecalho = (random_next(rng) & 1U) ? 16U : 24U;
    for (size_t b = 0U; b < n; b++) {
        M2Macrobloco *m = &x->macroblocos[b];
        uint32_t safe_sse = profile == 4U ? 100000U : between(rng, 20000U, 120000U);
        uint32_t detail_sse = 0U;
        uint32_t interp_sse = 0U;
        uint32_t complete_sse = 0U;
        m->opcoes[0] = (M2Opcao){(uint32_t)b,V1_UM_TOM,9U,safe_sse};
        m->quantidade = 2U;
        if (!multi) {
            uint32_t gain;
            if (profile == 4U) {
                gain = 5600U;
            } else {
                gain = between(rng, 1U, safe_sse);
            }
            detail_sse = safe_sse - gain;
            m->opcoes[1] = (M2Opcao){(uint32_t)b,V1_DETALHADO_4X4,65U,detail_sse};
        } else {
            uint32_t interp_cost = profile == 3U ? between(rng, 28U, 52U) : 43U;
            uint32_t detail_cost = profile == 3U ? between(rng, 54U, 77U) : 65U;
            uint32_t complete_cost = profile == 3U ? between(rng, 78U, 112U) : 91U;
            if (profile == 4U) {
                interp_sse = safe_sse - (interp_cost - 9U) * 100U;
                detail_sse = safe_sse - (detail_cost - 9U) * 100U;
                complete_sse = safe_sse - (complete_cost - 9U) * 100U;
            } else {
                interp_sse = safe_sse - between(rng, safe_sse / 5U, safe_sse * 4U / 5U);
                detail_sse = between(rng, 0U, safe_sse / 3U);
                if ((random_next(rng) % 4U) == 0U) {
                    complete_sse = detail_sse == 0U ? 0U : detail_sse - between(rng, 0U, detail_sse);
                } else {
                    complete_sse = detail_sse + between(rng, 0U, safe_sse / 5U);
                }
            }
            m->opcoes[1] = (M2Opcao){(uint32_t)b,V1_INTERPOLADO,interp_cost,interp_sse};
            m->opcoes[2] = (M2Opcao){(uint32_t)b,V1_COMPLETO,complete_cost,complete_sse};
            m->opcoes[3] = (M2Opcao){(uint32_t)b,V1_DETALHADO_4X4,detail_cost,detail_sse};
            m->quantidade = 4U;
        }
        for (size_t i = 0U; i < m->quantidade; i++) {
            if (m->opcoes[i].custo_bits > maxcost) maxcost = m->opcoes[i].custo_bits;
        }
    }
    base = x->bits_cabecalho + (uint64_t)n * 9U;
    if (case_id == SIZE_MAX || base > UINT64_MAX / 2U) return false;
    x->limite_bits = budget_for(rng, profile, base,
                                (maxcost - 9U) * n);
    if (x->limite_bits < base) x->limite_bits = bytes_ceil(base) * 8U;
    return true;
}

static bool equal_selection(const M2Resultado *a, const M2Resultado *b,
                            size_t n) {
    return a->viavel == b->viavel && a->sse == b->sse &&
           a->bits_uteis == b->bits_uteis &&
           memcmp(a->modos,b->modos,n) == 0;
}

static void write_result(FILE *out, size_t case_id, const char *group,
                         unsigned int profile, M2VisaoCandidatos view,
                         M2Seletor selector, uint32_t seed,
                         const M2Instancia *x, const M2Instancia *filtered,
                         const M2Resultado *opt, bool ok, bool deterministic,
                         double elapsed_us, const M2Resultado *result) {
    static const char *views[] = {"original", "pareto"};
    static const char *selectors[] = {"guloso_v0","guloso_multi",
                                      "lambda_m01_helper","lambda_m01_reparos"};
    uint64_t gap = ok && result->sse >= opt->sse ? result->sse - opt->sse : UINT64_MAX;
    char relative[40];
    if (gap == UINT64_MAX) strcpy(relative, "invalid");
    else if (opt->sse == 0U) strcpy(relative, gap == 0U ? "0" : "inf");
    else snprintf(relative, sizeof(relative), "%.9f", (double)gap / (double)opt->sse);
    unsigned int counts[4] = {0U,0U,0U,0U};
    if (ok) for (size_t i = 0U; i < filtered->quantidade_macroblocos; i++) {
        if (result->modos[i] < 4U) counts[result->modos[i]]++;
    }
    double psnr = ok && result->sse == 0U ? INFINITY :
                  ok ? 10.0 * log10(255.0 * 255.0 /
                                    ((double)result->sse / (double)result->pixels)) : 0.0;
    uint64_t idle = ok ? x->limite_bits - result->bits_uteis : 0U;
    fprintf(out,"%zu,%s,%s,%s,%s,%" PRIu32 ",%zu,%" PRIu64 ",%" PRIu64 ",%s,",
            case_id,group,profile_name(profile),views[view],
            selector < 4 ? selectors[selector] : "oraculo_exato",seed,
            x->quantidade_macroblocos,x->bits_cabecalho,x->limite_bits,
            ok ? "true" : "false");
    if (ok) {
        fprintf(out,"%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%s,%.9f,%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%.9f,",
                result->sse,opt->sse,gap,relative,psnr,result->bits_uteis,
                result->padding_bits,idle,result->bytes_previstos,result->bpp_previsto);
    } else {
        fputs(",,,,,,,,,,",out);
    }
    fprintf(out,"%u,%u,%u,%u,%.3f,%s,%s\n",counts[0],counts[1],counts[2],counts[3],
            elapsed_us,deterministic?"true":"false",
            ok && result->bits_uteis <= x->limite_bits ? "false":"true");
}

int main(int argc, char **argv) {
    uint32_t seed = UINT32_C(20261213);
    const char *path = argc > 1 ? argv[1] : "experimentos/marcela_volante_b/m2/resultados/piloto_m2.csv";
    FILE *out;
    if (argc > 2) {
        fprintf(stderr,"uso: %s [saida.csv]\n",argv[0]);
        return 2;
    }
    out = fopen(path,"wb");
    if (out == NULL) {
        perror(path);
        return 2;
    }
    fputs("id_instancia,grupo,perfil,candidatos,seletor,semente,macroblocos,cabecalho_bits,orcamento_bits,viavel,sse,sse_otimo,gap_sse,gap_relativo,psnr_simulado_db,bits_uteis,padding_bits,bits_ociosos,bytes_previstos,bpp_previsto,modo_uniforme,modo_interpolado,modo_completo,modo_detalhado,tempo_selecao_cpu_us,deterministico,violacao_orcamento\n",out);
    for (size_t id = 0U; id < 1000U; id++) {
        bool multi = id >= 500U;
        unsigned int profile = (unsigned int)(id % 5U);
        M2Instancia raw, variants[2];
        M2Resultado opt[2], baseline;
        M2Seletor selectors[5] = {M2_SELETOR_V0,M2_SELETOR_MULTI,
                                  M2_SELETOR_LAMBDA_HELPER,M2_SELETOR_LAMBDA_REPAROS,
                                  M2_SELETOR_MULTI};
        size_t selector_count = multi ? 3U : 4U;
        if (!generate_instance(&seed,id,multi,profile,&raw)) return 3;
        if (!m2_oraculo_exato(&raw,&baseline)) return 4;
        for (size_t v = 0U; v < 2U; v++) {
            M2VisaoCandidatos view = (M2VisaoCandidatos)v;
            if (!m2_filtrar(&raw,view,&variants[v]) ||
                !m2_oraculo_exato(&variants[v],&opt[v])) return 5;
            for (size_t s = 0U; s < selector_count; s++) {
                M2Resultado first = {0}, second = {0};
                M2Seletor sel = selectors[s + (multi ? 1U : 0U)];
                clock_t start = clock();
                bool ok = m2_selecionar(&variants[v],sel,&first);
                clock_t finish = clock();
                bool again = m2_selecionar(&variants[v],sel,&second);
                bool deterministic = ok == again &&
                    (!ok || equal_selection(&first,&second,variants[v].quantidade_macroblocos));
                write_result(out,id,multi?"B_multipla":"A_duas",profile,view,sel,
                             UINT32_C(20261213),&raw,&variants[v],&opt[v],ok,
                             deterministic,1.0e6*(double)(finish-start)/(double)CLOCKS_PER_SEC,
                             &first);
            }
            write_result(out,id,multi?"B_multipla":"A_duas",profile,view,
                         (M2Seletor)4,UINT32_C(20261213),&raw,&variants[v],&opt[v],
                         true,true,0.0,&opt[v]);
        }
    }
    if (fclose(out) != 0) return 6;
    printf("PILOTO_M2: 1000 instâncias (500 grupo A, 500 grupo B), seed=20261213: %s\n",path);
    return 0;
}
