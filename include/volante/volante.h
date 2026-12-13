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

#ifndef VOLANTE_H
#define VOLANTE_H

#include "volante/formato_volante.h"
#include "volante/passarinho.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint64_t limite_bytes;
    uint64_t limite_bits;
    uint64_t bits_cabecalho;
    uint64_t quantidade_macroblocos;
    uint64_t bits_base;
    uint64_t folga_bits;
} OrcamentoVolante;

typedef struct {
    MacroblocoVolante uniforme;
    MacroblocoVolante interpolado;
    MacroblocoVolante completo;
    MacroblocoVolante detalhado;
    uint64_t sse_uniforme;
    uint64_t sse_interpolado;
    uint64_t sse_completo;
    uint64_t sse_detalhado;
    bool interpolado_valido;
    bool completo_valido;
    bool detalhado_valido;
    uint32_t custo_uniforme;
    uint32_t custo_interpolado;
    uint32_t custo_completo;
    uint32_t custo_detalhado;
} VolanteOpcoesMacrobloco;

VolanteErro volante_calcular_orcamento(size_t lado, bool maxval_explicito,
                                       OrcamentoVolante *orcamento_saida);

VolanteErro volante_analisar_macrobloco(const uint8_t *pixels,
                                        size_t passo_linha,
                                        unsigned int maxval,
                                        VolanteOpcoesMacrobloco *opcoes_saida);

/* Gera candidatos válidos. A seleção é feita pelo formato que os utiliza. */
VolanteErro volante_gerar_macrobloco_com_mapas(const uint8_t *pixels, size_t passo_linha,
                                              unsigned int maxval, VolanteOpcoesMacrobloco *opcoes,
                                              bool otimizar_mapas);

VolanteErro volante_analisar_macrobloco_com_mapas(const uint8_t *pixels, size_t passo_linha,
                                                  unsigned int maxval,
                                                  VolanteOpcoesMacrobloco *opcoes,
                                                  bool otimizar_mapas);

VolanteErro volante_selecionar_lambda_viavel(const VolanteOpcoesMacrobloco *opcoes,
                                             size_t quantidade,
                                             uint64_t folga_bits,
                                             VolanteModo *modos,
                                             uint64_t *bits_saida,
                                             double *lambda_saida);

/* Custos absolutos dos modos mais bits_fixos (cabeçalho). */
VolanteErro volante_preencher_folga(const VolanteOpcoesMacrobloco *opcoes, size_t quantidade,
                                    uint64_t bits_fixos, uint64_t limite_bits, VolanteModo *modos,
                                    uint64_t *bits_saida, size_t *trocas_saida);

typedef struct {
    PassarinhoResultado selecao;
    size_t trocas_preenchimento;
    double tempo_busca_cpu_s; /* -1 quando clock() está indisponível. */
} VolanteEstatisticas;

VolanteErro volante_codificar_imagem(const struct pgm *imagem, FILE *saida);
VolanteErro volante_codificar_imagem_experimental(const struct pgm *imagem, FILE *saida,
                                                  bool usar_passarinho,
                                                  VolanteEstatisticas *estatisticas);

VolanteErro volante_codificar_com_mapas(const struct pgm *imagem, FILE *saida,
                                        bool usar_passarinho, bool otimizar_mapas,
                                        VolanteEstatisticas *estatisticas);

VolanteErro volante_decodificar_imagem(FILE *entrada, struct pgm *imagem_saida);

#endif
