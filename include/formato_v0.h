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

#ifndef FORMATO_V0_H
#define FORMATO_V0_H

#include "formato_a1.h"
#include "volente_btv.h"

#define V0_VERSAO 3U
#define V0_LADO_BLOCO 8U
#define V0_PIXELS_BLOCO 64U

typedef enum {
    V0_UM_TOM = 0,
    V0_DETALHADO = 1
} V0Modo;

typedef struct {
    V0Modo modo;
    uint8_t tom;
    BlocoAMBTC4x4 quadrantes[4]; /* superior esquerdo, superior direito, inferior esquerdo, inferior direito */
} MacroblocoV0;

typedef struct {
    uint64_t limite_bytes;
    uint64_t limite_bits;
    uint64_t bits_cabecalho;
    uint64_t quantidade_macroblocos;
    uint64_t bits_base;
    uint64_t folga_bits;
} V0Orcamento;

typedef struct {
    MacroblocoV0 seguro;
    MacroblocoV0 detalhado;
    uint64_t sse_seguro;
    uint64_t sse_detalhado;
    uint32_t custo_detalhado;
} V0OpcoesMacrobloco;

/* A linha do raster começa a cada passo_linha amostras. Empates em .5
 * sobem. A saída só é atualizada em sucesso. */
A1Erro v0_calcular_tom(const uint8_t *pixels, size_t passo_linha,
                      unsigned int maxval, uint8_t *tom_saida);

/* Os macroblocos usam um fluxo contínuo, sem alinhamento entre chamadas.
 * O chamador finaliza o fluxo. Falha de leitura não altera bloco_saida. */
A1Erro v0_escrever_macrobloco(EscritorBits *escritor, const MacroblocoV0 *bloco,
                              unsigned int maxval);
A1Erro v0_ler_macrobloco(LeitorBits *leitor, unsigned int maxval,
                         MacroblocoV0 *bloco_saida);

/* O chamador abre e fecha o arquivo. A Base B grava apenas V0_UM_TOM. */
A1Erro v0_codificar_base(const struct pgm *imagem, FILE *saida);
/* Base B com promoções detalhadas escolhidas pelo VOLENTE BTV guloso. */
A1Erro v0_codificar_volente(const struct pgm *imagem, FILE *saida);
A1Erro v0_calcular_orcamento(size_t lado, bool maxval_explicito,
                             V0Orcamento *orcamento_saida);
A1Erro v0_analisar_macrobloco(const uint8_t *pixels, size_t passo_linha,
                              unsigned int maxval, V0OpcoesMacrobloco *opcoes_saida);

/* Despacha A0, A1/A2 e V0 sem reposicionar o fluxo. Use imagem_saida
 * inicializada com {0}, sem raster anterior. Em erro permanece intacta. */
A1Erro formato_decodificar_imagem(FILE *entrada, struct pgm *imagem_saida);

#endif
