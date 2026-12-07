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

#ifndef FORMATO_A0_H
#define FORMATO_A0_H

#include "ambtc.h"
#include "bitstream.h"
#include "pgm.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

/* Constantes do contrato binario A0 (versao 1) definido em docs/arquitetura.md. */
#define A0_ASSINATURA 0xABU
#define A0_VERSAO 1U
#define A0_CODIGO_BLOCO_4X4 0U
#define A0_LADO_BLOCO 4U
#define A0_BYTES_POR_BLOCO 4U
#define A0_MAXVAL_PADRAO 255U

/*
 * Contrato do modulo de formato A0 (referencia AMBTC 4x4):
 * - Cabecalho compacto de 2 bytes (maxval == 255) ou 3 bytes (maxval em 1..254):
 *     Byte 0: assinatura 0xAB.
 *     Byte 1: [7..5]=versao (001), [4..3]=lado (00=128, 01=256, 10=512, 11=1024),
 *             [2..1]=bloco (00=4; demais reservados), [0]=flag maxval explicito.
 *     Byte 2 (opcional, quando flag == 1): maxval em 1..254 (0 e 255 rejeitados).
 * - Payload: (lado / 4)^2 blocos 4x4 em ordem de linhas (esquerda para direita,
 *   cima para baixo), cada bloco com 4 bytes MSB-first: tom_alto, tom_baixo,
 *   byte alto do mapa, byte baixo do mapa.
 * - Validacoes por bloco na camada de arquivo A0:
 *     0 <= tom_baixo <= tom_alto <= maxval;
 *     se tom_alto == tom_baixo, exige mapa == 0xFFFF (bloco uniforme canonico);
 *     se tom_alto > tom_baixo, exige mapa != 0x0000 e mapa != 0xFFFF.
 * - Propriedade de FILE * e memoria: quem abre/fecha os arquivos e o chamador;
 *   em erro, a0_decodificar_imagem nao altera *imagem_saida.
 */

typedef enum {
    A0_OK = 0,
    A0_ERR_ARGUMENTO,
    A0_ERR_ASSINATURA,
    A0_ERR_VERSAO,
    A0_ERR_BLOCO_NAO_SUPORTADO,
    A0_ERR_MAXVAL,
    A0_ERR_DIMENSOES,
    A0_ERR_CABECALHO_TRUNCADO,
    A0_ERR_PAYLOAD_TRUNCADO,
    A0_ERR_TOM_FORA_FAIXA,
    A0_ERR_ORDEM_TONS,
    A0_ERR_MAPA_NAO_CANONICO,
    A0_ERR_BYTES_EXTRAS,
    A0_ERR_IO,
    A0_ERR_MEMORIA
} A0Erro;

typedef struct {
    size_t lado_imagem;
    unsigned int lado_bloco;
    unsigned int maxval;
    bool maxval_explicito;
} CabecalhoA0;

size_t a0_quantidade_blocos(size_t lado_imagem);

A0Erro a0_escrever_cabecalho(EscritorBits *escritor, const CabecalhoA0 *cabecalho);
A0Erro a0_ler_cabecalho(LeitorBits *leitor, CabecalhoA0 *cabecalho_saida);

A0Erro a0_validar_bloco(const BlocoAMBTC4x4 *bloco, unsigned int maxval);
A0Erro a0_escrever_bloco(EscritorBits *escritor,
                         const BlocoAMBTC4x4 *bloco,
                         unsigned int maxval);
A0Erro a0_ler_bloco(LeitorBits *leitor,
                    unsigned int maxval,
                    BlocoAMBTC4x4 *bloco_saida);

A0Erro a0_codificar_imagem(const struct pgm *imagem, FILE *saida);
A0Erro a0_decodificar_imagem(FILE *entrada, struct pgm *imagem_saida);

bool a0_caminhos_textualmente_iguais(const char *caminho_a, const char *caminho_b);
/* Em sucesso, o chamador possui o caminho alocado e o FILE exclusivo.
 * Feche o FILE antes de publicar. A publicacao consome o temporario,
 * inclusive em falha, e exige um caminho de destino novo.
 */
A0Erro a0_abrir_temporario(const char *caminho_destino,
                          const char *sufixo,
                          char **caminho_temp_saida,
                          FILE **arquivo_saida);
A0Erro a0_publicar_temporario(const char *caminho_temp, const char *caminho_destino);

const char *a0_mensagem_erro(A0Erro erro);

#endif
