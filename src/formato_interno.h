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

#ifndef FORMATO_INTERNO_H
#define FORMATO_INTERNO_H

#include "formato_v0.h"

#define V0_CODIGO_BLOCO_8X8 1U
#define V1_VERSAO 4U
#define V1_CODIGO_BLOCO_8X8 1U

/* Envelope comum aos formatos. Os leitores A1 mantêm o conjunto
 * de versões que aceitavam antes do despacho V0. */
A1Erro formato_ler_cabecalho(LeitorBits *leitor, bool aceitar_a0,
                             bool aceitar_v0, bool aceitar_v1,
                             CabecalhoA1 *cabecalho_saida);
A1Erro formato_escrever_cabecalho(EscritorBits *escritor, const CabecalhoA1 *cabecalho);
A1Erro formato_decodificar_payload_a(LeitorBits *leitor, const CabecalhoA1 *cabecalho,
                                     struct pgm *imagem_saida);
A1Erro formato_erro_escrita_bits(BitstreamErro erro);
A1Erro formato_erro_leitura_bits(BitstreamErro erro, A1Erro erro_eof);

#endif
