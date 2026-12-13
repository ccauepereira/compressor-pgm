#include "formato_v1.h"
#include "pgm.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    uint64_t blocks;
    uint64_t raw_valid;
    uint64_t e1_eligible;
    uint64_t e2_eligible;
    uint64_t discarded_by_detailed;
    uint64_t removed_as_dominated;
    uint64_t not_better_than_uniform;
    uint64_t interp_valid;
    uint64_t complete_valid;
    uint64_t detailed_valid;
} Counts;

static bool dominates(uint32_t cost_a, uint64_t sse_a,
                      uint32_t cost_b, uint64_t sse_b) {
    return cost_a <= cost_b && sse_a <= sse_b &&
           (cost_a < cost_b || sse_a < sse_b);
}

int main(int argc, char **argv) {
    struct pgm image = {0};
    Counts counts = {0};
    ErroPGM pgm_error;

    if (argc != 2) {
        fprintf(stderr, "uso: %s imagem.pgm\n", argv[0]);
        return 2;
    }
    pgm_error = pgm_ler(argv[1], &image);
    if (pgm_error != PGM_OK || !pgm_dimensoes_trabalho(&image)) {
        fprintf(stderr, "PGM inválido: %s\n", argv[1]);
        return 2;
    }
    for (size_t y = 0; y < (size_t)image.r; y += V1_LADO_BLOCO) {
        for (size_t x = 0; x < (size_t)image.c; x += V1_LADO_BLOCO) {
            V1OpcoesMacrobloco options;
            const uint8_t *block = image.pData + y * (size_t)image.c + x;
            if (v1_analisar_macrobloco(block, (size_t)image.c,
                                       (unsigned int)image.mv, &options) != A1_OK) {
                pgm_liberar(&image);
                fprintf(stderr, "falha ao analisar macrobloco\n");
                return 2;
            }
            counts.blocks++;
            counts.detailed_valid += options.detalhado_valido ? 1U : 0U;
            bool raw_interpolated = options.interpolado.modo == V1_INTERPOLADO;
            bool raw_complete = options.completo.modo == V1_COMPLETO;
            bool raw_detailed = options.detalhado.modo == V1_DETALHADO_4X4;
            bool e1_interpolated = raw_interpolated &&
                options.sse_interpolado < options.sse_uniforme &&
                options.sse_interpolado <= options.sse_detalhado;
            bool e1_complete = raw_complete &&
                options.sse_completo < options.sse_uniforme &&
                options.sse_completo <= options.sse_detalhado;
            bool e1_detailed = raw_detailed &&
                options.sse_detalhado < options.sse_uniforme;
            bool e2_interpolated = options.interpolado_valido &&
                options.sse_interpolado < options.sse_uniforme;
            bool e2_complete = options.completo_valido &&
                options.sse_completo < options.sse_uniforme;
            bool e2_detailed = options.detalhado_valido &&
                options.sse_detalhado < options.sse_uniforme;
            bool expected_interpolated = raw_interpolated &&
                !dominates(options.custo_uniforme, options.sse_uniforme,
                           options.custo_interpolado, options.sse_interpolado) &&
                !(raw_complete && dominates(options.custo_completo, options.sse_completo,
                                             options.custo_interpolado, options.sse_interpolado)) &&
                !(raw_detailed && dominates(options.custo_detalhado, options.sse_detalhado,
                                             options.custo_interpolado, options.sse_interpolado));
            bool expected_complete = raw_complete &&
                !dominates(options.custo_uniforme, options.sse_uniforme,
                           options.custo_completo, options.sse_completo) &&
                !(raw_interpolated && dominates(options.custo_interpolado, options.sse_interpolado,
                                                 options.custo_completo, options.sse_completo)) &&
                !(raw_detailed && dominates(options.custo_detalhado, options.sse_detalhado,
                                             options.custo_completo, options.sse_completo));
            bool expected_detailed = raw_detailed &&
                !dominates(options.custo_uniforme, options.sse_uniforme,
                           options.custo_detalhado, options.sse_detalhado) &&
                !(raw_interpolated && dominates(options.custo_interpolado, options.sse_interpolado,
                                                 options.custo_detalhado, options.sse_detalhado)) &&
                !(raw_complete && dominates(options.custo_completo, options.sse_completo,
                                             options.custo_detalhado, options.sse_detalhado));
            if (options.interpolado_valido != expected_interpolated ||
                options.completo_valido != expected_complete ||
                options.detalhado_valido != expected_detailed) {
                pgm_liberar(&image);
                fprintf(stderr, "fronteira Pareto divergente no bloco %" PRIu64 "\n",
                        counts.blocks);
                return 3;
            }
            counts.interp_valid += raw_interpolated ? 1U : 0U;
            counts.complete_valid += raw_complete ? 1U : 0U;
            counts.raw_valid += (raw_interpolated ? 1U : 0U) +
                                (raw_complete ? 1U : 0U) +
                                (raw_detailed ? 1U : 0U);

            counts.e1_eligible += e1_interpolated + e1_complete + e1_detailed;
            counts.e2_eligible += e2_interpolated + e2_complete + e2_detailed;
            counts.discarded_by_detailed +=
                (e2_interpolated && !e1_interpolated ? 1U : 0U) +
                (e2_complete && !e1_complete ? 1U : 0U);
            counts.removed_as_dominated +=
                (e1_interpolated && !e2_interpolated ? 1U : 0U) +
                (e1_complete && !e2_complete ? 1U : 0U) +
                (e1_detailed && !e2_detailed ? 1U : 0U);
            counts.not_better_than_uniform +=
                (raw_interpolated && options.sse_interpolado >= options.sse_uniforme ? 1U : 0U) +
                (raw_complete && options.sse_completo >= options.sse_uniforme ? 1U : 0U) +
                (raw_detailed && options.sse_detalhado >= options.sse_uniforme ? 1U : 0U);
        }
    }
    printf("macroblocos=%" PRIu64 ",opcoes_validas=%" PRIu64
           ",elegiveis_E1=%" PRIu64 ",elegiveis_E2=%" PRIu64
           ",descartados_corte_detalhado=%" PRIu64
           ",removidos_dominancia_E2=%" PRIu64
           ",nao_melhores_que_uniforme=%" PRIu64
           ",interpolado_valido=%" PRIu64 ",completo_valido=%" PRIu64
           ",detalhado_valido=%" PRIu64 "\n",
           counts.blocks, counts.raw_valid, counts.e1_eligible,
           counts.e2_eligible, counts.discarded_by_detailed,
           counts.removed_as_dominated,
           counts.not_better_than_uniform, counts.interp_valid,
           counts.complete_valid, counts.detailed_valid);
    pgm_liberar(&image);
    return 0;
}
