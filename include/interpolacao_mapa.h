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

#ifndef INTERPOLACAO_MAPA_H
#define INTERPOLACAO_MAPA_H

#include <stdint.h>

#define MAPA_REDUZIDO_LADO 4U
#define MAPA_COMPLETO_LADO 8U
#define MAPA_REDUZIDO_BITS 16U
#define MAPA_COMPLETO_BITS 64U

/* Expande uma grade binaria 4x4 para 8x8 por interpolacao bilinear inteira.
 * Os pontos da grade reduzida ficam nas coordenadas 0, 7/3, 14/3 e 7.
 * O limiar e >= 0,5, inclusive nos empates. */
void mapa_interpolar_4x4_para_8x8(const uint8_t reduzido[MAPA_REDUZIDO_BITS],
                                  uint8_t completo[MAPA_COMPLETO_BITS]);

#endif
