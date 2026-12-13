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

#ifndef FORMATO_V1_LAMBDA_INTERNO_H
#define FORMATO_V1_LAMBDA_INTERNO_H

#include "formato_v1.h"

A1Erro v1_selecionar_lambda_viavel(const V1OpcoesMacrobloco *opcoes,
                                  size_t quantidade, uint64_t folga_bits,
                                  V1Modo *modos, uint64_t *bits_saida,
                                  double *lambda_saida);

#endif
