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
/* Compilador: gcc versao 13.3.0                         */
/*********************************************************/

#include "avaliacao/metricas.h"
#include "imagem/pgm.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    unsigned long verificacoes;
    unsigned long falhas;
} ResultadoTestes;

static void verificar(ResultadoTestes *resultado,
                      bool condicao,
                      const char *descricao) {
    resultado->verificacoes++;
    if (!condicao) {
        resultado->falhas++;
        fprintf(stderr, "FALHA: %s\n", descricao);
    }
}

static bool quase_igual(double a, double b, double tolerancia) {
    return fabs(a - b) <= tolerancia;
}

static bool gravar_bytes(const char *caminho, const void *dados, size_t tamanho) {
    FILE *f = fopen(caminho, "wb");
    if (f == NULL) {
        return false;
    }
    if (tamanho > 0U && fwrite(dados, 1U, tamanho, f) != tamanho) {
        fclose(f);
        return false;
    }
    return fclose(f) == 0;
}

static bool gravar_zeros(const char *caminho, size_t tamanho) {
    FILE *f = fopen(caminho, "wb");
    uint8_t bloco[1024];
    size_t restante = tamanho;

    if (f == NULL) {
        return false;
    }
    memset(bloco, 0x55, sizeof(bloco));
    while (restante > 0U) {
        size_t chunk = restante < sizeof(bloco) ? restante : sizeof(bloco);
        if (fwrite(bloco, 1U, chunk, f) != chunk) {
            fclose(f);
            return false;
        }
        restante -= chunk;
    }
    return fclose(f) == 0;
}

static char *ler_texto_completo(const char *caminho, size_t *tamanho_saida) {
    FILE *f;
    long tam;
    char *buf;

    *tamanho_saida = 0U;
    f = fopen(caminho, "rb");
    if (f == NULL) {
        return NULL;
    }
    if (fseek(f, 0L, SEEK_END) != 0) {
        fclose(f);
        return NULL;
    }
    tam = ftell(f);
    if (tam < 0L || fseek(f, 0L, SEEK_SET) != 0) {
        fclose(f);
        return NULL;
    }
    buf = malloc((size_t)tam + 1U);
    if (buf == NULL) {
        fclose(f);
        return NULL;
    }
    if (tam > 0L && fread(buf, 1U, (size_t)tam, f) != (size_t)tam) {
        free(buf);
        fclose(f);
        return NULL;
    }
    buf[(size_t)tam] = '\0';
    fclose(f);
    *tamanho_saida = (size_t)tam;
    return buf;
}

static bool arquivo_existe(const char *caminho) {
    FILE *f = fopen(caminho, "rb");
    if (f == NULL) {
        return false;
    }
    fclose(f);
    return true;
}

static size_t contar_caractere(const char *texto, char alvo) {
    size_t contagem = 0U;
    const char *p;

    for (p = texto; *p != '\0'; p++) {
        if (*p == alvo) {
            contagem++;
        }
    }
    return contagem;
}

static void testar_metricas_numericas(ResultadoTestes *resultado) {
    ResultadoMetricas res;

    /* 1. Imagens identicas 2x2: SSE=0, MSE=0, PSNR infinito. */
    {
        uint8_t p[4] = {10U, 20U, 30U, 40U};
        struct pgm img = {.c = 2U, .r = 2U, .mv = 255U, .pData = p};

        verificar(resultado, metricas_calcular(&img, &img, 1U, &res) == METRICAS_OK,
                  "numerico 1: imagens identicas retorna OK");
        verificar(resultado,
                  res.sse == 0U && quase_igual(res.mse, 0.0, 1e-12) &&
                  res.psnr_infinito && quase_igual(res.bpp, 2.0, 1e-12),
                  "numerico 1: SSE=0, MSE=0, psnr_infinito=true, bpp=2.0");
    }

    /* 2. Erro uniforme de magnitude 1: 100 vs {101, 99, 101, 99}. */
    {
        uint8_t orig_p[4] = {100U, 100U, 100U, 100U};
        uint8_t rec_p[4] = {101U, 99U, 101U, 99U};
        struct pgm orig = {.c = 2U, .r = 2U, .mv = 255U, .pData = orig_p};
        struct pgm rec = {.c = 2U, .r = 2U, .mv = 255U, .pData = rec_p};

        verificar(resultado, metricas_calcular(&orig, &rec, 1U, &res) == METRICAS_OK,
                  "numerico 2: erro +-1 retorna OK");
        verificar(resultado,
                  res.sse == 4U && quase_igual(res.mse, 1.0, 1e-12) &&
                  !res.psnr_infinito && quase_igual(res.psnr, 48.130804, 1e-5),
                  "numerico 2: SSE=4, MSE=1, PSNR~=48.130804");
    }

    /* 3. Um erro de magnitude 2: {50,50,50,50} vs {52,50,50,50}. */
    {
        uint8_t orig_p[4] = {50U, 50U, 50U, 50U};
        uint8_t rec_p[4] = {52U, 50U, 50U, 50U};
        struct pgm orig = {.c = 2U, .r = 2U, .mv = 255U, .pData = orig_p};
        struct pgm rec = {.c = 2U, .r = 2U, .mv = 255U, .pData = rec_p};

        verificar(resultado, metricas_calcular(&orig, &rec, 2U, &res) == METRICAS_OK,
                  "numerico 3: erro unico 2 retorna OK");
        verificar(resultado,
                  res.sse == 4U && quase_igual(res.mse, 1.0, 1e-12) &&
                  !res.psnr_infinito && quase_igual(res.psnr, 48.130804, 1e-5) &&
                  quase_igual(res.bpp, 4.0, 1e-12),
                  "numerico 3: SSE=4, MSE=1, PSNR~=48.130804, bpp=4.0");
    }

    /* 4. Erro maximo em metade dos pixels: {0,255,0,255} vs {255,255,0,0}. */
    {
        uint8_t orig_p[4] = {0U, 255U, 0U, 255U};
        uint8_t rec_p[4] = {255U, 255U, 0U, 0U};
        struct pgm orig = {.c = 2U, .r = 2U, .mv = 255U, .pData = orig_p};
        struct pgm rec = {.c = 2U, .r = 2U, .mv = 255U, .pData = rec_p};

        verificar(resultado, metricas_calcular(&orig, &rec, 2U, &res) == METRICAS_OK,
                  "numerico 4: erro maximo 50% retorna OK");
        verificar(resultado,
                  res.sse == 130050U && quase_igual(res.mse, 32512.5, 1e-12) &&
                  !res.psnr_infinito && quase_igual(res.psnr, 3.010300, 1e-5),
                  "numerico 4: SSE=130050, MSE=32512.5, PSNR~=3.010300");
    }

    /* 5. Figura 3 do professor (4x4): SSE=25681, MSE=1605.0625, PSNR~=16.075884. */
    {
        uint8_t fig3_orig[16] = {
            121U, 114U,  56U,  47U,
             37U, 200U, 247U, 255U,
             16U,   0U,  12U, 169U,
             43U,   5U,   7U, 251U
        };
        uint8_t fig3_rec[16] = {
            194U, 194U,  25U,  25U,
             25U, 194U, 194U, 194U,
             25U,  25U,  25U, 194U,
             25U,  25U,  25U, 194U
        };
        struct pgm orig = {.c = 4U, .r = 4U, .mv = 255U, .pData = fig3_orig};
        struct pgm rec = {.c = 4U, .r = 4U, .mv = 255U, .pData = fig3_rec};

        verificar(resultado, metricas_calcular(&orig, &rec, 4U, &res) == METRICAS_OK,
                  "numerico 5: Figura 3 retorna OK");
        verificar(resultado,
                  res.sse == 25681U && quase_igual(res.mse, 1605.0625, 1e-12) &&
                  !res.psnr_infinito && quase_igual(res.psnr, 16.075884, 1e-5) &&
                  quase_igual(res.bpp, 2.0, 1e-12),
                  "numerico 5: Figura 3 SSE=25681, MSE=1605.0625, PSNR~=16.075884");
    }

    /* 6. Maior caso previsto (1024x1024 toda 0 vs toda 255): SSE = 68.183.654.400. */
    {
        const size_t n = 1024U * 1024U;
        uint8_t *zeros = calloc(n, 1U);
        uint8_t *brancos = malloc(n);

        verificar(resultado, zeros != NULL && brancos != NULL, "numerico 6: alocar 1024x1024");
        if (zeros != NULL && brancos != NULL) {
            struct pgm orig = {.c = 1024U, .r = 1024U, .mv = 255U, .pData = zeros};
            struct pgm rec = {.c = 1024U, .r = 1024U, .mv = 255U, .pData = brancos};

            memset(brancos, 255, n);
            verificar(resultado, metricas_calcular(&orig, &rec, 262146U, &res) == METRICAS_OK,
                      "numerico 6: 1024x1024 extremo retorna OK");
            verificar(resultado,
                      res.sse == UINT64_C(68183654400) &&
                      quase_igual(res.mse, 65025.0, 1e-9) &&
                      !res.psnr_infinito && quase_igual(res.psnr, 0.0, 1e-9) &&
                      quase_igual(res.bpp, 2.0000152587890625, 1e-12),
                      "numerico 6: SSE=68183654400 (sem overflow 32-bit), MSE=65025, PSNR=0");
        }
        free(zeros);
        free(brancos);
    }
}

static void testar_bpp_real_e_categorias(ResultadoTestes *resultado) {
    const char *bin_4098 = "build/met_test_4098.bin";
    const char *bin_262146 = "build/met_test_262146.bin";
    uint64_t bytes = 0U;

    verificar(resultado, gravar_zeros(bin_4098, 4098U), "bpp real: criar arquivo 4098 bytes");
    verificar(resultado,
              metricas_medir_tamanho_arquivo(bin_4098, &bytes) == METRICAS_OK && bytes == 4098U,
              "bpp real: medir exatamente 4098 bytes");
    verificar(resultado,
              quase_igual((double)(bytes * 8U) / (double)(128U * 128U), 2.0009765625, 1e-12),
              "bpp real: 4098 bytes em 128x128 == 2.0009765625");
    verificar(resultado, !metricas_respeita_categoria_a(128U, 128U, 4098U),
              "categoria A: 4098 B em 128x128 excede 2.0 bpp");
    verificar(resultado, metricas_respeita_categoria_a(128U, 128U, 4096U),
              "categoria A: 4096 B em 128x128 respeita 2.0 bpp");
    verificar(resultado, !metricas_respeita_categoria_b(128U, 128U, 2049U),
              "categoria B: 2049 B em 128x128 excede 1.0 bpp");
    verificar(resultado, metricas_respeita_categoria_b(128U, 128U, 2048U),
              "categoria B: 2048 B em 128x128 respeita 1.0 bpp");

    verificar(resultado, gravar_zeros(bin_262146, 262146U), "bpp real: criar arquivo 262146 bytes");
    verificar(resultado,
              metricas_medir_tamanho_arquivo(bin_262146, &bytes) == METRICAS_OK && bytes == 262146U,
              "bpp real: medir exatamente 262146 bytes");
    verificar(resultado,
              quase_igual((double)(bytes * 8U) / (double)(1024U * 1024U), 2.0000152587890625, 1e-12),
              "bpp real: 262146 bytes em 1024x1024 == 2.0000152587890625");
    verificar(resultado, !metricas_respeita_categoria_a(1024U, 1024U, 262146U),
              "categoria A: 262146 B em 1024x1024 excede 2.0 bpp (sem mascara de arredondamento)");
    verificar(resultado, metricas_respeita_categoria_a(1024U, 1024U, 262144U),
              "categoria A: 262144 B em 1024x1024 respeita 2.0 bpp");

    verificar(resultado, gravar_zeros(bin_4098, 4096U), "medir: preparar tamanho de um buffer inteiro");
    verificar(resultado,
              metricas_medir_tamanho_arquivo(bin_4098, &bytes) == METRICAS_OK && bytes == 4096U,
              "medir: EOF exatamente na fronteira do buffer");

    /* Protecao contra overflow nas checagens de categoria. */
    verificar(resultado, !metricas_respeita_categoria_a(1024U, 1024U, UINT64_MAX),
              "categoria A: rejeita overflow de bytes");
    verificar(resultado, !metricas_respeita_categoria_b(1024U, 1024U, UINT64_MAX),
              "categoria B: rejeita overflow de bytes");

    remove(bin_4098);
    remove(bin_262146);
}

static void testar_api_erros_e_csv(ResultadoTestes *resultado) {
    uint8_t p4[4] = {10U, 20U, 30U, 40U};
    uint8_t p16[16] = {0U};
    struct pgm a = {.c = 2U, .r = 2U, .mv = 255U, .pData = p4};
    struct pgm b_dim = {.c = 4U, .r = 4U, .mv = 255U, .pData = p16};
    struct pgm b_max = {.c = 2U, .r = 2U, .mv = 200U, .pData = p4};
    struct pgm b_zero = {.c = 0U, .r = 2U, .mv = 255U, .pData = p4};
    ResultadoMetricas res;
    char linha[256];
    uint64_t bytes = 99U;
    size_t i;

    verificar(resultado, metricas_calcular(NULL, &a, 1U, &res) == METRICAS_ERR_ARGUMENTO, "API: orig NULL");
    verificar(resultado, metricas_calcular(&a, NULL, 1U, &res) == METRICAS_ERR_ARGUMENTO, "API: rec NULL");
    verificar(resultado, metricas_calcular(&a, &a, 1U, NULL) == METRICAS_ERR_ARGUMENTO, "API: res NULL");
    verificar(resultado, metricas_calcular(&a, &b_dim, 1U, &res) == METRICAS_ERR_DIMENSOES, "API: dimensoes diferentes");
    verificar(resultado, metricas_calcular(&b_zero, &b_zero, 1U, &res) == METRICAS_ERR_DIMENSOES, "API: largura zero");
    verificar(resultado, metricas_calcular(&a, &b_max, 1U, &res) == METRICAS_ERR_MAXVAL, "API: maxval diferente");
    verificar(resultado, metricas_calcular(&a, &a, 0U, &res) == METRICAS_ERR_BINARIO_VAZIO, "API: 0 bytes");
    {
        uint8_t excedente[] = {181U, 20U, 30U, 40U};
        struct pgm valida = {.c = 2U, .r = 2U, .mv = 180U, .pData = p4};
        struct pgm invalida = {.c = 2U, .r = 2U, .mv = 180U, .pData = excedente};
        verificar(resultado, metricas_calcular(&valida, &invalida, 1U, &res) == METRICAS_ERR_AMOSTRA,
                  "API: rejeita amostra reconstruida acima do maxval");
        verificar(resultado, metricas_calcular(&invalida, &valida, 1U, &res) == METRICAS_ERR_AMOSTRA,
                  "API: rejeita amostra original acima do maxval");
    }
    verificar(resultado, metricas_calcular(&a, &a, UINT64_MAX / 8U, &res) == METRICAS_OK &&
              res.bytes_bitstream == UINT64_MAX / 8U &&
              quase_igual(res.bpp / 0x1p62, 1.0, 1e-12),
              "API: maior contagem representavel em bits produz bpp valido");
    verificar(resultado, metricas_calcular(&a, &a, UINT64_MAX / 8U + 1U, &res) == METRICAS_ERR_OVERFLOW,
              "API: primeiro valor fora do limite de bits");
    verificar(resultado, !metricas_respeita_categoria_a(128U, 128U, 0U) &&
              !metricas_respeita_categoria_b(128U, 128U, 0U), "categorias: rejeitam arquivo vazio");
#if SIZE_MAX == UINT64_MAX
    verificar(resultado, metricas_respeita_categoria_a(SIZE_MAX, 1U, UINT64_MAX / 4U) &&
              !metricas_respeita_categoria_a(SIZE_MAX, 1U, UINT64_MAX / 4U + 1U),
              "categoria A: fronteira perto do maximo de uint64_t");
    verificar(resultado, metricas_respeita_categoria_b(SIZE_MAX, 1U, UINT64_MAX / 8U) &&
              !metricas_respeita_categoria_b(SIZE_MAX, 1U, UINT64_MAX / 8U + 1U),
              "categoria B: fronteira perto do maximo de uint64_t");
#endif
    verificar(resultado, metricas_calcular(&a, &a, UINT64_MAX, &res) == METRICAS_ERR_OVERFLOW, "API: overflow 8*bytes");

    verificar(resultado, metricas_medir_tamanho_arquivo(NULL, &bytes) == METRICAS_ERR_ARGUMENTO, "medir: caminho NULL");
    verificar(resultado, metricas_medir_tamanho_arquivo("build/nao_existe_met.bin", &bytes) == METRICAS_ERR_IO,
              "medir: arquivo inexistente");

    /* Validacao de nome/basename e campos proibidos no CSV. */
    verificar(resultado, strcmp(metricas_nome_arquivo("dados/oficiais/house.pgm"), "house.pgm") == 0,
              "basename: remove diretorios Unix");
    verificar(resultado, strcmp(metricas_nome_arquivo("simples.pgm"), "simples.pgm") == 0,
              "basename: mantem nome simples");
    verificar(resultado, !metricas_campo_csv_valido(""), "campo CSV: rejeita vazio");
    verificar(resultado, !metricas_campo_csv_valido("a,b"), "campo CSV: rejeita virgula");
    verificar(resultado, !metricas_campo_csv_valido("a\nb"), "campo CSV: rejeita LF");
    verificar(resultado, !metricas_campo_csv_valido("a\rb"), "campo CSV: rejeita CR");
    verificar(resultado, !metricas_campo_csv_valido("a\"b"), "campo CSV: rejeita aspas");
    verificar(resultado, metricas_campo_csv_valido("bloco=4;versao=A0"), "campo CSV: aceita valido");

    /* Formatacao da linha CSV com ponto decimal e 7 virgulas (8 colunas). */
    verificar(resultado, metricas_calcular(&a, &a, 1U, &res) == METRICAS_OK, "formatar: preparar MSE 0");
    verificar(resultado,
              metricas_formatar_linha_csv("teste.pgm", &res, "A0", linha, sizeof(linha)) == METRICAS_OK &&
              strcmp(linha, "teste.pgm,2,2,1,2.000000,0.0000,inf,A0") == 0 &&
              contar_caractere(linha, ',') == 7U,
              "formatar: linha CSV com inf, ponto decimal e 8 colunas");
    verificar(resultado,
              metricas_formatar_linha_csv("ruim,nome.pgm", &res, "A0", linha, sizeof(linha)) == METRICAS_ERR_CAMPO_CSV,
              "formatar: rejeita nome com virgula");
    verificar(resultado,
              metricas_formatar_linha_csv("teste.pgm", &res, "a,b", linha, sizeof(linha)) == METRICAS_ERR_CAMPO_CSV,
              "formatar: rejeita parametros com virgula");
    verificar(resultado,
              metricas_formatar_linha_csv("teste.pgm", &res, "A0", linha, 10U) == METRICAS_ERR_MEMORIA,
              "formatar: detecta buffer pequeno");

    for (i = 0U; i <= (size_t)METRICAS_ERR_BINARIO_CSV + 1U; i++) {
        verificar(resultado, strlen(metricas_mensagem_erro((MetricasErro)i)) > 0U,
                  "metricas_mensagem_erro retorna texto nao vazio");
    }
}

static void testar_cli_csv_e_erros(ResultadoTestes *resultado) {
    const char *orig_pgm = "build/met_test_orig.pgm";
    const char *rec_pgm = "build/met_test_rec.pgm";
    const char *diff_dim_pgm = "build/met_test_dim.pgm";
    const char *diff_max_pgm = "build/met_test_max.pgm";
    const char *trunc_pgm = "build/met_test_trunc.pgm";
    const char *bin_ok = "build/met_test_ok.bin";
    const char *bin_vazio = "build/met_test_vazio.bin";
    const char *csv_teste = "build/met_test_res.csv";
    const char *csv_vazio = "build/met_test_vazio.csv";
    const char *csv_ruim = "build/met_test_ruim.csv";
    const char *csv_sem_lf = "build/met_test_semlf.csv";
    const char *virgula_pgm = "build/met_test_com,virgula.pgm";
    uint8_t p_orig[4] = {100U, 100U, 100U, 100U};
    uint8_t p_rec[4] = {101U, 99U, 101U, 99U};
    uint8_t p16[16] = {0U};
    struct pgm img_orig = {.c = 2U, .r = 2U, .mv = 255U, .pData = p_orig};
    struct pgm img_rec = {.c = 2U, .r = 2U, .mv = 255U, .pData = p_rec};
    struct pgm img_dim = {.c = 4U, .r = 4U, .mv = 255U, .pData = p16};
    struct pgm img_max = {.c = 2U, .r = 2U, .mv = 200U, .pData = p_orig};
    char *conteudo = NULL;
    size_t tam = 0U;
    bool raiz_tinha_csv = arquivo_existe("resultados.csv");

    verificar(resultado, pgm_escrever(orig_pgm, &img_orig, PGM_FORMATO_P5) == PGM_OK, "CLI: gravar orig");
    verificar(resultado, pgm_escrever(rec_pgm, &img_rec, PGM_FORMATO_P5) == PGM_OK, "CLI: gravar rec");
    verificar(resultado, pgm_escrever(diff_dim_pgm, &img_dim, PGM_FORMATO_P5) == PGM_OK, "CLI: gravar dim");
    verificar(resultado, pgm_escrever(diff_max_pgm, &img_max, PGM_FORMATO_P5) == PGM_OK, "CLI: gravar max");
    verificar(resultado, pgm_escrever(virgula_pgm, &img_orig, PGM_FORMATO_P5) == PGM_OK, "CLI: gravar nome com virgula");
    verificar(resultado, gravar_bytes(trunc_pgm, "P5\n2 2\n255\nA", 12U), "CLI: gravar PGM truncado");
    verificar(resultado, gravar_zeros(bin_ok, 1U), "CLI: gravar bin 1 byte");
    verificar(resultado, gravar_bytes(bin_vazio, "", 0U), "CLI: gravar bin vazio");

    /* 1. Execucao basica com os 3 argumentos do PDF em diretorio isolado (sem tocar na raiz). */
    verificar(resultado, system("mkdir -p build/met_test_cwd") == 0, "CLI: criar dir isolado");
    remove("build/met_test_cwd/resultados.csv");
    verificar(resultado,
              system("cd build/met_test_cwd && ../../avaliador ../met_test_orig.pgm ../met_test_rec.pgm ../met_test_ok.bin >/dev/null") == 0,
              "CLI: chamada basica com 3 argumentos cria resultados.csv local");
    conteudo = ler_texto_completo("build/met_test_cwd/resultados.csv", &tam);
    verificar(resultado,
              conteudo != NULL &&
              strcmp(conteudo,
                     "imagem,largura,altura,bytes,bpp,mse,psnr,parametros\n"
                     "met_test_orig.pgm,2,2,1,2.000000,1.0000,48.130804,nao_informado\n") == 0,
              "CLI: conteudo exato do resultados.csv basico (cabecalho + nao_informado)");
    free(conteudo);
    remove("build/met_test_cwd/resultados.csv");
    verificar(resultado, system("rmdir build/met_test_cwd") == 0, "CLI: remover dir isolado");

    /* 2. Execucao com --csv e --parametros + acrescimo de 2a linha (mesma imagem -> inf). */
    remove(csv_teste);
    verificar(resultado,
              system("./avaliador build/met_test_orig.pgm build/met_test_rec.pgm build/met_test_ok.bin "
                     "--parametros 'bloco=4;versao=A0' --csv build/met_test_res.csv >/dev/null") == 0,
              "CLI: 1a linha com --parametros e --csv");
    verificar(resultado,
              system("./avaliador build/met_test_orig.pgm build/met_test_orig.pgm build/met_test_ok.bin "
                     "--csv build/met_test_res.csv --parametros identica >/dev/null") == 0,
              "CLI: 2a linha avaliando imagem contra ela mesma (MSE=0 -> inf)");
    conteudo = ler_texto_completo(csv_teste, &tam);
    verificar(resultado,
              conteudo != NULL &&
              strcmp(conteudo,
                     "imagem,largura,altura,bytes,bpp,mse,psnr,parametros\n"
                     "met_test_orig.pgm,2,2,1,2.000000,1.0000,48.130804,bloco=4;versao=A0\n"
                     "met_test_orig.pgm,2,2,1,2.000000,0.0000,inf,identica\n") == 0,
              "CLI: 2 linhas sem duplicar cabecalho, ponto decimal e inf");
    free(conteudo);

    /* 3. CSV existente vazio: rejeita e preserva 0 bytes. */
    verificar(resultado, gravar_bytes(csv_vazio, "", 0U), "CLI: criar CSV vazio");
    verificar(resultado,
              system("./avaliador build/met_test_orig.pgm build/met_test_rec.pgm build/met_test_ok.bin "
                     "--csv build/met_test_vazio.csv 2>/dev/null") != 0,
              "CLI: rejeita CSV existente vazio");
    conteudo = ler_texto_completo(csv_vazio, &tam);
    verificar(resultado, conteudo != NULL && tam == 0U, "CLI: CSV vazio preservado intacto");
    free(conteudo);

    /* 4. CSV com cabecalho incorreto: rejeita e preserva intacto. */
    verificar(resultado, gravar_bytes(csv_ruim, "col1,col2\n1,2\n", 14U), "CLI: criar CSV ruim");
    verificar(resultado,
              system("./avaliador build/met_test_orig.pgm build/met_test_rec.pgm build/met_test_ok.bin "
                     "--csv build/met_test_ruim.csv 2>/dev/null") != 0,
              "CLI: rejeita CSV com cabecalho incorreto");
    conteudo = ler_texto_completo(csv_ruim, &tam);
    verificar(resultado, conteudo != NULL && tam == 14U && strcmp(conteudo, "col1,col2\n1,2\n") == 0,
              "CLI: CSV com cabecalho incorreto preservado");
    free(conteudo);

    /* 5. CSV sem LF final: rejeita e preserva intacto. */
    {
        const char *sem_lf = "imagem,largura,altura,bytes,bpp,mse,psnr,parametros\na.pgm,2,2,1,2.000000,0.0000,inf,x";
        size_t tam_sem_lf = strlen(sem_lf);

        verificar(resultado, gravar_bytes(csv_sem_lf, sem_lf, tam_sem_lf), "CLI: criar CSV sem LF");
        verificar(resultado,
                  system("./avaliador build/met_test_orig.pgm build/met_test_rec.pgm build/met_test_ok.bin "
                         "--csv build/met_test_semlf.csv 2>/dev/null") != 0,
                  "CLI: rejeita CSV sem quebra de linha final");
        conteudo = ler_texto_completo(csv_sem_lf, &tam);
        verificar(resultado, conteudo != NULL && tam == tam_sem_lf && strcmp(conteudo, sem_lf) == 0,
                  "CLI: CSV sem LF preservado intacto");
        free(conteudo);
    }

    /* 6. Campos com virgula/LF, dimensoes, maxval, arquivos invalidos e CLI invalida. */
    verificar(resultado,
              system("./avaliador build/met_test_com,virgula.pgm build/met_test_orig.pgm build/met_test_ok.bin "
                     "--csv build/met_test_res.csv 2>/dev/null") != 0,
              "CLI: rejeita nome de imagem com virgula");
    verificar(resultado,
              system("./avaliador build/met_test_orig.pgm build/met_test_rec.pgm build/met_test_ok.bin "
                     "--parametros 'a,b' --csv build/met_test_res.csv 2>/dev/null") != 0,
              "CLI: rejeita --parametros com virgula");
    verificar(resultado,
              system("./avaliador build/met_test_orig.pgm build/met_test_dim.pgm build/met_test_ok.bin "
                     "--csv build/met_test_res.csv 2>/dev/null") != 0,
              "CLI: rejeita dimensoes diferentes");
    verificar(resultado,
              system("./avaliador build/met_test_orig.pgm build/met_test_max.pgm build/met_test_ok.bin "
                     "--csv build/met_test_res.csv 2>/dev/null") != 0,
              "CLI: rejeita maxval diferentes");
    verificar(resultado,
              system("./avaliador build/nao_existe.pgm build/met_test_rec.pgm build/met_test_ok.bin "
                     "--csv build/met_test_res.csv 2>/dev/null") != 0,
              "CLI: rejeita PGM ausente");
    verificar(resultado,
              system("./avaliador build/met_test_trunc.pgm build/met_test_rec.pgm build/met_test_ok.bin "
                     "--csv build/met_test_res.csv 2>/dev/null") != 0,
              "CLI: rejeita PGM truncado");
    verificar(resultado,
              system("./avaliador build/met_test_orig.pgm build/met_test_rec.pgm build/nao_existe.bin "
                     "--csv build/met_test_res.csv 2>/dev/null") != 0,
              "CLI: rejeita binario ausente");
    verificar(resultado,
              system("./avaliador build/met_test_orig.pgm build/met_test_rec.pgm build/met_test_vazio.bin "
                     "--csv build/met_test_res.csv 2>/dev/null") != 0,
              "CLI: rejeita binario vazio");
    verificar(resultado,
              system("./avaliador build/met_test_orig.pgm build/met_test_rec.pgm build "
                     "--csv build/met_test_res.csv 2>/dev/null") != 0,
              "CLI: rejeita diretorio como binario no Linux");
    verificar(resultado, system("./avaliador 2>/dev/null") != 0, "CLI: sem argumentos");
    verificar(resultado,
              system("./avaliador build/met_test_orig.pgm build/met_test_rec.pgm build/met_test_ok.bin --foo 2>/dev/null") != 0,
              "CLI: opcao desconhecida");
    verificar(resultado,
              system("./avaliador build/met_test_orig.pgm build/met_test_rec.pgm build/met_test_ok.bin --csv 2>/dev/null") != 0,
              "CLI: --csv sem argumento");

    /* 7. Protecao de arquivos: CSV igual a entrada (textual e alias ./), dir inexistente. */
    verificar(resultado,
              system("./avaliador build/met_test_orig.pgm build/met_test_rec.pgm build/met_test_ok.bin "
                     "--csv build/met_test_orig.pgm 2>/dev/null") != 0,
              "protecao: rejeita --csv textualmente igual a entrada PGM");
    verificar(resultado,
              system("./avaliador build/met_test_orig.pgm build/met_test_rec.pgm build/met_test_ok.bin "
                     "--csv build/./met_test_orig.pgm 2>/dev/null") != 0,
              "protecao: rejeita --csv alias ./ para PGM original");
    verificar(resultado,
              system("./avaliador build/met_test_orig.pgm build/met_test_rec.pgm build/met_test_ok.bin "
                     "--csv build/./met_test_ok.bin 2>/dev/null") != 0,
              "protecao: rejeita --csv alias ./ para binario");
    verificar(resultado,
              system("./avaliador build/met_test_orig.pgm build/met_test_rec.pgm build/met_test_ok.bin "
                     "--csv build/dir_inexistente_met/out.csv 2>/dev/null") != 0,
              "protecao: falha ao criar CSV em diretorio inexistente");

    {
        const char csv_parcial[] = METRICAS_CSV_CABECALHO "\nparcial,2\n";
        verificar(resultado, gravar_bytes(csv_ruim, csv_parcial, strlen(csv_parcial)),
                  "CLI: preparar linha parcial terminada em LF");
        verificar(resultado,
                  system("./avaliador build/met_test_orig.pgm build/met_test_rec.pgm build/met_test_ok.bin "
                         "--csv build/met_test_ruim.csv 2>/dev/null") != 0,
                  "CLI: rejeita registro com menos de oito campos mesmo com LF");
        conteudo = ler_texto_completo(csv_ruim, &tam);
        verificar(resultado, conteudo != NULL && strcmp(conteudo, csv_parcial) == 0,
                  "CLI: registro incompleto nao sofre alteracao");
        free(conteudo);
        verificar(resultado, metricas_medir_tamanho_arquivo(csv_ruim, &(uint64_t){0}) == METRICAS_ERR_BINARIO_CSV,
                  "medir: recusa cabecalho do CSV de resultados como binario");
    }
    verificar(resultado,
              system("./avaliador build/met_test_orig.pgm build/met_test_rec.pgm build/met_test_ok.bin "
                     "--csv --parametros 2>/dev/null") != 0,
              "CLI: outra opcao nao pode virar caminho de saida");
    verificar(resultado,
              system("./avaliador build/met_test_orig.pgm build/met_test_rec.pgm build/met_test_ok.bin "
                     "--parametros --csv 2>/dev/null") != 0,
              "CLI: outra opcao nao pode virar valor de --parametros");

    /* Confere que entradas continuam legiveis e sem corrupcao e raiz sem resultados.csv novo. */
    {
        struct pgm conf = {0};
        uint64_t b = 0U;
        verificar(resultado,
                  pgm_ler(orig_pgm, &conf) == PGM_OK && conf.c == 2U && conf.pData[0] == 100U,
                  "protecao: PGM original intacto apos testes negativos");
        pgm_liberar(&conf);
        verificar(resultado,
                  metricas_medir_tamanho_arquivo(bin_ok, &b) == METRICAS_OK && b == 1U,
                  "protecao: binario intacto apos testes negativos");
        verificar(resultado, raiz_tinha_csv == arquivo_existe("resultados.csv"),
                  "protecao: resultados.csv da raiz nao foi criado pelos testes");
    }

    remove(orig_pgm);
    remove(rec_pgm);
    remove(diff_dim_pgm);
    remove(diff_max_pgm);
    remove(trunc_pgm);
    remove(bin_ok);
    remove(bin_vazio);
    remove(csv_teste);
    remove(csv_vazio);
    remove(csv_ruim);
    remove(csv_sem_lf);
    remove(virgula_pgm);
}

static void testar_ponta_a_ponta_a0(ResultadoTestes *resultado) {
    const uint8_t fig3_orig[16] = {
        121U, 114U,  56U,  47U,
         37U, 200U, 247U, 255U,
         16U,   0U,  12U, 169U,
         43U,   5U,   7U, 251U
    };
    const char *dir = "build/met_test_e2e";
    const char *orig = "build/met_test_e2e/sintetica_128.pgm";
    const char *bin = "build/met_test_e2e/sintetica_128.bin";
    const char *rec_p5 = "build/met_test_e2e/sintetica_128_rec.pgm";
    const char *rec_p2 = "build/met_test_e2e/sintetica_128_rec_p2.pgm";
    const char *csv = "build/met_test_e2e/e2e.csv";
    struct pgm img = {0};
    char *conteudo = NULL;
    size_t tam = 0U;
    size_t l;
    size_t c;

    verificar(resultado, system("mkdir -p build/met_test_e2e") == 0, "E2E: criar dir temporario");
    remove(orig);
    remove(bin);
    remove(rec_p5);
    remove(rec_p2);
    remove(csv);

    /*
     * 128x128 com Figura 3 no bloco (0,0) e zeros nos outros 1023 blocos:
     * SSE = 25681, MSE = 25681 / 16384 = 1.56744384765625 -> 1.5674,
     * PSNR = 10 * log10(65025 / 1.56744384765625) = 16.0758841 + 30.1029996 = 46.178884,
     * bytes = 4098, bpp = 8 * 4098 / 16384 = 2.0009765625 -> 2.000977.
     */
    img.c = 128U;
    img.r = 128U;
    img.mv = 255U;
    img.pData = calloc(128U * 128U, 1U);
    verificar(resultado, img.pData != NULL, "E2E: alocar imagem 128x128");
    if (img.pData != NULL) {
        for (l = 0U; l < 4U; l++) {
            for (c = 0U; c < 4U; c++) {
                img.pData[l * 128U + c] = fig3_orig[l * 4U + c];
            }
        }
        verificar(resultado, pgm_escrever(orig, &img, PGM_FORMATO_P5) == PGM_OK, "E2E: gravar PGM 128x128");
        verificar(resultado,
                  system("./encoder build/met_test_e2e/sintetica_128.pgm build/met_test_e2e/sintetica_128.bin") == 0,
                  "E2E: encoder VOLANTE");
        verificar(resultado,
                  system("./decoder build/met_test_e2e/sintetica_128.bin build/met_test_e2e/sintetica_128_rec.pgm") == 0,
                  "E2E: decoder VOLANTE (P5)");
        verificar(resultado,
                  system("./decoder build/met_test_e2e/sintetica_128.bin build/met_test_e2e/sintetica_128_rec_p2.pgm --p2") == 0,
                  "E2E: decoder VOLANTE (P2)");
        verificar(resultado,
                  system("./avaliador build/met_test_e2e/sintetica_128.pgm build/met_test_e2e/sintetica_128_rec.pgm "
                         "build/met_test_e2e/sintetica_128.bin --parametros 'modo=volante;saida=P5' "
                         "--csv build/met_test_e2e/e2e.csv >/dev/null") == 0,
                  "E2E: avaliador sobre reconstrucao P5");
        verificar(resultado,
                  system("./avaliador build/met_test_e2e/sintetica_128.pgm build/met_test_e2e/sintetica_128_rec_p2.pgm "
                         "build/met_test_e2e/sintetica_128.bin --parametros 'modo=volante;saida=P2' "
                         "--csv build/met_test_e2e/e2e.csv >/dev/null") == 0,
                  "E2E: avaliador sobre reconstrucao P2");

        {
            struct pgm p2 = {0};
            struct pgm p5 = {0};
            uint64_t bytes_e2e = 0U;
            ResultadoMetricas met_e2e = {0};
            char linha_p5[256];
            char linha_p2[256];
            char esperado[640];
            verificar(resultado,
                      pgm_ler(rec_p2, &p2) == PGM_OK && pgm_ler(rec_p5, &p5) == PGM_OK &&
                      p2.c == 128U && p2.r == 128U &&
                      p2.c == p5.c && p2.r == p5.r &&
                      p2.mv == p5.mv &&
                      memcmp(p2.pData, p5.pData, 128U * 128U) == 0,
                      "E2E: reconstrucoes P2 e P5 equivalem pixel a pixel");
            verificar(resultado,
                      metricas_medir_tamanho_arquivo(bin, &bytes_e2e) == METRICAS_OK &&
                      metricas_respeita_categoria_b(128U, 128U, bytes_e2e) &&
                      metricas_calcular(&img, &p5, bytes_e2e, &met_e2e) == METRICAS_OK &&
                      metricas_formatar_linha_csv("sintetica_128.pgm", &met_e2e,
                                                  "modo=volante;saida=P5",
                                                  linha_p5, sizeof linha_p5) == METRICAS_OK &&
                      metricas_formatar_linha_csv("sintetica_128.pgm", &met_e2e,
                                                  "modo=volante;saida=P2",
                                                  linha_p2, sizeof linha_p2) == METRICAS_OK,
                      "E2E: metricas VOLANTE respeitam Categoria B");
            snprintf(esperado, sizeof esperado, "%s\n%s\n%s\n",
                     METRICAS_CSV_CABECALHO, linha_p5, linha_p2);
            conteudo = ler_texto_completo(csv, &tam);
            verificar(resultado,
                      conteudo != NULL && strcmp(conteudo, esperado) == 0,
                      "E2E: CSV confere exatamente com metricas VOLANTE (P5==P2, <= 1 bpp)");
            free(conteudo);
            pgm_liberar(&p2);
            pgm_liberar(&p5);
        }
    }

    pgm_liberar(&img);
    remove(orig);
    remove(bin);
    remove(rec_p5);
    remove(rec_p2);
    remove(csv);
    (void)dir;
    verificar(resultado, system("rmdir build/met_test_e2e") == 0, "E2E: limpar dir temporario");
}

int main(void) {
    ResultadoTestes resultado = {0UL, 0UL};

    testar_metricas_numericas(&resultado);
    testar_bpp_real_e_categorias(&resultado);
    testar_api_erros_e_csv(&resultado);
    testar_cli_csv_e_erros(&resultado);
    testar_ponta_a_ponta_a0(&resultado);

    printf("TESTE;MODULO=METRICAS;VERIFICACOES=%lu;FALHAS=%lu\n",
           resultado.verificacoes,
           resultado.falhas);

    return resultado.falhas != 0UL ? 1 : 0;
}
