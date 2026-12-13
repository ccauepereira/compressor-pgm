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

#include "volante/interpolacao_mapa.h"

void mapa_interpolar_4x4_para_8x8(const uint8_t reduzido[MAPA_REDUZIDO_BITS],
                                  uint8_t completo[MAPA_COMPLETO_BITS]) {
    for (unsigned int y = 0U; y < MAPA_COMPLETO_LADO; y++) {
        unsigned int py = y * (MAPA_REDUZIDO_LADO - 1U);
        unsigned int y0 = py / (MAPA_COMPLETO_LADO - 1U);
        unsigned int ry = py % (MAPA_COMPLETO_LADO - 1U);
        unsigned int y1 = y0 == MAPA_REDUZIDO_LADO - 1U ? y0 : y0 + 1U;

        for (unsigned int x = 0U; x < MAPA_COMPLETO_LADO; x++) {
            unsigned int px = x * (MAPA_REDUZIDO_LADO - 1U);
            unsigned int x0 = px / (MAPA_COMPLETO_LADO - 1U);
            unsigned int rx = px % (MAPA_COMPLETO_LADO - 1U);
            unsigned int x1 = x0 == MAPA_REDUZIDO_LADO - 1U ? x0 : x0 + 1U;
            unsigned int c00 = reduzido[y0 * MAPA_REDUZIDO_LADO + x0] != 0U;
            unsigned int c10 = reduzido[y0 * MAPA_REDUZIDO_LADO + x1] != 0U;
            unsigned int c01 = reduzido[y1 * MAPA_REDUZIDO_LADO + x0] != 0U;
            unsigned int c11 = reduzido[y1 * MAPA_REDUZIDO_LADO + x1] != 0U;
            unsigned int numerador =
                (7U - rx) * (7U - ry) * c00 +
                rx * (7U - ry) * c10 +
                (7U - rx) * ry * c01 +
                rx * ry * c11;

            completo[y * MAPA_COMPLETO_LADO + x] =
                (uint8_t)(2U * numerador >= 49U ? 1U : 0U);
        }
    }
}
