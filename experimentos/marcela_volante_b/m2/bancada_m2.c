#include "bancada_m2.h"

#include "volente_btv.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    size_t bloco;
    uint8_t modo;
    uint32_t bits;
    uint64_t ganho;
} M2Promocao;

static const M2Opcao *opcao_modo(const M2Instancia *instancia, size_t bloco,
                                 uint8_t modo) {
    const M2Macrobloco *macro = &instancia->macroblocos[bloco];
    for (size_t i = 0U; i < macro->quantidade; i++) {
        if (macro->opcoes[i].id_modo == modo) {
            return &macro->opcoes[i];
        }
    }
    return NULL;
}

static bool soma_segura(uint64_t a, uint64_t b, uint64_t *saida) {
    if (a > UINT64_MAX - b) {
        return false;
    }
    *saida = a + b;
    return true;
}

static uint64_t teto_div8(uint64_t bits) {
    return bits / 8U + (bits % 8U != 0U);
}

static bool modo_preservado(const M2Macrobloco *macro, size_t indice,
                            M2VisaoCandidatos visao) {
    const M2Opcao *candidato = &macro->opcoes[indice];
    if (candidato->id_modo == V1_UM_TOM || candidato->id_modo == V1_DETALHADO_4X4) {
        return true;
    }
    if (visao == M2_CANDIDATOS_ORIGINAIS) {
        const M2Opcao *detalhado = NULL;
        for (size_t j = 0U; j < macro->quantidade; j++) {
            if (macro->opcoes[j].id_modo == V1_DETALHADO_4X4) {
                detalhado = &macro->opcoes[j];
                break;
            }
        }
        return detalhado != NULL && candidato->sse <= detalhado->sse;
    }
    for (size_t j = 0U; j < macro->quantidade; j++) {
        const M2Opcao *outro = &macro->opcoes[j];
        bool nao_pior = outro->custo_bits <= candidato->custo_bits &&
                        outro->sse <= candidato->sse;
        bool estrito = outro->custo_bits < candidato->custo_bits ||
                       outro->sse < candidato->sse;
        if (nao_pior && estrito) {
            return false;
        }
        if (j < indice && outro->custo_bits == candidato->custo_bits &&
            outro->sse == candidato->sse) {
            return false;
        }
    }
    return true;
}

bool m2_filtrar(const M2Instancia *entrada, M2VisaoCandidatos visao,
                M2Instancia *saida) {
    if (entrada == NULL || saida == NULL ||
        entrada->quantidade_macroblocos > M2_MAX_BLOCOS ||
        visao > M2_CANDIDATOS_PARETO) {
        return false;
    }
    *saida = *entrada;
    for (size_t b = 0U; b < entrada->quantidade_macroblocos; b++) {
        const M2Macrobloco *origem = &entrada->macroblocos[b];
        M2Macrobloco *destino = &saida->macroblocos[b];
        destino->quantidade = 0U;
        for (size_t i = 0U; i < origem->quantidade; i++) {
            if (modo_preservado(origem, i, visao)) {
                if (destino->quantidade == M2_MAX_OPCOES) {
                    return false;
                }
                destino->opcoes[destino->quantidade++] = origem->opcoes[i];
            }
        }
        if (opcao_modo(saida, b, V1_UM_TOM) == NULL ||
            opcao_modo(saida, b, V1_DETALHADO_4X4) == NULL) {
            return false;
        }
    }
    return true;
}

bool m2_validar(const M2Instancia *instancia, const uint8_t *modos,
                M2Resultado *resultado) {
    uint64_t bits, sse = 0U, quantidade_pixels;
    uint64_t lado;
    if (instancia == NULL || resultado == NULL || modos == NULL ||
        instancia->quantidade_macroblocos == 0U ||
        instancia->quantidade_macroblocos > M2_MAX_BLOCOS ||
        instancia->limite_bits % 8U != 0U ||
        instancia->bits_cabecalho > instancia->limite_bits) {
        return false;
    }
    bits = instancia->bits_cabecalho;
    for (size_t b = 0U; b < instancia->quantidade_macroblocos; b++) {
        const M2Opcao *opcao = opcao_modo(instancia, b, modos[b]);
        if (opcao == NULL || !soma_segura(bits, opcao->custo_bits, &bits) ||
            !soma_segura(sse, opcao->sse, &sse)) {
            return false;
        }
    }
    if (bits > UINT64_MAX - 7U) {
        return false;
    }
    memset(resultado, 0, sizeof(*resultado));
    memcpy(resultado->modos, modos, instancia->quantidade_macroblocos);
    resultado->sse = sse;
    resultado->bits_uteis = bits;
    resultado->bytes_previstos = teto_div8(bits);
    resultado->padding_bits = resultado->bytes_previstos * 8U - bits;
    resultado->viavel = bits <= instancia->limite_bits &&
                        resultado->bytes_previstos <= instancia->limite_bits / 8U;
    resultado->bits_ociosos = resultado->viavel ? instancia->limite_bits - bits : 0U;
    lado = instancia->quantidade_macroblocos * 64U;
    quantidade_pixels = lado;
    resultado->pixels = quantidade_pixels;
    resultado->bpp_previsto = (double)(resultado->bytes_previstos * 8U) /
                               (double)quantidade_pixels;
    return resultado->viavel;
}

typedef struct {
    const M2Instancia *instancia;
    uint8_t atual[M2_MAX_BLOCOS];
    uint8_t melhor[M2_MAX_BLOCOS];
    uint64_t melhor_sse;
    uint64_t contador;
    bool encontrado;
} M2BuscaExata;

static void enumerar_oraculo(M2BuscaExata *busca, size_t bloco,
                             uint64_t bits, uint64_t sse) {
    const M2Instancia *instancia = busca->instancia;
    if (++busca->contador > UINT64_C(20000000)) {
        return;
    }
    if (bits > instancia->limite_bits) {
        return;
    }
    if (bloco == instancia->quantidade_macroblocos) {
        if (!busca->encontrado || sse < busca->melhor_sse ||
            (sse == busca->melhor_sse &&
             memcmp(busca->atual, busca->melhor,
                    instancia->quantidade_macroblocos) < 0)) {
            busca->encontrado = true;
            busca->melhor_sse = sse;
            memcpy(busca->melhor, busca->atual,
                   instancia->quantidade_macroblocos);
        }
        return;
    }
    const M2Macrobloco *macro = &instancia->macroblocos[bloco];
    for (size_t i = 0U; i < macro->quantidade; i++) {
        uint64_t proximo_bits, proximo_sse;
        if (!soma_segura(bits, macro->opcoes[i].custo_bits, &proximo_bits) ||
            !soma_segura(sse, macro->opcoes[i].sse, &proximo_sse)) {
            continue;
        }
        busca->atual[bloco] = macro->opcoes[i].id_modo;
        enumerar_oraculo(busca, bloco + 1U, proximo_bits, proximo_sse);
    }
}

bool m2_oraculo_exato(const M2Instancia *instancia, M2Resultado *resultado) {
    if (instancia == NULL || resultado == NULL ||
        instancia->quantidade_macroblocos == 0U ||
        instancia->quantidade_macroblocos > M2_MAX_BLOCOS ||
        instancia->bits_cabecalho > instancia->limite_bits) {
        return false;
    }
    M2BuscaExata busca = {.instancia = instancia, .melhor_sse = UINT64_MAX};
    enumerar_oraculo(&busca, 0U, instancia->bits_cabecalho, 0U);
    if (!busca.encontrado || busca.contador > UINT64_C(20000000)) {
        return false;
    }
    return m2_validar(instancia, busca.melhor, resultado);
}

static bool m2_selecionar_v0(const M2Instancia *instancia,
                             M2Resultado *resultado) {
    VolenteCandidato candidatos[M2_MAX_BLOCOS];
    bool selecionados[M2_MAX_BLOCOS];
    uint8_t modos[M2_MAX_BLOCOS];
    uint64_t base = instancia->bits_cabecalho;
    for (size_t b = 0U; b < instancia->quantidade_macroblocos; b++) {
        const M2Opcao *seguro = opcao_modo(instancia, b, V1_UM_TOM);
        const M2Opcao *alternativa = NULL;
        if (seguro == NULL || instancia->macroblocos[b].quantidade != 2U) {
            return false;
        }
        alternativa = &instancia->macroblocos[b].opcoes[0];
        if (alternativa->id_modo == V1_UM_TOM) {
            alternativa = &instancia->macroblocos[b].opcoes[1];
        }
        if (alternativa->custo_bits < seguro->custo_bits ||
            alternativa->sse > seguro->sse) {
            return false;
        }
        candidatos[b] = (VolenteCandidato){
            b, (int64_t)(seguro->sse - alternativa->sse),
            alternativa->custo_bits - seguro->custo_bits};
        if (!soma_segura(base, seguro->custo_bits, &base)) {
            return false;
        }
        modos[b] = V1_UM_TOM;
    }
    if (base > instancia->limite_bits ||
        volente_selecionar_guloso(candidatos, instancia->quantidade_macroblocos,
                                  instancia->limite_bits - base, selecionados) != VOLENTE_OK) {
        return false;
    }
    for (size_t b = 0U; b < instancia->quantidade_macroblocos; b++) {
        if (selecionados[b]) {
            for (size_t j = 0U; j < instancia->macroblocos[b].quantidade; j++) {
                if (instancia->macroblocos[b].opcoes[j].id_modo != V1_UM_TOM) {
                    modos[b] = instancia->macroblocos[b].opcoes[j].id_modo;
                }
            }
        }
    }
    return m2_validar(instancia, modos, resultado);
}

static bool m2_selecionar_multi(const M2Instancia *instancia,
                                M2Resultado *resultado) {
    Lista listas[M2_MAX_BLOCOS];
    Opcao opcoes[M2_MAX_BLOCOS][M2_MAX_OPCOES];
    size_t indices[M2_MAX_BLOCOS][M2_MAX_OPCOES];
    size_t escolhas[M2_MAX_BLOCOS];
    uint8_t modos[M2_MAX_BLOCOS];
    for (size_t b = 0U; b < instancia->quantidade_macroblocos; b++) {
        const M2Macrobloco *macro = &instancia->macroblocos[b];
        size_t ordem[M2_MAX_OPCOES];
        size_t n = 0U;
        for (size_t i = 0U; i < macro->quantidade; i++) {
            size_t pos = n;
            while (pos > 0U && macro->opcoes[ordem[pos - 1U]].custo_bits >
                                       macro->opcoes[i].custo_bits) {
                ordem[pos] = ordem[pos - 1U];
                pos--;
            }
            ordem[pos] = i;
            n++;
        }
        size_t count = 0U;
        uint64_t melhor_sse = UINT64_MAX;
        for (size_t i = 0U; i < n; i++) {
            const M2Opcao *m = &macro->opcoes[ordem[i]];
            if (m->sse < melhor_sse) {
                opcoes[b][count] = (Opcao){.sse = (uint32_t)m->sse,
                                           .bits = m->custo_bits};
                indices[b][count] = ordem[i];
                melhor_sse = m->sse;
                count++;
            }
        }
        if (count == 0U || opcoes[b][0].bits > UINT_MAX) {
            return false;
        }
        listas[b] = (Lista){opcoes[b], count};
    }
    if (!selecionar(listas, instancia->quantidade_macroblocos,
                    instancia->bits_cabecalho, instancia->limite_bits / 8U,
                    escolhas)) {
        return false;
    }
    for (size_t b = 0U; b < instancia->quantidade_macroblocos; b++) {
        modos[b] = instancia->macroblocos[b].opcoes[indices[b][escolhas[b]]].id_modo;
    }
    return m2_validar(instancia, modos, resultado);
}

static bool modo_para_v1(const M2Instancia *instancia, size_t b,
                         V1OpcoesMacrobloco *v1, V1Modo *saida) {
    uint8_t modo = *saida;
    const M2Opcao *opcao = opcao_modo(instancia, b, modo);
    if (opcao == NULL) {
        return false;
    }
    if (modo == V1_UM_TOM) {
        v1->custo_uniforme = opcao->custo_bits;
        v1->sse_uniforme = opcao->sse;
    } else if (modo == V1_INTERPOLADO) {
        v1->custo_interpolado = opcao->custo_bits;
        v1->sse_interpolado = opcao->sse;
        v1->interpolado_valido = true;
    } else if (modo == V1_COMPLETO) {
        v1->custo_completo = opcao->custo_bits;
        v1->sse_completo = opcao->sse;
        v1->completo_valido = true;
    } else if (modo == V1_DETALHADO_4X4) {
        v1->custo_detalhado = opcao->custo_bits;
        v1->sse_detalhado = opcao->sse;
        v1->detalhado_valido = true;
    }
    return true;
}

static bool m2_lambda_base(const M2Instancia *instancia, uint8_t *modos,
                           uint64_t *bits_extra, uint64_t *folga) {
    V1OpcoesMacrobloco opcoes[M2_MAX_BLOCOS] = {0};
    V1Modo escolhidos[M2_MAX_BLOCOS];
    uint64_t bits_base = instancia->bits_cabecalho;
    if (instancia->quantidade_macroblocos == 0U ||
        instancia->quantidade_macroblocos > M2_MAX_BLOCOS) {
        return false;
    }
    for (size_t b = 0U; b < instancia->quantidade_macroblocos; b++) {
        const M2Opcao *seguro = opcao_modo(instancia, b, V1_UM_TOM);
        if (seguro == NULL) {
            return false;
        }
        opcoes[b].custo_uniforme = seguro->custo_bits;
        opcoes[b].sse_uniforme = seguro->sse;
        for (size_t j = 0U; j < instancia->macroblocos[b].quantidade; j++) {
            const M2Opcao *option = &instancia->macroblocos[b].opcoes[j];
            if (option->id_modo == V1_UM_TOM) {
                continue;
            }
            V1Modo mode = (V1Modo)option->id_modo;
            if (mode < V1_INTERPOLADO || mode > V1_DETALHADO_4X4) {
                return false;
            }
            if (!modo_para_v1(instancia, b, &opcoes[b], &mode)) {
                return false;
            }
        }
        escolhidos[b] = V1_UM_TOM;
        if (!soma_segura(bits_base, seguro->custo_bits, &bits_base)) {
            return false;
        }
    }
    if (bits_base > instancia->limite_bits) {
        return false;
    }
    *folga = instancia->limite_bits - bits_base;
    if (v1_selecionar_lambda_viavel(opcoes, instancia->quantidade_macroblocos,
                                    *folga, escolhidos, bits_extra, NULL) != A1_OK) {
        return false;
    }
    for (size_t b = 0U; b < instancia->quantidade_macroblocos; b++) {
        modos[b] = (uint8_t)escolhidos[b];
    }
    return true;
}

static bool promocao_antes(M2Promocao a, M2Promocao b) {
    uint64_t left = a.ganho * b.bits;
    uint64_t right = b.ganho * a.bits;
    if (left != right) {
        return left > right;
    }
    if (a.bits != b.bits) {
        return a.bits < b.bits;
    }
    if (a.bloco != b.bloco) {
        return a.bloco < b.bloco;
    }
    return a.modo < b.modo;
}

static bool m2_selecionar_lambda_com_reparos(const M2Instancia *instancia,
                                             M2Resultado *resultado,
                                             M2Resultado etapas[5]) {
    M2Promocao promocoes[M2_MAX_BLOCOS * (M2_MAX_OPCOES - 1U)];
    size_t quantidade = 0U;
    uint8_t modos[M2_MAX_BLOCOS];
    uint64_t bits_extra, folga, bits_atual;
    if (!m2_lambda_base(instancia, modos, &bits_extra, &folga)) {
        return false;
    }
    if (etapas != NULL && !m2_validar(instancia, modos, &etapas[0])) return false;
    for (size_t b = 0U; b < instancia->quantidade_macroblocos; b++) {
        const M2Opcao *safe = opcao_modo(instancia, b, V1_UM_TOM);
        for (size_t i = 0U; i < instancia->macroblocos[b].quantidade; i++) {
            const M2Opcao *candidate = &instancia->macroblocos[b].opcoes[i];
            if (candidate->id_modo != V1_UM_TOM && candidate->sse < safe->sse &&
                candidate->custo_bits >= safe->custo_bits) {
                promocoes[quantidade++] = (M2Promocao){
                    b, candidate->id_modo, candidate->custo_bits - safe->custo_bits,
                    safe->sse - candidate->sse};
            }
        }
    }
    for (size_t i = 1U; i < quantidade; i++) {
        M2Promocao value = promocoes[i];
        size_t j = i;
        while (j > 0U && promocao_antes(value, promocoes[j - 1U])) {
            promocoes[j] = promocoes[j - 1U];
            j--;
        }
        promocoes[j] = value;
    }
    bits_atual = 0U;
    for (size_t b = 0U; b < instancia->quantidade_macroblocos; b++) {
        const M2Opcao *selected = opcao_modo(instancia, b, modos[b]);
        const M2Opcao *safe = opcao_modo(instancia, b, V1_UM_TOM);
        bits_atual += selected->custo_bits - safe->custo_bits;
    }
    /* Replica os dois ajustes pós-helper do V1, sem chamar o encoder completo. */
    for (size_t i = 0U; i < quantidade; i++) {
        M2Promocao p = promocoes[i];
        const M2Opcao *current = opcao_modo(instancia, p.bloco, modos[p.bloco]);
        const M2Opcao *safe = opcao_modo(instancia, p.bloco, V1_UM_TOM);
        uint32_t custo_atual = current->custo_bits - safe->custo_bits;
        if (p.modo == modos[p.bloco] || p.bits >= custo_atual ||
            bits_atual - custo_atual + p.bits > folga) {
            continue;
        }
        modos[p.bloco] = p.modo;
        bits_atual = bits_atual - custo_atual + p.bits;
    }
    if (etapas != NULL && !m2_validar(instancia, modos, &etapas[1])) return false;
    for (unsigned int rodada = 0U; rodada < 3U; rodada++) {
        bool houve_troca = false;
        for (size_t b = 0U; b < instancia->quantidade_macroblocos; b++) {
            const M2Opcao *safe = opcao_modo(instancia, b, V1_UM_TOM);
            const M2Opcao *current = opcao_modo(instancia, b, modos[b]);
            uint64_t ganho_atual = safe->sse - current->sse;
            uint32_t custo_atual = current->custo_bits - safe->custo_bits;
            const M2Opcao *melhor = current;
            uint64_t ganho_melhor = ganho_atual;
            for (size_t i = 0U; i < instancia->macroblocos[b].quantidade; i++) {
                const M2Opcao *candidate = &instancia->macroblocos[b].opcoes[i];
                uint64_t ganho;
                if (candidate->id_modo == V1_UM_TOM || candidate->sse > safe->sse ||
                    candidate->custo_bits < safe->custo_bits) {
                    continue;
                }
                ganho = safe->sse - candidate->sse;
                if (ganho > ganho_melhor &&
                    bits_atual - custo_atual + candidate->custo_bits - safe->custo_bits <= folga) {
                    melhor = candidate;
                    ganho_melhor = ganho;
                }
            }
            if (melhor->id_modo != current->id_modo) {
                bits_atual = bits_atual - custo_atual +
                             melhor->custo_bits - safe->custo_bits;
                modos[b] = melhor->id_modo;
                houve_troca = true;
            }
        }
        if (!houve_troca) {
            if (etapas != NULL) {
                for (unsigned int restante = rodada; restante < 3U; restante++) {
                    if (!m2_validar(instancia, modos, &etapas[restante + 2U])) return false;
                }
            }
            break;
        }
        if (etapas != NULL && !m2_validar(instancia, modos, &etapas[rodada + 2U])) return false;
    }
    return m2_validar(instancia, modos, resultado);
}

bool m2_selecionar_lambda_reparos(const M2Instancia *instancia,
                                  M2Resultado *resultado) {
    if (instancia == NULL || resultado == NULL ||
        instancia->quantidade_macroblocos == 0U ||
        instancia->quantidade_macroblocos > M2_MAX_BLOCOS) {
        return false;
    }
    return m2_selecionar_lambda_com_reparos(instancia, resultado, NULL);
}

bool m2_selecionar_lambda_etapas(const M2Instancia *instancia,
                                 M2Resultado etapas[5]) {
    if (instancia == NULL || etapas == NULL ||
        instancia->quantidade_macroblocos == 0U ||
        instancia->quantidade_macroblocos > M2_MAX_BLOCOS) return false;
    return m2_selecionar_lambda_com_reparos(instancia, &etapas[4], etapas);
}

bool m2_selecionar(const M2Instancia *instancia, M2Seletor seletor,
                   M2Resultado *resultado) {
    if (instancia == NULL || resultado == NULL ||
        instancia->quantidade_macroblocos == 0U ||
        instancia->quantidade_macroblocos > M2_MAX_BLOCOS) {
        return false;
    }
    if (seletor == M2_SELETOR_MULTI) {
        return m2_selecionar_multi(instancia, resultado);
    }
    if (seletor == M2_SELETOR_LAMBDA_HELPER ||
        seletor == M2_SELETOR_LAMBDA_REPAROS) {
        uint8_t modos[M2_MAX_BLOCOS];
        uint64_t bits_extra, folga;
        if (!m2_lambda_base(instancia, modos, &bits_extra, &folga)) {
            return false;
        }
        (void)bits_extra;
        (void)folga;
        if (seletor == M2_SELETOR_LAMBDA_HELPER) {
            return m2_validar(instancia, modos, resultado);
        }
        return m2_selecionar_lambda_com_reparos(instancia, resultado, NULL);
    }
    if (seletor == M2_SELETOR_V0) {
        return m2_selecionar_v0(instancia, resultado);
    }
    return false;
}

typedef struct {
    unsigned int maxval;
    int header;
    int safe_bits;
    int interp_bits;
    int detail_bits;
    int safe_sse;
    int interp_sse;
} M2Div002;

uint64_t m2_oraculo_distribuicao_div002(unsigned int maxval,
                                        uint32_t modos[3], uint64_t *bits_out) {
    M2Div002 c;
    uint64_t best = UINT64_MAX, best_bits = 0U;
    if (maxval == 255U) {
        c = (M2Div002){255U,16,9,43,65,364144,104048};
    } else if (maxval == 180U) {
        c = (M2Div002){180U,24,9,43,65,181440,51840};
    } else {
        return UINT64_MAX;
    }
    for (uint32_t detailed = 0U; detailed <= 256U; detailed++) {
        for (uint32_t interpolated = 0U; interpolated + detailed <= 256U;
             interpolated++) {
            uint32_t safe = 256U - detailed - interpolated;
            uint64_t bits = (uint64_t)c.header + (uint64_t)safe * (unsigned int)c.safe_bits +
                            (uint64_t)interpolated * (unsigned int)c.interp_bits +
                            (uint64_t)detailed * (unsigned int)c.detail_bits;
            uint64_t sse = (uint64_t)safe * (unsigned int)c.safe_sse +
                           (uint64_t)interpolated * (unsigned int)c.interp_sse;
            if (bits > 16384U) {
                continue;
            }
            if (sse < best || (sse == best && bits < best_bits)) {
                best = sse;
                best_bits = bits;
                if (modos != NULL) {
                    modos[0] = safe;
                    modos[1] = interpolated;
                    modos[2] = detailed;
                }
            }
        }
    }
    if (bits_out != NULL) {
        *bits_out = best_bits;
    }
    return best;
}
