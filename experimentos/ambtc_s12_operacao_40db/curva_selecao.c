/* Simulador em memória da seleção misto V6 para tetos alternativos. */
#include "volante/misto.c"
#include <math.h>
#include <stdio.h>
#include <time.h>

static const double rates[] = {0.75, 1.0, 1.25, 1.5, 2.0};

static int processar(const char *path, FILE *out) {
    struct pgm im = {0};
    if (pgm_ler(path, &im) != PGM_OK || !pgm_dimensoes_trabalho(&im)) return 1;
    size_t side = (size_t)im.c, grid = side / 8U;
    OrcamentoVolante budget;
    if (volante_calcular_orcamento(side, im.mv != 255, &budget) != VOLANTE_OK) {
        pgm_liberar(&im); return 2;
    }
    size_t count = (size_t)budget.quantidade_macroblocos;
    uint8_t anchors[VOLANTE_PRED_MAX_ANCORAS] = {0};
    calcular_ancoras(&im, anchors);
    uint64_t fixed = budget.bits_cabecalho + 8U + 8U * (side / 32U) * (side / 32U);
    BlocoMisto *blocks = calloc(count, sizeof(*blocks));
    if (!blocks) { pgm_liberar(&im); return 3; }
    for (size_t i = 0; i < count; i++) {
        size_t y = (i / grid) * 8U, x = (i % grid) * 8U;
        blocks[i].versao6 = true; blocks[i].ajustar_residuo = true; blocks[i].flags = 95U;
        blocks[i].ancora = anchors[(y / 32U) * (side / 32U) + x / 32U];
        if (gerar_bloco(im.pData + y * side + x, side, (unsigned int)im.mv,
                        true, true, &blocks[i]) != VOLANTE_OK) {
            for (size_t j = 0; j <= i; j++) free(blocks[j].opcoes);
            free(blocks); pgm_liberar(&im); return 4;
        }
    }
    for (size_t ri = 0; ri < sizeof(rates) / sizeof(rates[0]); ri++) {
        double rate = rates[ri];
        uint64_t total = (uint64_t)(rate * (double)(side * side));
        uint64_t avail = total > fixed ? total - fixed : 0U;
        VolanteMedidaMista m = {0};
        clock_t begin = clock();
        VolanteErro e = selecionar(blocks, count, avail, &m);
        double sec = (double)(clock() - begin) / CLOCKS_PER_SEC;
        if (e != VOLANTE_OK) {
            fprintf(out, "%s,%.2f,sim,FAIL,%llu,0,0,0,%.6f\n", path, rate,
                    (unsigned long long)total, sec); continue;
        }
        fprintf(out, "%s,%.2f,sim,OK,%llu,%llu,%llu,%llu,%.6f\n", path, rate,
                (unsigned long long)total, (unsigned long long)(fixed + m.bits),
                (unsigned long long)m.sse,
                (unsigned long long)m.limite_inferior_sse, sec);
    }
    for (size_t i = 0; i < count; i++) free(blocks[i].opcoes);
    free(blocks); pgm_liberar(&im); return 0;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "uso: curva_selecao saida.csv imagem.pgm...\n"); return 2; }
    FILE *f = fopen(argv[1], "w"); if (!f) return 3;
    fputs("imagem,bpp_mirado,natureza,status,orcamento_bits,bits_previstos,sse_previsto,lb_reportado_nao_certificado,tempo_selecao_s\n", f);
    int rc = 0;
    for (int i = 2; i < argc; i++) if (processar(argv[i], f)) rc = 1;
    fclose(f); return rc;
}
