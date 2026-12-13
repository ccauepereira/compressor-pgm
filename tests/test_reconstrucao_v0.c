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

#include "formato_v0.h"
#include "metricas.h"
#include "pgm.h"

#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned int verificacoes;
static unsigned int falhas;

static void conferir(bool condicao, const char *rotulo, const char *descricao) {
    verificacoes++;
    if (!condicao) {
        falhas++;
        printf("FALHA;%s;%s\n", rotulo, descricao);
    }
}

typedef struct {
    const uint8_t *dados;
    size_t tamanho;
    size_t posicao_bit;
} LeitorRef;

static bool ler_ref(LeitorRef *leitor, unsigned int quantidade, uint32_t *valor) {
    uint32_t resultado = 0U;
    for (unsigned int i = 0U; i < quantidade; i++) {
        size_t byte = leitor->posicao_bit / 8U;
        unsigned int deslocamento = 7U - (unsigned int)(leitor->posicao_bit % 8U);
        if (byte >= leitor->tamanho) {
            return false;
        }
        resultado = (resultado << 1) | ((leitor->dados[byte] >> deslocamento) & 1U);
        leitor->posicao_bit++;
    }
    *valor = resultado;
    return true;
}

typedef struct {
    size_t lado;
    unsigned int maxval;
    bool maxval_explicito;
    uint8_t *pixels;
    uint8_t *modos;
    size_t macroblocos;
    size_t promovidos;
    uint64_t bits_usados;
} ReconstrucaoRef;

static bool reconstruir_quadrante(LeitorRef *leitor, unsigned int maxval, uint8_t *destino,
                                  size_t passo) {
    uint32_t t0, t1, bit;
    if (!ler_ref(leitor, 8U, &t0) || !ler_ref(leitor, 8U, &t1) || t0 > maxval || t1 > maxval) {
        return false;
    }
    for (size_t i = 0U; i < 16U; i++) {
        uint32_t tom = t0;
        if (i > 0U && t0 != t1) {
            if (!ler_ref(leitor, 1U, &bit)) {
                return false;
            }
            tom = bit ? t1 : t0;
        }
        destino[(i / 4U) * passo + (i % 4U)] = (uint8_t)tom;
    }
    return true;
}

static bool decodificar_referencia(const uint8_t *dados, size_t tamanho, ReconstrucaoRef *ref) {
    static const size_t lados[4] = {128U, 256U, 512U, 1024U};
    LeitorRef leitor = {dados, tamanho, 0U};
    uint32_t assinatura, versao, codigo_lado, codigo_bloco, flag, valor;
    memset(ref, 0, sizeof *ref);
    if (!ler_ref(&leitor, 8U, &assinatura) || assinatura != 0xABU ||
        !ler_ref(&leitor, 3U, &versao) || versao != 3U ||
        !ler_ref(&leitor, 2U, &codigo_lado) ||
        !ler_ref(&leitor, 2U, &codigo_bloco) || codigo_bloco != 1U ||
        !ler_ref(&leitor, 1U, &flag)) {
        return false;
    }
    ref->lado = lados[codigo_lado];
    ref->maxval = 255U;
    ref->maxval_explicito = flag != 0U;
    if (flag) {
        if (!ler_ref(&leitor, 8U, &valor) || valor == 0U || valor == 255U) {
            return false;
        }
        ref->maxval = valor;
    }
    ref->macroblocos = (ref->lado / 8U) * (ref->lado / 8U);
    ref->pixels = malloc(ref->lado * ref->lado);
    ref->modos = malloc(ref->macroblocos);
    if (ref->pixels == NULL || ref->modos == NULL) {
        return false;
    }
    for (size_t m = 0U; m < ref->macroblocos; m++) {
        size_t y0 = (m / (ref->lado / 8U)) * 8U;
        size_t x0 = (m % (ref->lado / 8U)) * 8U;
        uint8_t *origem = ref->pixels + y0 * ref->lado + x0;
        uint32_t modo;
        if (!ler_ref(&leitor, 1U, &modo)) {
            return false;
        }
        ref->modos[m] = (uint8_t)modo;
        if (modo == 0U) {
            if (!ler_ref(&leitor, 8U, &valor) || valor > ref->maxval) {
                return false;
            }
            for (size_t dy = 0U; dy < 8U; dy++) {
                memset(origem + dy * ref->lado, (int)valor, 8U);
            }
        } else {
            ref->promovidos++;
            for (size_t q = 0U; q < 4U; q++) {
                uint8_t *destino = origem + (q / 2U) * 4U * ref->lado + (q % 2U) * 4U;
                if (!reconstruir_quadrante(&leitor, ref->maxval, destino, ref->lado)) {
                    return false;
                }
            }
        }
    }
    ref->bits_usados = leitor.posicao_bit;
    while (leitor.posicao_bit % 8U != 0U) {
        if (!ler_ref(&leitor, 1U, &valor) || valor != 0U) {
            return false;
        }
    }
    return leitor.posicao_bit / 8U == tamanho;
}

static uint64_t sse_pixels(const uint8_t *a, const uint8_t *b, size_t total) {
    uint64_t soma = 0U;
    for (size_t i = 0U; i < total; i++) {
        int64_t d = (int64_t)a[i] - (int64_t)b[i];
        soma += (uint64_t)(d * d);
    }
    return soma;
}

static uint8_t *gravar_em_memoria(const struct pgm *imagem, bool volente, size_t *tamanho) {
    FILE *arquivo = tmpfile();
    uint8_t *dados = NULL;
    long fim;
    A1Erro erro;
    if (arquivo == NULL) {
        return NULL;
    }
    erro = volente ? v0_codificar_volente(imagem, arquivo) : v0_codificar_base(imagem, arquivo);
    if (erro == A1_OK && fseek(arquivo, 0L, SEEK_END) == 0 && (fim = ftell(arquivo)) > 0 &&
        fseek(arquivo, 0L, SEEK_SET) == 0) {
        dados = malloc((size_t)fim);
        if (dados != NULL && fread(dados, 1U, (size_t)fim, arquivo) != (size_t)fim) {
            free(dados);
            dados = NULL;
        }
        *tamanho = (size_t)fim;
    }
    fclose(arquivo);
    return dados;
}

static A1Erro decodificar_oficial(const uint8_t *dados, size_t tamanho, struct pgm *saida) {
    FILE *arquivo = tmpfile();
    A1Erro erro = A1_ERR_IO;
    if (arquivo == NULL) {
        return erro;
    }
    if (fwrite(dados, 1U, tamanho, arquivo) == tamanho && fflush(arquivo) == 0 &&
        fseek(arquivo, 0L, SEEK_SET) == 0) {
        erro = formato_decodificar_imagem(arquivo, saida);
    }
    fclose(arquivo);
    return erro;
}

static void avaliar(const char *nome, const struct pgm *original, bool volente) {
    char rotulo[256];
    size_t lado = (size_t)original->c;
    size_t total = lado * lado;
    size_t tamanho = 0U;
    size_t divergentes = 0U;
    size_t blocos_sse_errado = 0U;
    uint64_t sse_real, sse_previsto = 0U;
    uint8_t *dados;
    struct pgm decodificada = {0};
    ReconstrucaoRef ref;
    ResultadoMetricas metricas;
    bool ref_ok;

    snprintf(rotulo, sizeof rotulo, "%s;%s", nome, volente ? "volente" : "base");
    dados = gravar_em_memoria(original, volente, &tamanho);
    conferir(dados != NULL, rotulo, "encoder V0 gerou o bitstream");
    if (dados == NULL) {
        return;
    }
    conferir(decodificar_oficial(dados, tamanho, &decodificada) == A1_OK, rotulo,
             "decoder oficial aceitou o bitstream");
    ref_ok = decodificar_referencia(dados, tamanho, &ref);
    conferir(ref_ok, rotulo, "decoder de referencia independente aceitou o bitstream");
    if (decodificada.pData == NULL || !ref_ok) {
        free(ref.pixels);
        free(ref.modos);
        free(dados);
        pgm_liberar(&decodificada);
        return;
    }
    conferir(decodificada.c == original->c && decodificada.r == original->r, rotulo,
             "dimensoes preservadas");
    conferir(decodificada.mv == original->mv && ref.maxval == (unsigned int)original->mv, rotulo,
             "maxval preservado no cabecalho e na imagem");
    conferir(ref.maxval_explicito == (original->mv != 255), rotulo,
             "flag de maxval explicito coerente");
    for (size_t i = 0U; i < total; i++) {
        if (decodificada.pData[i] != ref.pixels[i]) {
            divergentes++;
        }
    }
    conferir(divergentes == 0U, rotulo, "pixels do decoder iguais a referencia independente");
    for (size_t m = 0U; m < ref.macroblocos; m++) {
        size_t y0 = (m / (lado / 8U)) * 8U;
        size_t x0 = (m % (lado / 8U)) * 8U;
        V0OpcoesMacrobloco opcoes;
        uint64_t sse_bloco = 0U;
        if (v0_analisar_macrobloco(original->pData + y0 * lado + x0, lado,
                                   (unsigned int)original->mv, &opcoes) != A1_OK) {
            blocos_sse_errado++;
            continue;
        }
        for (size_t dy = 0U; dy < 8U; dy++) {
            sse_bloco += sse_pixels(original->pData + (y0 + dy) * lado + x0,
                                    decodificada.pData + (y0 + dy) * lado + x0, 8U);
        }
        uint64_t esperado = ref.modos[m] ? opcoes.sse_detalhado : opcoes.sse_seguro;
        sse_previsto += esperado;
        if (sse_bloco != esperado) {
            blocos_sse_errado++;
        }
    }
    sse_real = sse_pixels(original->pData, decodificada.pData, total);
    conferir(blocos_sse_errado == 0U, rotulo, "SSE de cada macrobloco igual ao previsto pelo encoder");
    conferir(sse_real == sse_previsto, rotulo, "SSE total dos pixels igual ao previsto pelo encoder");
    conferir(metricas_calcular(original, &decodificada, (uint64_t)tamanho, &metricas) == METRICAS_OK,
             rotulo, "metricas_calcular aceitou o par");
    conferir(metricas.sse == sse_real, rotulo, "SSE do avaliador igual ao SSE dos pixels");
    conferir(metricas.psnr_infinito == (sse_real == 0U), rotulo, "PSNR infinito so com SSE zero");
    conferir((uint64_t)tamanho == (ref.bits_usados + 7U) / 8U, rotulo,
             "bytes do arquivo iguais aos bits usados arredondados");
    conferir((uint64_t)tamanho <= (uint64_t)total / 8U, rotulo, "arquivo dentro de 1 bpp");
    conferir(metricas_respeita_categoria_b(lado, lado, (uint64_t)tamanho), rotulo,
             "metricas confirma a Categoria B");
    if (!volente) {
        conferir(ref.promovidos == 0U, rotulo, "Base B nao promove macroblocos");
    }
    printf("%s;lado=%zu;maxval=%d;bytes=%zu;limite=%zu;promovidos=%zu/%zu;"
           "sse_pixels=%" PRIu64 ";sse_previsto=%" PRIu64 ";sse_avaliador=%" PRIu64
           ";pixels_divergentes=%zu\n",
           rotulo, lado, original->mv, tamanho, total / 8U, ref.promovidos, ref.macroblocos,
           sse_real, sse_previsto, metricas.sse, divergentes);
    free(ref.pixels);
    free(ref.modos);
    free(dados);
    pgm_liberar(&decodificada);
}

static uint32_t semente = 12345U;

static uint32_t aleatorio(void) {
    semente = semente * 1103515245U + 12345U;
    return (semente >> 16) & 0x7FFFU;
}

static uint8_t amostra(int padrao, size_t y, size_t x, size_t lado, unsigned int maxval) {
    switch (padrao) {
        case 0:
            return (uint8_t)(((x + y) * maxval) / (2U * lado - 2U));
        case 1:
            return (uint8_t)((((x / 3U) + (y / 5U)) % 2U) ? maxval : 0U);
        case 2:
            return (uint8_t)(aleatorio() % (maxval + 1U));
        case 3:
            return (uint8_t)(x < y ? maxval / 4U : (x * 3U + y) % (maxval + 1U));
        case 4:
            return (uint8_t)(maxval / 2U);
        default:
            return (uint8_t)((y % 8U < 4U ? (x % 8U < 4U ? 10U : 200U) : (x % 8U < 4U ? 90U : 30U)) *
                             maxval / 255U);
    }
}

static void testar_sinteticas(void) {
    static const size_t lados[] = {128U, 256U, 512U, 1024U};
    static const unsigned int maxvals[] = {255U, 254U, 180U, 15U, 1U};
    static const char *padroes[] = {"gradiente", "xadrez", "ruido", "diagonal", "constante",
                                    "quadrantes"};
    for (size_t l = 0U; l < sizeof lados / sizeof lados[0]; l++) {
        for (size_t m = 0U; m < sizeof maxvals / sizeof maxvals[0]; m++) {
            for (int p = 0; p < 6; p++) {
                char nome[96];
                struct pgm imagem = {5, (int)lados[l], (int)lados[l], (int)maxvals[m], NULL};
                if (lados[l] == 1024U && p != 2 && p != 3) {
                    continue;
                }
                imagem.pData = malloc(lados[l] * lados[l]);
                if (imagem.pData == NULL) {
                    conferir(false, "sintetica", "memoria");
                    return;
                }
                for (size_t y = 0U; y < lados[l]; y++) {
                    for (size_t x = 0U; x < lados[l]; x++) {
                        imagem.pData[y * lados[l] + x] = amostra(p, y, x, lados[l], maxvals[m]);
                    }
                }
                snprintf(nome, sizeof nome, "sintetica_%s_%zu_mv%u", padroes[p], lados[l],
                         maxvals[m]);
                avaliar(nome, &imagem, false);
                avaliar(nome, &imagem, true);
                free(imagem.pData);
            }
        }
    }
}

static void testar_quadrantes_assimetricos(void) {
    struct pgm imagem = {5, 128, 128, 255, NULL};
    struct pgm decodificada = {0};
    size_t tamanho = 0U;
    uint8_t *dados;
    imagem.pData = calloc(128U * 128U, 1U);
    if (imagem.pData == NULL) {
        conferir(false, "quadrantes", "memoria");
        return;
    }
    for (size_t y = 0U; y < 128U; y++) {
        for (size_t x = 0U; x < 128U; x++) {
            size_t q = ((y % 8U) / 4U) * 2U + (x % 8U) / 4U;
            imagem.pData[y * 128U + x] = (uint8_t)(q * 60U + ((x + y) % 2U) * 5U);
        }
    }
    dados = gravar_em_memoria(&imagem, true, &tamanho);
    conferir(dados != NULL && decodificar_oficial(dados, tamanho, &decodificada) == A1_OK,
             "quadrantes", "ida e volta do macrobloco assimetrico");
    if (decodificada.pData != NULL) {
        conferir(decodificada.pData[0] < 10U && decodificada.pData[4] >= 55U &&
                     decodificada.pData[4] < 70U && decodificada.pData[4U * 128U] >= 115U &&
                     decodificada.pData[4U * 128U] < 130U &&
                     decodificada.pData[4U * 128U + 4U] >= 175U,
                 "quadrantes", "ordem TL TR BL BR no raster");
    }
    avaliar("sintetica_quadrantes_assimetricos_128", &imagem, true);
    free(dados);
    free(imagem.pData);
    pgm_liberar(&decodificada);
}

int main(int argc, char **argv) {
    size_t arquivos = 0U;
    if (argc == 1) {
        testar_quadrantes_assimetricos();
        testar_sinteticas();
    }
    for (int i = 1; i < argc; i++) {
        struct pgm imagem = {0};
        ErroPGM erro = pgm_ler(argv[i], &imagem);
        conferir(erro == PGM_OK, argv[i], "leitura do PGM");
        if (erro != PGM_OK) {
            continue;
        }
        if (!pgm_dimensoes_trabalho(&imagem)) {
            printf("IGNORADA;%s;dimensoes fora do padrao do trabalho\n", argv[i]);
            pgm_liberar(&imagem);
            continue;
        }
        arquivos++;
        avaliar(metricas_nome_arquivo(argv[i]), &imagem, false);
        avaliar(metricas_nome_arquivo(argv[i]), &imagem, true);
        pgm_liberar(&imagem);
    }
    printf("TESTE;MODULO=RECONSTRUCAO_V0;VERIFICACOES=%u;FALHAS=%u;ARQUIVOS=%zu\n",
           verificacoes, falhas, arquivos);
    return falhas == 0U ? 0 : 1;
}
