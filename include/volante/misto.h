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

#ifndef VOLANTE_MISTO_H
#define VOLANTE_MISTO_H

#include "volante/formato_volante.h"

#define VOLANTE_VERSAO_MISTA 5U

typedef enum {
    VOLANTE_MAPA_BASE = 1,
    VOLANTE_MAPA_RESIDUO = 2,
    VOLANTE_MAPA_AMBOS = 3
} VolanteUsoMapa;

typedef struct {
    uint64_t bits;
    uint64_t sse;
    uint64_t limite_inferior_sse;
} VolanteMedidaMista;

VolanteErro volante_codificar_misto(const struct pgm *imagem, FILE *saida,
                                    bool usar_planos, bool usar_paletas, VolanteMedidaMista *medida);
VolanteErro volante_codificar_preditivo(const struct pgm *imagem, FILE *saida,
                                        unsigned int flags, VolanteMedidaMista *medida);
VolanteErro volante_codificar_preditivo_ajustado(const struct pgm *imagem, FILE *saida,
                                                unsigned int flags, bool ajustar_residuo,
                                                VolanteMedidaMista *medida);
VolanteErro volante_codificar_preditivo_experimental(
    const struct pgm *imagem, FILE *saida, unsigned int flags, bool ajustar_residuo,
    bool final_implicito, VolanteMedidaMista *medida);
VolanteErro volante_codificar_mapa_ambtc(const struct pgm *imagem, FILE *saida,
                                         VolanteUsoMapa uso, bool ajustar_residuo,
                                         VolanteMedidaMista *medida);
VolanteErro volante_ler_preditivo_versao(
    LeitorBits *leitor, unsigned int maxval, unsigned int flags, unsigned int versao,
    uint8_t ancora, uint8_t *destino, size_t passo);
VolanteErro volante_ler_preditivo_sintaxe(
    LeitorBits *leitor, unsigned int maxval, unsigned int flags, bool final_implicito,
    uint8_t ancora, uint8_t *destino, size_t passo);
VolanteErro volante_ler_preditivo(LeitorBits *leitor, unsigned int maxval, unsigned int flags,
                                  uint8_t ancora, uint8_t *destino, size_t passo);
VolanteErro volante_ler_misto(LeitorBits *leitor, unsigned int maxval,
                             uint8_t *destino, size_t passo_linha);

#endif
