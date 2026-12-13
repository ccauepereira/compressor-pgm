#ifndef BANCADA_M2_H
#define BANCADA_M2_H

#include "formato_v1.h"
#include "formato_v1_lambda.h"
#include "modelo.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define M2_MAX_BLOCOS 32U
#define M2_MAX_OPCOES 4U

typedef struct {
    uint32_t id_macrobloco;
    uint8_t id_modo;
    uint32_t custo_bits;
    uint64_t sse;
} M2Opcao;

typedef struct {
    M2Opcao opcoes[M2_MAX_OPCOES];
    size_t quantidade;
} M2Macrobloco;

typedef struct {
    M2Macrobloco macroblocos[M2_MAX_BLOCOS];
    size_t quantidade_macroblocos;
    uint64_t bits_cabecalho;
    uint64_t limite_bits;
} M2Instancia;

typedef struct {
    uint8_t modos[M2_MAX_BLOCOS];
    uint64_t sse;
    uint64_t bits_uteis;
    uint64_t padding_bits;
    uint64_t bytes_previstos;
    uint64_t bits_ociosos;
    uint64_t pixels;
    double bpp_previsto;
    bool viavel;
} M2Resultado;

typedef enum {
    M2_SELETOR_V0 = 0,
    M2_SELETOR_MULTI,
    M2_SELETOR_LAMBDA_HELPER,
    M2_SELETOR_LAMBDA_REPAROS
} M2Seletor;

typedef enum {
    M2_CANDIDATOS_ORIGINAIS = 0,
    M2_CANDIDATOS_PARETO
} M2VisaoCandidatos;

bool m2_filtrar(const M2Instancia *entrada, M2VisaoCandidatos visao,
                M2Instancia *saida);
bool m2_validar(const M2Instancia *instancia, const uint8_t *modos,
                M2Resultado *resultado);
bool m2_oraculo_exato(const M2Instancia *instancia, M2Resultado *resultado);
bool m2_selecionar(const M2Instancia *instancia, M2Seletor seletor,
                   M2Resultado *resultado);
bool m2_selecionar_lambda_reparos(const M2Instancia *instancia,
                                  M2Resultado *resultado);
/* Snapshot M01 lambda, greedy fill, then each of up to three local-swap rounds. */
bool m2_selecionar_lambda_etapas(const M2Instancia *instancia,
                                 M2Resultado etapas[5]);
uint64_t m2_oraculo_distribuicao_div002(unsigned int maxval,
                                        uint32_t modos[3], uint64_t *bits);

#endif
