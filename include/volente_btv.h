/*********************************************************/
/* Aluno: Ana Marcela Lucena Pontes                      */
/* Matricula: [PREENCHER]                                */
/* Aluno: Bruno Vinicius Peregrino Bomfim                */
/* Matricula: [PREENCHER]                                */
/* Aluno: Ruan Fernandes Azevedo                         */
/* Matricula: [PREENCHER]                                */
/* Aluno: Cauê Cavalcante Pereira                        */
/* Matricula: [PREENCHER]                                */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira            */
/* Compilador: gcc versao 13.3.0 [CONFERIR NA ENTREGA]   */
/*********************************************************/

#ifndef VOLENTE_BTV_H
#define VOLENTE_BTV_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    size_t indice;
    int64_t ganho_sse;
    uint32_t bits_adicionais;
} VolenteCandidato;

typedef enum {
    VOLENTE_OK = 0,
    VOLENTE_ERR_ARGUMENTO,
    VOLENTE_ERR_GANHO_NEGATIVO,
    VOLENTE_ERR_FAIXA,
    VOLENTE_ERR_MEMORIA
} VolenteErro;

/* Cada saída corresponde ao candidato de mesma posição na entrada. */
VolenteErro volente_selecionar_guloso(const VolenteCandidato *candidatos,
                                      size_t quantidade, uint64_t folga_bits,
                                      bool *selecionados);

#endif
