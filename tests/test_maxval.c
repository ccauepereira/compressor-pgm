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
#include "volante/volante.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CAMINHO_P2 "build/maxval_tmp_p2.pgm"
#define CAMINHO_P5 "build/maxval_tmp_p5.pgm"
#define CAMINHO_RUIM "build/maxval_tmp_ruim.pgm"

static unsigned int verificacoes;
static unsigned int falhas;

static void conferir(bool condicao, const char *rotulo, const char *descricao) {
    verificacoes++;
    if (!condicao) {
        falhas++;
        printf("FALHA;%s;%s\n", rotulo, descricao);
    }
}

static bool mesma_imagem(const struct pgm *a, const struct pgm *b) {
    return a->c == b->c && a->r == b->r && a->mv == b->mv && a->pData != NULL &&
           b->pData != NULL && memcmp(a->pData, b->pData, (size_t)a->c * (size_t)a->r) == 0;
}

static uint8_t *codificar(const struct pgm *imagem, size_t *tamanho, VolanteErro *erro) {
    FILE *arquivo = tmpfile();
    uint8_t *dados = NULL;
    long fim;
    *tamanho = 0U;
    if (arquivo == NULL) {
        *erro = VOLANTE_ERR_IO;
        return NULL;
    }
    *erro = volante_codificar_imagem(imagem, arquivo);
    if (*erro == VOLANTE_OK && fseek(arquivo, 0L, SEEK_END) == 0 && (fim = ftell(arquivo)) > 0 &&
        fseek(arquivo, 0L, SEEK_SET) == 0) {
        dados = malloc((size_t)fim);
        if (dados != NULL && fread(dados, 1U, (size_t)fim, arquivo) == (size_t)fim) {
            *tamanho = (size_t)fim;
        } else {
            free(dados);
            dados = NULL;
        }
    }
    fclose(arquivo);
    return dados;
}

static VolanteErro decodificar(const uint8_t *dados, size_t tamanho, struct pgm *saida) {
    FILE *arquivo = tmpfile();
    VolanteErro erro = VOLANTE_ERR_IO;
    if (arquivo == NULL) {
        return erro;
    }
    if (fwrite(dados, 1U, tamanho, arquivo) == tamanho && fseek(arquivo, 0L, SEEK_SET) == 0) {
        erro = volante_decodificar_imagem(arquivo, saida);
    }
    fclose(arquivo);
    return erro;
}

static void examinar(const char *nome, const struct pgm *original) {
    size_t total = (size_t)original->c * (size_t)original->r;
    unsigned int minimo = 255U, maximo = 0U;
    struct pgm p2 = {0}, p5 = {0}, reconstruida = {0};
    struct pgm copia = *original;
    size_t tamanho = 0U;
    VolanteErro erro_volante;
    uint8_t *dados;
    ResultadoMetricas metricas = {0};
    double psnr_maxval = 0.0;

    for (size_t i = 0U; i < total; i++) {
        minimo = original->pData[i] < minimo ? original->pData[i] : minimo;
        maximo = original->pData[i] > maximo ? original->pData[i] : maximo;
    }
    conferir(maximo <= (unsigned int)original->mv, nome, "nenhuma amostra acima do maxval");

    copia.tipo = PGM_FORMATO_P2;
    remove(CAMINHO_P2);
    remove(CAMINHO_P5);
    conferir(pgm_escrever(CAMINHO_P2, &copia, PGM_FORMATO_P2) == PGM_OK, nome, "gravou P2");
    conferir(pgm_ler(CAMINHO_P2, &p2) == PGM_OK, nome, "leu P2");
    if (p2.pData != NULL) {
        conferir(mesma_imagem(original, &p2), nome, "P2 preserva maxval e pixels");
        conferir(pgm_escrever(CAMINHO_P5, &p2, PGM_FORMATO_P5) == PGM_OK, nome, "gravou P5");
        conferir(pgm_ler(CAMINHO_P5, &p5) == PGM_OK, nome, "leu P5");
        conferir(p5.pData != NULL && mesma_imagem(original, &p5), nome,
                 "P5 -> P2 -> P5 preserva maxval e pixels");
    }
    remove(CAMINHO_P2);
    remove(CAMINHO_P5);

    dados = codificar(original, &tamanho, &erro_volante);
    conferir(erro_volante == VOLANTE_OK && dados != NULL, nome, "VOLANTE codificou");
    if (dados != NULL) {
        bool explicito = (dados[1] & 1U) != 0U;
        conferir(dados[0] == 0xABU, nome, "assinatura do bitstream");
        conferir(explicito == (original->mv != 255), nome, "flag de maxval explicito no cabecalho");
        conferir(!explicito || dados[2] == (uint8_t)original->mv, nome,
                 "byte de maxval no cabecalho igual ao da imagem");
        conferir(decodificar(dados, tamanho, &reconstruida) == VOLANTE_OK, nome, "VOLANTE decodificou");
    }
    if (reconstruida.pData != NULL) {
        bool dentro = true;
        for (size_t i = 0U; i < total; i++) {
            dentro = dentro && reconstruida.pData[i] <= (unsigned int)reconstruida.mv;
        }
        conferir(reconstruida.mv == original->mv, nome, "decoder devolve o mesmo maxval");
        conferir(dentro, nome, "pixels reconstruidos nao passam do maxval");
        conferir(metricas_calcular(original, &reconstruida, (uint64_t)tamanho, &metricas) ==
                     METRICAS_OK,
                 nome, "avaliador aceitou o par");
        if (!metricas.psnr_infinito && metricas.mse > 0.0) {
            psnr_maxval = 10.0 * log10(((double)original->mv * (double)original->mv) / metricas.mse);
        }
    }
    printf("%s;lado=%d;maxval=%d;min=%u;max=%u;maxval_atingido=%s;cabecalho=%s;bytes=%zu;"
           "psnr_pico255=%.4f;psnr_pico_maxval=%.4f\n",
           nome, original->c, original->mv, minimo, maximo,
           maximo == (unsigned int)original->mv ? "sim" : "nao",
           original->mv == 255 ? "2B" : "3B", tamanho,
           metricas.psnr_infinito ? INFINITY : metricas.psnr,
           metricas.psnr_infinito ? INFINITY : psnr_maxval);
    free(dados);
    pgm_liberar(&p2);
    pgm_liberar(&p5);
    pgm_liberar(&reconstruida);
}

static bool gravar_bruto(const char *caminho, const char *texto) {
    FILE *arquivo = fopen(caminho, "wb");
    bool ok;
    if (arquivo == NULL) {
        return false;
    }
    ok = fputs(texto, arquivo) >= 0;
    return fclose(arquivo) == 0 && ok;
}

static void testar_rejeicoes(void) {
    static const struct {
        const char *conteudo;
        ErroPGM esperado;
        const char *descricao;
    } casos[] = {
        {"P2\n2 1\n0\n0 0\n", PGM_MAXVAL, "maxval 0 rejeitado"},
        {"P2\n2 1\n256\n0 0\n", PGM_MAXVAL, "maxval 256 rejeitado"},
        {"P2\n2 1\n15\n3 16\n", PGM_AMOSTRA, "amostra acima do maxval rejeitada"},
        {"P2\n2 1\n15\n3 15\n", PGM_OK, "amostra igual ao maxval aceita"},
        {"P2\n2 1\n1\n0 1\n", PGM_OK, "maxval 1 aceito"},
    };
    uint8_t pixels[128U * 128U];
    struct pgm imagem = {PGM_FORMATO_P5, 128, 128, 100, pixels};
    struct pgm outra = {PGM_FORMATO_P5, 128, 128, 101, pixels};
    ResultadoMetricas metricas;
    size_t tamanho;
    VolanteErro erro;
    uint8_t *dados;

    for (size_t i = 0U; i < sizeof casos / sizeof casos[0]; i++) {
        struct pgm lida = {0};
        conferir(gravar_bruto(CAMINHO_RUIM, casos[i].conteudo), "rejeicoes", "gravou arquivo de teste");
        conferir(pgm_ler(CAMINHO_RUIM, &lida) == casos[i].esperado, "rejeicoes", casos[i].descricao);
        pgm_liberar(&lida);
    }
    remove(CAMINHO_RUIM);

    memset(pixels, 50, sizeof pixels);
    pixels[777] = 101U;
    dados = codificar(&imagem, &tamanho, &erro);
    conferir(dados == NULL && erro == VOLANTE_ERR_TOM_FORA_FAIXA, "rejeicoes",
             "encoder VOLANTE recusa pixel acima do maxval");
    free(dados);
    pixels[777] = 50U;
    imagem.mv = 0;
    dados = codificar(&imagem, &tamanho, &erro);
    conferir(dados == NULL && erro == VOLANTE_ERR_MAXVAL, "rejeicoes", "encoder VOLANTE recusa maxval 0");
    free(dados);
    imagem.mv = 256;
    dados = codificar(&imagem, &tamanho, &erro);
    conferir(dados == NULL && erro == VOLANTE_ERR_MAXVAL, "rejeicoes", "encoder VOLANTE recusa maxval 256");
    free(dados);
    imagem.mv = 100;
    conferir(metricas_calcular(&imagem, &outra, 100U, &metricas) == METRICAS_ERR_MAXVAL, "rejeicoes",
             "avaliador recusa maxval diferente entre original e reconstruida");
}

static void testar_sinteticas(void) {
    static const int maxvals[] = {1, 2, 15, 100, 180, 254, 255};
    static const int lados[] = {128, 256};
    for (size_t l = 0U; l < sizeof lados / sizeof lados[0]; l++) {
        for (size_t m = 0U; m < sizeof maxvals / sizeof maxvals[0]; m++) {
            for (int abaixo = 0; abaixo < 2; abaixo++) {
                char nome[64];
                size_t lado = (size_t)lados[l];
                int teto = abaixo ? (maxvals[m] > 1 ? maxvals[m] - 1 : maxvals[m]) : maxvals[m];
                struct pgm imagem = {PGM_FORMATO_P5, lados[l], lados[l], maxvals[m], NULL};
                imagem.pData = malloc(lado * lado);
                if (imagem.pData == NULL) {
                    conferir(false, "sintetica", "memoria");
                    return;
                }
                for (size_t y = 0U; y < lado; y++) {
                    for (size_t x = 0U; x < lado; x++) {
                        imagem.pData[y * lado + x] =
                            (uint8_t)(((x * 7U + y * 3U + (x * y) % 11U) % (lado + 1U)) *
                                      (size_t)teto / lado);
                    }
                }
                snprintf(nome, sizeof nome, "sintetica_%d_mv%d_%s", lados[l], maxvals[m],
                         abaixo ? "teto_abaixo" : "teto_atingido");
                examinar(nome, &imagem);
                free(imagem.pData);
            }
        }
    }
}

int main(int argc, char **argv) {
    size_t arquivos = 0U;
    if (argc == 1) {
        testar_rejeicoes();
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
        examinar(metricas_nome_arquivo(argv[i]), &imagem);
        pgm_liberar(&imagem);
    }
    printf("TESTE;MODULO=MAXVAL;VERIFICACOES=%u;FALHAS=%u;ARQUIVOS=%zu\n", verificacoes, falhas,
           arquivos);
    return falhas == 0U ? 0 : 1;
}
