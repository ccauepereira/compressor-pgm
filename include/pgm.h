/*********************************************************/
/* Aluno: [PREENCHER: nome(s) da equipe]                 */
/* Matricula: [PREENCHER: matricula(s) da equipe]        */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira            */
/* Compilador: gcc versao 13.3.0 [CONFERIR NA ENTREGA]   */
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
 * - pixels e um vetor linear em ordem de linhas (indice = y * largura + x).
 * - maxval atua como limite superior permitido das amostras (1 a 255).
 * - Na leitura P5, aceita 0 bytes extras ou exatamente um unico LF ('\n')
 *   apos o raster para compatibilidade com arquivos oficiais da disciplina.
 * - Posse de memoria: inicialize ImagemPGM com {0} antes de chamar pgm_ler e
 *   chame pgm_liberar(&imagem) antes de reutilizar a struct. Em caso de falha
 *   de pgm_ler, o conteudo de *imagem nao e alterado.
 */

typedef struct {
    size_t largura;
    size_t altura;
    unsigned int maxval;
    uint8_t *pixels;
} ImagemPGM;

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

ErroPGM pgm_ler(const char *caminho, ImagemPGM *imagem);
ErroPGM pgm_escrever(const char *caminho, const ImagemPGM *imagem, int formato);
/* Escreve no arquivo aberto em modo binario. O chamador deve verificar fclose. */
ErroPGM pgm_escrever_fluxo(FILE *arquivo, const ImagemPGM *imagem, int formato);
void pgm_liberar(ImagemPGM *imagem);
int pgm_dimensoes_trabalho(const ImagemPGM *imagem);
const char *pgm_mensagem(ErroPGM erro);

#endif
