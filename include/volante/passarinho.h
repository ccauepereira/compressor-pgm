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

#ifndef PASSARINHO_H
#define PASSARINHO_H

#include "volante/formato_volante.h"

#define PASSARINHO_MODOS (VOLANTE_DETALHADO_4X4 + 1)
#define PASSARINHO_MAX_RODADAS 32U

typedef struct {
    uint64_t sse;
    uint32_t bits; /* Zero indica modo indisponível. */
} PassarinhoOpcao;

typedef struct {
    PassarinhoOpcao modo[PASSARINHO_MODOS];
} PassarinhoBloco;

typedef struct {
    uint64_t sse_antes;
    uint64_t sse_depois;
    uint64_t bits_antes;
    uint64_t bits_depois;
    size_t trocas_simples;
    size_t trocas_duplas;
    size_t economias; /* Subconjunto das trocas simples. */
    unsigned int rodadas;
    bool convergiu; /* Houve uma rodada completa sem mudança. */
} PassarinhoResultado;

/* O cabeçalho já está em bits_fixos. Os custos dos modos são totais.
 * A entrada precisa ser viável. Com rodada_limite = 0, apenas mede a seleção. */
VolanteErro passarinho_refinar(const PassarinhoBloco *blocos, size_t quantidade,
                              uint64_t bits_fixos, uint64_t limite_bits,
                              unsigned int rodada_limite, VolanteModo *modos,
                              PassarinhoResultado *resultado);

#endif
