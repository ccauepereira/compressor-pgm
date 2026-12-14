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

#ifndef AMBTC_H
#define AMBTC_H

#include <stddef.h>
#include <stdint.h>

#define AMBTC_LADO_BLOCO_4X4 4U
#define AMBTC_PIXELS_BLOCO_4X4 16U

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
