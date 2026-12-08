#include "modelo.h"
#include "metricas.h"

#include <inttypes.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    Analise analise;
    Opcao *opcoes;
} Macrobloco;

typedef struct {
    uint64_t bits, sse, header, limite;
    size_t macro[MODOS8], quad[MODOS4];
    double segundos, psnr;
    long bytes_reais;
} Resultado;

static bool conferir_v0(const struct pgm *imagem, const uint8_t *raster,
                        uint64_t bytes, long *reais) {
    struct pgm decodificada = {0};
    FILE *arquivo = tmpfile();
    if (!arquivo) {
        return false;
    }
    bool ok = v0_codificar_volente(imagem, arquivo) == A1_OK;
    *reais = ftell(arquivo);
    ok = ok && *reais >= 0 && (uint64_t)*reais == bytes && fseek(arquivo, 0, SEEK_SET) == 0;
    ok = ok && formato_decodificar_imagem(arquivo, &decodificada) == A1_OK &&
         decodificada.c == imagem->c && decodificada.r == imagem->r &&
         decodificada.mv == imagem->mv &&
         memcmp(decodificada.pData, raster, (size_t)imagem->c * (size_t)imagem->r) == 0;
    pgm_liberar(&decodificada);
    return fclose(arquivo) == 0 && ok;
}

static bool simular(const struct pgm *imagem, unsigned int modos, Resultado *resultado) {
    clock_t inicio = clock();
    V0Orcamento orcamento;
    size_t lado = (size_t)imagem->c;
    if (!pgm_dimensoes_trabalho(imagem) ||
        v0_calcular_orcamento(lado, imagem->mv != 255, &orcamento) != A1_OK) {
        return false;
    }
    size_t n = (size_t)orcamento.quantidade_macroblocos;
    size_t por_linha = lado / 8U;
    Macrobloco *blocos = calloc(n, sizeof *blocos);
    Lista *listas = malloc(n * sizeof *listas);
    size_t *escolhas = malloc(n * sizeof *escolhas);
    uint8_t *raster = malloc(lado * lado);
    bool ok = false;
    if (!blocos || !listas || !escolhas || !raster) {
        goto liberar;
    }
    for (size_t i = 0; i < n; i++) {
        size_t origem = (i / por_linha * lado + i % por_linha) * 8U;
        Opcao opcoes[CUSTO_MAXIMO + 1];
        if (!analisar8(imagem->pData + origem, lado, (unsigned int)imagem->mv, modos, &blocos[i].analise)) {
            goto liberar;
        }
        size_t quantidade = montar_lista(&blocos[i].analise, modos, opcoes);
        blocos[i].opcoes = malloc(quantidade * sizeof *opcoes);
        if (!blocos[i].opcoes) {
            goto liberar;
        }
        memcpy(blocos[i].opcoes, opcoes, quantidade * sizeof *opcoes);
        listas[i] = (Lista){blocos[i].opcoes, quantidade};
    }
    *resultado = (Resultado){.header = orcamento.bits_cabecalho + (modos ? 8U : 0U),
                             .limite = orcamento.limite_bytes, .bytes_reais = -1};
    if (!selecionar(listas, n, resultado->header, resultado->limite, escolhas)) {
        goto liberar;
    }
    uint64_t sse_das_opcoes = 0;
    resultado->bits = resultado->header;
    for (size_t i = 0; i < n; i++) {
        size_t origem = (i / por_linha * lado + i % por_linha) * 8U;
        const Opcao *opcao = &listas[i].opcoes[escolhas[i]];
        uint8_t pixels[64];
        reconstruir8(&blocos[i].analise, opcao, pixels);
        for (size_t linha = 0; linha < 8; linha++) {
            memcpy(raster + origem + linha * lado, pixels + linha * 8, 8);
        }
        resultado->macro[opcao->modo]++;
        if (opcao->modo != SEGURO) {
            for (size_t q = 0; q < 4; q++) {
                resultado->quad[opcao->quadrantes[q]]++;
            }
        }
        resultado->bits += opcao->bits;
        sse_das_opcoes += opcao->sse;
    }
    uint64_t bytes = bytes_previstos(resultado->bits);
    struct pgm reconstruida = *imagem;
    reconstruida.pData = raster;
    ResultadoMetricas medidas;
    ok = bytes <= resultado->limite &&
         metricas_calcular(imagem, &reconstruida, bytes, &medidas) == METRICAS_OK &&
         medidas.sse == sse_das_opcoes;
    clock_t fim = clock();
    ok = ok && inicio != (clock_t)-1 && fim != (clock_t)-1;
    if (ok) {
        resultado->sse = medidas.sse;
        resultado->psnr = medidas.psnr_infinito ? INFINITY : medidas.psnr;
        resultado->segundos = (double)(fim - inicio) / CLOCKS_PER_SEC;
    }
    if (ok && modos == 0U) {
        ok = conferir_v0(imagem, raster, bytes, &resultado->bytes_reais);
    }
liberar:
    if (blocos) {
        for (size_t i = 0; i < n; i++) {
            free(blocos[i].opcoes);
        }
    }
    free(blocos);
    free(listas);
    free(escolhas);
    free(raster);
    return ok;
}

int main(int argc, char **argv) {
    unsigned int modos = 0;
    const char *ids = "BIHQ";
    if (argc != 3 || argv[2][0] == '\0') {
        fprintf(stderr, "Uso: %s imagem.pgm A|[BIHQ]+\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (strcmp(argv[2], "A") != 0) {
        for (const char *c = argv[2]; *c; c++) {
            const char *m = strchr(ids, *c);
            if (!m || (modos & HABILITA((unsigned int)(m - ids) + 1U))) {
                fprintf(stderr, "Modo inválido ou repetido: %c\n", *c);
                return EXIT_FAILURE;
            }
            modos |= HABILITA((unsigned int)(m - ids) + 1U);
        }
    }
    struct pgm imagem = {0};
    ErroPGM erro = pgm_ler(argv[1], &imagem);
    if (erro != PGM_OK) {
        fprintf(stderr, "%s: %s\n", argv[1], pgm_mensagem(erro));
        return EXIT_FAILURE;
    }
    Resultado r;
    bool ok = simular(&imagem, modos, &r);
    if (ok) {
        uint64_t bytes = bytes_previstos(r.bits);
        printf("%d,%d,%d,%" PRIu64 ",%.9f,%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64
               ",%" PRIu64 ",%.6f,", imagem.c, imagem.r, imagem.mv, r.sse, r.psnr, r.header, r.bits,
               bytes * 8U - r.bits, bytes, r.limite, r.segundos);
        if (r.bytes_reais >= 0) {
            printf("%ld", r.bytes_reais);
        }
        printf(",%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu\n",
               r.macro[SEGURO], r.macro[DETALHADO], r.macro[MISTO],
               r.quad[A2], r.quad[BINARIO], r.quad[INTERPOLADO], r.quad[HIBRIDO], r.quad[QUATRO]);
    } else {
        fprintf(stderr, "%s: falha na simulação ou na conferência do V0\n", argv[1]);
    }
    pgm_liberar(&imagem);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
