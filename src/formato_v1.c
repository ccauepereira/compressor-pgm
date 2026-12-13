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

#include "formato_v1.h"
#include "formato_v1_lambda.h"

#include "formato_interno.h"
#include "interpolacao_mapa.h"
#include "volente_btv.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    size_t indice;
    V1Modo modo;
    int64_t ganho_sse;
    uint32_t bits_adicionais;
} CandidatoV1;

static uint64_t erro_quadratico(uint8_t origem, uint8_t reconstruido) {
    int32_t diferenca = (int32_t)origem - (int32_t)reconstruido;
    return (uint64_t)(diferenca * diferenca);
}

static uint8_t media_arredondada(const uint8_t *pixels, size_t quantidade,
                                 unsigned int maxval) {
    uint64_t soma = 0U;

    for (size_t i = 0U; i < quantidade; i++) {
        soma += pixels[i];
    }
    (void)maxval;
    return (uint8_t)((soma + quantidade / 2U) / quantidade);
}

static void desempacotar_mapa16(uint16_t mapa, uint8_t destino[16]) {
    for (size_t i = 0U; i < 16U; i++) {
        destino[i] = (uint8_t)((mapa >> (15U - (unsigned int)i)) & 1U);
    }
}

static uint16_t empacotar_mapa16(const uint8_t mapa[16]) {
    uint16_t resultado = 0U;

    for (size_t i = 0U; i < 16U; i++) {
        resultado = (uint16_t)((resultado << 1U) | (mapa[i] != 0U ? 1U : 0U));
    }
    return resultado;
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

/* Calcula os dois tons a partir do mapa que sera realmente reconstruido.
 * Se o grupo 1 tiver media menor, inverte o mapa para manter 1 = tom alto. */
static bool calcular_tons_e_normalizar(uint8_t mapa[64], const uint8_t pixels[64],
                                       unsigned int maxval,
                                       uint8_t *tom_baixo,
                                       uint8_t *tom_alto) {
    uint64_t soma[2] = {0U, 0U};
    size_t quantidade[2] = {0U, 0U};
    uint8_t tons[2];

    for (size_t i = 0U; i < 64U; i++) {
        unsigned int grupo = mapa[i] != 0U ? 1U : 0U;
        soma[grupo] += pixels[i];
        quantidade[grupo]++;
    }
    if (quantidade[0] == 0U || quantidade[1] == 0U) {
        return false;
    }
    tons[0] = (uint8_t)((soma[0] + quantidade[0] / 2U) / quantidade[0]);
    tons[1] = (uint8_t)((soma[1] + quantidade[1] / 2U) / quantidade[1]);
    if (tons[0] > maxval || tons[1] > maxval || tons[0] == tons[1]) {
        return false;
    }
    if (tons[1] < tons[0]) {
        for (size_t i = 0U; i < 64U; i++) {
            mapa[i] = (uint8_t)(mapa[i] == 0U ? 1U : 0U);
        }
        *tom_baixo = tons[1];
        *tom_alto = tons[0];
    } else {
        *tom_baixo = tons[0];
        *tom_alto = tons[1];
    }
    return mapa_tem_dois_valores(mapa);
}

static uint64_t sse_mapa(const uint8_t pixels[64], const uint8_t mapa[64],
                         uint8_t tom_baixo, uint8_t tom_alto) {
    uint64_t sse = 0U;

    for (size_t i = 0U; i < 64U; i++) {
        sse += erro_quadratico(pixels[i], mapa[i] != 0U ? tom_alto : tom_baixo);
    }
    return sse;
}

static void mapa_reduzido_do_bloco(const uint8_t pixels[64], uint8_t reduzido[16]) {
    uint8_t media = media_arredondada(pixels, 64U, 255U);

    for (size_t y = 0U; y < 4U; y++) {
        for (size_t x = 0U; x < 4U; x++) {
            unsigned int altos = 0U;
            for (size_t dy = 0U; dy < 2U; dy++) {
                for (size_t dx = 0U; dx < 2U; dx++) {
                    altos += pixels[(2U * y + dy) * 8U + 2U * x + dx] >= media ? 1U : 0U;
                }
            }
            /* A maioria preserva a regiao do mapa AMBTC completo; no empate,
             * o bit alto mantem a regra de empate em >= media. */
            reduzido[y * 4U + x] = (uint8_t)(altos >= 2U ? 1U : 0U);
        }
    }
}

static void mapa_completo_por_media(const uint8_t pixels[64], uint8_t mapa[64]) {
    uint8_t media = media_arredondada(pixels, 64U, 255U);

    for (size_t i = 0U; i < 64U; i++) {
        mapa[i] = (uint8_t)(pixels[i] >= media ? 1U : 0U);
    }
}

static A1Erro analisar_detalhado_4x4(const uint8_t pixels[64], unsigned int maxval,
                                     MacroblocoV1 *bloco, uint64_t *sse_saida,
                                     uint32_t *custo_saida) {
    uint64_t sse = 0U;
    uint32_t custo = 1U;

    bloco->modo = V1_DETALHADO_4X4;
    for (size_t q = 0U; q < 4U; q++) {
        uint8_t quadrante[16];
        uint8_t reconstruido[16];
        BlocoA1 codificado;

        for (size_t y = 0U; y < 4U; y++) {
            memcpy(quadrante + y * 4U,
                   pixels + ((q / 2U) * 4U + y) * 8U + (q % 2U) * 4U, 4U);
        }
        if (ambtc_codificar_bloco_4x4_otimo(quadrante,
                                             &bloco->quadrantes[q]) != AMBTC_OK ||
            ambtc_decodificar_bloco_4x4(&bloco->quadrantes[q], reconstruido) != AMBTC_OK) {
            return A1_ERR_INTERNO;
        }
        for (size_t i = 0U; i < 16U; i++) {
            sse += erro_quadratico(quadrante[i], reconstruido[i]);
        }
        if (a1_converter_de_ambtc(&bloco->quadrantes[q], maxval, &codificado) != A1_OK) {
            return A1_ERR_INTERNO;
        }
        custo += codificado.tom_inicial == codificado.tom_secundario ?
                 A1_BITS_BLOCO_UNIFORME : A1_BITS_BLOCO_DOIS_TONS;
    }
    *sse_saida = sse;
    *custo_saida = custo;
    return A1_OK;
}

A1Erro v1_analisar_macrobloco(const uint8_t *pixels_origem, size_t passo_linha,
                              unsigned int maxval,
                              V1OpcoesMacrobloco *opcoes_saida) {
    uint8_t pixels[64];
    uint8_t mapa[64];
    uint8_t reduzido[16];
    V1OpcoesMacrobloco opcoes = {0};
    uint64_t sse_uniforme = 0U;

    if (pixels_origem == NULL || opcoes_saida == NULL || passo_linha < 8U ||
        maxval == 0U || maxval > A1_MAXVAL_PADRAO) {
        return A1_ERR_ARGUMENTO;
    }
    for (size_t y = 0U; y < 8U; y++) {
        for (size_t x = 0U; x < 8U; x++) {
            uint8_t pixel = pixels_origem[y * passo_linha + x];
            if (pixel > maxval) {
                return A1_ERR_TOM_FORA_FAIXA;
            }
            pixels[y * 8U + x] = pixel;
        }
    }

    opcoes.uniforme.modo = V1_UM_TOM;
    opcoes.uniforme.tom = media_arredondada(pixels, 64U, maxval);
    opcoes.custo_uniforme = opcoes.uniforme.tom == 255U ? 11U : V1_BITS_UM_TOM;
    for (size_t i = 0U; i < 64U; i++) {
        sse_uniforme += erro_quadratico(pixels[i], opcoes.uniforme.tom);
    }
    opcoes.sse_uniforme = sse_uniforme;

    mapa_reduzido_do_bloco(pixels, reduzido);
    mapa_interpolar_4x4_para_8x8(reduzido, mapa);
    {
        uint64_t mapa_original = empacotar_mapa64(mapa);
        bool valido = calcular_tons_e_normalizar(mapa, pixels, maxval,
                                    &opcoes.interpolado.tom_baixo,
                                    &opcoes.interpolado.tom_alto);
        if (valido && empacotar_mapa64(mapa) != mapa_original) {
            for (size_t i = 0U; i < 16U; i++) {
                reduzido[i] = (uint8_t)(reduzido[i] == 0U ? 1U : 0U);
            }
            mapa_interpolar_4x4_para_8x8(reduzido, mapa);
            valido = calcular_tons_e_normalizar(mapa, pixels, maxval,
                                                 &opcoes.interpolado.tom_baixo,
                                                 &opcoes.interpolado.tom_alto);
        }
        if (valido) {
        opcoes.interpolado.modo = V1_INTERPOLADO;
        opcoes.interpolado.mapa_reduzido = empacotar_mapa16(reduzido);
        opcoes.interpolado.mapa_completo = empacotar_mapa64(mapa);
        opcoes.sse_interpolado = sse_mapa(pixels, mapa,
                                          opcoes.interpolado.tom_baixo,
                                          opcoes.interpolado.tom_alto);
        opcoes.custo_interpolado = V1_BITS_INTERPOLADO;
        opcoes.interpolado_valido = true;
        }
    }

    mapa_completo_por_media(pixels, mapa);
    if (calcular_tons_e_normalizar(mapa, pixels, maxval,
                                    &opcoes.completo.tom_baixo,
                                    &opcoes.completo.tom_alto)) {
        opcoes.completo.modo = V1_COMPLETO;
        opcoes.completo.mapa_completo = empacotar_mapa64(mapa);
        opcoes.sse_completo = sse_mapa(pixels, mapa,
                                       opcoes.completo.tom_baixo,
                                       opcoes.completo.tom_alto);
        opcoes.custo_completo = V1_BITS_COMPLETO;
        opcoes.completo_valido = true;
    }

    opcoes.detalhado.modo = V1_DETALHADO_4X4;
    if (analisar_detalhado_4x4(pixels, maxval, &opcoes.detalhado,
                               &opcoes.sse_detalhado,
                               &opcoes.custo_detalhado) != A1_OK) {
        return A1_ERR_INTERNO;
    }
    opcoes.detalhado_valido = true;
    /* O modo novo so entra na selecao quando nao e pior que a representacao
     * AMBTC 4x4 que ja existia no V0 para o mesmo macrobloco. */
    if (opcoes.interpolado_valido && opcoes.sse_interpolado > opcoes.sse_detalhado) {
        opcoes.interpolado_valido = false;
    }
    if (opcoes.completo_valido && opcoes.sse_completo > opcoes.sse_detalhado) {
        opcoes.completo_valido = false;
    }
    *opcoes_saida = opcoes;
    return A1_OK;
}

static A1Erro validar_tons_mapa(uint8_t tom_baixo, uint8_t tom_alto,
                                uint64_t mapa, unsigned int maxval) {
    uint8_t bits[64];

    if (tom_baixo >= tom_alto || tom_alto > maxval) {
        return A1_ERR_TOM_FORA_FAIXA;
    }
    desempacotar_mapa64(mapa, bits);
    if (!mapa_tem_dois_valores(bits)) {
        return A1_ERR_MAPA_NAO_CANONICO;
    }
    return A1_OK;
}

A1Erro v1_escrever_macrobloco(EscritorBits *escritor,
                              const MacroblocoV1 *bloco,
                              unsigned int maxval) {
    BitstreamErro erro_bs;
    A1Erro erro;

    if (escritor == NULL || bloco == NULL || bloco->modo > V1_DETALHADO_4X4 ||
        maxval == 0U || maxval > A1_MAXVAL_PADRAO) {
        return A1_ERR_ARGUMENTO;
    }
    if (bloco->modo == V1_UM_TOM) {
        if (bloco->tom > maxval) {
            return A1_ERR_TOM_FORA_FAIXA;
        }
    } else if (bloco->modo == V1_INTERPOLADO) {
        uint8_t reduzido[16];
        if (bloco->tom_baixo >= bloco->tom_alto || bloco->tom_alto > maxval) {
            return A1_ERR_TOM_FORA_FAIXA;
        }
        desempacotar_mapa16(bloco->mapa_reduzido, reduzido);
        {
            uint8_t completo[64];
            mapa_interpolar_4x4_para_8x8(reduzido, completo);
            erro = validar_tons_mapa(bloco->tom_baixo, bloco->tom_alto,
                                     empacotar_mapa64(completo), maxval);
        }
        if (erro != A1_OK) {
            return erro;
        }
    } else if (bloco->modo == V1_COMPLETO) {
        erro = validar_tons_mapa(bloco->tom_baixo, bloco->tom_alto,
                                 bloco->mapa_completo, maxval);
        if (erro != A1_OK) {
            return erro;
        }
    } else {
        for (size_t q = 0U; q < 4U; q++) {
            BlocoA1 representacao;
            erro = a1_converter_de_ambtc(&bloco->quadrantes[q], maxval, &representacao);
            if (erro != A1_OK) {
                return erro;
            }
        }
    }

    if (bloco->modo == V1_UM_TOM) {
        erro_bs = escrever_bits(escritor, 0U, 1U);
        if (erro_bs == BITSTREAM_OK) {
            erro_bs = escrever_byte(escritor, bloco->tom);
        }
        if (erro_bs == BITSTREAM_OK && bloco->tom == 255U) {
            erro_bs = escrever_bits(escritor, 0U, 2U);
        }
        return formato_erro_escrita_bits(erro_bs);
    }
    if (bloco->modo == V1_DETALHADO_4X4) {
        erro_bs = escrever_bits(escritor, 1U, 1U);
        if (erro_bs != BITSTREAM_OK) {
            return formato_erro_escrita_bits(erro_bs);
        }
        for (size_t q = 0U; q < 4U; q++) {
            erro = a1_escrever_bloco(escritor, &bloco->quadrantes[q], maxval);
            if (erro != A1_OK) {
                return erro;
            }
        }
        return A1_OK;
    }
    /* 0 + 0xFF e o escape para os dois modos que nao existiam no V0. */
    erro_bs = escrever_bits(escritor, 0U, 1U);
    if (erro_bs == BITSTREAM_OK) {
        erro_bs = escrever_byte(escritor, 255U);
    }
    if (erro_bs == BITSTREAM_OK) {
        erro_bs = escrever_bits(escritor, bloco->modo == V1_INTERPOLADO ? 1U : 2U, 2U);
    }
    if (erro_bs != BITSTREAM_OK) {
        return formato_erro_escrita_bits(erro_bs);
    }
    if (bloco->modo == V1_INTERPOLADO) {
        erro_bs = escrever_byte(escritor, bloco->tom_baixo);
        if (erro_bs == BITSTREAM_OK) {
            erro_bs = escrever_byte(escritor, bloco->tom_alto);
        }
        if (erro_bs == BITSTREAM_OK) {
            erro_bs = escrever_bits(escritor, bloco->mapa_reduzido, 16U);
        }
        return formato_erro_escrita_bits(erro_bs);
    }
    if (bloco->modo == V1_COMPLETO) {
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
        return formato_erro_escrita_bits(erro_bs);
    }
    return A1_ERR_INTERNO;
}

A1Erro v1_ler_macrobloco(LeitorBits *leitor, unsigned int maxval,
                         MacroblocoV1 *bloco_saida) {
    MacroblocoV1 bloco = {0};
    uint32_t modo = 0U;
    uint32_t prefixo = 0U;
    bool tom_ja_lido = false;
    BitstreamErro erro_bs;
    A1Erro erro;

    if (leitor == NULL || bloco_saida == NULL || maxval == 0U ||
        maxval > A1_MAXVAL_PADRAO) {
        return A1_ERR_ARGUMENTO;
    }
    erro_bs = ler_bits(leitor, 1U, &prefixo);
    if (erro_bs != BITSTREAM_OK) {
        return formato_erro_leitura_bits(erro_bs, A1_ERR_PAYLOAD_TRUNCADO);
    }
    if (prefixo == 0U) {
        erro_bs = ler_byte(leitor, &bloco.tom);
        if (erro_bs != BITSTREAM_OK) {
            return formato_erro_leitura_bits(erro_bs, A1_ERR_PAYLOAD_TRUNCADO);
        }
        tom_ja_lido = true;
        if (bloco.tom != 255U) {
            bloco.modo = V1_UM_TOM;
        } else {
            erro_bs = ler_bits(leitor, 2U, &modo);
            if (erro_bs != BITSTREAM_OK) {
                return formato_erro_leitura_bits(erro_bs, A1_ERR_PAYLOAD_TRUNCADO);
            }
            if (modo == 0U) {
                bloco.modo = V1_UM_TOM;
            } else if (modo == 1U) {
                bloco.modo = V1_INTERPOLADO;
            } else if (modo == 2U) {
                bloco.modo = V1_COMPLETO;
            } else {
                return A1_ERR_ARGUMENTO;
            }
        }
    } else {
        bloco.modo = V1_DETALHADO_4X4;
    }
    if (bloco.modo == V1_UM_TOM) {
        if (!tom_ja_lido) {
            erro_bs = ler_byte(leitor, &bloco.tom);
            if (erro_bs != BITSTREAM_OK) {
                return formato_erro_leitura_bits(erro_bs, A1_ERR_PAYLOAD_TRUNCADO);
            }
        }
        if (bloco.tom > maxval) {
            return A1_ERR_TOM_FORA_FAIXA;
        }
    } else if (bloco.modo == V1_INTERPOLADO) {
        uint8_t reduzido[16];
        uint8_t completo[64];
        uint32_t mapa;
        if (ler_byte(leitor, &bloco.tom_baixo) != BITSTREAM_OK ||
            ler_byte(leitor, &bloco.tom_alto) != BITSTREAM_OK ||
            ler_bits(leitor, 16U, &mapa) != BITSTREAM_OK) {
            return A1_ERR_PAYLOAD_TRUNCADO;
        }
        bloco.mapa_reduzido = (uint16_t)mapa;
        desempacotar_mapa16(bloco.mapa_reduzido, reduzido);
        mapa_interpolar_4x4_para_8x8(reduzido, completo);
        bloco.mapa_completo = empacotar_mapa64(completo);
        erro = validar_tons_mapa(bloco.tom_baixo, bloco.tom_alto,
                                 bloco.mapa_completo, maxval);
        if (erro != A1_OK) {
            return erro;
        }
    } else if (bloco.modo == V1_COMPLETO) {
        uint32_t superior, inferior;
        if (ler_byte(leitor, &bloco.tom_baixo) != BITSTREAM_OK ||
            ler_byte(leitor, &bloco.tom_alto) != BITSTREAM_OK ||
            ler_bits(leitor, 32U, &superior) != BITSTREAM_OK ||
            ler_bits(leitor, 32U, &inferior) != BITSTREAM_OK) {
            return A1_ERR_PAYLOAD_TRUNCADO;
        }
        bloco.mapa_completo = ((uint64_t)superior << 32U) | inferior;
        erro = validar_tons_mapa(bloco.tom_baixo, bloco.tom_alto,
                                 bloco.mapa_completo, maxval);
        if (erro != A1_OK) {
            return erro;
        }
    } else {
        for (size_t q = 0U; q < 4U; q++) {
            erro = a1_ler_bloco(leitor, maxval, &bloco.quadrantes[q]);
            if (erro != A1_OK) {
                return erro;
            }
        }
    }
    *bloco_saida = bloco;
    return A1_OK;
}

static A1Erro v1_calcular_orcamento(size_t lado, bool maxval_explicito,
                                    V0Orcamento *orcamento_saida) {
    FILE *temporario;
    EscritorBits escritor;
    CabecalhoA1 cabecalho;
    A1Erro erro;
    uint64_t quantidade;

    if (orcamento_saida == NULL || (lado != 128U && lado != 256U &&
        lado != 512U && lado != 1024U)) {
        return A1_ERR_ARGUMENTO;
    }
    temporario = tmpfile();
    if (temporario == NULL) {
        return A1_ERR_IO;
    }
    cabecalho = (CabecalhoA1){V1_VERSAO, lado, V1_LADO_BLOCO,
                              maxval_explicito ? 254U : A1_MAXVAL_PADRAO,
                              maxval_explicito};
    erro = formato_erro_escrita_bits(iniciar_escritor(&escritor, temporario));
    if (erro == A1_OK) {
        erro = formato_escrever_cabecalho(&escritor, &cabecalho);
    }
    if (fclose(temporario) != 0 && erro == A1_OK) {
        erro = A1_ERR_IO;
    }
    if (erro != A1_OK) {
        return erro;
    }
    quantidade = ((uint64_t)lado / V1_LADO_BLOCO) *
                 ((uint64_t)lado / V1_LADO_BLOCO);
    orcamento_saida->limite_bytes = ((uint64_t)lado * lado) / 8U;
    orcamento_saida->limite_bits = orcamento_saida->limite_bytes * 8U;
    orcamento_saida->bits_cabecalho = escritor.bits_escritos;
    orcamento_saida->quantidade_macroblocos = quantidade;
    orcamento_saida->bits_base = escritor.bits_escritos + V1_BITS_UM_TOM * quantidade;
    if (orcamento_saida->bits_base > orcamento_saida->limite_bits) {
        return A1_ERR_INTERNO;
    }
    orcamento_saida->folga_bits = orcamento_saida->limite_bits - orcamento_saida->bits_base;
    return A1_OK;
}

static int comparar_candidatos(const void *a, const void *b) {
    const CandidatoV1 *ca = (const CandidatoV1 *)a;
    const CandidatoV1 *cb = (const CandidatoV1 *)b;
    uint64_t esquerda = (uint64_t)ca->ganho_sse * cb->bits_adicionais;
    uint64_t direita = (uint64_t)cb->ganho_sse * ca->bits_adicionais;

    if (esquerda != direita) {
        return esquerda < direita ? 1 : -1;
    }
    if (ca->ganho_sse != cb->ganho_sse) {
        return ca->ganho_sse < cb->ganho_sse ? 1 : -1;
    }
    return ca->bits_adicionais > cb->bits_adicionais ? 1 :
           (ca->bits_adicionais < cb->bits_adicionais ? -1 : 0);
}

static const MacroblocoV1 *opcao_por_modo(const V1OpcoesMacrobloco *opcoes,
                                           V1Modo modo) {
    switch (modo) {
        case V1_INTERPOLADO: return &opcoes->interpolado;
        case V1_COMPLETO: return &opcoes->completo;
        case V1_DETALHADO_4X4: return &opcoes->detalhado;
        case V1_UM_TOM:
        default: return &opcoes->uniforme;
    }
}

static uint64_t sse_por_modo(const V1OpcoesMacrobloco *opcoes, V1Modo modo) {
    switch (modo) {
        case V1_INTERPOLADO: return opcoes->sse_interpolado;
        case V1_COMPLETO: return opcoes->sse_completo;
        case V1_DETALHADO_4X4: return opcoes->sse_detalhado;
        case V1_UM_TOM:
        default: return opcoes->sse_uniforme;
    }
}

static uint32_t custo_por_modo(const V1OpcoesMacrobloco *opcoes, V1Modo modo) {
    switch (modo) {
        case V1_INTERPOLADO: return opcoes->custo_interpolado;
        case V1_COMPLETO: return opcoes->custo_completo;
        case V1_DETALHADO_4X4: return opcoes->custo_detalhado;
        case V1_UM_TOM:
        default: return opcoes->custo_uniforme;
    }
}

static uint64_t selecionar_por_lambda(const V1OpcoesMacrobloco *opcoes,
                                      size_t quantidade, double lambda,
                                      V1Modo *modos) {
    uint64_t bits_usados = 0U;

    for (size_t i = 0U; i < quantidade; i++) {
        V1Modo melhor = V1_UM_TOM;
        uint64_t melhor_ganho = 0U;
        double melhor_score = 0.0;

        for (V1Modo modo = V1_INTERPOLADO; modo <= V1_DETALHADO_4X4; modo++) {
            bool valido = modo == V1_INTERPOLADO ? opcoes[i].interpolado_valido :
                          modo == V1_COMPLETO ? opcoes[i].completo_valido :
                          opcoes[i].detalhado_valido;
            uint64_t ganho;
            uint32_t custo;
            double score;

            if (!valido) {
                continue;
            }
            if (sse_por_modo(&opcoes[i], modo) >= opcoes[i].sse_uniforme) {
                continue;
            }
            ganho = opcoes[i].sse_uniforme - sse_por_modo(&opcoes[i], modo);
            custo = custo_por_modo(&opcoes[i], modo) - opcoes[i].custo_uniforme;
            score = (double)ganho - lambda * (double)custo;
            if (score > melhor_score ||
                (score == melhor_score && ganho > melhor_ganho)) {
                melhor = modo;
                melhor_ganho = ganho;
                melhor_score = score;
            }
        }
        modos[i] = melhor;
        if (melhor != V1_UM_TOM) {
            bits_usados += custo_por_modo(&opcoes[i], melhor) - opcoes[i].custo_uniforme;
        }
    }
    return bits_usados;
}

A1Erro v1_selecionar_lambda_viavel(const V1OpcoesMacrobloco *opcoes,
                                  size_t quantidade, uint64_t folga_bits,
                                  V1Modo *modos, uint64_t *bits_saida,
                                  double *lambda_saida) {
    V1Modo *modos_viaveis;
    double inferior = 0.0;
    double superior = 0.0;
    uint64_t bits_viaveis;

    if (opcoes == NULL || modos == NULL || bits_saida == NULL ||
        quantidade == 0U || quantidade > SIZE_MAX / sizeof(*modos_viaveis)) {
        return A1_ERR_ARGUMENTO;
    }
    modos_viaveis = malloc(quantidade * sizeof(*modos_viaveis));
    if (modos_viaveis == NULL) {
        return A1_ERR_MEMORIA;
    }

    for (size_t i = 0U; i < quantidade; i++) {
        for (V1Modo modo = V1_INTERPOLADO; modo <= V1_DETALHADO_4X4; modo++) {
            bool valido = modo == V1_INTERPOLADO ? opcoes[i].interpolado_valido :
                          modo == V1_COMPLETO ? opcoes[i].completo_valido :
                          opcoes[i].detalhado_valido;
            uint32_t custo_total;
            uint32_t custo_adicional;
            uint64_t ganho;
            double razao;

            if (!valido || sse_por_modo(&opcoes[i], modo) >= opcoes[i].sse_uniforme) {
                continue;
            }
            custo_total = custo_por_modo(&opcoes[i], modo);
            if (custo_total < opcoes[i].custo_uniforme) {
                free(modos_viaveis);
                return A1_ERR_INTERNO;
            }
            custo_adicional = custo_total - opcoes[i].custo_uniforme;
            ganho = opcoes[i].sse_uniforme - sse_por_modo(&opcoes[i], modo);
            if (custo_adicional == 0U) {
                continue;
            }
            razao = (double)ganho / (double)custo_adicional;
            if (razao > superior) {
                superior = razao;
            }
        }
    }

    /* O ganho SSE de um macrobloco é limitado por 64*255^2. Somar 1.0 torna
     * o limite estritamente maior que a maior razão sem arredondar ao empate. */
    superior += 1.0;
    bits_viaveis = selecionar_por_lambda(opcoes, quantidade, superior, modos);
    for (unsigned int rodada = 0U; bits_viaveis > folga_bits && rodada < 64U; rodada++) {
        superior = superior * 2.0 + 1.0;
        bits_viaveis = selecionar_por_lambda(opcoes, quantidade, superior, modos);
    }
    if (bits_viaveis > folga_bits) {
        free(modos_viaveis);
        return A1_ERR_INTERNO;
    }
    memcpy(modos_viaveis, modos, quantidade * sizeof(*modos_viaveis));

    for (unsigned int rodada = 0U; rodada < 64U; rodada++) {
        double meio = inferior + (superior - inferior) / 2.0;
        uint64_t usado;

        if (meio <= inferior || meio >= superior) {
            break;
        }
        usado = selecionar_por_lambda(opcoes, quantidade, meio, modos);
        if (usado > folga_bits) {
            inferior = meio;
        } else {
            superior = meio;
            bits_viaveis = usado;
            memcpy(modos_viaveis, modos, quantidade * sizeof(*modos_viaveis));
        }
    }

    memcpy(modos, modos_viaveis, quantidade * sizeof(*modos));
    free(modos_viaveis);
    if (bits_viaveis > folga_bits) {
        return A1_ERR_INTERNO;
    }
    *bits_saida = bits_viaveis;
    if (lambda_saida != NULL) {
        *lambda_saida = superior;
    }
    return A1_OK;
}

A1Erro v1_codificar_volente(const struct pgm *imagem, FILE *saida) {
    V0Orcamento orcamento;
    V1OpcoesMacrobloco *opcoes = NULL;
    CandidatoV1 *candidatos = NULL;
    V1Modo *modos = NULL;
    size_t quantidade;
    size_t quantidade_candidatos = 0U;
    uint64_t bits_usados = 0U;
    EscritorBits escritor;
    CabecalhoA1 cabecalho;
    A1Erro erro = A1_OK;

    if (imagem == NULL || imagem->pData == NULL || saida == NULL ||
        !pgm_dimensoes_trabalho(imagem) || imagem->mv < 1 ||
        imagem->mv > (int)A1_MAXVAL_PADRAO) {
        return A1_ERR_ARGUMENTO;
    }
    erro = v1_calcular_orcamento((size_t)imagem->c,
                                 imagem->mv != (int)A1_MAXVAL_PADRAO,
                                 &orcamento);
    if (erro != A1_OK) {
        return erro;
    }
    quantidade = (size_t)orcamento.quantidade_macroblocos;
    if (quantidade == 0U || quantidade > SIZE_MAX / 3U ||
        quantidade > SIZE_MAX / sizeof(*opcoes) ||
        quantidade * 3U > SIZE_MAX / sizeof(*candidatos) ||
        quantidade > SIZE_MAX / sizeof(*modos)) {
        return A1_ERR_MEMORIA;
    }
    opcoes = calloc(quantidade, sizeof(*opcoes));
    candidatos = calloc(quantidade * 3U, sizeof(*candidatos));
    modos = calloc(quantidade, sizeof(*modos));
    if (opcoes == NULL || candidatos == NULL || modos == NULL) {
        erro = A1_ERR_MEMORIA;
        goto liberar;
    }

    for (size_t y = 0U; y < (size_t)imagem->c; y += 8U) {
        for (size_t x = 0U; x < (size_t)imagem->c; x += 8U) {
            size_t indice = (y / 8U) * ((size_t)imagem->c / 8U) + x / 8U;
            erro = v1_analisar_macrobloco(imagem->pData + y * (size_t)imagem->c + x,
                                          (size_t)imagem->c, (unsigned int)imagem->mv,
                                          &opcoes[indice]);
            if (erro != A1_OK) {
                goto liberar;
            }
            modos[indice] = V1_UM_TOM;
            if (opcoes[indice].interpolado_valido &&
                opcoes[indice].sse_interpolado < opcoes[indice].sse_uniforme &&
                opcoes[indice].sse_interpolado <= opcoes[indice].sse_detalhado) {
                candidatos[quantidade_candidatos++] = (CandidatoV1){
                    indice, V1_INTERPOLADO,
                    (int64_t)(opcoes[indice].sse_uniforme - opcoes[indice].sse_interpolado),
                    opcoes[indice].custo_interpolado - opcoes[indice].custo_uniforme};
            }
            if (opcoes[indice].completo_valido &&
                opcoes[indice].sse_completo < opcoes[indice].sse_uniforme &&
                opcoes[indice].sse_completo <= opcoes[indice].sse_detalhado) {
                candidatos[quantidade_candidatos++] = (CandidatoV1){
                    indice, V1_COMPLETO,
                    (int64_t)(opcoes[indice].sse_uniforme - opcoes[indice].sse_completo),
                    opcoes[indice].custo_completo - opcoes[indice].custo_uniforme};
            }
            if (opcoes[indice].detalhado_valido &&
                opcoes[indice].sse_detalhado < opcoes[indice].sse_uniforme) {
                candidatos[quantidade_candidatos++] = (CandidatoV1){
                    indice, V1_DETALHADO_4X4,
                    (int64_t)(opcoes[indice].sse_uniforme - opcoes[indice].sse_detalhado),
                    opcoes[indice].custo_detalhado - opcoes[indice].custo_uniforme};
            }
        }
    }
    {
        uint64_t extras_uniformes = 0U;
        for (size_t i = 0U; i < quantidade; i++) {
            extras_uniformes += opcoes[i].custo_uniforme - V1_BITS_UM_TOM;
        }
        if (extras_uniformes > orcamento.folga_bits) {
            erro = A1_ERR_INTERNO;
            goto liberar;
        }
        orcamento.bits_base += extras_uniformes;
        orcamento.folga_bits -= extras_uniformes;
    }
    /* A busca começa e permanece com um limite superior cuja seleção cabe
     * na folga, inclusive quando a penalização encontra razões empatadas. */
    erro = v1_selecionar_lambda_viavel(opcoes, quantidade, orcamento.folga_bits,
                                       modos, &bits_usados, NULL);
    if (erro != A1_OK || bits_usados > orcamento.folga_bits) {
        erro = A1_ERR_INTERNO;
        goto liberar;
    }

    /* Preenche sobras com candidatos em ordem de ganho por bit. */
    qsort(candidatos, quantidade_candidatos, sizeof(*candidatos), comparar_candidatos);
    for (size_t i = 0U; i < quantidade_candidatos; i++) {
        const CandidatoV1 *candidato = &candidatos[i];
        uint32_t custo_atual = custo_por_modo(&opcoes[candidato->indice],
                                              modos[candidato->indice]) -
                      opcoes[candidato->indice].custo_uniforme;
        uint32_t novo_custo = candidato->bits_adicionais;
        if (candidato->modo == modos[candidato->indice] ||
            novo_custo >= custo_atual ||
            bits_usados - custo_atual + novo_custo > orcamento.folga_bits) {
            continue;
        }
        modos[candidato->indice] = candidato->modo;
        bits_usados = bits_usados - custo_atual + novo_custo;
    }

    /* Completa a busca com trocas locais de maior ganho absoluto. Isso trata
     * os saltos discretos da penalizacao lambda quando ainda existe folga. */
    for (unsigned int rodada = 0U; rodada < 3U; rodada++) {
        bool houve_troca = false;
        for (size_t indice = 0U; indice < quantidade; indice++) {
            V1Modo atual = modos[indice];
            uint64_t ganho_atual = opcoes[indice].sse_uniforme -
                                   sse_por_modo(&opcoes[indice], atual);
            uint32_t custo_atual = custo_por_modo(&opcoes[indice], atual) -
                                   opcoes[indice].custo_uniforme;
            V1Modo melhor = atual;
            uint64_t ganho_melhor = ganho_atual;
            uint32_t custo_melhor = custo_atual;
            for (V1Modo candidato = V1_INTERPOLADO; candidato <= V1_DETALHADO_4X4; candidato++) {
                bool valido = candidato == V1_INTERPOLADO ? opcoes[indice].interpolado_valido :
                              candidato == V1_COMPLETO ? opcoes[indice].completo_valido :
                              opcoes[indice].detalhado_valido;
                uint64_t ganho;
                uint32_t custo;
                if (!valido) {
                    continue;
                }
                ganho = opcoes[indice].sse_uniforme - sse_por_modo(&opcoes[indice], candidato);
                custo = custo_por_modo(&opcoes[indice], candidato) -
                        opcoes[indice].custo_uniforme;
                if (ganho > ganho_melhor &&
                    bits_usados - custo_atual + custo <= orcamento.folga_bits) {
                    melhor = candidato;
                    ganho_melhor = ganho;
                    custo_melhor = custo;
                }
            }
            if (melhor != atual) {
                bits_usados = bits_usados - custo_atual + custo_melhor;
                modos[indice] = melhor;
                houve_troca = true;
            }
        }
        if (!houve_troca) {
            break;
        }
    }

    cabecalho = (CabecalhoA1){V1_VERSAO, (size_t)imagem->c, V1_LADO_BLOCO,
                              (unsigned int)imagem->mv,
                              imagem->mv != (int)A1_MAXVAL_PADRAO};
    erro = formato_erro_escrita_bits(iniciar_escritor(&escritor, saida));
    if (erro != A1_OK) {
        goto liberar;
    }
    erro = formato_escrever_cabecalho(&escritor, &cabecalho);
    if (erro != A1_OK) {
        goto liberar;
    }
    for (size_t i = 0U; i < quantidade; i++) {
        const MacroblocoV1 *bloco = opcao_por_modo(&opcoes[i], modos[i]);
        erro = v1_escrever_macrobloco(&escritor, bloco, (unsigned int)imagem->mv);
        if (erro != A1_OK) {
            goto liberar;
        }
    }
    erro = formato_erro_escrita_bits(finalizar_escritor(&escritor));
    if (erro == A1_OK) {
        uint64_t bits_previstos = orcamento.bits_base + bits_usados;
        uint64_t bytes_previstos = (bits_previstos + 7U) / 8U;
        if (escritor.bits_escritos != bits_previstos ||
            escritor.bytes_escritos != bytes_previstos ||
            bytes_previstos > orcamento.limite_bytes || fflush(saida) != 0) {
            erro = escritor.bits_escritos != bits_previstos ||
                           escritor.bytes_escritos != bytes_previstos ||
                           bytes_previstos > orcamento.limite_bytes ?
                       A1_ERR_INTERNO : A1_ERR_IO;
        }
    }

liberar:
    free(modos);
    free(candidatos);
    free(opcoes);
    return erro;
}

static A1Erro reconstruir_v1_macrobloco(const MacroblocoV1 *bloco,
                                         uint8_t *destino, size_t passo_linha) {
    if (bloco->modo == V1_UM_TOM) {
        for (size_t y = 0U; y < 8U; y++) {
            memset(destino + y * passo_linha, bloco->tom, 8U);
        }
        return A1_OK;
    }
    if (bloco->modo == V1_DETALHADO_4X4) {
        for (size_t q = 0U; q < 4U; q++) {
            uint8_t pixels[16];
            if (ambtc_decodificar_bloco_4x4(&bloco->quadrantes[q], pixels) != AMBTC_OK) {
                return A1_ERR_INTERNO;
            }
            for (size_t y = 0U; y < 4U; y++) {
                memcpy(destino + ((q / 2U) * 4U + y) * passo_linha + (q % 2U) * 4U,
                       pixels + y * 4U, 4U);
            }
        }
        return A1_OK;
    }
    {
        uint8_t mapa[64];
        if (bloco->modo == V1_INTERPOLADO) {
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
    return A1_OK;
}

A1Erro v1_decodificar_payload(LeitorBits *leitor,
                             const CabecalhoA1 *cabecalho,
                             struct pgm *imagem_saida) {
    struct pgm nova = {0};
    size_t lado;
    A1Erro erro;

    if (leitor == NULL || cabecalho == NULL || imagem_saida == NULL ||
        cabecalho->lado_bloco != V1_LADO_BLOCO) {
        return A1_ERR_ARGUMENTO;
    }
    lado = cabecalho->lado_imagem;
    if (lado == 0U || lado > SIZE_MAX / lado) {
        return A1_ERR_DIMENSOES;
    }
    nova.pData = malloc(lado * lado);
    if (nova.pData == NULL) {
        return A1_ERR_MEMORIA;
    }
    nova.tipo = PGM_FORMATO_P5;
    nova.c = (int)lado;
    nova.r = (int)lado;
    nova.mv = (int)cabecalho->maxval;
    for (size_t y = 0U; y < lado; y += 8U) {
        for (size_t x = 0U; x < lado; x += 8U) {
            MacroblocoV1 bloco;
            erro = v1_ler_macrobloco(leitor, cabecalho->maxval, &bloco);
            if (erro == A1_OK) {
                erro = reconstruir_v1_macrobloco(&bloco, nova.pData + y * lado + x, lado);
            }
            if (erro != A1_OK) {
                pgm_liberar(&nova);
                return erro;
            }
        }
    }
    erro = formato_erro_leitura_bits(finalizar_leitor(leitor, true), A1_ERR_PAYLOAD_TRUNCADO);
    if (erro != A1_OK) {
        pgm_liberar(&nova);
        return erro;
    }
    *imagem_saida = nova;
    return A1_OK;
}
