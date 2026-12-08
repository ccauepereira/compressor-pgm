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

#ifndef AMBTC_H
#define AMBTC_H

#include <stddef.h>
#include <stdint.h>

/* Dimensoes fixas do bloco basico 4x4 definido na secao 2.1 do enunciado. */
#define AMBTC_LADO_BLOCO_4X4 4U
#define AMBTC_PIXELS_BLOCO_4X4 16U

/*
 * Contrato do modulo AMBTC para um bloco 4x4 em memoria:
 * - Os 16 pixels sao recebidos/gravados em ordem de linhas (esquerda para a
 *   direita, de cima para baixo): indice = linha * 4 + coluna (0 a 15).
 * - Classificacao exata sem ponto flutuante: bit 1 quando
 *   16 * pixel >= soma_dos_16_pixels (equivalente a pixel >= media); bit 0
 *   caso contrario.
 * - Convencao do mapa de 16 bits: o primeiro pixel (indice 0) ocupa o bit 15
 *   (mais significativo) e o ultimo pixel (indice 15) ocupa o bit 0 (menos
 *   significativo).
 * - Tons representativos: tom_alto (a) e a media do grupo com bit 1 e
 *   tom_baixo (b) e a media do grupo com bit 0, arredondadas para o inteiro
 *   mais proximo com empate exato em 0,5 arredondado para cima.
 * - Bloco uniforme: todos os pixels pertencem ao grupo alto (mapa = 0xFFFF) e
 *   tom_alto == tom_baixo == valor do bloco, sem divisao por zero.
 * - Estrategia A2 (ambtc_codificar_bloco_4x4_otimo):
 *     * Para bloco uniforme, produz tom_alto == tom_baixo == pixels[0] e
 *       mapa = 0xFFFF (SSE = 0).
 *     * Para bloco nao uniforme, inicializa com o candidato classico A1,
 *       ordena copia local dos 16 pixels e avalia todos os cortes k = 1..15
 *       onde ordenado[k - 1] < ordenado[k], usando o mesmo arredondamento
 *       inteiro (empate em 0,5 para cima).
 *     * Substitui o melhor candidato apenas se o SSE inteiro for estritamente
 *       menor (empate preserva A1; empates entre cortes melhores que A1
 *       preservam o menor k).
 *     * Precondicao de faixa: esta API nao recebe maxval; o chamador deve
 *       garantir 0 <= pixels[i] <= maxval antes da chamada. Como os tons sao
 *       medias arredondadas de subconjuntos nao vazios dos pixels, ambos
 *       permanecem no intervalo [min(pixels), max(pixels)] <= maxval.
 * - Propriedade dos dados: este modulo nao aloca memoria dinamica; todos os
 *   buffers de entrada e saida pertencem ao chamador. Em erro, os dados de
 *   entrada nao sao modificados.
 */

typedef enum {
    AMBTC_OK = 0,
    AMBTC_ERR_ARGUMENTO,
    AMBTC_ERR_INDICE
} AmbtcErro;

typedef struct {
    uint8_t tom_alto;
    uint8_t tom_baixo;
    uint16_t mapa;
} BlocoAMBTC4x4;

AmbtcErro ambtc_codificar_bloco_4x4(const uint8_t pixels[AMBTC_PIXELS_BLOCO_4X4], BlocoAMBTC4x4 *bloco_saida);

AmbtcErro ambtc_codificar_bloco_4x4_otimo(const uint8_t pixels[AMBTC_PIXELS_BLOCO_4X4], BlocoAMBTC4x4 *bloco_saida);

AmbtcErro ambtc_calcular_sse_bloco_4x4(const uint8_t pixels[AMBTC_PIXELS_BLOCO_4X4],
                                       const BlocoAMBTC4x4 *bloco,
                                       uint32_t *sse_saida);

AmbtcErro ambtc_decodificar_bloco_4x4(const BlocoAMBTC4x4 *bloco,uint8_t pixels_saida[AMBTC_PIXELS_BLOCO_4X4]);

AmbtcErro ambtc_obter_bit_mapa_4x4(uint16_t mapa,size_t indice,uint8_t *bit_saida);

const char *ambtc_mensagem_erro(AmbtcErro erro);

#endif
