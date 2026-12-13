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

#ifndef PGM_H
#define PGM_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* Formatos suportados por pgm_escrever (tambem aceita os inteiros 2 e 5). */
#define PGM_FORMATO_P2 2
#define PGM_FORMATO_P5 5

/*
 * Contrato do modulo PGM:
 * - pData e o raster linear (indice = y * c + x).
 * - mv atua como limite superior permitido das amostras (1 a 255).
 * - Na leitura P5, aceita 0 bytes extras ou exatamente um unico LF ('\n')
 *   apos o raster para compatibilidade com arquivos oficiais da disciplina.
 * - Posse de memoria: inicialize struct pgm com {0} antes de chamar pgm_ler e
 *   chame pgm_liberar(&imagem) antes de reutilizar a struct. Em caso de falha
 *   de pgm_ler, o conteudo de *imagem nao e alterado.
 */

/* Estrutura fornecida por Daniel Ferreira em pgm.zip. */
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

/* Interface do material da disciplina. Leitura e escrita relatam erro
 * em stderr. A escrita usa imagem->tipo e preserva imagem->mv.
 */
void readPGMImage(struct pgm *imagem, char *caminho);
void writePGMImage(struct pgm *imagem, char *caminho);
void viewPGMImage(struct pgm *imagem);

/* Operacoes com retorno de erro para chamadores que precisam recupera-lo. */
ErroPGM pgm_ler(const char *caminho, struct pgm *imagem);
ErroPGM pgm_escrever(const char *caminho, const struct pgm *imagem, int formato);
/* Escreve no arquivo aberto em modo binario. O chamador deve verificar fclose. */
ErroPGM pgm_escrever_fluxo(FILE *arquivo, const struct pgm *imagem, int formato);
void pgm_liberar(struct pgm *imagem);
int pgm_dimensoes_trabalho(const struct pgm *imagem);
const char *pgm_mensagem(ErroPGM erro);

#endif
