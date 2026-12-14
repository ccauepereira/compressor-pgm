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

#include "volante/predicao.h"

bool predicao_flags_validas(unsigned int flags) {
    unsigned int extensoes = VOLANTE_PRED_ESPARSO | VOLANTE_PRED_BASE_AMBTC |
                             VOLANTE_PRED_PASSOS_INTERMEDIARIOS | VOLANTE_PRED_COMPACTAR_RESIDUO;
    return flags <= VOLANTE_PRED_TODOS &&
           ((flags & extensoes) == 0U || (flags & VOLANTE_PRED_RESIDUAL) != 0U);
}

typedef struct {
    unsigned int codigo, largura_bits;
} Campo;

static uint8_t preditor(const uint8_t *tons, unsigned int indice_tom, uint8_t ancora,
                        bool tons_ordenados) {
    if (indice_tom == 0U) return ancora;
    return tons_ordenados ? tons[indice_tom - 1U] : 128U;
}

static Campo codificar_tom(uint8_t tom_atual, uint8_t tom_previsto,
                           bool delta_nao_negativo) {
    int diferenca = (int)tom_atual - (int)tom_previsto;
    if (delta_nao_negativo) {
        if (diferenca >= 0 && diferenca <= 15) return (Campo){(unsigned int)diferenca, 5U};
        return (Campo){256U + tom_atual, 9U};
    }
    if (diferenca >= -4 && diferenca <= 3) return (Campo){(unsigned int)(diferenca + 4), 4U};
    if (diferenca >= -16 && diferenca <= 15)
        return (Campo){64U + (unsigned int)(diferenca + 16), 7U};
    return (Campo){768U + tom_atual, 10U};
}

unsigned int predicao_custo_tons(const uint8_t *tons, unsigned int n, uint8_t ancora,
                               bool predizer, bool ordenados) {
    unsigned int bits = 0U;
    if (!predizer) return 8U * n;
    for (unsigned int i = 0U; i < n; i++) {
        bits += codificar_tom(tons[i], preditor(tons, i, ancora, ordenados), ordenados && i > 0U)
                    .largura_bits;
    }
    return bits;
}

BitstreamErro predicao_escrever_tons(EscritorBits *e, const uint8_t *tons, unsigned int n,
                                    uint8_t ancora, bool predizer, bool ordenados) {
    for (unsigned int i = 0U; i < n; i++) {
        Campo campo_tom = predizer
                              ? codificar_tom(tons[i], preditor(tons, i, ancora, ordenados),
                                              ordenados && i > 0U)
                              : (Campo){tons[i], 8U};
        BitstreamErro erro = escrever_bits(e, campo_tom.codigo, campo_tom.largura_bits);
        if (erro != BITSTREAM_OK) return erro;
    }
    return BITSTREAM_OK;
}

static BitstreamErro ler_tom(LeitorBits *l, uint8_t previsto, bool predizer,
                             bool positivo, int *tom) {
    uint32_t marcador = 0U, dados = 0U;
    BitstreamErro erro;
    int base = 0;
    unsigned int n = 8U;
    if (predizer) {
        erro = ler_bits(l, 1U, &marcador);
        if (erro != BITSTREAM_OK) return erro;
        if (positivo && marcador == 0U) {
            n = 4U;
            base = previsto;
        } else if (!positivo && marcador == 0U) {
            n = 3U;
            base = (int)previsto - 4;
        } else if (!positivo) {
            erro = ler_bits(l, 1U, &marcador);
            if (erro != BITSTREAM_OK) return erro;
            if (marcador == 0U) {
                n = 5U;
                base = (int)previsto - 16;
            }
        }
    }
    erro = ler_bits(l, n, &dados);
    if (erro == BITSTREAM_OK) *tom = base + (int)dados;
    return erro;
}

VolanteErro predicao_ler_tons(LeitorBits *l, uint8_t *tons, unsigned int n, uint8_t ancora,
                             bool predizer, bool ordenados, unsigned int maxval, bool plano) {
    for (unsigned int i = 0U; i < n; i++) {
        int tom;
        BitstreamErro erro = ler_tom(l, preditor(tons, i, ancora, ordenados), predizer,
                                     ordenados && i > 0U, &tom);
        if (erro != BITSTREAM_OK) return volante_erro_leitura_bits(erro, VOLANTE_ERR_PAYLOAD_TRUNCADO);
        unsigned int teto = plano && i > 0U ? 255U : maxval;
        if (tom < 0 || (unsigned int)tom > teto) return VOLANTE_ERR_TOM_FORA_FAIXA;
        if (ordenados && i > 0U && tom < tons[i - 1U]) return VOLANTE_ERR_MAPA_NAO_CANONICO;
        tons[i] = (uint8_t)tom;
    }
    return VOLANTE_OK;
}

static unsigned int custo_grupos(uint64_t mapa, unsigned int n) {
    unsigned int bits = 0U;
    for (unsigned int resto = n; resto > 0U; resto -= 4U) {
        unsigned int grupo = (unsigned int)((mapa >> (resto - 4U)) & 15U);
        bits += grupo == 0U || grupo == 15U ? 2U : 5U;
    }
    return bits;
}

unsigned int predicao_custo_mapa(uint64_t mapa, unsigned int n, bool compactar) {
    if (!compactar) return n;
    unsigned int bits = custo_grupos(mapa, n);
    return 1U + (bits < n ? bits : n);
}

BitstreamErro predicao_escrever_mapa(EscritorBits *e, uint64_t mapa, unsigned int n, bool compactar) {
    bool grupos = compactar && custo_grupos(mapa, n) < n;
    if (compactar) {
        BitstreamErro erro = escrever_bits(e, grupos, 1U);
        if (erro != BITSTREAM_OK) return erro;
    }
    if (!grupos) {
        if (n > 32U) {
            BitstreamErro erro = escrever_bits(e, (uint32_t)(mapa >> 32U), n - 32U);
            if (erro != BITSTREAM_OK) return erro;
            n = 32U;
        }
        return escrever_bits(e, (uint32_t)mapa, n);
    }
    for (unsigned int resto = n; resto > 0U; resto -= 4U) {
        unsigned int g = (unsigned int)((mapa >> (resto - 4U)) & 15U);
        BitstreamErro erro = g == 0U || g == 15U ? escrever_bits(e, g != 0U, 2U)
                                                  : escrever_bits(e, 16U + g, 5U);
        if (erro != BITSTREAM_OK) return erro;
    }
    return BITSTREAM_OK;
}

BitstreamErro predicao_ler_mapa(LeitorBits *l, uint64_t *mapa, unsigned int n, bool compactar) {
    uint32_t modo = 0U, dado;
    BitstreamErro erro;
    *mapa = 0U;
    if (compactar && (erro = ler_bits(l, 1U, &modo)) != BITSTREAM_OK) return erro;
    if (modo == 0U) {
        if (n > 32U) {
            erro = ler_bits(l, n - 32U, &dado);
            if (erro != BITSTREAM_OK) return erro;
            *mapa = (uint64_t)dado << 32U;
            n = 32U;
        }
        erro = ler_bits(l, n, &dado);
        if (erro == BITSTREAM_OK) *mapa |= dado;
        return erro;
    }
    for (unsigned int i = 0U; i < n; i += 4U) {
        erro = ler_bits(l, 1U, &modo);
        if (erro != BITSTREAM_OK) return erro;
        erro = ler_bits(l, modo ? 4U : 1U, &dado);
        if (erro != BITSTREAM_OK) return erro;
        *mapa = (*mapa << 4U) | (modo ? dado : 15U * dado);
    }
    return BITSTREAM_OK;
}

static unsigned int custo_repeticoes(const uint8_t *indices, unsigned int n) {
    unsigned int custo = 0U, anterior = 0U;
    unsigned int lado = n == 16U ? 4U : 8U;
    for (unsigned int i = 0U; i < n; i++) {
        if (i % lado == 0U) anterior = 0U;
        custo += indices[i] == anterior ? 1U : 3U;
        anterior = indices[i];
    }
    return custo;
}

unsigned int predicao_custo_indices(const uint8_t *indices, unsigned int n, bool compactar) {
    if (!compactar) return 2U * n;
    unsigned int bits = custo_repeticoes(indices, n);
    return 1U + (bits < 2U * n ? bits : 2U * n);
}

BitstreamErro predicao_escrever_indices(EscritorBits *e, const uint8_t *indices, unsigned int n,
                                       bool compactar) {
    bool predizer = compactar && custo_repeticoes(indices, n) < 2U * n;
    unsigned int anterior = 0U, lado = n == 16U ? 4U : 8U;
    if (compactar) {
        BitstreamErro erro = escrever_bits(e, predizer, 1U);
        if (erro != BITSTREAM_OK) return erro;
    }
    for (unsigned int i = 0U; i < n; i++) {
        if (i % lado == 0U) anterior = 0U;
        Campo campo_indice = {indices[i], 2U};
        if (predizer)
            campo_indice = indices[i] == anterior ? (Campo){0U, 1U}
                                                   : (Campo){4U + indices[i], 3U};
        BitstreamErro erro = escrever_bits(e, campo_indice.codigo, campo_indice.largura_bits);
        if (erro != BITSTREAM_OK) return erro;
        anterior = indices[i];
    }
    return BITSTREAM_OK;
}

BitstreamErro predicao_ler_indices(LeitorBits *l, uint8_t *indices, unsigned int n, bool compactar) {
    uint32_t predizer = 0U, anterior = 0U, modo, dado;
    unsigned int lado = n == 16U ? 4U : 8U;
    BitstreamErro erro;
    if (compactar && (erro = ler_bits(l, 1U, &predizer)) != BITSTREAM_OK) return erro;
    for (unsigned int i = 0U; i < n; i++) {
        if (i % lado == 0U) anterior = 0U;
        modo = 1U;
        if (predizer && (erro = ler_bits(l, 1U, &modo)) != BITSTREAM_OK) return erro;
        dado = anterior;
        if (modo && (erro = ler_bits(l, 2U, &dado)) != BITSTREAM_OK) return erro;
        indices[i] = (uint8_t)dado;
        anterior = dado;
    }
    return BITSTREAM_OK;
}

static unsigned int projetar(unsigned int d, unsigned int x, unsigned int y) {
    static const uint8_t pesos[8][3] = {
        {1,0,0}, {0,1,0}, {1,1,0}, {1,1,1}, {2,1,0}, {2,1,1}, {1,2,0}, {1,2,1}
    };
    return pesos[d][0] * x + pesos[d][1] * (pesos[d][2] ? 7U - y : y);
}

#define ESCAPE_MAPA_AMBTC 7U

static unsigned int bits_corte(unsigned int direcao) {
    return direcao < 4U ? 3U : 4U;
}

static unsigned int limite_corte(unsigned int direcao) {
    return direcao < 4U ? 7U : 14U;
}

typedef struct {
    unsigned int n, soma, altos;
} FaixaAmbtc;

bool predicao_analisar_mapa_ambtc(const uint8_t *pixels, size_t passo, MapaAmbtc *mapa) {
    unsigned int soma = 0U, quadrados = 0U, total_altos = 0U, melhor_distancia = 65U;
    MapaAmbtc melhor = {.sse = UINT32_MAX};
    for (unsigned int y = 0U; y < 8U; y++) {
        for (unsigned int x = 0U; x < 8U; x++) {
            unsigned int pixel = pixels[y * passo + x];
            soma += pixel;
            quadrados += pixel * pixel;
        }
    }
    for (unsigned int y = 0U; y < 8U; y++) {
        for (unsigned int x = 0U; x < 8U; x++) {
            total_altos += 64U * pixels[y * passo + x] >= soma;
        }
    }
    if (total_altos == 64U) return false;

    for (unsigned int orientacao = 0U; orientacao < 4U; orientacao++) {
        FaixaAmbtc faixas[15] = {{0}}, anterior = {0};
        for (unsigned int y = 0U; y < 8U; y++) {
            for (unsigned int x = 0U; x < 8U; x++) {
                unsigned int pixel = pixels[y * passo + x];
                FaixaAmbtc *f = &faixas[projetar(orientacao, x, y)];
                f->n++;
                f->soma += pixel;
                f->altos += 64U * pixel >= soma;
            }
        }
        for (unsigned int corte = 1U; corte <= limite_corte(orientacao * 2U); corte++) {
            anterior.n += faixas[corte - 1U].n;
            anterior.soma += faixas[corte - 1U].soma;
            anterior.altos += faixas[corte - 1U].altos;
            unsigned int posterior_n = 64U - anterior.n, posterior_soma = soma - anterior.soma;
            unsigned int a = (anterior.soma + anterior.n / 2U) / anterior.n;
            unsigned int b = (posterior_soma + posterior_n / 2U) / posterior_n;
            if (a == b) continue;
            unsigned int inverter = b < a;
            unsigned int distancia = anterior.altos + posterior_n - (total_altos - anterior.altos);
            if (inverter) distancia = 64U - distancia;
            unsigned int sse = quadrados + anterior.n * a * a + posterior_n * b * b -
                               2U * (a * anterior.soma + b * posterior_soma);
            if (distancia > melhor_distancia || (distancia == melhor_distancia && sse >= melhor.sse))
                continue;
            melhor_distancia = distancia;
            melhor = (MapaAmbtc){{(uint8_t)(inverter ? b : a), (uint8_t)(inverter ? a : b)},
                                 (uint8_t)(2U * orientacao + inverter), (uint8_t)corte, sse};
        }
    }
    if (melhor.sse == UINT32_MAX) return false;
    *mapa = melhor;
    return true;
}

void predicao_reconstruir_mapa_ambtc(const MapaAmbtc *mapa, uint8_t *destino, size_t passo) {
    unsigned int orientacao = mapa->direcao / 2U;
    unsigned int polaridade = mapa->direcao % 2U;
    for (unsigned int y = 0U; y < 8U; y++) {
        for (unsigned int x = 0U; x < 8U; x++) {
            unsigned int grupo = (projetar(orientacao, x, y) >= mapa->corte) ^ polaridade;
            destino[y * passo + x] = mapa->tons[grupo];
        }
    }
}

unsigned int predicao_custo_mapa_ambtc(const MapaAmbtc *mapa, uint8_t ancora) {
    return 3U + 3U + bits_corte(mapa->direcao) + 1U +
           predicao_custo_tons(mapa->tons, 2U, ancora, true, true);
}

BitstreamErro predicao_escrever_mapa_ambtc(EscritorBits *e, const MapaAmbtc *mapa,
                                          uint8_t ancora, bool residual) {
    BitstreamErro erro = escrever_bits(e, mapa->direcao, 3U);
    if (erro == BITSTREAM_OK) erro = escrever_bits(e, ESCAPE_MAPA_AMBTC, 3U);
    if (erro == BITSTREAM_OK) erro = escrever_bits(e, mapa->corte, bits_corte(mapa->direcao));
    if (erro == BITSTREAM_OK) erro = escrever_bits(e, residual, 1U);
    if (erro != BITSTREAM_OK) return erro;
    return predicao_escrever_tons(e, mapa->tons, 2U, ancora, true, true);
}

static VolanteErro ler_mapa_ambtc(LeitorBits *l, unsigned int direcao, unsigned int maxval,
                                  uint8_t ancora, uint8_t *destino, size_t passo, bool *residual) {
    uint32_t corte, tem_residuo;
    BitstreamErro erro = ler_bits(l, bits_corte(direcao), &corte);
    if (erro == BITSTREAM_OK) erro = ler_bits(l, 1U, &tem_residuo);
    if (erro != BITSTREAM_OK) return volante_erro_leitura_bits(erro, VOLANTE_ERR_PAYLOAD_TRUNCADO);
    if (corte == 0U || corte > limite_corte(direcao)) return VOLANTE_ERR_MAPA_NAO_CANONICO;
    MapaAmbtc mapa = {.direcao = (uint8_t)direcao, .corte = (uint8_t)corte};
    VolanteErro v = predicao_ler_tons(l, mapa.tons, 2U, ancora, true, true, maxval, false);
    if (v != VOLANTE_OK) return v;
    if (mapa.tons[0] == mapa.tons[1]) return VOLANTE_ERR_MAPA_NAO_CANONICO;
    predicao_reconstruir_mapa_ambtc(&mapa, destino, passo);
    *residual = tem_residuo != 0U;
    return VOLANTE_OK;
}

BordaVolante predicao_analisar_borda(const uint8_t *pixels, size_t passo) {
    BordaVolante melhor = {.sse = UINT32_MAX};
    for (unsigned int d = 0U; d < 8U && melhor.sse != 0U; d++) {
        unsigned int n[23] = {0}, soma[23] = {0}, total = 0U;
        unsigned int quadrados = 0U, limite = 0U;
        for (unsigned int y = 0U; y < 8U; y++) {
            for (unsigned int x = 0U; x < 8U; x++) {
                unsigned int p = 1U + projetar(d, x, y);
                unsigned int v = pixels[y * passo + x];
                n[p]++;
                soma[p] += v;
                quadrados += v * v;
                total += v;
                if (p > limite) limite = p;
            }
        }
        for (unsigned int i = 1U; i <= limite; i++) {
            n[i] += n[i - 1U];
            soma[i] += soma[i - 1U];
        }
        for (unsigned int a = 0U; a < limite; a++) {
            for (unsigned int b = a + 1U; b <= limite; b++) {
                unsigned int cont = n[b] - n[a];
                if (cont == 0U || cont == 64U) continue;
                unsigned int s_in = soma[b] - soma[a], s_out = total - s_in;
                unsigned int t_in = (s_in + cont / 2U) / cont;
                unsigned int t_out = (s_out + (64U - cont) / 2U) / (64U - cont);
                unsigned int sse = quadrados + cont * t_in * t_in + (64U - cont) * t_out * t_out -
                                   2U * (t_in * s_in + t_out * s_out);
                if (sse >= melhor.sse) continue;
                melhor = (BordaVolante){{(uint8_t)t_out, (uint8_t)t_in}, (uint8_t)d,
                                        (uint8_t)a, (uint8_t)(b - 1U), sse};
            }
        }
    }
    return melhor;
}

static VolanteErro ler_borda(LeitorBits *l, unsigned int maxval, uint8_t ancora, bool tons,
                              uint8_t *destino, size_t passo, bool *residual) {
    if (l == NULL || destino == NULL || maxval == 0U || maxval > 255U ||
        passo < 8U || passo > (SIZE_MAX - 7U) / 7U || (tons && ancora > maxval))
        return VOLANTE_ERR_ARGUMENTO;
    uint32_t d, inicio, fim;
    uint8_t t[2];
    BitstreamErro erro = ler_bits(l, 3U, &d);
    if (erro == BITSTREAM_OK && residual != NULL) {
        erro = ler_bits(l, 3U, &inicio);
        if (erro != BITSTREAM_OK) return volante_erro_leitura_bits(erro, VOLANTE_ERR_PAYLOAD_TRUNCADO);
        if (inicio == ESCAPE_MAPA_AMBTC)
            return ler_mapa_ambtc(l, d, maxval, ancora, destino, passo, residual);
        uint32_t resto;
        erro = ler_bits(l, 2U, &resto);
        if (erro == BITSTREAM_OK) inicio = (inicio << 2U) | resto;
    } else if (erro == BITSTREAM_OK) {
        erro = ler_bits(l, 5U, &inicio);
    }
    if (erro == BITSTREAM_OK) erro = ler_bits(l, 5U, &fim);
    if (erro != BITSTREAM_OK) return volante_erro_leitura_bits(erro, VOLANTE_ERR_PAYLOAD_TRUNCADO);
    unsigned int max_proj = projetar(d, 7U, 7U);
    if (projetar(d, 7U, 0U) > max_proj) max_proj = projetar(d, 7U, 0U);
    if (inicio > fim || fim > max_proj || (inicio == 0U && fim == max_proj)) return VOLANTE_ERR_MAPA_NAO_CANONICO;
    VolanteErro v = predicao_ler_tons(l, t, 2U, ancora, tons, false, maxval, false);
    if (v != VOLANTE_OK) return v;
    for (unsigned int y = 0U; y < 8U; y++) {
        for (unsigned int x = 0U; x < 8U; x++) {
            unsigned int p = projetar(d, x, y);
            destino[y * passo + x] = t[p >= inicio && p <= fim];
        }
    }
    return VOLANTE_OK;
}

VolanteErro predicao_ler_borda(LeitorBits *l, unsigned int maxval, uint8_t ancora, bool tons,
                               uint8_t *destino, size_t passo) {
    return ler_borda(l, maxval, ancora, tons, destino, passo, NULL);
}

VolanteErro predicao_ler_borda_mapa(LeitorBits *l, unsigned int maxval, uint8_t ancora,
                                    uint8_t *destino, size_t passo, bool *residual) {
    if (residual == NULL) return VOLANTE_ERR_ARGUMENTO;
    *residual = false;
    return ler_borda(l, maxval, ancora, true, destino, passo, residual);
}

BitstreamErro predicao_escrever_borda(EscritorBits *e, const BordaVolante *borda,
                                     uint8_t ancora, bool tons) {
    BitstreamErro erro = escrever_bits(e, borda->direcao, 3U);
    if (erro == BITSTREAM_OK) erro = escrever_bits(e, borda->inicio, 5U);
    if (erro == BITSTREAM_OK) erro = escrever_bits(e, borda->fim, 5U);
    if (erro != BITSTREAM_OK) return erro;
    return predicao_escrever_tons(e, borda->tom, 2U, ancora, tons, false);
}
