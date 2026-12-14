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

#ifndef FORMATO_VOLANTE_H
#define FORMATO_VOLANTE_H

#include "ambtc/ambtc.h"
#include "formato/bitstream.h"
#include "imagem/pgm.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define VOLANTE_ASSINATURA 0xABU
#define VOLANTE_VERSAO 4U
#define VOLANTE_CODIGO_BLOCO_8X8 1U
#define VOLANTE_LADO_BLOCO 8U
#define VOLANTE_PIXELS_BLOCO 64U
#define VOLANTE_MAXVAL_PADRAO 255U

#define VOLANTE_BITS_CABECALHO_BASE 16U
#define VOLANTE_BITS_MAXVAL_EXPLICITO 8U
#define VOLANTE_BITS_QUADRANTE_UNIFORME 16U
#define VOLANTE_BITS_QUADRANTE_DOIS_TONS 31U

/* O bit 1 sinaliza detalhamento em quatro blocos AMBTC 4x4. O prefixo 0 seguido
 * de 0xFF e dois bits de escape identifica os modos de mapa 8x8 e o tom 255;
 * tons uniformes diferentes de 255 continuam usando exatamente 9 bits. */
#define VOLANTE_BITS_UM_TOM 9U
#define VOLANTE_BITS_UM_TOM_ESCAPE 11U
#define VOLANTE_BITS_DETALHADO (1U + 4U * VOLANTE_BITS_QUADRANTE_UNIFORME)
#define VOLANTE_BITS_INTERPOLADO (1U + 8U + 2U + 8U + 8U + 16U)
#define VOLANTE_BITS_COMPLETO (1U + 8U + 2U + 8U + 8U + 64U)

typedef enum {
    VOLANTE_OK = 0,
    VOLANTE_ERR_ARGUMENTO,
    VOLANTE_ERR_ASSINATURA,
    VOLANTE_ERR_VERSAO,
    VOLANTE_ERR_BLOCO_NAO_SUPORTADO,
    VOLANTE_ERR_MAXVAL,
    VOLANTE_ERR_DIMENSOES,
    VOLANTE_ERR_CABECALHO_TRUNCADO,
    VOLANTE_ERR_PAYLOAD_TRUNCADO,
    VOLANTE_ERR_PADDING,
    VOLANTE_ERR_BYTES_EXTRAS,
    VOLANTE_ERR_TOM_FORA_FAIXA,
    VOLANTE_ERR_MAPA_NAO_CANONICO,
    VOLANTE_ERR_IO,
    VOLANTE_ERR_MEMORIA,
    VOLANTE_ERR_INTERNO,
    VOLANTE_ERR_ORCAMENTO
} VolanteErro;

typedef struct {
    unsigned int versao;
    size_t lado_imagem;
    unsigned int lado_bloco;
    unsigned int maxval;
    bool maxval_explicito;
} CabecalhoVolante;

typedef enum {
    VOLANTE_UM_TOM = 0,
    VOLANTE_INTERPOLADO = 1,
    VOLANTE_COMPLETO = 2,
    VOLANTE_DETALHADO_4X4 = 3
} VolanteModo;

typedef struct {
    VolanteModo modo;
    uint8_t tom;
    uint8_t tom_baixo;
    uint8_t tom_alto;
    uint16_t mapa_reduzido;
    uint64_t mapa_completo;
    BlocoAMBTC4x4 quadrantes[4];
} MacroblocoVolante;

VolanteErro volante_erro_escrita_bits(BitstreamErro erro);
VolanteErro volante_erro_leitura_bits(BitstreamErro erro, VolanteErro erro_eof);

VolanteErro volante_bits_cabecalho(const CabecalhoVolante *cabecalho,
                                   uint64_t *bits_saida);
VolanteErro volante_escrever_cabecalho(EscritorBits *escritor,
                                       const CabecalhoVolante *cabecalho);
VolanteErro volante_ler_cabecalho(LeitorBits *leitor,
                                  CabecalhoVolante *cabecalho_saida);

VolanteErro volante_custo_quadrante_ambtc(const BlocoAMBTC4x4 *bloco,
                                          unsigned int maxval,
                                          uint32_t *bits_saida);

VolanteErro volante_escrever_macrobloco(EscritorBits *escritor,
                                        const MacroblocoVolante *bloco,
                                        unsigned int maxval);
VolanteErro volante_ler_macrobloco(LeitorBits *leitor,
                                   unsigned int maxval,
                                   MacroblocoVolante *bloco_saida);
/* Lê a partir do tom inicial quando o prefixo zero já foi consumido. */
VolanteErro volante_ler_macrobloco_sem_detalhado(LeitorBits *leitor, unsigned int maxval,
                                                 MacroblocoVolante *bloco);
VolanteErro volante_reconstruir_macrobloco(const MacroblocoVolante *bloco,
                                           uint8_t *destino,
                                           size_t passo_linha);
VolanteErro volante_decodificar_payload(LeitorBits *leitor,
                                        const CabecalhoVolante *cabecalho,
                                        struct pgm *imagem_saida);

/* Utilitarios de protecao de arquivos para publicacao segura via temporario. */
bool volante_caminhos_textualmente_iguais(const char *caminho_a,
                                          const char *caminho_b);
VolanteErro volante_abrir_temporario(const char *caminho_destino,
                                     const char *sufixo,
                                     char **caminho_temp_saida,
                                     FILE **arquivo_saida);
VolanteErro volante_publicar_temporario(const char *caminho_temp,
                                        const char *caminho_destino);

const char *volante_mensagem_erro(VolanteErro erro);

#endif
