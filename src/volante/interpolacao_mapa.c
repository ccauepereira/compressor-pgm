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
    enum {
        ESCALA_INTERPOLACAO = MAPA_COMPLETO_LADO - 1U,
        DENOMINADOR_INTERPOLACAO = ESCALA_INTERPOLACAO * ESCALA_INTERPOLACAO
    };

    for (unsigned int linha_8x8 = 0U; linha_8x8 < MAPA_COMPLETO_LADO; linha_8x8++) {
        unsigned int posicao_y_escalada = linha_8x8 * (MAPA_REDUZIDO_LADO - 1U);
        unsigned int linha_superior_4x4 = posicao_y_escalada / ESCALA_INTERPOLACAO;
        unsigned int fracao_y = posicao_y_escalada % ESCALA_INTERPOLACAO;
        unsigned int linha_inferior_4x4 =
            linha_superior_4x4 == MAPA_REDUZIDO_LADO - 1U
                ? linha_superior_4x4
                : linha_superior_4x4 + 1U;

        for (unsigned int coluna_8x8 = 0U; coluna_8x8 < MAPA_COMPLETO_LADO; coluna_8x8++) {
            unsigned int posicao_x_escalada = coluna_8x8 * (MAPA_REDUZIDO_LADO - 1U);
            unsigned int coluna_esquerda_4x4 = posicao_x_escalada / ESCALA_INTERPOLACAO;
            unsigned int fracao_x = posicao_x_escalada % ESCALA_INTERPOLACAO;
            unsigned int coluna_direita_4x4 =
                coluna_esquerda_4x4 == MAPA_REDUZIDO_LADO - 1U
                    ? coluna_esquerda_4x4
                    : coluna_esquerda_4x4 + 1U;
            unsigned int canto_superior_esquerdo =
                reduzido[linha_superior_4x4 * MAPA_REDUZIDO_LADO + coluna_esquerda_4x4] != 0U;
            unsigned int canto_superior_direito =
                reduzido[linha_superior_4x4 * MAPA_REDUZIDO_LADO + coluna_direita_4x4] != 0U;
            unsigned int canto_inferior_esquerdo =
                reduzido[linha_inferior_4x4 * MAPA_REDUZIDO_LADO + coluna_esquerda_4x4] != 0U;
            unsigned int canto_inferior_direito =
                reduzido[linha_inferior_4x4 * MAPA_REDUZIDO_LADO + coluna_direita_4x4] != 0U;
            unsigned int numerador_interpolado =
                (ESCALA_INTERPOLACAO - fracao_x) * (ESCALA_INTERPOLACAO - fracao_y) * canto_superior_esquerdo +
                fracao_x * (ESCALA_INTERPOLACAO - fracao_y) * canto_superior_direito +
                (ESCALA_INTERPOLACAO - fracao_x) * fracao_y * canto_inferior_esquerdo +
                fracao_x * fracao_y * canto_inferior_direito;

            completo[linha_8x8 * MAPA_COMPLETO_LADO + coluna_8x8] =
                (uint8_t)(2U * numerador_interpolado >= DENOMINADOR_INTERPOLACAO ? 1U : 0U);
        }
    }
}
