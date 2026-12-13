#define main piloto_m2_main
#include "piloto_m2.c"
#undef main

static const char *mode_name(unsigned int mode) {
    static const char *names[] = {"uniforme", "interpolado", "completo", "detalhado"};
    return mode < 4U ? names[mode] : "desconhecido";
}

static const char *selector_name(unsigned int selector) {
    static const char *names[] = {"guloso_multi", "lambda_helper", "lambda_reparos"};
    return selector < 3U ? names[selector] : "oraculo_exato";
}

static bool contains_option(const M2Macrobloco *block, const M2Opcao *wanted) {
    for (size_t i = 0; i < block->quantidade; i++) {
        const M2Opcao *candidate = &block->opcoes[i];
        if (candidate->id_modo == wanted->id_modo &&
            candidate->custo_bits == wanted->custo_bits &&
            candidate->sse == wanted->sse) return true;
    }
    return false;
}

int main(int argc, char **argv) {
    uint32_t state = UINT32_C(20261213);
    const char *path = argc > 1 ? argv[1] :
        "experimentos/marcela_volante_b/m2/resultados/instancias_693_991.csv";
    FILE *out;
    if (argc > 2 || (out = fopen(path, "wb")) == NULL) {
        fprintf(stderr, "uso: %s [saida.csv]\n", argv[0]);
        return 2;
    }
    fputs("id,perfil,orcamento_bits,visao,seletor,bloco,modo,custo_bits,sse_opcao,"
          "elegivel,selecionado,sse_selecao,gap_sse,bits_selecao,bits_ociosos,"
          "sse_otimo,bits_otimo\n", out);
    for (size_t id = 0; id < 1000U; id++) {
        bool multi = id >= 500U;
        unsigned int profile = (unsigned int)(id % 5U);
        M2Instancia raw;
        if (!generate_instance(&state, id, multi, profile, &raw)) return 3;
        if (id != 693U && id != 991U) continue;
        for (unsigned int view = 0; view < 2U; view++) {
            M2Instancia filtered;
            M2Resultado optimum;
            if (!m2_filtrar(&raw, (M2VisaoCandidatos)view, &filtered) ||
                !m2_oraculo_exato(&filtered, &optimum)) return 4;
            for (unsigned int selector = 0; selector < 4U; selector++) {
                M2Resultado result;
                bool ok = selector == 3U ? m2_oraculo_exato(&filtered, &result) :
                          m2_selecionar(&filtered,
                              selector == 0U ? M2_SELETOR_MULTI :
                              selector == 1U ? M2_SELETOR_LAMBDA_HELPER :
                                               M2_SELETOR_LAMBDA_REPAROS,
                              &result);
                if (!ok || !result.viavel) return 5;
                for (size_t block = 0; block < raw.quantidade_macroblocos; block++) {
                    const M2Macrobloco *original = &raw.macroblocos[block];
                    const M2Macrobloco *view_block = &filtered.macroblocos[block];
                    for (size_t i = 0; i < original->quantidade; i++) {
                        const M2Opcao *option = &original->opcoes[i];
                        bool eligible = contains_option(view_block, option);
                        bool selected = result.modos[block] == option->id_modo;
                        fprintf(out, "%zu,%s,%" PRIu64 ",%s,%s,%zu,%s,%" PRIu32
                                ",%" PRIu64 ",%s,%s,%" PRIu64 ",%" PRIu64
                                ",%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64 "\n",
                                id, profile_name(profile), raw.limite_bits,
                                view == 0U ? "original" : "pareto",
                                selector_name(selector), block, mode_name(option->id_modo),
                                option->custo_bits, option->sse,
                                eligible ? "true" : "false", selected ? "true" : "false",
                                result.sse, result.sse - optimum.sse, result.bits_uteis,
                                result.bits_ociosos, optimum.sse, optimum.bits_uteis);
                    }
                }
            }
        }
    }
    if (fclose(out) != 0) return 6;
    printf("M2_INSTANCIAS: id=693,991; seed=20261213: %s\n", path);
    return 0;
}
