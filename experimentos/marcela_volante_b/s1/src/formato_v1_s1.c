#include "formato_v1_s1.h"

#include "volente_btv.h"

#include <stdlib.h>

static bool valido(const V1OpcoesMacrobloco *o, V1Modo modo) {
    if (modo == V1_INTERPOLADO) return o->interpolado_valido;
    if (modo == V1_COMPLETO) return o->completo_valido;
    return modo == V1_DETALHADO_4X4 && o->detalhado_valido;
}

static uint64_t sse(const V1OpcoesMacrobloco *o, V1Modo modo) {
    if (modo == V1_INTERPOLADO) return o->sse_interpolado;
    if (modo == V1_COMPLETO) return o->sse_completo;
    return o->sse_detalhado;
}

static uint32_t custo(const V1OpcoesMacrobloco *o, V1Modo modo) {
    if (modo == V1_INTERPOLADO) return o->custo_interpolado;
    if (modo == V1_COMPLETO) return o->custo_completo;
    return o->custo_detalhado;
}

A1Erro v1_selecionar_s1(const V1OpcoesMacrobloco *opcoes, size_t quantidade,
                        uint64_t folga_bits, V1Modo *modos_saida,
                        uint64_t *bits_adicionais_saida) {
    VolenteCandidato *promocoes = NULL;
    bool *selecionadas = NULL;
    V1Modo *modos_promovidos = NULL;
    bool *promocao_gratuita = NULL;
    uint64_t usados = 0U;
    A1Erro erro = A1_OK;

    if (opcoes == NULL || modos_saida == NULL || bits_adicionais_saida == NULL || quantidade == 0U ||
        quantidade > SIZE_MAX / sizeof(*promocoes) ||
        quantidade > SIZE_MAX / sizeof(*selecionadas) ||
        quantidade > SIZE_MAX / sizeof(*modos_promovidos)) return A1_ERR_ARGUMENTO;
    promocoes = calloc(quantidade, sizeof(*promocoes));
    selecionadas = calloc(quantidade, sizeof(*selecionadas));
    modos_promovidos = calloc(quantidade, sizeof(*modos_promovidos));
    promocao_gratuita = calloc(quantidade, sizeof(*promocao_gratuita));
    if (!promocoes || !selecionadas || !modos_promovidos || !promocao_gratuita) {
        erro = A1_ERR_MEMORIA; goto fim;
    }
    for (size_t i = 0U; i < quantidade; ++i) {
        V1Modo melhor = V1_UM_TOM;
        uint64_t melhor_sse = opcoes[i].sse_uniforme;
        uint32_t melhor_custo = opcoes[i].custo_uniforme;
        modos_saida[i] = V1_UM_TOM;
        for (V1Modo modo = V1_INTERPOLADO; modo <= V1_DETALHADO_4X4; modo++) {
            uint64_t atual_sse;
            uint32_t atual_custo;
            if (!valido(&opcoes[i], modo)) continue;
            atual_sse = sse(&opcoes[i], modo);
            atual_custo = custo(&opcoes[i], modo);
            if (atual_sse < melhor_sse ||
                (atual_sse == melhor_sse && atual_sse < opcoes[i].sse_uniforme &&
                 (melhor == V1_UM_TOM || atual_custo < melhor_custo ||
                  (atual_custo == melhor_custo && modo < melhor)))) {
                melhor = modo; melhor_sse = atual_sse; melhor_custo = atual_custo;
            }
        }
        if (melhor == V1_UM_TOM) continue;
        if (melhor_sse >= opcoes[i].sse_uniforme || melhor_custo < opcoes[i].custo_uniforme) {
            erro = A1_ERR_ARGUMENTO; goto fim;
        }
        uint64_t ganho = opcoes[i].sse_uniforme - melhor_sse;
        uint32_t extra = melhor_custo - opcoes[i].custo_uniforme;
        if (ganho > INT64_MAX || ganho > UINT32_MAX) { erro = A1_ERR_ARGUMENTO; goto fim; }
        modos_promovidos[i] = melhor;
        if (extra == 0U) {
            promocao_gratuita[i] = true;
            continue;
        }
        promocoes[i] = (VolenteCandidato){i, (int64_t)ganho, extra};
    }
    for (size_t i = 0U; i < quantidade; ++i) {
        if (promocao_gratuita[i]) modos_saida[i] = modos_promovidos[i];
    }
    erro = volente_selecionar_guloso(promocoes, quantidade, folga_bits, selecionadas) == VOLENTE_OK ?
           A1_OK : A1_ERR_ARGUMENTO;
    if (erro != A1_OK) goto fim;
    for (size_t i = 0U; i < quantidade; ++i) if (selecionadas[i]) {
        modos_saida[i] = modos_promovidos[i];
        usados += promocoes[i].bits_adicionais;
    }
    if (usados > folga_bits) { erro = A1_ERR_INTERNO; goto fim; }
    *bits_adicionais_saida = usados;
fim:
    free(promocao_gratuita); free(modos_promovidos); free(selecionadas); free(promocoes);
    return erro;
}
