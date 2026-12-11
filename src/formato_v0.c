/*********************************************************/
/* Aluno: Ana Marcela Lucena Pontes                      */
/* Matricula: [PREENCHER]                                */
/* Aluno: Bruno Vinicius Peregrino Bomfim                */
/* Matricula: [PREENCHER]                                */
/* Aluno: Ruan Fernandes Azevedo                         */
/* Matricula: [PREENCHER]                                */
/* Aluno: Cauê Cavalcante Pereira                        */
/* Matricula: [PREENCHER]                                */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira            */
/* Compilador: gcc versao 13.3.0 [CONFERIR NA ENTREGA]   */
/*********************************************************/

#include "formato_interno.h"
#include "formato_v1.h"

#include <stdlib.h>
#include <string.h>

static bool maxval_valido(unsigned int maxval) {
    return maxval >= 1U && maxval <= A1_MAXVAL_PADRAO;
}

A1Erro v0_calcular_orcamento(size_t lado, bool maxval_explicito,
                             V0Orcamento *orcamento_saida) {
    V0Orcamento calculado;
    uint64_t pixels;
    FILE *cabecalho_temp;
    EscritorBits escritor;
    CabecalhoA1 cabecalho;
    A1Erro erro;
    if (orcamento_saida == NULL || (lado != 128U && lado != 256U &&
        lado != 512U && lado != 1024U)) {
        return A1_ERR_ARGUMENTO;
    }
    pixels = (uint64_t)lado * (uint64_t)lado;
    calculado.limite_bytes = pixels / 8U;
    calculado.limite_bits = calculado.limite_bytes * 8U;
    /* Usa o serializador comum: o orçamento acompanha o cabeçalho real V0. */
    cabecalho_temp = tmpfile();
    if (cabecalho_temp == NULL) {
        return A1_ERR_IO;
    }
    erro = formato_erro_escrita_bits(iniciar_escritor(&escritor, cabecalho_temp));
    cabecalho = (CabecalhoA1){V0_VERSAO, lado, V0_LADO_BLOCO,
                              maxval_explicito ? 254U : A1_MAXVAL_PADRAO,
                              maxval_explicito};
    if (erro == A1_OK) {
        erro = formato_escrever_cabecalho(&escritor, &cabecalho);
    }
    if (erro == A1_OK) {
        calculado.bits_cabecalho = escritor.bits_escritos;
    }
    if (fclose(cabecalho_temp) != 0 && erro == A1_OK) {
        erro = A1_ERR_IO;
    }
    if (erro != A1_OK) {
        return erro;
    }
    calculado.quantidade_macroblocos = ((uint64_t)lado / V0_LADO_BLOCO) *
                                      ((uint64_t)lado / V0_LADO_BLOCO);
    // Reserva o cabeçalho e 9 bits por macrobloco antes de distribuir a folga.
    calculado.bits_base = calculado.bits_cabecalho + 9U * calculado.quantidade_macroblocos;
    if (calculado.bits_base > calculado.limite_bits) {
        return A1_ERR_INTERNO;
    }
    calculado.folga_bits = calculado.limite_bits - calculado.bits_base;
    *orcamento_saida = calculado;
    return A1_OK;
}

static uint64_t erro_quadratico(uint8_t original, uint8_t reconstruido) {
    int32_t diferenca = (int32_t)original - (int32_t)reconstruido;
    return (uint64_t)(diferenca * diferenca);
}

A1Erro v0_analisar_macrobloco(const uint8_t *pixels_origem, size_t passo_linha,
                              unsigned int maxval, V0OpcoesMacrobloco *opcoes_saida) {
    uint8_t pixels[AMBTC_PIXELS_BLOCO_4X4];
    uint64_t sse_base = 0U;
    uint64_t sse_atacante = 0U;
    uint32_t bits_atacante = 1U;
    V0OpcoesMacrobloco opcoes = {0};
    A1Erro erro;

    if (pixels_origem == NULL || opcoes_saida == NULL || passo_linha < V0_LADO_BLOCO) {
        return A1_ERR_ARGUMENTO;
    }
    erro = v0_calcular_tom(pixels_origem, passo_linha, maxval, &opcoes.seguro.tom);
    if (erro != A1_OK) {
        return erro;
    }
    for (size_t dy = 0U; dy < V0_LADO_BLOCO; dy++) {
        for (size_t dx = 0U; dx < V0_LADO_BLOCO; dx++) {
            uint8_t pixel = pixels_origem[dy * passo_linha + dx];
            if (pixel > maxval) {
                return A1_ERR_TOM_FORA_FAIXA;
            }
            // O modo seguro reconstrói todos os pixels com a mesma média inteira.
            sse_base += erro_quadratico(pixel, opcoes.seguro.tom);
        }
    }
    opcoes.detalhado.modo = V0_DETALHADO;
    // q / 2 escolhe a metade vertical e q % 2 a horizontal no raster original.
    for (size_t q = 0U; q < 4U; q++) {
        for (size_t linha = 0U; linha < A1_LADO_BLOCO; linha++) {
            memcpy(pixels + linha * A1_LADO_BLOCO,
                   pixels_origem + ((q / 2U) * A1_LADO_BLOCO + linha) * passo_linha +
                       (q % 2U) * A1_LADO_BLOCO,
                   A1_LADO_BLOCO);
        }
        if (ambtc_codificar_bloco_4x4_otimo(pixels, &opcoes.detalhado.quadrantes[q]) != AMBTC_OK) {
            return A1_ERR_INTERNO;
        }
        uint8_t reconstruidos[AMBTC_PIXELS_BLOCO_4X4];
        // Mede o erro do corte A2 nos pixels que o mapa e os tons reproduzem.
        if (ambtc_decodificar_bloco_4x4(&opcoes.detalhado.quadrantes[q], reconstruidos) != AMBTC_OK) {
            return A1_ERR_INTERNO;
        }
        for (size_t i = 0U; i < AMBTC_PIXELS_BLOCO_4X4; i++) {
            sse_atacante += erro_quadratico(pixels[i], reconstruidos[i]);
        }
        BlocoA1 codificado;
        erro = a1_converter_de_ambtc(&opcoes.detalhado.quadrantes[q], maxval, &codificado);
        if (erro != A1_OK) {
            return erro;
        }
        // A flag já foi contada. Em A1, tons iguais dispensam os 15 bits do mapa.
        bits_atacante += codificado.tom_inicial == codificado.tom_secundario
                             ? A1_BITS_BLOCO_UNIFORME
                             : A1_BITS_BLOCO_DOIS_TONS;
    }
    // Valida o ganho antes de fazer a subtração com SSE sem sinal.
    if (sse_atacante > sse_base || bits_atacante < 65U || bits_atacante > 125U) {
        return A1_ERR_INTERNO;
    }
    opcoes.seguro.modo = V0_UM_TOM;
    opcoes.detalhado.modo = V0_DETALHADO;
    opcoes.sse_seguro = sse_base;
    opcoes.sse_detalhado = sse_atacante;
    opcoes.custo_detalhado = bits_atacante;
    *opcoes_saida = opcoes;
    return A1_OK;
}

A1Erro v0_codificar_volente(const struct pgm *imagem, FILE *saida) {
    size_t lado;
    size_t total_pixels;
    size_t quantidade;
    V0OpcoesMacrobloco *opcoes = NULL;
    VolenteCandidato *candidatos = NULL;
    bool *selecionados = NULL;
    V0Orcamento orcamento;
    EscritorBits escritor;
    CabecalhoA1 cabecalho;
    uint64_t bits_previstos;
    uint64_t bytes_previstos;
    A1Erro erro = A1_OK;

    if (imagem == NULL || imagem->pData == NULL || saida == NULL) {
        return A1_ERR_ARGUMENTO;
    }
    if (!pgm_dimensoes_trabalho(imagem) || (size_t)imagem->c > SIZE_MAX / (size_t)imagem->r) {
        return A1_ERR_DIMENSOES;
    }
    if (imagem->mv < 1 || imagem->mv > (int)A1_MAXVAL_PADRAO) {
        return A1_ERR_MAXVAL;
    }
    lado = (size_t)imagem->c;
    total_pixels = lado * lado;
    for (size_t i = 0U; i < total_pixels; i++) {
        if (imagem->pData[i] > (unsigned int)imagem->mv) {
            return A1_ERR_TOM_FORA_FAIXA;
        }
    }
    erro = v0_calcular_orcamento(lado, imagem->mv != (int)A1_MAXVAL_PADRAO, &orcamento);
    if (erro != A1_OK) {
        return erro;
    }
    quantidade = (size_t)orcamento.quantidade_macroblocos;
    if (quantidade > SIZE_MAX / sizeof *opcoes || quantidade > SIZE_MAX / sizeof *candidatos ||
        quantidade > SIZE_MAX / sizeof *selecionados) {
        return A1_ERR_MEMORIA;
    }
    opcoes = calloc(quantidade, sizeof *opcoes);
    candidatos = calloc(quantidade, sizeof *candidatos);
    selecionados = calloc(quantidade, sizeof *selecionados);
    if (opcoes == NULL || candidatos == NULL || selecionados == NULL) {
        erro = A1_ERR_MEMORIA;
        goto liberar;
    }
    for (size_t y = 0U; y < lado; y += V0_LADO_BLOCO) {
        for (size_t x = 0U; x < lado; x += V0_LADO_BLOCO) {
            uint64_t sse_seguro, sse_detalhado;
            uint32_t custo_detalhado;
            size_t indice = (y / V0_LADO_BLOCO) * (lado / V0_LADO_BLOCO) + x / V0_LADO_BLOCO;
            erro = v0_analisar_macrobloco(imagem->pData + y * lado + x, lado,
                                           (unsigned int)imagem->mv, &opcoes[indice]);
            if (erro != A1_OK) {
                goto liberar;
            }
            sse_seguro = opcoes[indice].sse_seguro;
            sse_detalhado = opcoes[indice].sse_detalhado;
            custo_detalhado = opcoes[indice].custo_detalhado;
            if (sse_seguro - sse_detalhado > INT64_MAX || custo_detalhado < 9U) {
                erro = A1_ERR_INTERNO;
                goto liberar;
            }
            // A promoção paga só a diferença: os 9 bits seguros já estão reservados.
            candidatos[indice] = (VolenteCandidato){indice,
                (int64_t)(sse_seguro - sse_detalhado), custo_detalhado - 9U};
        }
    }
    erro = A1_OK;
    VolenteErro erro_volente = volente_selecionar_guloso(candidatos, quantidade,
                                                          orcamento.folga_bits, selecionados);
    if (erro_volente == VOLENTE_ERR_MEMORIA) {
        erro = A1_ERR_MEMORIA;
    } else if (erro_volente != VOLENTE_OK) {
        erro = erro_volente == VOLENTE_ERR_GANHO_NEGATIVO ? A1_ERR_INTERNO : A1_ERR_ARGUMENTO;
    }
    if (erro != A1_OK) {
        goto liberar;
    }
    cabecalho = (CabecalhoA1){V0_VERSAO, lado, V0_LADO_BLOCO,
                              (unsigned int)imagem->mv, imagem->mv != (int)A1_MAXVAL_PADRAO};
    erro = formato_erro_escrita_bits(iniciar_escritor(&escritor, saida));
    if (erro != A1_OK) {
        goto liberar;
    }
    erro = formato_escrever_cabecalho(&escritor, &cabecalho);
    if (erro != A1_OK) {
        goto liberar;
    }
    bits_previstos = orcamento.bits_base;
    // A seleção ordenou por ganho. O V0 grava em ordem raster para o decoder.
    for (size_t i = 0U; i < quantidade; i++) {
        if (selecionados[i]) {
            opcoes[i].detalhado.modo = V0_DETALHADO;
            bits_previstos += candidatos[i].bits_adicionais;
        }
        erro = v0_escrever_macrobloco(&escritor,
                                      selecionados[i] ? &opcoes[i].detalhado : &opcoes[i].seguro,
                                      (unsigned int)imagem->mv);
        if (erro != A1_OK) {
            goto liberar;
        }
    }
    erro = formato_erro_escrita_bits(finalizar_escritor(&escritor));
    if (erro != A1_OK) {
        goto liberar;
    }
    // Só o último byte pode receber padding. Ele também entra no teto de 1 bpp.
    bytes_previstos = (bits_previstos + 7U) / 8U;
    if (escritor.bits_escritos != bits_previstos ||
        escritor.bytes_escritos != bytes_previstos ||
        bytes_previstos > orcamento.limite_bytes || fflush(saida) != 0) {
        erro = escritor.bits_escritos != bits_previstos ||
                       escritor.bytes_escritos != bytes_previstos ||
                       bytes_previstos > orcamento.limite_bytes
                   ? A1_ERR_INTERNO : A1_ERR_IO;
    }

liberar:
    free(selecionados);
    free(candidatos);
    free(opcoes);
    return erro;
}

A1Erro v0_calcular_tom(const uint8_t *pixels, size_t passo_linha,
                      unsigned int maxval, uint8_t *tom_saida) {
    uint32_t soma = 0U;

    if (pixels == NULL || tom_saida == NULL || passo_linha < V0_LADO_BLOCO ||
        passo_linha > (SIZE_MAX - (V0_LADO_BLOCO - 1U)) / (V0_LADO_BLOCO - 1U)) {
        return A1_ERR_ARGUMENTO;
    }
    if (!maxval_valido(maxval)) {
        return A1_ERR_MAXVAL;
    }
    for (size_t y = 0U; y < V0_LADO_BLOCO; y++) {
        for (size_t x = 0U; x < V0_LADO_BLOCO; x++) {
            uint8_t amostra = pixels[y * passo_linha + x];
            if (amostra > maxval) {
                return A1_ERR_TOM_FORA_FAIXA;
            }
            soma += amostra;
        }
    }
    // A média minimiza o SSE de um tom. Somar 32 arredonda empates para cima.
    *tom_saida = (uint8_t)((soma + V0_PIXELS_BLOCO / 2U) / V0_PIXELS_BLOCO);
    return A1_OK;
}

A1Erro v0_escrever_macrobloco(EscritorBits *escritor, const MacroblocoV0 *bloco,
                              unsigned int maxval) {
    A1Erro erro;

    if (escritor == NULL || bloco == NULL ||
        (bloco->modo != V0_UM_TOM && bloco->modo != V0_DETALHADO)) {
        return A1_ERR_ARGUMENTO;
    }
    if (!maxval_valido(maxval)) {
        return A1_ERR_MAXVAL;
    }
    if (bloco->modo == V0_UM_TOM) {
        if (bloco->tom > maxval) {
            return A1_ERR_TOM_FORA_FAIXA;
        }
    } else {
        // Valida os quatro quadrantes antes de emitir a flag.
        for (size_t q = 0U; q < 4U; q++) {
            BlocoA1 representacao;
            erro = a1_converter_de_ambtc(&bloco->quadrantes[q], maxval, &representacao);
            if (erro != A1_OK) {
                return erro;
            }
        }
    }

    erro = formato_erro_escrita_bits(escrever_bits(escritor, (uint32_t)bloco->modo, 1U));
    if (erro != A1_OK) {
        return erro;
    }
    if (bloco->modo == V0_UM_TOM) {
        return formato_erro_escrita_bits(escrever_byte(escritor, bloco->tom));
    }
    for (size_t q = 0U; q < 4U; q++) {
        erro = a1_escrever_bloco(escritor, &bloco->quadrantes[q], maxval);
        if (erro != A1_OK) {
            return erro;
        }
    }
    return A1_OK;
}

A1Erro v0_ler_macrobloco(LeitorBits *leitor, unsigned int maxval,
                         MacroblocoV0 *bloco_saida) {
    MacroblocoV0 bloco = {0};
    uint32_t modo;
    A1Erro erro;

    if (leitor == NULL || bloco_saida == NULL) {
        return A1_ERR_ARGUMENTO;
    }
    if (!maxval_valido(maxval)) {
        return A1_ERR_MAXVAL;
    }
    erro = formato_erro_leitura_bits(ler_bits(leitor, 1U, &modo), A1_ERR_PAYLOAD_TRUNCADO);
    if (erro != A1_OK) {
        return erro;
    }
    if (modo == 0U) {
        erro = formato_erro_leitura_bits(ler_byte(leitor, &bloco.tom), A1_ERR_PAYLOAD_TRUNCADO);
        if (erro != A1_OK) {
            return erro;
        }
        if (bloco.tom > maxval) {
            return A1_ERR_TOM_FORA_FAIXA;
        }
    } else {
        bloco.modo = V0_DETALHADO;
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

A1Erro v0_codificar_base(const struct pgm *imagem, FILE *saida) {
    EscritorBits escritor;
    A1Erro erro;

    if (imagem == NULL || imagem->pData == NULL || saida == NULL) {
        return A1_ERR_ARGUMENTO;
    }
    if (!pgm_dimensoes_trabalho(imagem) || (size_t)imagem->c > SIZE_MAX / (size_t)imagem->r) {
        return A1_ERR_DIMENSOES;
    }
    if (imagem->mv < 1 || imagem->mv > (int)A1_MAXVAL_PADRAO) {
        return A1_ERR_MAXVAL;
    }
    size_t lado = (size_t)imagem->c;
    size_t total_pixels = lado * lado;
    unsigned int maxval = (unsigned int)imagem->mv;
    CabecalhoA1 cabecalho = {V0_VERSAO, lado, V0_LADO_BLOCO, maxval, maxval != A1_MAXVAL_PADRAO};

    // Valida todas as amostras antes de escrever qualquer byte no fluxo de saida.
    for (size_t i = 0U; i < total_pixels; i++) {
        if (imagem->pData[i] > maxval) {
            return A1_ERR_TOM_FORA_FAIXA;
        }
    }

    erro = formato_erro_escrita_bits(iniciar_escritor(&escritor, saida));
    if (erro != A1_OK) {
        return erro;
    }
    erro = formato_escrever_cabecalho(&escritor, &cabecalho);
    if (erro != A1_OK) {
        return erro;
    }
    for (size_t y = 0U; y < lado; y += V0_LADO_BLOCO) {
        for (size_t x = 0U; x < lado; x += V0_LADO_BLOCO) {
            MacroblocoV0 bloco = {.modo = V0_UM_TOM};
            erro = v0_calcular_tom(imagem->pData + y * lado + x, lado, maxval, &bloco.tom);
            if (erro != A1_OK) {
                return erro;
            }
            erro = v0_escrever_macrobloco(&escritor, &bloco, maxval);
            if (erro != A1_OK) {
                return erro;
            }
        }
    }
    return formato_erro_escrita_bits(finalizar_escritor(&escritor));
}

static A1Erro reconstruir_macrobloco(const MacroblocoV0 *bloco, uint8_t *destino, size_t lado) {
    if (bloco->modo == V0_UM_TOM) {
        for (size_t y = 0U; y < V0_LADO_BLOCO; y++) {
            memset(destino + y * lado, bloco->tom, V0_LADO_BLOCO);
        }
        return A1_OK;
    }

    for (size_t q = 0U; q < 4U; q++) {
        uint8_t pixels[AMBTC_PIXELS_BLOCO_4X4];
        size_t origem_y = (q / 2U) * A1_LADO_BLOCO;
        size_t origem_x = (q % 2U) * A1_LADO_BLOCO;
        if (ambtc_decodificar_bloco_4x4(&bloco->quadrantes[q], pixels) != AMBTC_OK) {
            return A1_ERR_ARGUMENTO;
        }
        for (size_t y = 0U; y < A1_LADO_BLOCO; y++) {
            memcpy(destino + (origem_y + y) * lado + origem_x,
                   pixels + y * A1_LADO_BLOCO, A1_LADO_BLOCO);
        }
    }
    return A1_OK;
}

static A1Erro decodificar_payload_v0(LeitorBits *leitor, const CabecalhoA1 *cabecalho,
                                     struct pgm *imagem_saida) {
    size_t lado = cabecalho->lado_imagem;
    struct pgm nova = {PGM_FORMATO_P5, (int)lado, (int)lado, (int)cabecalho->maxval, NULL};
    A1Erro erro;

    if (lado > SIZE_MAX / lado) {
        return A1_ERR_DIMENSOES;
    }
    nova.pData = malloc(lado * lado);
    if (nova.pData == NULL) {
        return A1_ERR_MEMORIA;
    }
    for (size_t y = 0U; y < lado; y += V0_LADO_BLOCO) {
        for (size_t x = 0U; x < lado; x += V0_LADO_BLOCO) {
            MacroblocoV0 bloco;
            erro = v0_ler_macrobloco(leitor, cabecalho->maxval, &bloco);
            if (erro == A1_OK) {
                erro = reconstruir_macrobloco(&bloco, nova.pData + y * lado + x, lado);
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

A1Erro formato_decodificar_imagem(FILE *entrada, struct pgm *imagem_saida) {
    LeitorBits leitor;
    CabecalhoA1 cabecalho;
    A1Erro erro;

    if (entrada == NULL || imagem_saida == NULL) {
        return A1_ERR_ARGUMENTO;
    }
    erro = formato_erro_leitura_bits(iniciar_leitor(&leitor, entrada), A1_ERR_CABECALHO_TRUNCADO);
    if (erro != A1_OK) {
        return erro;
    }
    erro = formato_ler_cabecalho(&leitor, true, true, true, &cabecalho);
    if (erro != A1_OK) {
        return erro;
    }
    if (cabecalho.versao == V0_VERSAO) {
        return decodificar_payload_v0(&leitor, &cabecalho, imagem_saida);
    }
    if (cabecalho.versao == V1_VERSAO) {
        return v1_decodificar_payload(&leitor, &cabecalho, imagem_saida);
    }
    return formato_decodificar_payload_a(&leitor, &cabecalho, imagem_saida);
}
