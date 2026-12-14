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

#ifndef VOLANTE_PREDICAO_H
#define VOLANTE_PREDICAO_H

#include "volante/formato_volante.h"

#define VOLANTE_VERSAO_PREDITIVA 6U
#define VOLANTE_VERSAO_FINAL_IMPLICITO 7U
#define VOLANTE_VERSAO_MAPA_AMBTC 8U
#define VOLANTE_FLAGS_MAPA_AMBTC 95U
#define VOLANTE_PRED_TONS 1U
#define VOLANTE_PRED_BORDAS 2U
#define VOLANTE_PRED_MAPAS 4U
#define VOLANTE_PRED_RESIDUAL 8U
#define VOLANTE_PRED_ESPARSO 16U
#define VOLANTE_PRED_BASE_AMBTC 32U
#define VOLANTE_PRED_PASSOS_INTERMEDIARIOS 64U
#define VOLANTE_PRED_COMPACTAR_RESIDUO 128U
#define VOLANTE_PRED_TODOS 255U
#define VOLANTE_PRED_LADO 32U
#define VOLANTE_PRED_MAX_ANCORAS 1024U

typedef struct {
    uint8_t tom[2]; /* primeiro fora da faixa, segundo dentro */
    uint8_t direcao, inicio, fim;
    uint32_t sse;
} BordaVolante;

typedef struct {
    uint8_t tons[2];
    uint8_t direcao, corte;
    uint32_t sse;
} MapaAmbtc;

bool predicao_analisar_mapa_ambtc(const uint8_t *pixels, size_t passo, MapaAmbtc *mapa);
void predicao_reconstruir_mapa_ambtc(const MapaAmbtc *mapa, uint8_t *destino, size_t passo);
unsigned int predicao_custo_mapa_ambtc(const MapaAmbtc *mapa, uint8_t ancora);
BitstreamErro predicao_escrever_mapa_ambtc(EscritorBits *e, const MapaAmbtc *mapa,
                                          uint8_t ancora, bool residual);
VolanteErro predicao_ler_borda_mapa(LeitorBits *l, unsigned int maxval, uint8_t ancora,
                                    uint8_t *destino, size_t passo, bool *residual);

bool predicao_flags_validas(unsigned int flags);

unsigned int predicao_custo_tons(const uint8_t *tons, unsigned int n, uint8_t ancora,
                               bool predizer, bool ordenados);
BitstreamErro predicao_escrever_tons(EscritorBits *e, const uint8_t *tons, unsigned int n,
                                    uint8_t ancora, bool predizer, bool ordenados);
VolanteErro predicao_ler_tons(LeitorBits *l, uint8_t *tons, unsigned int n, uint8_t ancora,
                             bool predizer, bool ordenados, unsigned int maxval, bool plano);
unsigned int predicao_custo_mapa(uint64_t mapa, unsigned int n, bool compactar);
BitstreamErro predicao_escrever_mapa(EscritorBits *e, uint64_t mapa, unsigned int n, bool compactar);
BitstreamErro predicao_ler_mapa(LeitorBits *l, uint64_t *mapa, unsigned int n, bool compactar);
unsigned int predicao_custo_indices(const uint8_t *indices, unsigned int n, bool compactar);
BitstreamErro predicao_escrever_indices(EscritorBits *e, const uint8_t *indices, unsigned int n,
                                       bool compactar);
BitstreamErro predicao_ler_indices(LeitorBits *l, uint8_t *indices, unsigned int n, bool compactar);

BordaVolante predicao_analisar_borda(const uint8_t *pixels, size_t passo);
VolanteErro predicao_ler_borda(LeitorBits *l, unsigned int maxval, uint8_t ancora, bool tons,
                               uint8_t *destino, size_t passo);
BitstreamErro predicao_escrever_borda(EscritorBits *e, const BordaVolante *borda,
                                     uint8_t ancora, bool tons);

#endif
