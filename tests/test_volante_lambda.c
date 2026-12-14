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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned int verificacoes;

static void conferir(int ok, const char *expressao, int linha) {
    verificacoes++;
    if (!ok) {
        fprintf(stderr, "VOLANTE-LAMBDA: falha na linha %d: %s\n", linha, expressao);
        exit(EXIT_FAILURE);
    }
}

#define CONFERE(expr) conferir((expr), #expr, __LINE__)

static VolanteOpcoesMacrobloco opcao_com_ganho(uint64_t ganho, uint32_t custo_adicional) {
    VolanteOpcoesMacrobloco opcao = {0};
    opcao.custo_uniforme = 9U;
    opcao.sse_uniforme = 1000U;
    opcao.custo_detalhado = opcao.custo_uniforme + custo_adicional;
    opcao.sse_detalhado = opcao.sse_uniforme - ganho;
    opcao.detalhado_valido = true;
    return opcao;
}

static void testar_orcamento_zero(void) {
    VolanteOpcoesMacrobloco opcao = opcao_com_ganho(100U, 56U);
    VolanteModo modo = VOLANTE_DETALHADO_4X4;
    uint64_t bits = UINT64_MAX;
    double lambda = -1.0;

    CONFERE(volante_selecionar_lambda_viavel(&opcao, 1U, 0U, &modo, &bits, &lambda) == VOLANTE_OK);
    CONFERE(bits == 0U);
    CONFERE(modo == VOLANTE_UM_TOM);
    CONFERE(lambda > 100.0 / 56.0);
}

static void testar_razoes_identicas(void) {
    VolanteOpcoesMacrobloco opcoes[2] = {
        opcao_com_ganho(100U, 56U), opcao_com_ganho(100U, 56U)
    };
    VolanteModo modos[2] = {VOLANTE_DETALHADO_4X4, VOLANTE_DETALHADO_4X4};
    uint64_t bits = UINT64_MAX;

    /* As duas promocoes empatam em 100/56, mas so uma caberia. */
    CONFERE(volante_selecionar_lambda_viavel(opcoes, 2U, 56U, modos, &bits, NULL) == VOLANTE_OK);
    CONFERE(bits <= 56U);
    CONFERE(modos[0] == VOLANTE_UM_TOM && modos[1] == VOLANTE_UM_TOM);
}

static void testar_ganho_zero(void) {
    VolanteOpcoesMacrobloco opcao = opcao_com_ganho(0U, 56U);
    VolanteModo modo = VOLANTE_DETALHADO_4X4;
    uint64_t bits = UINT64_MAX;

    CONFERE(volante_selecionar_lambda_viavel(&opcao, 1U, 100U, &modo, &bits, NULL) == VOLANTE_OK);
    CONFERE(bits == 0U && modo == VOLANTE_UM_TOM);
}

static void preencher_quadrantes(uint8_t *raster, size_t lado, size_t indice,
                                 unsigned int maxval) {
    uint8_t tons[4] = {(uint8_t)(maxval / 5U), (uint8_t)(2U * maxval / 5U),
                       (uint8_t)(3U * maxval / 5U), (uint8_t)maxval};
    size_t bx = (indice % (lado / 8U)) * 8U;
    size_t by = (indice / (lado / 8U)) * 8U;
    for (size_t y = 0U; y < 8U; y++) {
        for (size_t x = 0U; x < 8U; x++) {
            size_t q = (y >= 4U ? 2U : 0U) + (x >= 4U ? 1U : 0U);
            raster[(by + y) * lado + bx + x] = tons[q];
        }
    }
}

static FILE *codificar_padrao(const uint8_t *raster, int maxval) {
    struct pgm imagem = {PGM_FORMATO_P5, 128, 128, maxval, (uint8_t *)raster};
    FILE *arquivo = tmpfile();
    CONFERE(arquivo != NULL);
    CONFERE(volante_codificar_imagem(&imagem, arquivo) == VOLANTE_OK);
    CONFERE(fflush(arquivo) == 0);
    return arquivo;
}

static void conferir_modos(FILE *arquivo, unsigned int maxval,
                           size_t uniformes, size_t detalhados) {
    LeitorBits leitor;
    CabecalhoVolante cabecalho;
    size_t contagem[4] = {0U, 0U, 0U, 0U};

    rewind(arquivo);
    CONFERE(iniciar_leitor(&leitor, arquivo) == BITSTREAM_OK);
    CONFERE(volante_ler_cabecalho(&leitor, &cabecalho) == VOLANTE_OK);
    CONFERE(cabecalho.versao == VOLANTE_VERSAO);
    CONFERE(cabecalho.maxval == maxval);
    CONFERE(cabecalho.maxval_explicito == (maxval != 255U));
    for (size_t i = 0U; i < 256U; i++) {
        MacroblocoVolante bloco;
        CONFERE(volante_ler_macrobloco(&leitor, maxval, &bloco) == VOLANTE_OK);
        contagem[bloco.modo]++;
    }
    CONFERE(finalizar_leitor(&leitor, true) == BITSTREAM_OK);
    CONFERE(contagem[VOLANTE_UM_TOM] == uniformes);
    CONFERE(contagem[VOLANTE_DETALHADO_4X4] == detalhados);
}

static void testar_quadrantes(unsigned int maxval, size_t esperado_bytes) {
    const size_t lado = 128U;
    uint8_t *raster = malloc(lado * lado);
    struct pgm reconstruida = {0};
    FILE *arquivo;
    long bytes;
    uint64_t sse = 0U;

    CONFERE(raster != NULL);
    memset(raster, 73, lado * lado);
    for (size_t i = 0U; i < 256U; i++) {
        preencher_quadrantes(raster, lado, i, maxval);
    }
    arquivo = codificar_padrao(raster, (int)maxval);
    bytes = ftell(arquivo);
    CONFERE(bytes == (long)esperado_bytes && (uint64_t)bytes <= lado * lado / 8U);
    rewind(arquivo);
    CONFERE(volante_decodificar_imagem(arquivo, &reconstruida) == VOLANTE_OK);
    CONFERE(reconstruida.c == 128 && reconstruida.r == 128 && reconstruida.mv == (int)maxval);
    for (size_t i = 0U; i < lado * lado; i++) {
        int delta = (int)raster[i] - (int)reconstruida.pData[i];
        sse += (uint64_t)(delta * delta);
    }
    CONFERE(sse == (maxval == 255U ? UINT64_C(1820720) : UINT64_C(907200)));
    conferir_modos(arquivo, maxval, 5U, 251U);
    pgm_liberar(&reconstruida);
    fclose(arquivo);
    free(raster);
}

static void testar_orcamento_exatamente_preenchido(void) {
    const size_t lado = 128U;
    uint8_t *raster = malloc(lado * lado);
    FILE *arquivo;

    CONFERE(raster != NULL);
    memset(raster, 73, lado * lado);
    for (size_t i = 0U; i < 251U; i++) {
        preencher_quadrantes(raster, lado, i, 180U);
    }
    arquivo = codificar_padrao(raster, 180);
    CONFERE(ftell(arquivo) == 2048L);
    conferir_modos(arquivo, 180U, 5U, 251U);
    fclose(arquivo);
    free(raster);
}

static void testar_uniformes(void) {
    uint8_t *raster = malloc(128U * 128U);
    FILE *arquivo;

    CONFERE(raster != NULL);
    memset(raster, 73, 128U * 128U);
    arquivo = codificar_padrao(raster, 255);
    CONFERE(ftell(arquivo) == 290L);
    conferir_modos(arquivo, 255U, 256U, 0U);
    fclose(arquivo);
    memset(raster, 255, 128U * 128U);
    arquivo = codificar_padrao(raster, 255);
    CONFERE(ftell(arquivo) == 354L); /* 16 bits + 256 * 11 bits */
    conferir_modos(arquivo, 255U, 256U, 0U);
    fclose(arquivo);
    free(raster);
}

static void testar_preenchimento_marginal(void) {
    VolanteOpcoesMacrobloco opcoes[2] = {
        {.custo_uniforme=9U, .sse_uniforme=100U,
         .custo_interpolado=19U, .sse_interpolado=60U, .interpolado_valido=true,
         .custo_detalhado=34U, .sse_detalhado=40U, .detalhado_valido=true},
        {.custo_uniforme=9U, .sse_uniforme=100U,
         .custo_detalhado=24U, .sse_detalhado=70U, .detalhado_valido=true}
    };
    VolanteModo modos[2] = {VOLANTE_UM_TOM, VOLANTE_UM_TOM};
    uint64_t bits = 0U;
    size_t trocas = 0U;

    /* Primeiro 40/10. Depois a prioridade do primeiro bloco muda para
     * 20/15 e perde para 30/15. O cabeçalho e a reserva já usam 34 bits. */
    CONFERE(volante_preencher_folga(opcoes, 2U, 16U, 59U, modos, &bits, &trocas) == VOLANTE_OK);
    CONFERE(bits == 59U && trocas == 2U);
    CONFERE(modos[0] == VOLANTE_INTERPOLADO && modos[1] == VOLANTE_DETALHADO_4X4);

    modos[0] = modos[1] = VOLANTE_UM_TOM;
    CONFERE(volante_preencher_folga(opcoes, 2U, 16U, 43U, modos, &bits, &trocas) == VOLANTE_OK);
    CONFERE(bits == 34U && trocas == 0U);

    opcoes[1] = opcoes[0];
    CONFERE(volante_preencher_folga(opcoes, 2U, 16U, 44U, modos, &bits, &trocas) == VOLANTE_OK);
    CONFERE(bits == 44U && trocas == 1U && modos[0] == VOLANTE_INTERPOLADO &&
            modos[1] == VOLANTE_UM_TOM);
    CONFERE(volante_preencher_folga(opcoes, 2U, UINT64_MAX-27U, UINT64_MAX,
                                   modos, &bits, &trocas) == VOLANTE_ERR_ARGUMENTO);

    /* Quando a opção mais eficiente do segundo bloco não cabe mais,
     * a fila considera sua alternativa menor. */
    modos[0] = modos[1] = VOLANTE_UM_TOM;
    opcoes[1].custo_detalhado = 29U;
    opcoes[1].custo_interpolado = 14U;
    opcoes[1].sse_interpolado = 88U;
    CONFERE(volante_preencher_folga(opcoes, 2U, 16U, 59U, modos, &bits, &trocas) == VOLANTE_OK);
    CONFERE(bits == 49U && trocas == 2U && modos[0] == VOLANTE_INTERPOLADO &&
            modos[1] == VOLANTE_INTERPOLADO);
}

int main(void) {
    testar_preenchimento_marginal();
    testar_orcamento_zero();
    testar_razoes_identicas();
    testar_ganho_zero();
    testar_quadrantes(255U, 2047U);
    testar_quadrantes(180U, 2048U);
    testar_orcamento_exatamente_preenchido();
    testar_uniformes();
    printf("TESTE;MODULO=VOLANTE_LAMBDA;VERIFICACOES=%u;FALHAS=0\n", verificacoes);
    return 0;
}
