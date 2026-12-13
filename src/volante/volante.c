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

#include "volante/volante.h"
#include "volante/interpolacao_mapa.h"

#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    size_t indice;
    VolanteModo modo;
    int64_t ganho_sse;
    uint32_t bits_adicionais;
} CandidatoVolante;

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

static uint16_t empacotar_mapa16(const uint8_t mapa[16]) {
    uint16_t resultado = 0U;

    for (size_t i = 0U; i < 16U; i++) {
        resultado = (uint16_t)((resultado << 1U) | (mapa[i] != 0U ? 1U : 0U));
    }
    return resultado;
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

static VolanteErro analisar_detalhado_4x4(const uint8_t pixels[64], unsigned int maxval,
                                          MacroblocoVolante *bloco, uint64_t *sse_saida,
                                          uint32_t *custo_saida) {
    uint64_t sse = 0U;
    uint32_t custo = 1U;

    bloco->modo = VOLANTE_DETALHADO_4X4;
    for (size_t q = 0U; q < 4U; q++) {
        uint8_t quadrante[16];
        uint8_t reconstruido[16];
        uint32_t bits_quadrante = 0U;

        for (size_t y = 0U; y < 4U; y++) {
            memcpy(quadrante + y * 4U,
                   pixels + ((q / 2U) * 4U + y) * 8U + (q % 2U) * 4U, 4U);
        }
        if (ambtc_codificar_bloco_4x4_otimo(quadrante,
                                             &bloco->quadrantes[q]) != AMBTC_OK ||
            ambtc_decodificar_bloco_4x4(&bloco->quadrantes[q], reconstruido) != AMBTC_OK) {
            return VOLANTE_ERR_INTERNO;
        }
        for (size_t i = 0U; i < 16U; i++) {
            sse += erro_quadratico(quadrante[i], reconstruido[i]);
        }
        if (volante_custo_quadrante_ambtc(&bloco->quadrantes[q], maxval,
                                          &bits_quadrante) != VOLANTE_OK) {
            return VOLANTE_ERR_INTERNO;
        }
        custo += bits_quadrante;
    }
    *sse_saida = sse;
    *custo_saida = custo;
    return VOLANTE_OK;
}

VolanteErro volante_analisar_macrobloco(const uint8_t *pixels_origem,
                                        size_t passo_linha,
                                        unsigned int maxval,
                                        VolanteOpcoesMacrobloco *opcoes_saida) {
    uint8_t pixels[64];
    uint8_t mapa[64];
    uint8_t reduzido[16];
    VolanteOpcoesMacrobloco opcoes = {0};
    uint64_t sse_uniforme = 0U;

    if (pixels_origem == NULL || opcoes_saida == NULL || passo_linha < 8U ||
        maxval == 0U || maxval > VOLANTE_MAXVAL_PADRAO) {
        return VOLANTE_ERR_ARGUMENTO;
    }
    for (size_t y = 0U; y < 8U; y++) {
        for (size_t x = 0U; x < 8U; x++) {
            uint8_t pixel = pixels_origem[y * passo_linha + x];
            if (pixel > maxval) {
                return VOLANTE_ERR_TOM_FORA_FAIXA;
            }
            pixels[y * 8U + x] = pixel;
        }
    }

    opcoes.uniforme.modo = VOLANTE_UM_TOM;
    opcoes.uniforme.tom = media_arredondada(pixels, 64U, maxval);
    opcoes.custo_uniforme = opcoes.uniforme.tom == 255U ?
                            VOLANTE_BITS_UM_TOM_ESCAPE : VOLANTE_BITS_UM_TOM;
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
            opcoes.interpolado.modo = VOLANTE_INTERPOLADO;
            opcoes.interpolado.mapa_reduzido = empacotar_mapa16(reduzido);
            opcoes.interpolado.mapa_completo = empacotar_mapa64(mapa);
            opcoes.sse_interpolado = sse_mapa(pixels, mapa,
                                              opcoes.interpolado.tom_baixo,
                                              opcoes.interpolado.tom_alto);
            opcoes.custo_interpolado = VOLANTE_BITS_INTERPOLADO;
            opcoes.interpolado_valido = true;
        }
    }

    mapa_completo_por_media(pixels, mapa);
    if (calcular_tons_e_normalizar(mapa, pixels, maxval,
                                   &opcoes.completo.tom_baixo,
                                   &opcoes.completo.tom_alto)) {
        opcoes.completo.modo = VOLANTE_COMPLETO;
        opcoes.completo.mapa_completo = empacotar_mapa64(mapa);
        opcoes.sse_completo = sse_mapa(pixels, mapa,
                                       opcoes.completo.tom_baixo,
                                       opcoes.completo.tom_alto);
        opcoes.custo_completo = VOLANTE_BITS_COMPLETO;
        opcoes.completo_valido = true;
    }

    opcoes.detalhado.modo = VOLANTE_DETALHADO_4X4;
    if (analisar_detalhado_4x4(pixels, maxval, &opcoes.detalhado,
                               &opcoes.sse_detalhado,
                               &opcoes.custo_detalhado) != VOLANTE_OK) {
        return VOLANTE_ERR_INTERNO;
    }
    opcoes.detalhado_valido = true;
    if (opcoes.interpolado_valido && opcoes.sse_interpolado > opcoes.sse_detalhado) {
        opcoes.interpolado_valido = false;
    }
    if (opcoes.completo_valido && opcoes.sse_completo > opcoes.sse_detalhado) {
        opcoes.completo_valido = false;
    }
    *opcoes_saida = opcoes;
    return VOLANTE_OK;
}

VolanteErro volante_calcular_orcamento(size_t lado, bool maxval_explicito,
                                       OrcamentoVolante *orcamento_saida) {
    CabecalhoVolante cabecalho;
    VolanteErro erro;
    uint64_t bits_cabecalho = 0U;
    uint64_t quantidade;

    if (orcamento_saida == NULL || (lado != 128U && lado != 256U &&
        lado != 512U && lado != 1024U)) {
        return VOLANTE_ERR_ARGUMENTO;
    }
    cabecalho = (CabecalhoVolante){VOLANTE_VERSAO, lado, VOLANTE_LADO_BLOCO,
                                   maxval_explicito ? 254U : VOLANTE_MAXVAL_PADRAO,
                                   maxval_explicito};
    erro = volante_bits_cabecalho(&cabecalho, &bits_cabecalho);
    if (erro != VOLANTE_OK) {
        return erro;
    }
    quantidade = ((uint64_t)lado / VOLANTE_LADO_BLOCO) *
                 ((uint64_t)lado / VOLANTE_LADO_BLOCO);
    orcamento_saida->limite_bytes = ((uint64_t)lado * lado) / 8U;
    orcamento_saida->limite_bits = orcamento_saida->limite_bytes * 8U;
    orcamento_saida->bits_cabecalho = bits_cabecalho;
    orcamento_saida->quantidade_macroblocos = quantidade;
    orcamento_saida->bits_base = bits_cabecalho + VOLANTE_BITS_UM_TOM * quantidade;
    if (orcamento_saida->bits_base > orcamento_saida->limite_bits) {
        return VOLANTE_ERR_INTERNO;
    }
    orcamento_saida->folga_bits = orcamento_saida->limite_bits - orcamento_saida->bits_base;
    return VOLANTE_OK;
}

static int comparar_candidatos(const void *a, const void *b) {
    const CandidatoVolante *ca = (const CandidatoVolante *)a;
    const CandidatoVolante *cb = (const CandidatoVolante *)b;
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

static const MacroblocoVolante *opcao_por_modo(const VolanteOpcoesMacrobloco *opcoes,
                                               VolanteModo modo) {
    switch (modo) {
        case VOLANTE_INTERPOLADO:
            return &opcoes->interpolado;
        case VOLANTE_COMPLETO:
            return &opcoes->completo;
        case VOLANTE_DETALHADO_4X4:
            return &opcoes->detalhado;
        case VOLANTE_UM_TOM:
        default:
            return &opcoes->uniforme;
    }
}

static uint64_t sse_por_modo(const VolanteOpcoesMacrobloco *opcoes, VolanteModo modo) {
    switch (modo) {
        case VOLANTE_INTERPOLADO:
            return opcoes->sse_interpolado;
        case VOLANTE_COMPLETO:
            return opcoes->sse_completo;
        case VOLANTE_DETALHADO_4X4:
            return opcoes->sse_detalhado;
        case VOLANTE_UM_TOM:
        default:
            return opcoes->sse_uniforme;
    }
}

static uint32_t custo_por_modo(const VolanteOpcoesMacrobloco *opcoes, VolanteModo modo) {
    switch (modo) {
        case VOLANTE_INTERPOLADO:
            return opcoes->custo_interpolado;
        case VOLANTE_COMPLETO:
            return opcoes->custo_completo;
        case VOLANTE_DETALHADO_4X4:
            return opcoes->custo_detalhado;
        case VOLANTE_UM_TOM:
        default:
            return opcoes->custo_uniforme;
    }
}

static uint64_t selecionar_por_lambda(const VolanteOpcoesMacrobloco *opcoes,
                                      size_t quantidade, double lambda,
                                      VolanteModo *modos) {
    uint64_t bits_usados = 0U;

    for (size_t i = 0U; i < quantidade; i++) {
        VolanteModo melhor = VOLANTE_UM_TOM;
        uint64_t melhor_ganho = 0U;
        double melhor_score = 0.0;

        for (VolanteModo modo = VOLANTE_INTERPOLADO; modo <= VOLANTE_DETALHADO_4X4; modo++) {
            bool valido = modo == VOLANTE_INTERPOLADO ? opcoes[i].interpolado_valido :
                          modo == VOLANTE_COMPLETO ? opcoes[i].completo_valido :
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
        if (melhor != VOLANTE_UM_TOM) {
            bits_usados += custo_por_modo(&opcoes[i], melhor) - opcoes[i].custo_uniforme;
        }
    }
    return bits_usados;
}

VolanteErro volante_selecionar_lambda_viavel(const VolanteOpcoesMacrobloco *opcoes,
                                             size_t quantidade,
                                             uint64_t folga_bits,
                                             VolanteModo *modos,
                                             uint64_t *bits_saida,
                                             double *lambda_saida) {
    VolanteModo *modos_viaveis;
    double inferior = 0.0;
    double superior = 0.0;
    uint64_t bits_viaveis;

    if (opcoes == NULL || modos == NULL || bits_saida == NULL ||
        quantidade == 0U || quantidade > SIZE_MAX / sizeof(*modos_viaveis)) {
        return VOLANTE_ERR_ARGUMENTO;
    }
    modos_viaveis = malloc(quantidade * sizeof(*modos_viaveis));
    if (modos_viaveis == NULL) {
        return VOLANTE_ERR_MEMORIA;
    }

    for (size_t i = 0U; i < quantidade; i++) {
        for (VolanteModo modo = VOLANTE_INTERPOLADO; modo <= VOLANTE_DETALHADO_4X4; modo++) {
            bool valido = modo == VOLANTE_INTERPOLADO ? opcoes[i].interpolado_valido :
                          modo == VOLANTE_COMPLETO ? opcoes[i].completo_valido :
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
                return VOLANTE_ERR_INTERNO;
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

    /* O ganho SSE de um macrobloco e limitado por 64*255^2. Somar 1.0 torna
     * o limite estritamente maior que a maior razao sem arredondar ao empate. */
    superior += 1.0;
    bits_viaveis = selecionar_por_lambda(opcoes, quantidade, superior, modos);
    for (unsigned int rodada = 0U; bits_viaveis > folga_bits && rodada < 64U; rodada++) {
        superior = superior * 2.0 + 1.0;
        bits_viaveis = selecionar_por_lambda(opcoes, quantidade, superior, modos);
    }
    if (bits_viaveis > folga_bits) {
        free(modos_viaveis);
        return VOLANTE_ERR_INTERNO;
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
        return VOLANTE_ERR_INTERNO;
    }
    *bits_saida = bits_viaveis;
    if (lambda_saida != NULL) {
        *lambda_saida = superior;
    }
    return VOLANTE_OK;
}

/* Adapta custos e SSE já calculados pelo VOLANTE à busca, sem reconstruir
 * blocos nem alterar a elegibilidade adotada pela seleção anterior. */
static VolanteErro refinar_selecao(const VolanteOpcoesMacrobloco *opcoes, size_t quantidade,
                                   const OrcamentoVolante *orcamento, bool usar_passarinho,
                                   VolanteModo *modos, uint64_t *bits_usados,
                                   VolanteEstatisticas *estatisticas) {
    PassarinhoBloco *blocos;
    PassarinhoResultado res;
    VolanteErro erro;
    clock_t inicio;
    clock_t fim;

    if (quantidade > SIZE_MAX / sizeof(*blocos)) {
        return VOLANTE_ERR_MEMORIA;
    }
    blocos = calloc(quantidade, sizeof(*blocos));
    if (blocos == NULL) {
        return VOLANTE_ERR_MEMORIA;
    }
    for (size_t i = 0U; i < quantidade; i++) {
        const bool validos[] = {true, opcoes[i].interpolado_valido,
                                opcoes[i].completo_valido, opcoes[i].detalhado_valido};
        for (VolanteModo m = VOLANTE_UM_TOM; m < PASSARINHO_MODOS; m++) {
            if (validos[m]) {
                blocos[i].modo[m] = (PassarinhoOpcao){sse_por_modo(&opcoes[i], m),
                                                     custo_por_modo(&opcoes[i], m)};
            }
        }
    }

    inicio = clock();
    erro = passarinho_refinar(blocos, quantidade, orcamento->bits_cabecalho,
                              orcamento->limite_bits,
                              usar_passarinho ? PASSARINHO_MAX_RODADAS : 0U, modos, &res);
    fim = clock();
    free(blocos);
    if (erro != VOLANTE_OK) {
        return erro;
    }
    if (*bits_usados > orcamento->folga_bits ||
        res.bits_antes != orcamento->bits_base + *bits_usados ||
        res.bits_depois < orcamento->bits_base) {
        return VOLANTE_ERR_INTERNO;
    }
    *bits_usados = res.bits_depois - orcamento->bits_base;
    if (estatisticas != NULL) {
        estatisticas->selecao = res;
        estatisticas->tempo_busca_cpu_s = !usar_passarinho ? 0.0 :
            inicio == (clock_t)-1 || fim == (clock_t)-1 || fim < inicio ? -1.0 :
            ((double)fim - (double)inicio) / CLOCKS_PER_SEC;
    }
    return VOLANTE_OK;
}

VolanteErro volante_codificar_imagem(const struct pgm *imagem, FILE *saida) {
    return volante_codificar_imagem_experimental(imagem, saida, false, NULL);
}

VolanteErro volante_codificar_imagem_experimental(const struct pgm *imagem, FILE *saida,
                                                  bool usar_passarinho,
                                                  VolanteEstatisticas *estatisticas) {
    OrcamentoVolante orcamento;
    VolanteOpcoesMacrobloco *opcoes = NULL;
    CandidatoVolante *candidatos = NULL;
    VolanteModo *modos = NULL;
    size_t quantidade;
    size_t quantidade_candidatos = 0U;
    uint64_t bits_usados = 0U;
    EscritorBits escritor;
    CabecalhoVolante cabecalho;
    VolanteErro erro = VOLANTE_OK;

    if (imagem == NULL || imagem->pData == NULL || saida == NULL ||
        !pgm_dimensoes_trabalho(imagem)) {
        return VOLANTE_ERR_ARGUMENTO;
    }
    if (imagem->mv < 1 || imagem->mv > (int)VOLANTE_MAXVAL_PADRAO) {
        return VOLANTE_ERR_MAXVAL;
    }
    erro = volante_calcular_orcamento((size_t)imagem->c,
                                      imagem->mv != (int)VOLANTE_MAXVAL_PADRAO,
                                      &orcamento);
    if (erro != VOLANTE_OK) {
        return erro;
    }
    quantidade = (size_t)orcamento.quantidade_macroblocos;
    if (quantidade == 0U || quantidade > SIZE_MAX / 3U ||
        quantidade > SIZE_MAX / sizeof(*opcoes) ||
        quantidade * 3U > SIZE_MAX / sizeof(*candidatos) ||
        quantidade > SIZE_MAX / sizeof(*modos)) {
        return VOLANTE_ERR_MEMORIA;
    }
    opcoes = calloc(quantidade, sizeof(*opcoes));
    candidatos = calloc(quantidade * 3U, sizeof(*candidatos));
    modos = calloc(quantidade, sizeof(*modos));
    if (opcoes == NULL || candidatos == NULL || modos == NULL) {
        erro = VOLANTE_ERR_MEMORIA;
        goto liberar;
    }

    for (size_t y = 0U; y < (size_t)imagem->c; y += 8U) {
        for (size_t x = 0U; x < (size_t)imagem->c; x += 8U) {
            size_t indice = (y / 8U) * ((size_t)imagem->c / 8U) + x / 8U;
            erro = volante_analisar_macrobloco(imagem->pData + y * (size_t)imagem->c + x,
                                               (size_t)imagem->c,
                                               (unsigned int)imagem->mv,
                                               &opcoes[indice]);
            if (erro != VOLANTE_OK) {
                goto liberar;
            }
            modos[indice] = VOLANTE_UM_TOM;
            if (opcoes[indice].interpolado_valido &&
                opcoes[indice].sse_interpolado < opcoes[indice].sse_uniforme &&
                opcoes[indice].sse_interpolado <= opcoes[indice].sse_detalhado) {
                candidatos[quantidade_candidatos++] = (CandidatoVolante){
                    indice, VOLANTE_INTERPOLADO,
                    (int64_t)(opcoes[indice].sse_uniforme - opcoes[indice].sse_interpolado),
                    opcoes[indice].custo_interpolado - opcoes[indice].custo_uniforme};
            }
            if (opcoes[indice].completo_valido &&
                opcoes[indice].sse_completo < opcoes[indice].sse_uniforme &&
                opcoes[indice].sse_completo <= opcoes[indice].sse_detalhado) {
                candidatos[quantidade_candidatos++] = (CandidatoVolante){
                    indice, VOLANTE_COMPLETO,
                    (int64_t)(opcoes[indice].sse_uniforme - opcoes[indice].sse_completo),
                    opcoes[indice].custo_completo - opcoes[indice].custo_uniforme};
            }
            if (opcoes[indice].detalhado_valido &&
                opcoes[indice].sse_detalhado < opcoes[indice].sse_uniforme) {
                candidatos[quantidade_candidatos++] = (CandidatoVolante){
                    indice, VOLANTE_DETALHADO_4X4,
                    (int64_t)(opcoes[indice].sse_uniforme - opcoes[indice].sse_detalhado),
                    opcoes[indice].custo_detalhado - opcoes[indice].custo_uniforme};
            }
        }
    }

    {
        uint64_t extras_uniformes = 0U;
        for (size_t i = 0U; i < quantidade; i++) {
            extras_uniformes += opcoes[i].custo_uniforme - VOLANTE_BITS_UM_TOM;
        }
        if (extras_uniformes > orcamento.folga_bits) {
            erro = VOLANTE_ERR_INTERNO;
            goto liberar;
        }
        orcamento.bits_base += extras_uniformes;
        orcamento.folga_bits -= extras_uniformes;
    }

    /* A busca comeca e permanece com um limite superior cuja selecao cabe
     * na folga, inclusive quando a penalizacao encontra razoes empatadas. */
    erro = volante_selecionar_lambda_viavel(opcoes, quantidade, orcamento.folga_bits,
                                            modos, &bits_usados, NULL);
    if (erro != VOLANTE_OK || bits_usados > orcamento.folga_bits) {
        erro = VOLANTE_ERR_INTERNO;
        goto liberar;
    }

    /* Preenche sobras com candidatos em ordem de ganho por bit. */
    qsort(candidatos, quantidade_candidatos, sizeof(*candidatos), comparar_candidatos);
    for (size_t i = 0U; i < quantidade_candidatos; i++) {
        const CandidatoVolante *candidato = &candidatos[i];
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

    /* Completa a busca com trocas locais de maior ganho absoluto. */
    for (unsigned int rodada = 0U; rodada < 3U; rodada++) {
        bool houve_troca = false;
        for (size_t indice = 0U; indice < quantidade; indice++) {
            VolanteModo atual = modos[indice];
            uint64_t ganho_atual = opcoes[indice].sse_uniforme -
                                   sse_por_modo(&opcoes[indice], atual);
            uint32_t custo_atual = custo_por_modo(&opcoes[indice], atual) -
                                   opcoes[indice].custo_uniforme;
            VolanteModo melhor = atual;
            uint64_t ganho_melhor = ganho_atual;
            uint32_t custo_melhor = custo_atual;
            for (VolanteModo candidato = VOLANTE_INTERPOLADO;
                 candidato <= VOLANTE_DETALHADO_4X4; candidato++) {
                bool valido = candidato == VOLANTE_INTERPOLADO ? opcoes[indice].interpolado_valido :
                              candidato == VOLANTE_COMPLETO ? opcoes[indice].completo_valido :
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

    /* PASSARINHO recebe os modos já escolhidos, antes do primeiro bit. */
    if (usar_passarinho || estatisticas != NULL) {
        erro = refinar_selecao(opcoes, quantidade, &orcamento, usar_passarinho,
                               modos, &bits_usados, estatisticas);
        if (erro != VOLANTE_OK) {
            goto liberar;
        }
    }

    cabecalho = (CabecalhoVolante){VOLANTE_VERSAO, (size_t)imagem->c, VOLANTE_LADO_BLOCO,
                                   (unsigned int)imagem->mv,
                                   imagem->mv != (int)VOLANTE_MAXVAL_PADRAO};
    erro = volante_erro_escrita_bits(iniciar_escritor(&escritor, saida));
    if (erro != VOLANTE_OK) {
        goto liberar;
    }
    erro = volante_escrever_cabecalho(&escritor, &cabecalho);
    if (erro != VOLANTE_OK) {
        goto liberar;
    }
    for (size_t i = 0U; i < quantidade; i++) {
        const MacroblocoVolante *bloco = opcao_por_modo(&opcoes[i], modos[i]);
        erro = volante_escrever_macrobloco(&escritor, bloco, (unsigned int)imagem->mv);
        if (erro != VOLANTE_OK) {
            goto liberar;
        }
    }
    erro = volante_erro_escrita_bits(finalizar_escritor(&escritor));
    if (erro == VOLANTE_OK) {
        uint64_t bits_previstos = orcamento.bits_base + bits_usados;
        uint64_t bytes_previstos = (bits_previstos + 7U) / 8U;
        if (escritor.bits_escritos != bits_previstos ||
            escritor.bytes_escritos != bytes_previstos ||
            bytes_previstos > orcamento.limite_bytes || fflush(saida) != 0) {
            erro = escritor.bits_escritos != bits_previstos ||
                           escritor.bytes_escritos != bytes_previstos ||
                           bytes_previstos > orcamento.limite_bytes ?
                       VOLANTE_ERR_INTERNO : VOLANTE_ERR_IO;
        }
    }

liberar:
    free(modos);
    free(candidatos);
    free(opcoes);
    return erro;
}

VolanteErro volante_decodificar_imagem(FILE *entrada, struct pgm *imagem_saida) {
    LeitorBits leitor;
    CabecalhoVolante cabecalho = {0U, 0U, 0U, 0U, false};
    VolanteErro erro;

    if (entrada == NULL || imagem_saida == NULL) {
        return VOLANTE_ERR_ARGUMENTO;
    }
    erro = volante_erro_leitura_bits(iniciar_leitor(&leitor, entrada),
                                     VOLANTE_ERR_CABECALHO_TRUNCADO);
    if (erro != VOLANTE_OK) {
        return erro;
    }
    erro = volante_ler_cabecalho(&leitor, &cabecalho);
    if (erro != VOLANTE_OK) {
        return erro;
    }
    return volante_decodificar_payload(&leitor, &cabecalho, imagem_saida);
}
