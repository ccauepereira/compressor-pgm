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

#include "volante/formato_volante.h"
#include "volante/interpolacao_mapa.h"
#include "volante/misto.h"
#include "volante/predicao.h"

#include <stdlib.h>
#include <string.h>

#define VOLANTE_BITS_MAPA_QUADRANTE 15U
#define VOLANTE_MASCARA_MAPA_15 0x7FFFU
#define VOLANTE_MAX_TENTATIVAS_TEMP 10000U

typedef struct {
    uint8_t tom_inicial;
    uint8_t tom_secundario;
    uint16_t mapa_15;
} QuadranteCompacto;

static bool lado_para_codigo(size_t lado_imagem, uint32_t *codigo_saida) {
    switch (lado_imagem) {
        case 128U:
            *codigo_saida = 0U;
            return true;
        case 256U:
            *codigo_saida = 1U;
            return true;
        case 512U:
            *codigo_saida = 2U;
            return true;
        case 1024U:
            *codigo_saida = 3U;
            return true;
        default:
            return false;
    }
}

static bool codigo_para_lado(uint32_t codigo, size_t *lado_saida) {
    switch (codigo) {
        case 0U:
            *lado_saida = 128U;
            return true;
        case 1U:
            *lado_saida = 256U;
            return true;
        case 2U:
            *lado_saida = 512U;
            return true;
        case 3U:
            *lado_saida = 1024U;
            return true;
        default:
            return false;
    }
}

static void desempacotar_mapa16(uint16_t mapa, uint8_t destino[16]) {
    for (size_t i = 0U; i < 16U; i++) {
        destino[i] = (uint8_t)((mapa >> (15U - (unsigned int)i)) & 1U);
    }
}

static void desempacotar_mapa64(uint64_t mapa, uint8_t destino[64]) {
    for (size_t i = 0U; i < 64U; i++) {
        destino[i] = (uint8_t)((mapa >> (63U - (unsigned int)i)) & UINT64_C(1));
    }
}

static uint64_t empacotar_mapa64(const uint8_t mapa[64]) {
    uint64_t resultado = 0U;

    for (size_t i = 0U; i < 64U; i++) {
        resultado = (resultado << 1U) | (mapa[i] != 0U ? UINT64_C(1) : UINT64_C(0));
    }
    return resultado;
}

static bool mapa_tem_dois_valores(const uint8_t mapa[64]) {
    bool tem_zero = false;
    bool tem_um = false;

    for (size_t i = 0U; i < 64U; i++) {
        tem_zero = tem_zero || mapa[i] == 0U;
        tem_um = tem_um || mapa[i] != 0U;
    }
    return tem_zero && tem_um;
}

static VolanteErro validar_tons_mapa(uint8_t tom_baixo, uint8_t tom_alto,
                                     uint64_t mapa, unsigned int maxval) {
    uint8_t bits[64];

    if (tom_baixo >= tom_alto || tom_alto > maxval) {
        return VOLANTE_ERR_TOM_FORA_FAIXA;
    }
    desempacotar_mapa64(mapa, bits);
    if (!mapa_tem_dois_valores(bits)) {
        return VOLANTE_ERR_MAPA_NAO_CANONICO;
    }
    return VOLANTE_OK;
}

static VolanteErro validar_bloco_ambtc(const BlocoAMBTC4x4 *bloco, unsigned int maxval) {
    if (bloco == NULL) {
        return VOLANTE_ERR_ARGUMENTO;
    }
    if (maxval == 0U || maxval > VOLANTE_MAXVAL_PADRAO) {
        return VOLANTE_ERR_MAXVAL;
    }
    if ((unsigned int)bloco->tom_alto > maxval ||
        (unsigned int)bloco->tom_baixo > maxval) {
        return VOLANTE_ERR_TOM_FORA_FAIXA;
    }
    if (bloco->tom_alto < bloco->tom_baixo) {
        return VOLANTE_ERR_MAPA_NAO_CANONICO;
    }
    if (bloco->tom_alto == bloco->tom_baixo) {
        if (bloco->mapa != 0xFFFFU) {
            return VOLANTE_ERR_MAPA_NAO_CANONICO;
        }
    } else if (bloco->mapa == 0x0000U || bloco->mapa == 0xFFFFU) {
        return VOLANTE_ERR_MAPA_NAO_CANONICO;
    }
    return VOLANTE_OK;
}

static VolanteErro validar_quadrante_compacto(const QuadranteCompacto *bloco,
                                              unsigned int maxval) {
    if (bloco == NULL) {
        return VOLANTE_ERR_ARGUMENTO;
    }
    if (maxval == 0U || maxval > VOLANTE_MAXVAL_PADRAO) {
        return VOLANTE_ERR_MAXVAL;
    }
    if ((unsigned int)bloco->tom_inicial > maxval ||
        (unsigned int)bloco->tom_secundario > maxval) {
        return VOLANTE_ERR_TOM_FORA_FAIXA;
    }
    if (bloco->mapa_15 > (uint16_t)VOLANTE_MASCARA_MAPA_15) {
        return VOLANTE_ERR_MAPA_NAO_CANONICO;
    }
    if (bloco->tom_inicial == bloco->tom_secundario) {
        return bloco->mapa_15 == 0U ? VOLANTE_OK : VOLANTE_ERR_MAPA_NAO_CANONICO;
    }
    return bloco->mapa_15 == 0U ? VOLANTE_ERR_MAPA_NAO_CANONICO : VOLANTE_OK;
}

static VolanteErro converter_ambtc_para_compacto(const BlocoAMBTC4x4 *bloco_ambtc,
                                                 unsigned int maxval,
                                                 QuadranteCompacto *saida) {
    VolanteErro erro;
    uint32_t mapa_u32;
    uint32_t p0_alto;
    QuadranteCompacto convertido = {0U, 0U, 0U};

    if (bloco_ambtc == NULL || saida == NULL) {
        return VOLANTE_ERR_ARGUMENTO;
    }
    erro = validar_bloco_ambtc(bloco_ambtc, maxval);
    if (erro != VOLANTE_OK) {
        return erro;
    }
    if (bloco_ambtc->tom_alto == bloco_ambtc->tom_baixo) {
        convertido.tom_inicial = bloco_ambtc->tom_alto;
        convertido.tom_secundario = bloco_ambtc->tom_baixo;
        convertido.mapa_15 = 0U;
        *saida = convertido;
        return VOLANTE_OK;
    }

    mapa_u32 = (uint32_t)bloco_ambtc->mapa;
    p0_alto = (mapa_u32 >> 15U) & UINT32_C(1);
    if (p0_alto != 0U) {
        convertido.tom_inicial = bloco_ambtc->tom_alto;
        convertido.tom_secundario = bloco_ambtc->tom_baixo;
        convertido.mapa_15 = (uint16_t)((mapa_u32 ^ UINT32_C(0x7FFF)) & UINT32_C(0x7FFF));
    } else {
        convertido.tom_inicial = bloco_ambtc->tom_baixo;
        convertido.tom_secundario = bloco_ambtc->tom_alto;
        convertido.mapa_15 = (uint16_t)(mapa_u32 & UINT32_C(0x7FFF));
    }

    if (validar_quadrante_compacto(&convertido, maxval) != VOLANTE_OK) {
        return VOLANTE_ERR_MAPA_NAO_CANONICO;
    }
    *saida = convertido;
    return VOLANTE_OK;
}

static VolanteErro converter_compacto_para_ambtc(const QuadranteCompacto *compacto,
                                                 unsigned int maxval,
                                                 BlocoAMBTC4x4 *saida) {
    VolanteErro erro;
    BlocoAMBTC4x4 bloco = {0U, 0U, 0U};
    uint32_t mapa15_u32;

    if (compacto == NULL || saida == NULL) {
        return VOLANTE_ERR_ARGUMENTO;
    }
    erro = validar_quadrante_compacto(compacto, maxval);
    if (erro != VOLANTE_OK) {
        return erro;
    }
    if (compacto->tom_inicial == compacto->tom_secundario) {
        bloco.tom_alto = compacto->tom_inicial;
        bloco.tom_baixo = compacto->tom_inicial;
        bloco.mapa = 0xFFFFU;
        *saida = bloco;
        return VOLANTE_OK;
    }

    mapa15_u32 = (uint32_t)compacto->mapa_15 & UINT32_C(0x7FFF);
    if (compacto->tom_inicial > compacto->tom_secundario) {
        bloco.tom_alto = compacto->tom_inicial;
        bloco.tom_baixo = compacto->tom_secundario;
        bloco.mapa = (uint16_t)(UINT32_C(0x8000) | (mapa15_u32 ^ UINT32_C(0x7FFF)));
    } else {
        bloco.tom_alto = compacto->tom_secundario;
        bloco.tom_baixo = compacto->tom_inicial;
        bloco.mapa = (uint16_t)mapa15_u32;
    }
    *saida = bloco;
    return VOLANTE_OK;
}

static VolanteErro escrever_quadrante_compacto(EscritorBits *escritor,
                                               const BlocoAMBTC4x4 *bloco,
                                               unsigned int maxval) {
    QuadranteCompacto compacto = {0U, 0U, 0U};
    VolanteErro erro;
    BitstreamErro erro_bs;

    erro = converter_ambtc_para_compacto(bloco, maxval, &compacto);
    if (erro != VOLANTE_OK) {
        return erro;
    }
    erro_bs = escrever_byte(escritor, compacto.tom_inicial);
    if (erro_bs != BITSTREAM_OK) {
        return volante_erro_escrita_bits(erro_bs);
    }
    erro_bs = escrever_byte(escritor, compacto.tom_secundario);
    if (erro_bs != BITSTREAM_OK) {
        return volante_erro_escrita_bits(erro_bs);
    }
    if (compacto.tom_inicial != compacto.tom_secundario) {
        erro_bs = escrever_bits(escritor, (uint32_t)compacto.mapa_15,
                                VOLANTE_BITS_MAPA_QUADRANTE);
        if (erro_bs != BITSTREAM_OK) {
            return volante_erro_escrita_bits(erro_bs);
        }
    }
    return VOLANTE_OK;
}

static VolanteErro ler_quadrante_compacto(LeitorBits *leitor,
                                          unsigned int maxval,
                                          BlocoAMBTC4x4 *bloco_saida) {
    QuadranteCompacto compacto = {0U, 0U, 0U};
    BlocoAMBTC4x4 bloco_ambtc = {0U, 0U, 0U};
    BitstreamErro erro_bs;
    VolanteErro erro;

    erro_bs = ler_byte(leitor, &compacto.tom_inicial);
    if (erro_bs != BITSTREAM_OK) {
        return volante_erro_leitura_bits(erro_bs, VOLANTE_ERR_PAYLOAD_TRUNCADO);
    }
    erro_bs = ler_byte(leitor, &compacto.tom_secundario);
    if (erro_bs != BITSTREAM_OK) {
        return volante_erro_leitura_bits(erro_bs, VOLANTE_ERR_PAYLOAD_TRUNCADO);
    }
    if ((unsigned int)compacto.tom_inicial > maxval ||
        (unsigned int)compacto.tom_secundario > maxval) {
        return VOLANTE_ERR_TOM_FORA_FAIXA;
    }
    if (compacto.tom_inicial != compacto.tom_secundario) {
        uint32_t mapa_lido = 0U;
        erro_bs = ler_bits(leitor, VOLANTE_BITS_MAPA_QUADRANTE, &mapa_lido);
        if (erro_bs != BITSTREAM_OK) {
            return volante_erro_leitura_bits(erro_bs, VOLANTE_ERR_PAYLOAD_TRUNCADO);
        }
        compacto.mapa_15 = (uint16_t)mapa_lido;
    }
    erro = converter_compacto_para_ambtc(&compacto, maxval, &bloco_ambtc);
    if (erro != VOLANTE_OK) {
        return erro;
    }
    *bloco_saida = bloco_ambtc;
    return VOLANTE_OK;
}

VolanteErro volante_erro_escrita_bits(BitstreamErro erro) {
    if (erro == BITSTREAM_OK) {
        return VOLANTE_OK;
    }
    if (erro == BITSTREAM_ERR_IO) {
        return VOLANTE_ERR_IO;
    }
    return VOLANTE_ERR_ARGUMENTO;
}

VolanteErro volante_erro_leitura_bits(BitstreamErro erro, VolanteErro erro_eof) {
    if (erro == BITSTREAM_OK) {
        return VOLANTE_OK;
    }
    if (erro == BITSTREAM_ERR_EOF) {
        return erro_eof;
    }
    if (erro == BITSTREAM_ERR_PADDING) {
        return VOLANTE_ERR_PADDING;
    }
    if (erro == BITSTREAM_ERR_BYTES_EXTRAS) {
        return VOLANTE_ERR_BYTES_EXTRAS;
    }
    if (erro == BITSTREAM_ERR_IO) {
        return VOLANTE_ERR_IO;
    }
    return VOLANTE_ERR_ARGUMENTO;
}

/* Novo espaço experimental de versões; não consome outro código em AB. */
#define ASSINATURA_MAPA_AMBTC 0xACU
#define SUBVERSAO_MAPA_AMBTC 0U

static bool versao_preditiva(unsigned int versao) {
    return versao == VOLANTE_VERSAO_PREDITIVA || versao == VOLANTE_VERSAO_FINAL_IMPLICITO ||
           versao == VOLANTE_VERSAO_MAPA_AMBTC;
}

static VolanteErro validar_cabecalho_escrita(const CabecalhoVolante *cabecalho,
                                             uint32_t *codigo_lado_saida) {
    uint32_t codigo_lado = 0U;

    if (cabecalho == NULL) {
        return VOLANTE_ERR_ARGUMENTO;
    }
    if (cabecalho->versao != VOLANTE_VERSAO && cabecalho->versao != VOLANTE_VERSAO_MISTA &&
        !versao_preditiva(cabecalho->versao)) {
        return VOLANTE_ERR_VERSAO;
    }
    if (!lado_para_codigo(cabecalho->lado_imagem, &codigo_lado)) {
        return VOLANTE_ERR_DIMENSOES;
    }
    if (cabecalho->lado_bloco != VOLANTE_LADO_BLOCO) {
        return VOLANTE_ERR_BLOCO_NAO_SUPORTADO;
    }
    if (cabecalho->maxval == 0U || cabecalho->maxval > VOLANTE_MAXVAL_PADRAO) {
        return VOLANTE_ERR_MAXVAL;
    }
    if ((cabecalho->maxval == VOLANTE_MAXVAL_PADRAO && cabecalho->maxval_explicito) ||
        (cabecalho->maxval != VOLANTE_MAXVAL_PADRAO && !cabecalho->maxval_explicito)) {
        return VOLANTE_ERR_MAXVAL;
    }
    if (codigo_lado_saida != NULL) {
        *codigo_lado_saida = codigo_lado;
    }
    return VOLANTE_OK;
}

VolanteErro volante_bits_cabecalho(const CabecalhoVolante *cabecalho,
                                   uint64_t *bits_saida) {
    VolanteErro erro;

    if (cabecalho == NULL || bits_saida == NULL) {
        return VOLANTE_ERR_ARGUMENTO;
    }
    erro = validar_cabecalho_escrita(cabecalho, NULL);
    if (erro != VOLANTE_OK) {
        return erro;
    }
    *bits_saida = (uint64_t)VOLANTE_BITS_CABECALHO_BASE +
                  (cabecalho->maxval_explicito ? (uint64_t)VOLANTE_BITS_MAXVAL_EXPLICITO : UINT64_C(0));
    return VOLANTE_OK;
}

VolanteErro volante_escrever_cabecalho(EscritorBits *escritor,
                                       const CabecalhoVolante *cabecalho) {
    uint32_t codigo_lado = 0U;
    uint32_t flag_maxval;
    VolanteErro erro;
    BitstreamErro erro_bs;

    if (escritor == NULL || cabecalho == NULL) {
        return VOLANTE_ERR_ARGUMENTO;
    }
    erro = validar_cabecalho_escrita(cabecalho, &codigo_lado);
    if (erro != VOLANTE_OK) {
        return erro;
    }

    flag_maxval = cabecalho->maxval_explicito ? 1U : 0U;

    bool mapa_ambtc = cabecalho->versao == VOLANTE_VERSAO_MAPA_AMBTC;
    erro_bs = escrever_byte(escritor, mapa_ambtc ? ASSINATURA_MAPA_AMBTC : VOLANTE_ASSINATURA);
    if (erro_bs != BITSTREAM_OK) {
        return volante_erro_escrita_bits(erro_bs);
    }
    erro_bs = escrever_bits(escritor, mapa_ambtc ? SUBVERSAO_MAPA_AMBTC : cabecalho->versao, 3U);
    if (erro_bs != BITSTREAM_OK) {
        return volante_erro_escrita_bits(erro_bs);
    }
    erro_bs = escrever_bits(escritor, codigo_lado, 2U);
    if (erro_bs != BITSTREAM_OK) {
        return volante_erro_escrita_bits(erro_bs);
    }
    erro_bs = escrever_bits(escritor, VOLANTE_CODIGO_BLOCO_8X8, 2U);
    if (erro_bs != BITSTREAM_OK) {
        return volante_erro_escrita_bits(erro_bs);
    }
    erro_bs = escrever_bits(escritor, flag_maxval, 1U);
    if (erro_bs != BITSTREAM_OK) {
        return volante_erro_escrita_bits(erro_bs);
    }
    if (cabecalho->maxval_explicito) {
        erro_bs = escrever_byte(escritor, (uint8_t)cabecalho->maxval);
        if (erro_bs != BITSTREAM_OK) {
            return volante_erro_escrita_bits(erro_bs);
        }
    }
    return VOLANTE_OK;
}

VolanteErro volante_ler_cabecalho(LeitorBits *leitor,
                                  CabecalhoVolante *cabecalho_saida) {
    uint8_t assinatura = 0U;
    uint32_t versao = 0U;
    uint32_t codigo_lado = 0U;
    uint32_t codigo_bloco = 0U;
    uint32_t flag_maxval = 0U;
    size_t lado_imagem = 0U;
    unsigned int maxval = VOLANTE_MAXVAL_PADRAO;
    BitstreamErro erro_bs;

    if (leitor == NULL || cabecalho_saida == NULL) {
        return VOLANTE_ERR_ARGUMENTO;
    }
    erro_bs = ler_byte(leitor, &assinatura);
    if (erro_bs != BITSTREAM_OK) {
        return volante_erro_leitura_bits(erro_bs, VOLANTE_ERR_CABECALHO_TRUNCADO);
    }
    if (assinatura != VOLANTE_ASSINATURA && assinatura != ASSINATURA_MAPA_AMBTC) {
        return VOLANTE_ERR_ASSINATURA;
    }

    erro_bs = ler_bits(leitor, 3U, &versao);
    if (erro_bs != BITSTREAM_OK) {
        return volante_erro_leitura_bits(erro_bs, VOLANTE_ERR_CABECALHO_TRUNCADO);
    }
    if (assinatura == ASSINATURA_MAPA_AMBTC) {
        if (versao != SUBVERSAO_MAPA_AMBTC) return VOLANTE_ERR_VERSAO;
        versao = VOLANTE_VERSAO_MAPA_AMBTC;
    } else if (versao != VOLANTE_VERSAO && versao != VOLANTE_VERSAO_MISTA && !versao_preditiva(versao)) {
        return VOLANTE_ERR_VERSAO;
    }

    erro_bs = ler_bits(leitor, 2U, &codigo_lado);
    if (erro_bs != BITSTREAM_OK) {
        return volante_erro_leitura_bits(erro_bs, VOLANTE_ERR_CABECALHO_TRUNCADO);
    }
    erro_bs = ler_bits(leitor, 2U, &codigo_bloco);
    if (erro_bs != BITSTREAM_OK) {
        return volante_erro_leitura_bits(erro_bs, VOLANTE_ERR_CABECALHO_TRUNCADO);
    }
    erro_bs = ler_bits(leitor, 1U, &flag_maxval);
    if (erro_bs != BITSTREAM_OK) {
        return volante_erro_leitura_bits(erro_bs, VOLANTE_ERR_CABECALHO_TRUNCADO);
    }

    if (codigo_bloco != VOLANTE_CODIGO_BLOCO_8X8) {
        return VOLANTE_ERR_BLOCO_NAO_SUPORTADO;
    }
    if (!codigo_para_lado(codigo_lado, &lado_imagem)) {
        return VOLANTE_ERR_DIMENSOES;
    }

    if (flag_maxval != 0U) {
        uint8_t maxval_byte = 0U;
        erro_bs = ler_byte(leitor, &maxval_byte);
        if (erro_bs != BITSTREAM_OK) {
            return volante_erro_leitura_bits(erro_bs, VOLANTE_ERR_CABECALHO_TRUNCADO);
        }
        if (maxval_byte == 0U || maxval_byte == (uint8_t)VOLANTE_MAXVAL_PADRAO) {
            return VOLANTE_ERR_MAXVAL;
        }
        maxval = (unsigned int)maxval_byte;
    }

    cabecalho_saida->versao = (unsigned int)versao;
    cabecalho_saida->lado_imagem = lado_imagem;
    cabecalho_saida->lado_bloco = VOLANTE_LADO_BLOCO;
    cabecalho_saida->maxval = maxval;
    cabecalho_saida->maxval_explicito = (flag_maxval != 0U);
    return VOLANTE_OK;
}

VolanteErro volante_custo_quadrante_ambtc(const BlocoAMBTC4x4 *bloco,
                                          unsigned int maxval,
                                          uint32_t *bits_saida) {
    QuadranteCompacto codificado;
    VolanteErro erro;

    if (bloco == NULL || bits_saida == NULL) {
        return VOLANTE_ERR_ARGUMENTO;
    }
    erro = converter_ambtc_para_compacto(bloco, maxval, &codificado);
    if (erro != VOLANTE_OK) {
        return erro;
    }
    *bits_saida = codificado.tom_inicial == codificado.tom_secundario ?
                  VOLANTE_BITS_QUADRANTE_UNIFORME : VOLANTE_BITS_QUADRANTE_DOIS_TONS;
    return VOLANTE_OK;
}

VolanteErro volante_escrever_macrobloco(EscritorBits *escritor,
                                        const MacroblocoVolante *bloco,
                                        unsigned int maxval) {
    BitstreamErro erro_bs;
    VolanteErro erro;

    if (escritor == NULL || bloco == NULL || bloco->modo > VOLANTE_DETALHADO_4X4 ||
        maxval == 0U || maxval > VOLANTE_MAXVAL_PADRAO) {
        return VOLANTE_ERR_ARGUMENTO;
    }
    if (bloco->modo == VOLANTE_UM_TOM) {
        if (bloco->tom > maxval) {
            return VOLANTE_ERR_TOM_FORA_FAIXA;
        }
    } else if (bloco->modo == VOLANTE_INTERPOLADO) {
        uint8_t reduzido[16];
        uint8_t completo[64];
        if (bloco->tom_baixo >= bloco->tom_alto || bloco->tom_alto > maxval) {
            return VOLANTE_ERR_TOM_FORA_FAIXA;
        }
        desempacotar_mapa16(bloco->mapa_reduzido, reduzido);
        mapa_interpolar_4x4_para_8x8(reduzido, completo);
        erro = validar_tons_mapa(bloco->tom_baixo, bloco->tom_alto,
                                 empacotar_mapa64(completo), maxval);
        if (erro != VOLANTE_OK) {
            return erro;
        }
    } else if (bloco->modo == VOLANTE_COMPLETO) {
        erro = validar_tons_mapa(bloco->tom_baixo, bloco->tom_alto,
                                 bloco->mapa_completo, maxval);
        if (erro != VOLANTE_OK) {
            return erro;
        }
    } else {
        for (size_t q = 0U; q < 4U; q++) {
            QuadranteCompacto representacao;
            erro = converter_ambtc_para_compacto(&bloco->quadrantes[q], maxval,
                                                 &representacao);
            if (erro != VOLANTE_OK) {
                return erro;
            }
        }
    }

    if (bloco->modo == VOLANTE_UM_TOM) {
        erro_bs = escrever_bits(escritor, 0U, 1U);
        if (erro_bs == BITSTREAM_OK) {
            erro_bs = escrever_byte(escritor, bloco->tom);
        }
        if (erro_bs == BITSTREAM_OK && bloco->tom == 255U) {
            erro_bs = escrever_bits(escritor, 0U, 2U);
        }
        return volante_erro_escrita_bits(erro_bs);
    }
    if (bloco->modo == VOLANTE_DETALHADO_4X4) {
        erro_bs = escrever_bits(escritor, 1U, 1U);
        if (erro_bs != BITSTREAM_OK) {
            return volante_erro_escrita_bits(erro_bs);
        }
        for (size_t q = 0U; q < 4U; q++) {
            erro = escrever_quadrante_compacto(escritor, &bloco->quadrantes[q], maxval);
            if (erro != VOLANTE_OK) {
                return erro;
            }
        }
        return VOLANTE_OK;
    }

    erro_bs = escrever_bits(escritor, 0U, 1U);
    if (erro_bs == BITSTREAM_OK) {
        erro_bs = escrever_byte(escritor, 255U);
    }
    if (erro_bs == BITSTREAM_OK) {
        erro_bs = escrever_bits(escritor, bloco->modo == VOLANTE_INTERPOLADO ? 1U : 2U, 2U);
    }
    if (erro_bs != BITSTREAM_OK) {
        return volante_erro_escrita_bits(erro_bs);
    }
    if (bloco->modo == VOLANTE_INTERPOLADO) {
        erro_bs = escrever_byte(escritor, bloco->tom_baixo);
        if (erro_bs == BITSTREAM_OK) {
            erro_bs = escrever_byte(escritor, bloco->tom_alto);
        }
        if (erro_bs == BITSTREAM_OK) {
            erro_bs = escrever_bits(escritor, bloco->mapa_reduzido, 16U);
        }
        return volante_erro_escrita_bits(erro_bs);
    }
    if (bloco->modo == VOLANTE_COMPLETO) {
        erro_bs = escrever_byte(escritor, bloco->tom_baixo);
        if (erro_bs == BITSTREAM_OK) {
            erro_bs = escrever_byte(escritor, bloco->tom_alto);
        }
        if (erro_bs == BITSTREAM_OK) {
            erro_bs = escrever_bits(escritor, (uint32_t)(bloco->mapa_completo >> 32U), 32U);
        }
        if (erro_bs == BITSTREAM_OK) {
            erro_bs = escrever_bits(escritor, (uint32_t)bloco->mapa_completo, 32U);
        }
        return volante_erro_escrita_bits(erro_bs);
    }
    return VOLANTE_ERR_INTERNO;
}

static VolanteErro ler_macrobloco(LeitorBits *leitor, unsigned int maxval,
                                  MacroblocoVolante *bloco_saida, bool ler_prefixo) {
    MacroblocoVolante bloco = {0};
    uint32_t modo = 0U;
    uint32_t prefixo = 0U;
    bool tom_ja_lido = false;
    BitstreamErro erro_bs;
    VolanteErro erro;

    if (leitor == NULL || bloco_saida == NULL || maxval == 0U ||
        maxval > VOLANTE_MAXVAL_PADRAO) {
        return VOLANTE_ERR_ARGUMENTO;
    }
    if (ler_prefixo) {
        erro_bs = ler_bits(leitor, 1U, &prefixo);
        if (erro_bs != BITSTREAM_OK) {
            return volante_erro_leitura_bits(erro_bs, VOLANTE_ERR_PAYLOAD_TRUNCADO);
        }
    }
    if (prefixo == 0U) {
        erro_bs = ler_byte(leitor, &bloco.tom);
        if (erro_bs != BITSTREAM_OK) {
            return volante_erro_leitura_bits(erro_bs, VOLANTE_ERR_PAYLOAD_TRUNCADO);
        }
        tom_ja_lido = true;
        if (bloco.tom != 255U) {
            bloco.modo = VOLANTE_UM_TOM;
        } else {
            erro_bs = ler_bits(leitor, 2U, &modo);
            if (erro_bs != BITSTREAM_OK) {
                return volante_erro_leitura_bits(erro_bs, VOLANTE_ERR_PAYLOAD_TRUNCADO);
            }
            if (modo == 0U) {
                bloco.modo = VOLANTE_UM_TOM;
            } else if (modo == 1U) {
                bloco.modo = VOLANTE_INTERPOLADO;
            } else if (modo == 2U) {
                bloco.modo = VOLANTE_COMPLETO;
            } else {
                return VOLANTE_ERR_ARGUMENTO;
            }
        }
    } else {
        bloco.modo = VOLANTE_DETALHADO_4X4;
    }

    if (bloco.modo == VOLANTE_UM_TOM) {
        if (!tom_ja_lido) {
            erro_bs = ler_byte(leitor, &bloco.tom);
            if (erro_bs != BITSTREAM_OK) {
                return volante_erro_leitura_bits(erro_bs, VOLANTE_ERR_PAYLOAD_TRUNCADO);
            }
        }
        if (bloco.tom > maxval) {
            return VOLANTE_ERR_TOM_FORA_FAIXA;
        }
    } else if (bloco.modo == VOLANTE_INTERPOLADO) {
        uint8_t reduzido[16];
        uint8_t completo[64];
        uint32_t mapa;
        if (ler_byte(leitor, &bloco.tom_baixo) != BITSTREAM_OK ||
            ler_byte(leitor, &bloco.tom_alto) != BITSTREAM_OK ||
            ler_bits(leitor, 16U, &mapa) != BITSTREAM_OK) {
            return VOLANTE_ERR_PAYLOAD_TRUNCADO;
        }
        bloco.mapa_reduzido = (uint16_t)mapa;
        desempacotar_mapa16(bloco.mapa_reduzido, reduzido);
        mapa_interpolar_4x4_para_8x8(reduzido, completo);
        bloco.mapa_completo = empacotar_mapa64(completo);
        erro = validar_tons_mapa(bloco.tom_baixo, bloco.tom_alto,
                                 bloco.mapa_completo, maxval);
        if (erro != VOLANTE_OK) {
            return erro;
        }
    } else if (bloco.modo == VOLANTE_COMPLETO) {
        uint32_t superior, inferior;
        if (ler_byte(leitor, &bloco.tom_baixo) != BITSTREAM_OK ||
            ler_byte(leitor, &bloco.tom_alto) != BITSTREAM_OK ||
            ler_bits(leitor, 32U, &superior) != BITSTREAM_OK ||
            ler_bits(leitor, 32U, &inferior) != BITSTREAM_OK) {
            return VOLANTE_ERR_PAYLOAD_TRUNCADO;
        }
        bloco.mapa_completo = ((uint64_t)superior << 32U) | inferior;
        erro = validar_tons_mapa(bloco.tom_baixo, bloco.tom_alto,
                                 bloco.mapa_completo, maxval);
        if (erro != VOLANTE_OK) {
            return erro;
        }
    } else {
        for (size_t q = 0U; q < 4U; q++) {
            erro = ler_quadrante_compacto(leitor, maxval, &bloco.quadrantes[q]);
            if (erro != VOLANTE_OK) {
                return erro;
            }
        }
    }
    *bloco_saida = bloco;
    return VOLANTE_OK;
}

VolanteErro volante_ler_macrobloco(LeitorBits *leitor, unsigned int maxval,
                                   MacroblocoVolante *bloco) {
    return ler_macrobloco(leitor, maxval, bloco, true);
}

VolanteErro volante_ler_macrobloco_sem_detalhado(LeitorBits *leitor, unsigned int maxval,
                                                 MacroblocoVolante *bloco) {
    return ler_macrobloco(leitor, maxval, bloco, false);
}

VolanteErro volante_reconstruir_macrobloco(const MacroblocoVolante *bloco,
                                           uint8_t *destino,
                                           size_t passo_linha) {
    if (bloco == NULL || destino == NULL || passo_linha < VOLANTE_LADO_BLOCO) {
        return VOLANTE_ERR_ARGUMENTO;
    }
    if (bloco->modo == VOLANTE_UM_TOM) {
        for (size_t y = 0U; y < 8U; y++) {
            memset(destino + y * passo_linha, bloco->tom, 8U);
        }
        return VOLANTE_OK;
    }
    if (bloco->modo == VOLANTE_DETALHADO_4X4) {
        for (size_t q = 0U; q < 4U; q++) {
            uint8_t pixels[16];
            if (ambtc_decodificar_bloco_4x4(&bloco->quadrantes[q], pixels) != AMBTC_OK) {
                return VOLANTE_ERR_INTERNO;
            }
            for (size_t y = 0U; y < 4U; y++) {
                memcpy(destino + ((q / 2U) * 4U + y) * passo_linha + (q % 2U) * 4U,
                       pixels + y * 4U, 4U);
            }
        }
        return VOLANTE_OK;
    }
    {
        uint8_t mapa[64];
        if (bloco->modo == VOLANTE_INTERPOLADO) {
            uint8_t reduzido[16];
            desempacotar_mapa16(bloco->mapa_reduzido, reduzido);
            mapa_interpolar_4x4_para_8x8(reduzido, mapa);
        } else {
            desempacotar_mapa64(bloco->mapa_completo, mapa);
        }
        for (size_t y = 0U; y < 8U; y++) {
            for (size_t x = 0U; x < 8U; x++) {
                destino[y * passo_linha + x] = mapa[y * 8U + x] != 0U ?
                                               bloco->tom_alto : bloco->tom_baixo;
            }
        }
    }
    return VOLANTE_OK;
}

VolanteErro volante_decodificar_payload(LeitorBits *leitor,
                                        const CabecalhoVolante *cabecalho,
                                        struct pgm *imagem_saida) {
    struct pgm nova = {0};
    size_t lado, grade;
    uint8_t flags = 0U, ancoras[VOLANTE_PRED_MAX_ANCORAS] = {0};
    VolanteErro erro;

    if (leitor == NULL || cabecalho == NULL || imagem_saida == NULL ||
        cabecalho->lado_bloco != VOLANTE_LADO_BLOCO) {
        return VOLANTE_ERR_ARGUMENTO;
    }
    erro = validar_cabecalho_escrita(cabecalho, NULL);
    if (erro != VOLANTE_OK) return erro;
    lado = cabecalho->lado_imagem;
    grade = lado / VOLANTE_PRED_LADO;
    if (versao_preditiva(cabecalho->versao)) {
        if (grade == 0U || grade > VOLANTE_PRED_MAX_ANCORAS / grade) return VOLANTE_ERR_DIMENSOES;
        BitstreamErro bs = ler_byte(leitor, &flags);
        if (bs != BITSTREAM_OK) return volante_erro_leitura_bits(bs, VOLANTE_ERR_PAYLOAD_TRUNCADO);
        if (!predicao_flags_validas(flags) ||
            (cabecalho->versao == VOLANTE_VERSAO_FINAL_IMPLICITO && !(flags & VOLANTE_PRED_RESIDUAL)) ||
            (cabecalho->versao == VOLANTE_VERSAO_MAPA_AMBTC && flags != VOLANTE_FLAGS_MAPA_AMBTC))
            return VOLANTE_ERR_MAPA_NAO_CANONICO;
        if ((flags & VOLANTE_PRED_TONS) != 0U) {
            for (size_t i = 0U; i < grade * grade; i++) {
                bs = ler_byte(leitor, &ancoras[i]);
                if (bs != BITSTREAM_OK) return volante_erro_leitura_bits(bs, VOLANTE_ERR_PAYLOAD_TRUNCADO);
                if (ancoras[i] > cabecalho->maxval) return VOLANTE_ERR_TOM_FORA_FAIXA;
            }
        }
    }
    nova.pData = malloc(lado * lado);
    if (nova.pData == NULL) {
        return VOLANTE_ERR_MEMORIA;
    }
    nova.tipo = PGM_FORMATO_P5;
    nova.c = (int)lado;
    nova.r = (int)lado;
    nova.mv = (int)cabecalho->maxval;
    for (size_t y = 0U; y < lado; y += 8U) {
        for (size_t x = 0U; x < lado; x += 8U) {
            MacroblocoVolante bloco;
            uint8_t *destino = nova.pData + y * lado + x;
            if (versao_preditiva(cabecalho->versao)) {
                uint8_t ancora = ancoras[(y / VOLANTE_PRED_LADO) * grade + x / VOLANTE_PRED_LADO];
                erro = volante_ler_preditivo_versao(
                    leitor, cabecalho->maxval, flags, cabecalho->versao, ancora, destino, lado);
            } else if (cabecalho->versao == VOLANTE_VERSAO_MISTA) {
                erro = volante_ler_misto(leitor, cabecalho->maxval, destino, lado);
            } else {
                erro = volante_ler_macrobloco(leitor, cabecalho->maxval, &bloco);
                if (erro == VOLANTE_OK) erro = volante_reconstruir_macrobloco(&bloco, destino, lado);
            }
            if (erro != VOLANTE_OK) {
                pgm_liberar(&nova);
                return erro;
            }
        }
    }
    if (cabecalho->versao >= VOLANTE_VERSAO_MISTA && leitor->bits_lidos > (uint64_t)lado * lado) {
        pgm_liberar(&nova);
        return VOLANTE_ERR_ORCAMENTO;
    }
    erro = volante_erro_leitura_bits(finalizar_leitor(leitor, true), VOLANTE_ERR_PAYLOAD_TRUNCADO);
    if (erro != VOLANTE_OK) {
        pgm_liberar(&nova);
        return erro;
    }
    *imagem_saida = nova;
    return VOLANTE_OK;
}

bool volante_caminhos_textualmente_iguais(const char *caminho_a,
                                          const char *caminho_b) {
    if (caminho_a == NULL || caminho_b == NULL) {
        return false;
    }
    return strcmp(caminho_a, caminho_b) == 0;
}

VolanteErro volante_abrir_temporario(const char *caminho_destino,
                                     const char *sufixo,
                                     char **caminho_temp_saida,
                                     FILE **arquivo_saida) {
    size_t tam_destino;
    size_t tam_sufixo;
    size_t capacidade;
    char *candidato;
    unsigned int tentativa;

    if (caminho_temp_saida != NULL) {
        *caminho_temp_saida = NULL;
    }
    if (arquivo_saida != NULL) {
        *arquivo_saida = NULL;
    }
    if (caminho_destino == NULL || sufixo == NULL ||
        caminho_temp_saida == NULL || arquivo_saida == NULL ||
        caminho_destino[0] == '\0' || sufixo[0] == '\0') {
        return VOLANTE_ERR_ARGUMENTO;
    }

    tam_destino = strlen(caminho_destino);
    tam_sufixo = strlen(sufixo);
    if (tam_sufixo > SIZE_MAX - 16U ||
        tam_destino > SIZE_MAX - tam_sufixo - 16U) {
        return VOLANTE_ERR_MEMORIA;
    }

    capacidade = tam_destino + tam_sufixo + 16U;
    candidato = malloc(capacidade);
    if (candidato == NULL) {
        return VOLANTE_ERR_MEMORIA;
    }

    for (tentativa = 0U; tentativa < VOLANTE_MAX_TENTATIVAS_TEMP; tentativa++) {
        int escritos = snprintf(candidato, capacidade, "%s.%s_%u",
                                caminho_destino, sufixo, tentativa);
        if (escritos < 0 || (size_t)escritos >= capacidade) {
            break;
        }
        *arquivo_saida = fopen(candidato, "wbx");
        if (*arquivo_saida != NULL) {
            *caminho_temp_saida = candidato;
            return VOLANTE_OK;
        }
    }

    free(candidato);
    return VOLANTE_ERR_IO;
}

VolanteErro volante_publicar_temporario(const char *caminho_temp,
                                        const char *caminho_destino) {
    FILE *reserva;

    if (caminho_temp == NULL || caminho_destino == NULL) {
        return VOLANTE_ERR_ARGUMENTO;
    }

    reserva = fopen(caminho_destino, "wbx");
    if (reserva == NULL) {
        remove(caminho_temp);
        return VOLANTE_ERR_IO;
    }
    if (fclose(reserva) != 0 || remove(caminho_destino) != 0 ||
        rename(caminho_temp, caminho_destino) != 0) {
        remove(caminho_destino);
        remove(caminho_temp);
        return VOLANTE_ERR_IO;
    }
    return VOLANTE_OK;
}

const char *volante_mensagem_erro(VolanteErro erro) {
    switch (erro) {
        case VOLANTE_OK:
            return "sem erro";
        case VOLANTE_ERR_ARGUMENTO:
            return "argumento nulo ou invalido";
        case VOLANTE_ERR_ASSINATURA:
            return "assinatura invalida (esperado 0xAB ou 0xAC)";
        case VOLANTE_ERR_VERSAO:
            return "versao de formato desconhecida ou nao suportada";
        case VOLANTE_ERR_BLOCO_NAO_SUPORTADO:
            return "codigo de tamanho de bloco nao suportado";
        case VOLANTE_ERR_MAXVAL:
            return "maxval invalido ou combinacao ilegal com a flag de maxval";
        case VOLANTE_ERR_DIMENSOES:
            return "dimensoes fora do padrao aceito (quadradas 128, 256, 512 ou 1024)";
        case VOLANTE_ERR_CABECALHO_TRUNCADO:
            return "cabecalho truncado antes do fim esperado";
        case VOLANTE_ERR_PAYLOAD_TRUNCADO:
            return "dados dos blocos truncados antes do fim da imagem";
        case VOLANTE_ERR_PADDING:
            return "bits de preenchimento final diferentes de zero";
        case VOLANTE_ERR_BYTES_EXTRAS:
            return "bytes extras encontrados apos o fim dos dados esperados";
        case VOLANTE_ERR_TOM_FORA_FAIXA:
            return "tom de pixel ou bloco fora da faixa 0..maxval";
        case VOLANTE_ERR_MAPA_NAO_CANONICO:
            return "combinacao nao canonica entre tons e mapa de bits";
        case VOLANTE_ERR_IO:
            return "falha de entrada/saida ao ler, gravar ou publicar arquivo";
        case VOLANTE_ERR_MEMORIA:
            return "falha ao alocar memoria";
        case VOLANTE_ERR_ORCAMENTO:
            return "bitstream acima de 1 bpp";
        case VOLANTE_ERR_INTERNO:
            return "inconsistencia interna do codificador";
        default:
            return "erro desconhecido do formato VOLANTE";
    }
}
