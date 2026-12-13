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

#ifndef VOLANTE_RESIDUAL_H
#define VOLANTE_RESIDUAL_H

#include "volante/predicao.h"

#define VOLANTE_RES_PASSOS 6U
#define VOLANTE_RES_TRUNCAMENTOS 10U

typedef struct {
    uint16_t bits;
    uint8_t passo;
    uint8_t ultimo;
    uint32_t sse;
} CandidatoResidual;

void residual_analisar(const uint8_t *pixels, size_t salto, uint8_t centro, unsigned int maxval,
                       unsigned int limiar, int16_t coef[64], CandidatoResidual opcoes[VOLANTE_RES_PASSOS * VOLANTE_RES_TRUNCAMENTOS]);
BitstreamErro residual_escrever(EscritorBits *e, const int16_t coef[64], unsigned int passo,
                                unsigned int ultimo, unsigned int limiar);
VolanteErro residual_ler(LeitorBits *l, unsigned int maxval, uint8_t centro,
                          uint8_t *destino, size_t salto);

#endif
