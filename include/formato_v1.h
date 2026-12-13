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

#ifndef FORMATO_V1_H
#define FORMATO_V1_H

#include "formato_a1.h"

#include <stdbool.h>
#include <stdint.h>

#define V1_VERSAO 4U
#define V1_LADO_BLOCO 8U
#define V1_PIXELS_BLOCO 64U
/* O bit 1 preserva o detalhamento do V0. O prefixo 0 seguido de 0xFF e
 * dois bits de escape identifica os modos novos; tons uniformes diferentes
 * de 255 continuam usando exatamente 9 bits. */
#define V1_BITS_UM_TOM 9U
#define V1_BITS_DETALHADO (1U + 4U * 16U)
#define V1_BITS_INTERPOLADO (1U + 8U + 2U + 8U + 8U + 16U)
#define V1_BITS_COMPLETO (1U + 8U + 2U + 8U + 8U + 64U)

typedef enum {
    V1_UM_TOM = 0,
    V1_INTERPOLADO = 1,
    V1_COMPLETO = 2,
    V1_DETALHADO_4X4 = 3
} V1Modo;

typedef struct {
    V1Modo modo;
    uint8_t tom;
    uint8_t tom_baixo;
    uint8_t tom_alto;
    uint16_t mapa_reduzido;
    uint64_t mapa_completo;
    BlocoAMBTC4x4 quadrantes[4];
} MacroblocoV1;

typedef struct {
    MacroblocoV1 uniforme;
    MacroblocoV1 interpolado;
    MacroblocoV1 completo;
    MacroblocoV1 detalhado;
    uint64_t sse_uniforme;
    uint64_t sse_interpolado;
    uint64_t sse_completo;
    uint64_t sse_detalhado;
    bool interpolado_valido;
    bool completo_valido;
    bool detalhado_valido;
    uint32_t custo_uniforme;
    uint32_t custo_interpolado;
    uint32_t custo_completo;
    uint32_t custo_detalhado;
} V1OpcoesMacrobloco;

A1Erro v1_analisar_macrobloco(const uint8_t *pixels, size_t passo_linha,
                              unsigned int maxval,
                              V1OpcoesMacrobloco *opcoes_saida);
A1Erro v1_escrever_macrobloco(EscritorBits *escritor,
                              const MacroblocoV1 *bloco,
                              unsigned int maxval);
A1Erro v1_ler_macrobloco(LeitorBits *leitor, unsigned int maxval,
                         MacroblocoV1 *bloco_saida);
A1Erro v1_codificar_volente(const struct pgm *imagem, FILE *saida);
A1Erro v1_decodificar_payload(LeitorBits *leitor,
                             const CabecalhoA1 *cabecalho,
                             struct pgm *imagem_saida);

#endif
