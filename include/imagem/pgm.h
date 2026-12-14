/*********************************************************/
/* Aluna: Ana Marcela Lucena Pontes                      */
/* Matricula: 20261045050426                             */
/* Aluno: Bruno Vinicius Peregrino Bomfim                */
/* Matricula: 20261045050043                             */
/* Aluno: Cauê Cavalcante Pereira                        */
/* Matricula: 20261045050612                             */
/* Aluno: Ruan Fernandes Azevedo                         */
/* Matricula: 20261045050353                             */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira            */
/* Compilador: gcc versao 13.3.0 [CONFERIR NA ENTREGA]   */
/*********************************************************/

#ifndef PGM_H
#define PGM_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define PGM_FORMATO_P2 2
#define PGM_FORMATO_P5 5

struct pgm {
    int tipo;
    int c;
    int r;
    int mv;
    unsigned char *pData;
};

typedef enum {
    PGM_OK = 0,
    PGM_ARGUMENTO,
    PGM_IO,
    PGM_FORMATO,
    PGM_DIMENSOES,
    PGM_MAXVAL,
    PGM_AMOSTRA,
    PGM_TRUNCADO,
    PGM_MEMORIA,
    PGM_EXCEDENTE
} ErroPGM;

void readPGMImage(struct pgm *imagem, char *caminho);
void writePGMImage(struct pgm *imagem, char *caminho);
void viewPGMImage(struct pgm *imagem);

ErroPGM pgm_ler(const char *caminho, struct pgm *imagem);
ErroPGM pgm_escrever(const char *caminho, const struct pgm *imagem, int formato);

ErroPGM pgm_escrever_fluxo(FILE *arquivo, const struct pgm *imagem, int formato);
void pgm_liberar(struct pgm *imagem);
int pgm_dimensoes_trabalho(const struct pgm *imagem);
const char *pgm_mensagem(ErroPGM erro);

#endif
