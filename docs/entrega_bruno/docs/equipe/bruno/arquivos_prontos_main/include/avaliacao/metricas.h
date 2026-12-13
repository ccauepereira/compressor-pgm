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

#ifndef METRICAS_H
#define METRICAS_H

#include "imagem/pgm.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Constantes de avaliacao conforme as secoes 2.2 e 3.3 do enunciado. */
#define METRICAS_PICO_PSNR 255.0
#define METRICAS_CSV_CABECALHO "imagem,largura,altura,bytes,bpp,mse,psnr,parametros"
#define METRICAS_PARAMETROS_PADRAO "nao_informado"
#define METRICAS_CSV_PADRAO "resultados.csv"

/*
 * Contrato do modulo de metricas:
 * - MSE = SSE / (largura * altura), com SSE acumulado em uint64_t para evitar
 *   overflow em 1024x1024 (SSE maximo = 68.183.654.400 > UINT32_MAX).
 * - PSNR = 10 * log10(255^2 / MSE) com pico 255 conforme secao 2.2 do PDF.
 *   Quando SSE == 0, psnr_infinito e marcado como true sem divisao por zero
 *   (no CSV grava provisoriamente "inf", sujeito a confirmacao do professor).
 * - bpp = 8 * bytes_bitstream / (largura * altura), usando o tamanho fisico
 *   completo contado com fread. O calculo aceita 1..UINT64_MAX/8 bytes
 *   e converte o total de bits para double apos o produto inteiro verificado.
 *   A checagem de categorias exige dimensoes positivas e bytes nao nulos.
 * - A medicao rejeita arquivo que comece com o cabecalho exato deste CSV.
 * - Como decisao inicial da equipe (a confirmar com o professor), exige-se
 *   maxval igual entre original e reconstruida (isolado em METRICAS_ERR_MAXVAL).
 * - Politica do CSV: inexistente -> cria com cabecalho via "wbx"; existente
 *   vazio -> rejeita (METRICAS_ERR_CSV_VAZIO); existente com cabecalho diferente
 *   ou registros sem 8 campos nao vazios terminados em LF -> rejeita; valido ->
 *   acrescenta uma linha pelo mesmo fluxo usado para validar. Falha de E/S
 *   pode deixar dados parciais. A funcao nunca remove arquivos.
 * - Os buffers de pixels devem ter largura * altura elementos validos.
 * - A formatacao da API pressupoe LC_NUMERIC com ponto decimal (locale C).
 */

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
