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

#include "formato_interno.h"

#include <stdlib.h>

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

A1Erro formato_erro_escrita_bits(BitstreamErro erro) {
    if (erro == BITSTREAM_OK) {
        return A1_OK;
    }
    if (erro == BITSTREAM_ERR_IO) {
        return A1_ERR_IO;
    }
    return A1_ERR_ARGUMENTO;
}

A1Erro formato_erro_leitura_bits(BitstreamErro erro, A1Erro erro_eof) {
    if (erro == BITSTREAM_OK) {
        return A1_OK;
    }
    if (erro == BITSTREAM_ERR_EOF) {
        return erro_eof;
    }
    if (erro == BITSTREAM_ERR_PADDING) {
        return A1_ERR_PADDING;
    }
    if (erro == BITSTREAM_ERR_BYTES_EXTRAS) {
        return A1_ERR_BYTES_EXTRAS;
    }
    if (erro == BITSTREAM_ERR_IO) {
        return A1_ERR_IO;
    }
    return A1_ERR_ARGUMENTO;
}

static A1Erro mapear_erro_a0(A0Erro erro) {
    switch (erro) {
        case A0_OK:
            return A1_OK;
        case A0_ERR_ARGUMENTO:
            return A1_ERR_ARGUMENTO;
        case A0_ERR_ASSINATURA:
            return A1_ERR_ASSINATURA;
        case A0_ERR_VERSAO:
            return A1_ERR_VERSAO;
        case A0_ERR_BLOCO_NAO_SUPORTADO:
            return A1_ERR_BLOCO_NAO_SUPORTADO;
        case A0_ERR_MAXVAL:
            return A1_ERR_MAXVAL;
        case A0_ERR_DIMENSOES:
            return A1_ERR_DIMENSOES;
        case A0_ERR_CABECALHO_TRUNCADO:
            return A1_ERR_CABECALHO_TRUNCADO;
        case A0_ERR_PAYLOAD_TRUNCADO:
            return A1_ERR_PAYLOAD_TRUNCADO;
        case A0_ERR_TOM_FORA_FAIXA:
            return A1_ERR_TOM_FORA_FAIXA;
        case A0_ERR_ORDEM_TONS:
            return A1_ERR_ORDEM_TONS;
        case A0_ERR_MAPA_NAO_CANONICO:
            return A1_ERR_MAPA_NAO_CANONICO;
        case A0_ERR_BYTES_EXTRAS:
            return A1_ERR_BYTES_EXTRAS;
        case A0_ERR_IO:
            return A1_ERR_IO;
        case A0_ERR_MEMORIA:
            return A1_ERR_MEMORIA;
        default:
            return A1_ERR_ARGUMENTO;
    }
}

static void extrair_bloco_4x4(const struct pgm *imagem,
                              size_t origem_y,
                              size_t origem_x,
                              uint8_t pixels_bloco[AMBTC_PIXELS_BLOCO_4X4]) {
    size_t linha;
    size_t coluna;

    for (linha = 0U; linha < A1_LADO_BLOCO; linha++) {
        size_t inicio_linha = (origem_y + linha) * (size_t)imagem->c + origem_x;
        for (coluna = 0U; coluna < A1_LADO_BLOCO; coluna++) {
            pixels_bloco[linha * A1_LADO_BLOCO + coluna] = imagem->pData[inicio_linha + coluna];
        }
    }
}

static void gravar_bloco_4x4(struct pgm *imagem,
                             size_t origem_y,
                             size_t origem_x,
                             const uint8_t pixels_bloco[AMBTC_PIXELS_BLOCO_4X4]) {
    size_t linha;
    size_t coluna;

    for (linha = 0U; linha < A1_LADO_BLOCO; linha++) {
        size_t inicio_linha = (origem_y + linha) * (size_t)imagem->c + origem_x;
        for (coluna = 0U; coluna < A1_LADO_BLOCO; coluna++) {
            imagem->pData[inicio_linha + coluna] = pixels_bloco[linha * A1_LADO_BLOCO + coluna];
        }
    }
}

A1Erro formato_ler_cabecalho(LeitorBits *leitor, bool aceitar_a0,
                             bool aceitar_v0, bool aceitar_v1,
                             CabecalhoA1 *cabecalho_saida) {
    uint8_t assinatura = 0U;
    uint32_t versao = 0U;
    uint32_t codigo_lado = 0U;
    uint32_t codigo_bloco = 0U;
    uint32_t flag_maxval = 0U;
    size_t lado_imagem = 0U;
    unsigned int maxval = A1_MAXVAL_PADRAO;
    BitstreamErro erro_bs;

    if (leitor == NULL || cabecalho_saida == NULL) {
        return A1_ERR_ARGUMENTO;
    }

    erro_bs = ler_byte(leitor, &assinatura);
    if (erro_bs != BITSTREAM_OK) {
        return formato_erro_leitura_bits(erro_bs, A1_ERR_CABECALHO_TRUNCADO);
    }
    if (assinatura != (uint8_t)A1_ASSINATURA) {
        return A1_ERR_ASSINATURA;
    }

    // Valida a versao antes de interpretar os demais campos do byte de controle.
    erro_bs = ler_bits(leitor, 3U, &versao);
    if (erro_bs != BITSTREAM_OK) {
        return formato_erro_leitura_bits(erro_bs, A1_ERR_CABECALHO_TRUNCADO);
    }
    if (versao != A1_VERSAO && !(aceitar_a0 && versao == A0_VERSAO) &&
        !(aceitar_v0 && versao == V0_VERSAO) &&
        !(aceitar_v1 && versao == V1_VERSAO)) {
        return A1_ERR_VERSAO;
    }

    erro_bs = ler_bits(leitor, 2U, &codigo_lado);
    if (erro_bs != BITSTREAM_OK) {
        return formato_erro_leitura_bits(erro_bs, A1_ERR_CABECALHO_TRUNCADO);
    }
    erro_bs = ler_bits(leitor, 2U, &codigo_bloco);
    if (erro_bs != BITSTREAM_OK) {
        return formato_erro_leitura_bits(erro_bs, A1_ERR_CABECALHO_TRUNCADO);
    }
    erro_bs = ler_bits(leitor, 1U, &flag_maxval);
    if (erro_bs != BITSTREAM_OK) {
        return formato_erro_leitura_bits(erro_bs, A1_ERR_CABECALHO_TRUNCADO);
    }

    if (codigo_bloco != ((versao == V0_VERSAO || versao == V1_VERSAO) ?
                         V0_CODIGO_BLOCO_8X8 : A1_CODIGO_BLOCO_4X4)) {
        return A1_ERR_BLOCO_NAO_SUPORTADO;
    }
    if (!codigo_para_lado(codigo_lado, &lado_imagem)) {
        return A1_ERR_DIMENSOES;
    }

    if (flag_maxval != 0U) {
        uint8_t maxval_byte = 0U;

        erro_bs = ler_byte(leitor, &maxval_byte);
        if (erro_bs != BITSTREAM_OK) {
            return formato_erro_leitura_bits(erro_bs, A1_ERR_CABECALHO_TRUNCADO);
        }
        // Contrato compacto: 255 e apenas implicito; explicito aceita somente 1..254.
        if (maxval_byte == 0U || maxval_byte == (uint8_t)A1_MAXVAL_PADRAO) {
            return A1_ERR_MAXVAL;
        }
        maxval = (unsigned int)maxval_byte;
    }

    cabecalho_saida->versao = (unsigned int)versao;
    cabecalho_saida->lado_imagem = lado_imagem;
    cabecalho_saida->lado_bloco = (versao == V0_VERSAO || versao == V1_VERSAO) ?
                                  V0_LADO_BLOCO : A1_LADO_BLOCO;
    cabecalho_saida->maxval = maxval;
    cabecalho_saida->maxval_explicito = (flag_maxval != 0U);
    return A1_OK;
}

static A1Erro validar_cabecalho_escrita(const CabecalhoA1 *cabecalho,
                                        uint32_t *codigo_lado_saida) {
    uint32_t codigo_lado = 0U;

    if (cabecalho == NULL) {
        return A1_ERR_ARGUMENTO;
    }
    if (cabecalho->versao != A1_VERSAO && cabecalho->versao != V0_VERSAO &&
        cabecalho->versao != V1_VERSAO) {
        return A1_ERR_VERSAO;
    }
    if (!lado_para_codigo(cabecalho->lado_imagem, &codigo_lado)) {
        return A1_ERR_DIMENSOES;
    }
    if (cabecalho->lado_bloco != ((cabecalho->versao == V0_VERSAO ||
                                   cabecalho->versao == V1_VERSAO) ?
                                  V0_LADO_BLOCO : A1_LADO_BLOCO)) {
        return A1_ERR_BLOCO_NAO_SUPORTADO;
    }
    if (cabecalho->maxval == 0U || cabecalho->maxval > A1_MAXVAL_PADRAO) {
        return A1_ERR_MAXVAL;
    }
    if ((cabecalho->maxval == A1_MAXVAL_PADRAO && cabecalho->maxval_explicito) ||
        (cabecalho->maxval != A1_MAXVAL_PADRAO && !cabecalho->maxval_explicito)) {
        return A1_ERR_MAXVAL;
    }

    if (codigo_lado_saida != NULL) {
        *codigo_lado_saida = codigo_lado;
    }
    return A1_OK;
}

A1Erro formato_bits_cabecalho(const CabecalhoA1 *cabecalho, uint64_t *bits_saida) {
    A1Erro erro;

    if (cabecalho == NULL || bits_saida == NULL) {
        return A1_ERR_ARGUMENTO;
    }
    erro = validar_cabecalho_escrita(cabecalho, NULL);
    if (erro != A1_OK) {
        return erro;
    }

    // Assinatura (8) + controle (8) = 16 bits; maxval explicito soma 8 bits (24).
    *bits_saida = (uint64_t)FORMATO_BITS_CABECALHO_BASE +
                  (cabecalho->maxval_explicito ? (uint64_t)FORMATO_BITS_MAXVAL_EXPLICITO : UINT64_C(0));
    return A1_OK;
}

A1Erro formato_escrever_cabecalho(EscritorBits *escritor, const CabecalhoA1 *cabecalho) {
    uint32_t codigo_bloco;
    uint32_t codigo_lado = 0U;
    uint32_t flag_maxval;
    A1Erro erro;
    BitstreamErro erro_bs;

    if (escritor == NULL || cabecalho == NULL) {
        return A1_ERR_ARGUMENTO;
    }
    erro = validar_cabecalho_escrita(cabecalho, &codigo_lado);
    if (erro != A1_OK) {
        return erro;
    }

    codigo_bloco = (cabecalho->versao == V0_VERSAO ||
                    cabecalho->versao == V1_VERSAO) ?
                   V0_CODIGO_BLOCO_8X8 : A1_CODIGO_BLOCO_4X4;
    flag_maxval = cabecalho->maxval_explicito ? 1U : 0U;

    erro_bs = escrever_byte(escritor, (uint8_t)A1_ASSINATURA);
    if (erro_bs != BITSTREAM_OK) {
        return formato_erro_escrita_bits(erro_bs);
    }

    // Byte de controle MSB-first: versao (3), lado (2), bloco (2), flag (1).
    erro_bs = escrever_bits(escritor, cabecalho->versao, 3U);
    if (erro_bs != BITSTREAM_OK) {
        return formato_erro_escrita_bits(erro_bs);
    }
    erro_bs = escrever_bits(escritor, codigo_lado, 2U);
    if (erro_bs != BITSTREAM_OK) {
        return formato_erro_escrita_bits(erro_bs);
    }
    erro_bs = escrever_bits(escritor, codigo_bloco, 2U);
    if (erro_bs != BITSTREAM_OK) {
        return formato_erro_escrita_bits(erro_bs);
    }
    erro_bs = escrever_bits(escritor, flag_maxval, 1U);
    if (erro_bs != BITSTREAM_OK) {
        return formato_erro_escrita_bits(erro_bs);
    }

    if (cabecalho->maxval_explicito) {
        erro_bs = escrever_byte(escritor, (uint8_t)cabecalho->maxval);
        if (erro_bs != BITSTREAM_OK) {
            return formato_erro_escrita_bits(erro_bs);
        }
    }

    return A1_OK;
}

A1Erro a1_escrever_cabecalho(EscritorBits *escritor, const CabecalhoA1 *cabecalho) {
    if (escritor == NULL || cabecalho == NULL) {
        return A1_ERR_ARGUMENTO;
    }
    if (cabecalho->versao != A1_VERSAO) {
        return A1_ERR_VERSAO;
    }
    return formato_escrever_cabecalho(escritor, cabecalho);
}

A1Erro a1_ler_cabecalho(LeitorBits *leitor, CabecalhoA1 *cabecalho_saida) {
    return formato_ler_cabecalho(leitor, false, false, false, cabecalho_saida);
}

A1Erro a1_ler_cabecalho_auto(LeitorBits *leitor, CabecalhoA1 *cabecalho_saida) {
    return formato_ler_cabecalho(leitor, true, false, false, cabecalho_saida);
}

A1Erro a1_validar_bloco(const BlocoA1 *bloco, unsigned int maxval) {
    if (bloco == NULL) {
        return A1_ERR_ARGUMENTO;
    }
    if (maxval == 0U || maxval > A1_MAXVAL_PADRAO) {
        return A1_ERR_MAXVAL;
    }
    if ((unsigned int)bloco->tom_inicial > maxval ||
        (unsigned int)bloco->tom_secundario > maxval) {
        return A1_ERR_TOM_FORA_FAIXA;
    }
    if (bloco->mapa_15 > (uint16_t)A1_MASCARA_MAPA_15) {
        return A1_ERR_MAPA_NAO_CANONICO;
    }

    if (bloco->tom_inicial == bloco->tom_secundario) {
        if (bloco->mapa_15 != 0U) {
            return A1_ERR_MAPA_NAO_CANONICO;
        }
        return A1_OK;
    }

    // Regra canonica da A1: com t0 != t1, ao menos um dos pixels 1..15 deve usar t1.
    // map15 == 0x7FFF e valido (pixel 0 usa t0 e os demais 15 usam t1).
    if (bloco->mapa_15 == 0U) {
        return A1_ERR_MAPA_NAO_CANONICO;
    }

    return A1_OK;
}

A1Erro a1_converter_de_ambtc(const BlocoAMBTC4x4 *bloco_ambtc,
                             unsigned int maxval,
                             BlocoA1 *bloco_a1_saida) {
    uint32_t p0_alto;
    uint32_t mapa_u32;
    BlocoA1 convertido = {0U, 0U, 0U};
    A1Erro erro;

    if (bloco_ambtc == NULL || bloco_a1_saida == NULL) {
        return A1_ERR_ARGUMENTO;
    }
    // Valida a representacao de origem antes de omitir ou converter o mapa.
    erro = mapear_erro_a0(a0_validar_bloco(bloco_ambtc, maxval));
    if (erro != A1_OK) {
        return erro;
    }

    // A distincao de 1 tom vs 2 tons depende dos tons produzidos pelo nucleo AMBTC.
    if (bloco_ambtc->tom_alto == bloco_ambtc->tom_baixo) {
        convertido.tom_inicial = bloco_ambtc->tom_alto;
        convertido.tom_secundario = bloco_ambtc->tom_baixo;
        convertido.mapa_15 = 0U;
        *bloco_a1_saida = convertido;
        return A1_OK;
    }

    mapa_u32 = (uint32_t)bloco_ambtc->mapa;
    p0_alto = (mapa_u32 >> 15U) & UINT32_C(1);

    if (p0_alto != 0U) {
        // Pixel 0 e alto (a): t0=a, t1=b; inverte os 15 bits restantes via XOR sem sinal.
        convertido.tom_inicial = bloco_ambtc->tom_alto;
        convertido.tom_secundario = bloco_ambtc->tom_baixo;
        convertido.mapa_15 = (uint16_t)((mapa_u32 ^ UINT32_C(0x7FFF)) & UINT32_C(0x7FFF));
    } else {
        // Pixel 0 e baixo (b): t0=b, t1=a; preserva os 15 bits restantes (0->t0, 1->t1).
        convertido.tom_inicial = bloco_ambtc->tom_baixo;
        convertido.tom_secundario = bloco_ambtc->tom_alto;
        convertido.mapa_15 = (uint16_t)(mapa_u32 & UINT32_C(0x7FFF));
    }

    if (a1_validar_bloco(&convertido, maxval) != A1_OK) {
        return A1_ERR_MAPA_NAO_CANONICO;
    }

    *bloco_a1_saida = convertido;
    return A1_OK;
}

A1Erro a1_converter_para_ambtc(const BlocoA1 *bloco_a1,
                               unsigned int maxval,
                               BlocoAMBTC4x4 *bloco_ambtc_saida) {
    A1Erro erro_validacao;
    BlocoAMBTC4x4 bloco = {0U, 0U, 0U};
    uint32_t mapa15_u32;

    if (bloco_a1 == NULL || bloco_ambtc_saida == NULL) {
        return A1_ERR_ARGUMENTO;
    }

    erro_validacao = a1_validar_bloco(bloco_a1, maxval);
    if (erro_validacao != A1_OK) {
        return erro_validacao;
    }

    if (bloco_a1->tom_inicial == bloco_a1->tom_secundario) {
        bloco.tom_alto = bloco_a1->tom_inicial;
        bloco.tom_baixo = bloco_a1->tom_inicial;
        bloco.mapa = 0xFFFFU;
        *bloco_ambtc_saida = bloco;
        return A1_OK;
    }

    mapa15_u32 = (uint32_t)bloco_a1->mapa_15 & UINT32_C(0x7FFF);

    // Converte para a convencao do nucleo AMBTC (bit 1 -> tom_alto, bit 0 -> tom_baixo)
    // para reaproveitar ambtc_decodificar_bloco_4x4 sem duplicar reconstrucao.
    if (bloco_a1->tom_inicial > bloco_a1->tom_secundario) {
        bloco.tom_alto = bloco_a1->tom_inicial;
        bloco.tom_baixo = bloco_a1->tom_secundario;
        bloco.mapa = (uint16_t)(UINT32_C(0x8000) | (mapa15_u32 ^ UINT32_C(0x7FFF)));
    } else {
        bloco.tom_alto = bloco_a1->tom_secundario;
        bloco.tom_baixo = bloco_a1->tom_inicial;
        bloco.mapa = (uint16_t)mapa15_u32;
    }

    *bloco_ambtc_saida = bloco;
    return A1_OK;
}

A1Erro a1_escrever_bloco(EscritorBits *escritor,
                         const BlocoAMBTC4x4 *bloco,
                         unsigned int maxval) {
    BlocoA1 bloco_a1 = {0U, 0U, 0U};
    A1Erro erro;
    BitstreamErro erro_bs;

    if (escritor == NULL || bloco == NULL) {
        return A1_ERR_ARGUMENTO;
    }

    erro = a1_converter_de_ambtc(bloco, maxval, &bloco_a1);
    if (erro != A1_OK) {
        return erro;
    }

    erro_bs = escrever_byte(escritor, bloco_a1.tom_inicial);
    if (erro_bs != BITSTREAM_OK) {
        return formato_erro_escrita_bits(erro_bs);
    }
    erro_bs = escrever_byte(escritor, bloco_a1.tom_secundario);
    if (erro_bs != BITSTREAM_OK) {
        return formato_erro_escrita_bits(erro_bs);
    }

    // Bloco com tons iguais omite o mapa (16 bits); dois tons grava 15 bits (31 bits).
    if (bloco_a1.tom_inicial != bloco_a1.tom_secundario) {
        erro_bs = escrever_bits(escritor, (uint32_t)bloco_a1.mapa_15, A1_BITS_MAPA);
        if (erro_bs != BITSTREAM_OK) {
            return formato_erro_escrita_bits(erro_bs);
        }
    }

    return A1_OK;
}

A1Erro a1_ler_bloco(LeitorBits *leitor,
                    unsigned int maxval,
                    BlocoAMBTC4x4 *bloco_saida) {
    BlocoA1 bloco_a1 = {0U, 0U, 0U};
    BlocoAMBTC4x4 bloco_ambtc = {0U, 0U, 0U};
    BitstreamErro erro_bs;
    A1Erro erro;

    if (leitor == NULL || bloco_saida == NULL) {
        return A1_ERR_ARGUMENTO;
    }
    if (maxval == 0U || maxval > A1_MAXVAL_PADRAO) {
        return A1_ERR_MAXVAL;
    }

    erro_bs = ler_byte(leitor, &bloco_a1.tom_inicial);
    if (erro_bs != BITSTREAM_OK) {
        return formato_erro_leitura_bits(erro_bs, A1_ERR_PAYLOAD_TRUNCADO);
    }
    erro_bs = ler_byte(leitor, &bloco_a1.tom_secundario);
    if (erro_bs != BITSTREAM_OK) {
        return formato_erro_leitura_bits(erro_bs, A1_ERR_PAYLOAD_TRUNCADO);
    }

    if ((unsigned int)bloco_a1.tom_inicial > maxval ||
        (unsigned int)bloco_a1.tom_secundario > maxval) {
        return A1_ERR_TOM_FORA_FAIXA;
    }

    if (bloco_a1.tom_inicial != bloco_a1.tom_secundario) {
        uint32_t mapa_lido = 0U;

        erro_bs = ler_bits(leitor, A1_BITS_MAPA, &mapa_lido);
        if (erro_bs != BITSTREAM_OK) {
            return formato_erro_leitura_bits(erro_bs, A1_ERR_PAYLOAD_TRUNCADO);
        }
        bloco_a1.mapa_15 = (uint16_t)mapa_lido;
    }

    erro = a1_converter_para_ambtc(&bloco_a1, maxval, &bloco_ambtc);
    if (erro != A1_OK) {
        return erro;
    }

    *bloco_saida = bloco_ambtc;
    return A1_OK;
}

static A1Erro codificar_imagem_interna(const struct pgm *imagem,
                                       FILE *saida,
                                       bool usar_corte_otimo) {
    EscritorBits escritor;
    CabecalhoA1 cabecalho;
    size_t total_pixels;
    size_t i;
    size_t origem_y;
    size_t origem_x;
    BitstreamErro erro_bs;
    A1Erro erro;

    if (imagem == NULL || imagem->pData == NULL || saida == NULL) {
        return A1_ERR_ARGUMENTO;
    }
    if (!pgm_dimensoes_trabalho(imagem)) {
        return A1_ERR_DIMENSOES;
    }
    if (imagem->mv <= 0 || imagem->mv > (int)A1_MAXVAL_PADRAO) {
        return A1_ERR_MAXVAL;
    }
    if ((size_t)imagem->c > SIZE_MAX / (size_t)imagem->r) {
        return A1_ERR_DIMENSOES;
    }

    total_pixels = (size_t)imagem->c * (size_t)imagem->r;
    for (i = 0U; i < total_pixels; i++) {
        if (imagem->pData[i] > imagem->mv) {
            return A1_ERR_TOM_FORA_FAIXA;
        }
    }

    erro_bs = iniciar_escritor(&escritor, saida);
    if (erro_bs != BITSTREAM_OK) {
        return formato_erro_escrita_bits(erro_bs);
    }

    cabecalho.versao = A1_VERSAO;
    cabecalho.lado_imagem = (size_t)imagem->c;
    cabecalho.lado_bloco = A1_LADO_BLOCO;
    cabecalho.maxval = (unsigned int)imagem->mv;
    cabecalho.maxval_explicito = (cabecalho.maxval != A1_MAXVAL_PADRAO);

    erro = a1_escrever_cabecalho(&escritor, &cabecalho);
    if (erro != A1_OK) {
        return erro;
    }

    // Fluxo continuo: nenhum alinhamento entre blocos; padding apenas no fim do arquivo.
    for (origem_y = 0U; origem_y < cabecalho.lado_imagem; origem_y += A1_LADO_BLOCO) {
        for (origem_x = 0U; origem_x < cabecalho.lado_imagem; origem_x += A1_LADO_BLOCO) {
            uint8_t pixels_bloco[AMBTC_PIXELS_BLOCO_4X4];
            BlocoAMBTC4x4 bloco = {0U, 0U, 0U};
            AmbtcErro erro_ambtc;

            extrair_bloco_4x4(imagem, origem_y, origem_x, pixels_bloco);
            if (usar_corte_otimo) {
                erro_ambtc = ambtc_codificar_bloco_4x4_otimo(pixels_bloco, &bloco);
            } else {
                erro_ambtc = ambtc_codificar_bloco_4x4(pixels_bloco, &bloco);
            }
            if (erro_ambtc != AMBTC_OK) {
                return A1_ERR_ARGUMENTO;
            }

            erro = a1_escrever_bloco(&escritor, &bloco, cabecalho.maxval);
            if (erro != A1_OK) {
                return erro;
            }
        }
    }

    erro_bs = finalizar_escritor(&escritor);
    if (erro_bs != BITSTREAM_OK) {
        return formato_erro_escrita_bits(erro_bs);
    }

    return A1_OK;
}

A1Erro a1_codificar_imagem(const struct pgm *imagem, FILE *saida) {
    return codificar_imagem_interna(imagem, saida, false);
}

A1Erro a1_codificar_imagem_corte_otimo(const struct pgm *imagem, FILE *saida) {
    return codificar_imagem_interna(imagem, saida, true);
}

A1Erro formato_decodificar_payload_a(LeitorBits *leitor, const CabecalhoA1 *cabecalho,
                                     struct pgm *imagem_saida) {
    struct pgm nova = {0};
    size_t total_pixels;
    size_t origem_y;
    size_t origem_x;
    BitstreamErro erro_bs;
    A1Erro erro;

    if (cabecalho->lado_imagem == 0U ||
        cabecalho->lado_imagem > SIZE_MAX / cabecalho->lado_imagem) {
        return A1_ERR_DIMENSOES;
    }

    total_pixels = cabecalho->lado_imagem * cabecalho->lado_imagem;
    nova.pData = malloc(total_pixels);
    if (nova.pData == NULL) {
        return A1_ERR_MEMORIA;
    }
    nova.tipo = PGM_FORMATO_P5;
    nova.c = (int)cabecalho->lado_imagem;
    nova.r = nova.c;
    nova.mv = (int)cabecalho->maxval;

    for (origem_y = 0U; origem_y < cabecalho->lado_imagem; origem_y += A1_LADO_BLOCO) {
        for (origem_x = 0U; origem_x < cabecalho->lado_imagem; origem_x += A1_LADO_BLOCO) {
            BlocoAMBTC4x4 bloco = {0U, 0U, 0U};
            uint8_t pixels_bloco[AMBTC_PIXELS_BLOCO_4X4];

            if (cabecalho->versao == A0_VERSAO) {
                erro = mapear_erro_a0(a0_ler_bloco(leitor, cabecalho->maxval, &bloco));
            } else {
                erro = a1_ler_bloco(leitor, cabecalho->maxval, &bloco);
            }
            if (erro != A1_OK) {
                pgm_liberar(&nova);
                return erro;
            }

            if (ambtc_decodificar_bloco_4x4(&bloco, pixels_bloco) != AMBTC_OK) {
                pgm_liberar(&nova);
                return A1_ERR_ARGUMENTO;
            }

            gravar_bloco_4x4(&nova, origem_y, origem_x, pixels_bloco);
        }
    }

    // Valida bits de padding zero no ultimo byte e exige EOF imediato.
    erro_bs = finalizar_leitor(leitor, true);
    if (erro_bs != BITSTREAM_OK) {
        pgm_liberar(&nova);
        return formato_erro_leitura_bits(erro_bs, A1_ERR_PAYLOAD_TRUNCADO);
    }

    *imagem_saida = nova;
    return A1_OK;
}

static A1Erro decodificar_imagem_interna(FILE *entrada,
                                         bool aceitar_a0,
                                         struct pgm *imagem_saida,
                                         unsigned int *versao_saida) {
    LeitorBits leitor;
    CabecalhoA1 cabecalho = {0U, 0U, 0U, 0U, false};
    BitstreamErro erro_bs;
    A1Erro erro;

    if (versao_saida != NULL) {
        *versao_saida = 0U;
    }
    if (entrada == NULL || imagem_saida == NULL) {
        return A1_ERR_ARGUMENTO;
    }

    erro_bs = iniciar_leitor(&leitor, entrada);
    if (erro_bs != BITSTREAM_OK) {
        return formato_erro_leitura_bits(erro_bs, A1_ERR_CABECALHO_TRUNCADO);
    }

    erro = formato_ler_cabecalho(&leitor, aceitar_a0, false, false, &cabecalho);
    if (erro != A1_OK) {
        return erro;
    }

    erro = formato_decodificar_payload_a(&leitor, &cabecalho, imagem_saida);
    if (erro == A1_OK && versao_saida != NULL) {
        *versao_saida = cabecalho.versao;
    }
    return erro;
}

A1Erro a1_decodificar_imagem(FILE *entrada, struct pgm *imagem_saida) {
    return decodificar_imagem_interna(entrada, false, imagem_saida, NULL);
}

A1Erro a1_decodificar_imagem_auto(FILE *entrada,
                                  struct pgm *imagem_saida,
                                  unsigned int *versao_saida) {
    return decodificar_imagem_interna(entrada, true, imagem_saida, versao_saida);
}

const char *a1_mensagem_erro(A1Erro erro) {
    switch (erro) {
        case A1_OK:
            return "sem erro";
        case A1_ERR_ARGUMENTO:
            return "argumento nulo ou invalido";
        case A1_ERR_ASSINATURA:
            return "assinatura invalida (esperado 0xAB)";
        case A1_ERR_VERSAO:
            return "versao de formato desconhecida ou nao suportada";
        case A1_ERR_BLOCO_NAO_SUPORTADO:
            return "codigo de tamanho de bloco nao suportado";
        case A1_ERR_MAXVAL:
            return "maxval invalido ou combinacao ilegal com a flag de maxval";
        case A1_ERR_DIMENSOES:
            return "dimensoes fora do padrao aceito (quadradas 128, 256, 512 ou 1024)";
        case A1_ERR_CABECALHO_TRUNCADO:
            return "cabecalho binario truncado";
        case A1_ERR_PAYLOAD_TRUNCADO:
            return "payload binario truncado antes do fim dos blocos";
        case A1_ERR_TOM_FORA_FAIXA:
            return "tom ou amostra excede o maxval declarado";
        case A1_ERR_ORDEM_TONS:
            return "bloco invalido: tom alto menor que tom baixo (a < b)";
        case A1_ERR_MAPA_NAO_CANONICO:
            return "combinacao nao canonica entre tons e mapa de bits";
        case A1_ERR_PADDING:
            return "bits de preenchimento invalidos no ultimo byte";
        case A1_ERR_BYTES_EXTRAS:
            return "bytes extras encontrados apos o fim do payload";
        case A1_ERR_IO:
            return "falha de entrada/saida ao ler, gravar ou publicar arquivo";
        case A1_ERR_MEMORIA:
            return "falha de alocacao de memoria";
        case A1_ERR_INTERNO:
            return "inconsistencia interna do codificador";
        default:
            return "erro desconhecido no formato A1";
    }
}
