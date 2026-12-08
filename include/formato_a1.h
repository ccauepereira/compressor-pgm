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

#ifndef FORMATO_A1_H
#define FORMATO_A1_H

#include "ambtc.h"
#include "bitstream.h"
#include "formato_a0.h"
#include "pgm.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* Constantes do contrato binario A1 ("bit fantasma", versao 2). */
#define A1_ASSINATURA A0_ASSINATURA
#define A1_VERSAO 2U
#define A1_CODIGO_BLOCO_4X4 A0_CODIGO_BLOCO_4X4
#define A1_LADO_BLOCO A0_LADO_BLOCO
#define A1_MAXVAL_PADRAO A0_MAXVAL_PADRAO
#define A1_BITS_MAPA 15U
#define A1_MASCARA_MAPA_15 0x7FFFU
#define A1_BITS_BLOCO_UNIFORME 16U
#define A1_BITS_BLOCO_DOIS_TONS 31U

/*
 * Contrato do modulo de formato A1 (AMBTC 4x4 com "bit fantasma"):
 * - Reaproveita o mesmo envelope de cabecalho compacto da A0 (2 bytes para
 *   maxval == 255 ou 3 bytes para maxval explicito em 1..254), diferenciando-se
 *   pelo campo versao = 2 (010 em bits 7..5 do byte 1):
 *     128x128: AB 40 | 256x256: AB 48 | 512x512: AB 50 | 1024x1024: AB 58.
 * - Payload continuo sem padding entre blocos (ordem de linhas dos blocos 4x4
 *   e dos 16 pixels internos, campos MSB-first):
 *     * Bloco de um tom (a == b): grava t0 = a (8 bits) e t1 = b (8 bits),
 *       sem mapa (16 bits no total).
 *     * Bloco de dois tons (a != b): grava t0 (8 bits), t1 (8 bits) e os
 *       15 bits do mapa referentes aos pixels 1..15 (31 bits no total).
 *       O pixel 0 usa t0 implicitamente; nos demais pixels, bit 0 seleciona
 *       t0 e bit 1 seleciona t1. Tanto t0 > t1 quanto t0 < t1 sao validos.
 * - Regra canonica adotada pela A1 (decisao de formato):
 *     quando t0 != t1, exige map15 != 0 (0x0001..0x7FFF). Se map15 == 0,
 *     t1 nao seria usado e o bloco deveria usar a forma de 16 bits (t0 == t1).
 *     map15 == 0x7FFF e valido (pixel 0 usa t0; pixels 1..15 usam t1).
 * - Preenchimento final: somente o ultimo byte do arquivo recebe 0..7 bits
 *   zero de padding via bitstream; o decoder exige padding zero e EOF imediato.
 * - Despacho unificado: a1_decodificar_imagem_auto identifica A0 (versao 1) e
 *   A1 (versao 2) pelo cabecalho sem flag externa, delegando blocos A0 para
 *   a0_ler_bloco e reconstruindo pixels via ambtc_decodificar_bloco_4x4.
 */

typedef enum {
    A1_OK = 0,
    A1_ERR_ARGUMENTO,
    A1_ERR_ASSINATURA,
    A1_ERR_VERSAO,
    A1_ERR_BLOCO_NAO_SUPORTADO,
    A1_ERR_MAXVAL,
    A1_ERR_DIMENSOES,
    A1_ERR_CABECALHO_TRUNCADO,
    A1_ERR_PAYLOAD_TRUNCADO,
    A1_ERR_TOM_FORA_FAIXA,
    A1_ERR_ORDEM_TONS,
    A1_ERR_MAPA_NAO_CANONICO,
    A1_ERR_PADDING,
    A1_ERR_BYTES_EXTRAS,
    A1_ERR_IO,
    A1_ERR_MEMORIA,
    A1_ERR_INTERNO
} A1Erro;

typedef struct {
    unsigned int versao;
    size_t lado_imagem;
    unsigned int lado_bloco;
    unsigned int maxval;
    bool maxval_explicito;
} CabecalhoA1;

typedef struct {
    uint8_t tom_inicial;
    uint8_t tom_secundario;
    uint16_t mapa_15;
} BlocoA1;

A1Erro a1_escrever_cabecalho(EscritorBits *escritor, const CabecalhoA1 *cabecalho);
A1Erro a1_ler_cabecalho(LeitorBits *leitor, CabecalhoA1 *cabecalho_saida);
A1Erro a1_ler_cabecalho_auto(LeitorBits *leitor, CabecalhoA1 *cabecalho_saida);

A1Erro a1_validar_bloco(const BlocoA1 *bloco, unsigned int maxval);
/* Os conversores so alteram a estrutura de saida em sucesso.
 * A origem A0 deve ser canonica segundo a0_validar_bloco, inclusive tons iguais.
 */
A1Erro a1_converter_de_ambtc(const BlocoAMBTC4x4 *bloco_ambtc,
                             unsigned int maxval,
                             BlocoA1 *bloco_a1_saida);
A1Erro a1_converter_para_ambtc(const BlocoA1 *bloco_a1,
                               unsigned int maxval,
                               BlocoAMBTC4x4 *bloco_ambtc_saida);

/* Um bloco A0 invalido e rejeitado antes de escrever qualquer bit. */
A1Erro a1_escrever_bloco(EscritorBits *escritor,
                         const BlocoAMBTC4x4 *bloco,
                         unsigned int maxval);
A1Erro a1_ler_bloco(LeitorBits *leitor,
                    unsigned int maxval,
                    BlocoAMBTC4x4 *bloco_saida);

A1Erro a1_codificar_imagem(const struct pgm *imagem, FILE *saida);
/* Codifica no mesmo formato binario A1 (versao 2), escolhendo os tons e o mapa
 * de cada bloco 4x4 pela estrategia A2 (corte otimo de menor erro SSE).
 */
A1Erro a1_codificar_imagem_corte_otimo(const struct pgm *imagem, FILE *saida);
/* O chamador abre e fecha os arquivos. Inicialize imagem_saida com {0} e
 * libere o raster anterior antes de reutiliza-la. Em erro, imagem_saida
 * permanece intacta. A funcao abaixo aceita somente A1.
 */
A1Erro a1_decodificar_imagem(FILE *entrada, struct pgm *imagem_saida);
/* Aceita A0 e A1. Se informado, versao_saida recebe 0 em erro ou a versao
 * identificada apos validar o arquivo completo.
 */
A1Erro a1_decodificar_imagem_auto(FILE *entrada,
                                  struct pgm *imagem_saida,
                                  unsigned int *versao_saida);

const char *a1_mensagem_erro(A1Erro erro);

#endif
