/*********************************************************/
/* Aluna: Ana Marcela Lucena Pontes                      */
/* Matricula: 20261045050426                             */
/* Aluno: Bruno Vinicius Peregrino Bomfim                */
/* Matricula: 20261045050043                             */
/* Aluno: Cauê Cavalcante Pereira                        */
/* Matricula: 20261045050612                             */
/* Aluno: Ruan Fernandes Azevedo                         */
/* Matricula: 20261045050353                             */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira            */
/* Compilador: gcc versao 13.3.0 [CONFERIR NA ENTREGA]   */
/*********************************************************/

#ifndef METRICAS_H
#define METRICAS_H

#include "imagem/pgm.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define METRICAS_PICO_PSNR 255.0
#define METRICAS_CSV_CABECALHO "imagem,largura,altura,bytes,bpp,mse,psnr,parametros"
#define METRICAS_PARAMETROS_PADRAO "nao_informado"
#define METRICAS_CSV_PADRAO "resultados.csv"

typedef enum {
    METRICAS_OK = 0,
    METRICAS_ERR_ARGUMENTO,
    METRICAS_ERR_DIMENSOES,
    METRICAS_ERR_MAXVAL,
    METRICAS_ERR_OVERFLOW,
    METRICAS_ERR_BINARIO_VAZIO,
    METRICAS_ERR_CAMPO_CSV,
    METRICAS_ERR_CSV_CABECALHO,
    METRICAS_ERR_CSV_INCOMPLETO,
    METRICAS_ERR_CSV_VAZIO,
    METRICAS_ERR_IO,
    METRICAS_ERR_MEMORIA,
    METRICAS_ERR_AMOSTRA,
    METRICAS_ERR_BINARIO_CSV
} MetricasErro;

typedef struct {
    size_t largura;
    size_t altura;
    uint64_t total_pixels;
    uint64_t bytes_bitstream;
    uint64_t sse;
    double mse;
    double psnr;
    bool psnr_infinito;
    double bpp;
} ResultadoMetricas;

MetricasErro metricas_calcular(const struct pgm *original,
                               const struct pgm *reconstruida,
                               uint64_t bytes_bitstream,
                               ResultadoMetricas *resultado_saida);

MetricasErro metricas_medir_tamanho_arquivo(const char *caminho,
                                            uint64_t *bytes_saida);

bool metricas_respeita_categoria_a(size_t largura,
                                   size_t altura,
                                   uint64_t bytes_bitstream);

bool metricas_respeita_categoria_b(size_t largura,
                                   size_t altura,
                                   uint64_t bytes_bitstream);

const char *metricas_nome_arquivo(const char *caminho);

bool metricas_campo_csv_valido(const char *texto);

MetricasErro metricas_formatar_linha_csv(const char *nome_imagem,
                                         const ResultadoMetricas *resultado,
                                         const char *parametros,
                                         char *buffer,
                                         size_t tamanho_buffer);

MetricasErro metricas_anexar_csv(const char *caminho_csv,
                                 const char *nome_imagem,
                                 const ResultadoMetricas *resultado,
                                 const char *parametros);

const char *metricas_mensagem_erro(MetricasErro erro);

#endif
