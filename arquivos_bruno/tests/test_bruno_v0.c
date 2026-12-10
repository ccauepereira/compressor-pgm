#include <inttypes.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ambtc.h"
#include "formato_v0.h"
#include "pgm.h"

static unsigned verificacoes = 0U;
static unsigned falhas = 0U;

static void confere(bool condicao, const char *descricao) {
    verificacoes++;
    if (!condicao) {
        falhas++;
        printf("FALHA: %s\n", descricao);
    }
}

static uint8_t pixel_referencia(const BlocoAMBTC4x4 *bloco, unsigned indice) {
    unsigned bit = ((unsigned)bloco->mapa >> (15U - indice)) & 1U;
    return bit ? bloco->tom_alto : bloco->tom_baixo;
}

static uint64_t quadrado(int diferenca) {
    return (uint64_t)((int64_t)diferenca * (int64_t)diferenca);
}

static void reconstruir_detalhado(const MacroblocoV0 *bloco, uint8_t saida[64]) {
    unsigned q, i;
    for (q = 0U; q < 4U; q++) {
        unsigned linha0 = (q / 2U) * 4U;
        unsigned coluna0 = (q % 2U) * 4U;
        for (i = 0U; i < 16U; i++) {
            unsigned y = linha0 + i / 4U;
            unsigned x = coluna0 + i % 4U;
            saida[y * 8U + x] = pixel_referencia(&bloco->quadrantes[q], i);
        }
    }
}

static uint64_t sse_ordenado_minimo(const uint8_t pixels[16]) {
    uint64_t melhor = UINT64_MAX;
    unsigned limiar, i;
    bool uniforme = true;
    for (i = 1U; i < 16U; i++) {
        if (pixels[i] != pixels[0]) uniforme = false;
    }
    for (limiar = 0U; limiar <= 256U; limiar++) {
        unsigned soma_alto = 0U, soma_baixo = 0U, n_alto = 0U, n_baixo = 0U;
        unsigned tom_alto, tom_baixo;
        uint64_t sse = 0U;
        for (i = 0U; i < 16U; i++) {
            if (pixels[i] >= limiar) {
                soma_alto += pixels[i];
                n_alto++;
            } else {
                soma_baixo += pixels[i];
                n_baixo++;
            }
        }
        if (n_alto == 0U || (n_baixo == 0U && !uniforme)) {
            continue;
        }
        tom_alto = (2U * soma_alto + n_alto) / (2U * n_alto);
        tom_baixo = n_baixo ? (2U * soma_baixo + n_baixo) / (2U * n_baixo) : tom_alto;
        for (i = 0U; i < 16U; i++) {
            unsigned tom = pixels[i] >= limiar ? tom_alto : tom_baixo;
            sse += quadrado((int)pixels[i] - (int)tom);
        }
        if (sse < melhor) {
            melhor = sse;
        }
    }
    return melhor;
}

static void testar_vetor_4x4(const char *nome, const uint8_t pixels[16]) {
    BlocoAMBTC4x4 bloco;
    uint32_t sse_modulo = 0U;
    uint64_t sse_referencia = 0U;
    uint8_t decodificado[16];
    unsigned i;
    char descricao[160];
    bool pixels_iguais = true;

    confere(ambtc_codificar_bloco_4x4_otimo(pixels, &bloco) == AMBTC_OK, nome);
    confere(ambtc_calcular_sse_bloco_4x4(pixels, &bloco, &sse_modulo) == AMBTC_OK, nome);
    confere(ambtc_decodificar_bloco_4x4(&bloco, decodificado) == AMBTC_OK, nome);
    for (i = 0U; i < 16U; i++) {
        uint8_t referencia = pixel_referencia(&bloco, i);
        sse_referencia += quadrado((int)pixels[i] - (int)referencia);
        if (referencia != decodificado[i]) {
            pixels_iguais = false;
        }
    }
    snprintf(descricao, sizeof descricao, "%s: pixels do decoder iguais a referencia", nome);
    confere(pixels_iguais, descricao);
    snprintf(descricao, sizeof descricao, "%s: SSE do modulo igual ao SSE por pixel", nome);
    confere((uint64_t)sse_modulo == sse_referencia, descricao);
    snprintf(descricao, sizeof descricao, "%s: A2 atinge o menor SSE entre os cortes", nome);
    confere(sse_referencia == sse_ordenado_minimo(pixels), descricao);
    printf("VETOR;%s;TOM_ALTO=%u;TOM_BAIXO=%u;MAPA=0x%04X;SSE=%" PRIu64 "\n", nome,
           bloco.tom_alto, bloco.tom_baixo, bloco.mapa, sse_referencia);
}

static void testar_vetores(void) {
    uint8_t v[16];
    unsigned i;
    uint32_t estado = 12345U;

    for (i = 0U; i < 16U; i++) v[i] = (uint8_t)((((i / 4U) + (i % 4U)) % 2U) ? 255U : 0U);
    testar_vetor_4x4("xadrez", v);
    for (i = 0U; i < 16U; i++) v[i] = (uint8_t)((i / 4U) < 2U ? 40U : 200U);
    testar_vetor_4x4("borda_horizontal", v);
    for (i = 0U; i < 16U; i++) v[i] = (uint8_t)((i % 4U) < 2U ? 40U : 200U);
    testar_vetor_4x4("borda_vertical", v);
    for (i = 0U; i < 16U; i++) v[i] = (uint8_t)((i % 4U) > (i / 4U) ? 220U : 30U);
    testar_vetor_4x4("borda_diagonal", v);
    for (i = 0U; i < 16U; i++) v[i] = (uint8_t)(i < 8U ? 100U : 101U);
    testar_vetor_4x4("empate_maioria", v);
    for (i = 0U; i < 16U; i++) v[i] = (uint8_t)(i * 16U);
    testar_vetor_4x4("gradiente", v);
    for (i = 0U; i < 16U; i++) v[i] = (uint8_t)((i % 2U) ? 250U : 5U);
    testar_vetor_4x4("alternado_alta_frequencia", v);
    for (i = 0U; i < 16U; i++) v[i] = 77U;
    testar_vetor_4x4("uniforme", v);
    for (i = 0U; i < 16U; i++) {
        estado = estado * 1103515245U + 12345U;
        v[i] = (uint8_t)(estado >> 24);
    }
    testar_vetor_4x4("ruido", v);
}

static void testar_quadrantes(void) {
    uint8_t pixels[64];
    const uint8_t esperado[4] = {10U, 20U, 30U, 40U};
    V0OpcoesMacrobloco opcoes;
    unsigned y, x, q;

    for (y = 0U; y < 8U; y++) {
        for (x = 0U; x < 8U; x++) {
            pixels[y * 8U + x] = esperado[(y / 4U) * 2U + (x / 4U)];
        }
    }
    confere(v0_analisar_macrobloco(pixels, 8U, 255U, &opcoes) == A1_OK, "quadrantes: analise");
    for (q = 0U; q < 4U; q++) {
        confere(opcoes.detalhado.quadrantes[q].tom_alto == esperado[q] &&
                opcoes.detalhado.quadrantes[q].tom_baixo == esperado[q],
                "quadrantes: ordem TL, TR, BL, BR");
    }
    confere(opcoes.sse_detalhado == 0U, "quadrantes: detalhado exato");

    for (y = 0U; y < 8U; y++) {
        for (x = 0U; x < 8U; x++) {
            pixels[y * 8U + x] = (uint8_t)(y * 8U + x);
        }
    }
    confere(v0_analisar_macrobloco(pixels, 8U, 255U, &opcoes) == A1_OK, "assimetrico: analise");
    {
        uint8_t rec[64];
        uint64_t sse = 0U;
        unsigned i;
        reconstruir_detalhado(&opcoes.detalhado, rec);
        for (i = 0U; i < 64U; i++) sse += quadrado((int)pixels[i] - (int)rec[i]);
        confere(sse == opcoes.sse_detalhado, "assimetrico: SSE detalhado igual ao recalculado");
        for (i = 0U; i < 64U; i++) {
            unsigned y0 = i / 8U, x0 = i % 8U;
            unsigned q0 = (y0 / 4U) * 2U + (x0 / 4U);
            const BlocoAMBTC4x4 *b = &opcoes.detalhado.quadrantes[q0];
            unsigned menor = b->tom_baixo < b->tom_alto ? b->tom_baixo : b->tom_alto;
            unsigned maior = b->tom_baixo < b->tom_alto ? b->tom_alto : b->tom_baixo;
            unsigned minimo = (y0 / 4U) * 32U + (x0 / 4U) * 4U;
            if (menor < minimo || maior > minimo + 27U) {
                confere(false, "assimetrico: tons fora da faixa do quadrante");
                break;
            }
        }
    }
}

typedef struct {
    unsigned seguro;
    unsigned detalhado;
    unsigned divergentes;
    unsigned pixels_errados;
    uint64_t sse_previsto;
    uint64_t sse_pixels;
    long bytes;
    uint64_t limite;
    bool maxval_ok;
} Conferencia;

static bool conferir_imagem(const struct pgm *original, const char *caminho_bin, Conferencia *c) {
    FILE *arquivo;
    struct pgm decodificada = {0};
    size_t lado = (size_t)original->c;
    size_t bx, by;
    A1Erro erro;

    memset(c, 0, sizeof *c);
    remove(caminho_bin);
    arquivo = fopen(caminho_bin, "wb");
    if (arquivo == NULL) return false;
    erro = v0_codificar_volente(original, arquivo);
    if (fclose(arquivo) != 0 || erro != A1_OK) return false;

    arquivo = fopen(caminho_bin, "rb");
    if (arquivo == NULL) return false;
    if (fseek(arquivo, 0L, SEEK_END) != 0) {
        fclose(arquivo);
        return false;
    }
    c->bytes = ftell(arquivo);
    rewind(arquivo);
    erro = formato_decodificar_imagem(arquivo, &decodificada);
    fclose(arquivo);
    remove(caminho_bin);
    if (erro != A1_OK) return false;

    c->limite = (uint64_t)lado * lado / 8U;
    c->maxval_ok = decodificada.mv == original->mv && decodificada.c == original->c &&
                   decodificada.r == original->r;
    if (!c->maxval_ok) {
        pgm_liberar(&decodificada);
        return true;
    }

    for (by = 0U; by < lado; by += 8U) {
        for (bx = 0U; bx < lado; bx += 8U) {
            V0OpcoesMacrobloco opcoes;
            uint8_t seguro[64], detalhado[64];
            uint64_t s = 0U;
            bool igual_seguro = true, igual_detalhado = true;
            unsigned y, x, i;
            const uint8_t *base_o = original->pData + by * lado + bx;
            const uint8_t *base_d = decodificada.pData + by * lado + bx;

            if (v0_analisar_macrobloco(base_o, lado, (unsigned)original->mv, &opcoes) != A1_OK) {
                c->divergentes++;
                continue;
            }
            memset(seguro, opcoes.seguro.tom, sizeof seguro);
            reconstruir_detalhado(&opcoes.detalhado, detalhado);
            for (y = 0U; y < 8U; y++) {
                for (x = 0U; x < 8U; x++) {
                    i = y * 8U + x;
                    s += quadrado((int)base_o[y * lado + x] - (int)base_d[y * lado + x]);
                    if (base_d[y * lado + x] != seguro[i]) igual_seguro = false;
                    if (base_d[y * lado + x] != detalhado[i]) igual_detalhado = false;
                }
            }
            c->sse_pixels += s;
            if (igual_seguro && s == opcoes.sse_seguro) {
                c->seguro++;
                c->sse_previsto += opcoes.sse_seguro;
            } else if (igual_detalhado && s == opcoes.sse_detalhado) {
                c->detalhado++;
                c->sse_previsto += opcoes.sse_detalhado;
            } else {
                c->divergentes++;
                if (!igual_seguro && !igual_detalhado) c->pixels_errados++;
            }
        }
    }
    pgm_liberar(&decodificada);
    return true;
}

static void relatar(const char *nome, const struct pgm *imagem, const char *caminho_bin) {
    Conferencia c;
    bool ok = conferir_imagem(imagem, caminho_bin, &c);
    double psnr;
    char descricao[256];
    bool aprovado;
    double n = (double)imagem->c * (double)imagem->r;

    snprintf(descricao, sizeof descricao, "%s: codificar e decodificar V0", nome);
    confere(ok, descricao);
    if (!ok) return;
    snprintf(descricao, sizeof descricao, "%s: dimensoes e maxval preservados", nome);
    confere(c.maxval_ok, descricao);
    snprintf(descricao, sizeof descricao, "%s: macroblocos sem divergencia", nome);
    confere(c.divergentes == 0U, descricao);
    snprintf(descricao, sizeof descricao, "%s: SSE previsto igual ao SSE dos pixels", nome);
    confere(c.sse_previsto == c.sse_pixels, descricao);
    snprintf(descricao, sizeof descricao, "%s: tamanho dentro de 1 bpp", nome);
    confere(c.bytes > 0L && (uint64_t)c.bytes <= c.limite, descricao);

    aprovado = c.maxval_ok && c.divergentes == 0U && c.sse_previsto == c.sse_pixels &&
               (uint64_t)c.bytes <= c.limite;
    psnr = c.sse_pixels == 0U ? INFINITY : 10.0 * log10(255.0 * 255.0 / ((double)c.sse_pixels / n));
    printf("IMAGEM;%s;LADO=%d;MAXVAL=%d;BYTES=%ld;LIMITE=%" PRIu64 ";BPP=%.6f;SEGURO=%u;DETALHADO=%u;"
           "DIVERGENTES=%u;SSE_PREVISTO=%" PRIu64 ";SSE_PIXELS=%" PRIu64 ";PSNR=%.6f;ORIGEM=V0_FISICO;%s\n",
           nome, imagem->c, imagem->mv, c.bytes, c.limite, 8.0 * (double)c.bytes / n, c.seguro,
           c.detalhado, c.divergentes, c.sse_previsto, c.sse_pixels, psnr, aprovado ? "OK" : "FALHA");
}

static uint8_t sintetico(unsigned tipo, size_t x, size_t y, size_t lado, uint32_t *estado, int maxval) {
    unsigned valor;
    *estado = *estado * 1664525U + 1013904223U;
    switch (tipo) {
    case 0: valor = (unsigned)(x * 255U / (lado - 1U)); break;
    case 1: valor = *estado >> 24; break;
    case 2: valor = (x + y > lado) ? 200U : 30U; break;
    case 3: valor = ((x + y) % 2U) ? 255U : 0U; break;
    case 4: valor = (unsigned)((x * y) % 181U); break;
    case 5: valor = (unsigned)(128.0 + 100.0 * sin((double)x / 7.0) * cos((double)y / 11.0)) +
                    ((*estado >> 28) & 7U); break;
    default: valor = 77U; break;
    }
    if (valor > (unsigned)maxval) valor = (unsigned)maxval;
    return (uint8_t)valor;
}

static void testar_sinteticas(void) {
    static const struct { const char *nome; unsigned tipo; size_t lado; int maxval; } casos[] = {
        {"sintetica_gradiente_256", 0U, 256U, 255},
        {"sintetica_ruido_128", 1U, 128U, 255},
        {"sintetica_borda_512", 2U, 512U, 255},
        {"sintetica_xadrez_128", 3U, 128U, 255},
        {"sintetica_maxval180_128", 4U, 128U, 180},
        {"sintetica_textura_256", 5U, 256U, 255},
        {"sintetica_constante_1024", 6U, 1024U, 255},
    };
    size_t k;
    for (k = 0U; k < sizeof casos / sizeof casos[0]; k++) {
        struct pgm imagem = {0};
        size_t x, y;
        uint32_t estado = 42U;
        imagem.tipo = 5;
        imagem.c = (int)casos[k].lado;
        imagem.r = (int)casos[k].lado;
        imagem.mv = casos[k].maxval;
        imagem.pData = malloc(casos[k].lado * casos[k].lado);
        if (imagem.pData == NULL) {
            confere(false, "memoria para imagem sintetica");
            return;
        }
        for (y = 0U; y < casos[k].lado; y++) {
            for (x = 0U; x < casos[k].lado; x++) {
                imagem.pData[y * casos[k].lado + x] =
                    sintetico(casos[k].tipo, x, y, casos[k].lado, &estado, casos[k].maxval);
            }
        }
        relatar(casos[k].nome, &imagem, "build/bruno_v0_sintetica.bin");
        free(imagem.pData);
    }
}

static const char *nome_base(const char *caminho) {
    const char *p = caminho, *nome = caminho;
    for (; *p != '\0'; p++) {
        if (*p == '/' || *p == '\\') nome = p + 1;
    }
    return nome;
}

int main(int argc, char **argv) {
    int i;
    if (argc == 1) {
        testar_vetores();
        testar_quadrantes();
        testar_sinteticas();
    }
    for (i = 1; i < argc; i++) {
        struct pgm imagem = {0};
        ErroPGM erro = pgm_ler(argv[i], &imagem);
        char descricao[512];
        snprintf(descricao, sizeof descricao, "%s: leitura PGM", argv[i]);
        confere(erro == PGM_OK, descricao);
        if (erro != PGM_OK) continue;
        if (!pgm_dimensoes_trabalho(&imagem)) {
            printf("IMAGEM;%s;IGNORADA;dimensao fora de 128/256/512/1024\n", nome_base(argv[i]));
        } else {
            relatar(nome_base(argv[i]), &imagem, "build/bruno_v0_imagem.bin");
        }
        pgm_liberar(&imagem);
    }
    printf("TESTE;MODULO=BRUNO_V0;VERIFICACOES=%u;FALHAS=%u\n", verificacoes, falhas);
    return falhas == 0U ? 0 : 1;
}
