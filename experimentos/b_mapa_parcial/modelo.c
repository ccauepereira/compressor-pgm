#include "modelo.h"

#include <stdlib.h>
#include <string.h>

static const unsigned int ancoras[8] = {0, 2, 5, 7, 8, 10, 13, 15};
static const uint8_t vizinhos[16] = {
    0, 7, 0, 10, 21, 0, 46, 0, 0, 116, 0, 168, 80, 0, 224, 0
};

static uint32_t erro(unsigned int original, unsigned int reconstruido) {
    int delta = (int)original - (int)reconstruido;
    return (uint32_t)(delta * delta);
}

static uint32_t sse4(const uint8_t pixels[16], const uint8_t saida[16]) {
    uint32_t sse = 0;
    for (size_t i = 0; i < 16; i++) {
        sse += erro(pixels[i], saida[i]);
    }
    return sse;
}

void reconstruir4(enum Modo4 modo, const Candidato4 *candidato, uint8_t saida[16]) {
    unsigned int mapa = candidato->mapa;
    if (modo == A2 || modo == QUATRO) {
        unsigned int largura = modo == A2 ? 1U : 2U;
        unsigned int mascara = (1U << largura) - 1U;
        for (unsigned int i = 0; i < 16; i++) {
            saida[i] = candidato->tons[(mapa >> (largura * (15U - i))) & mascara];
        }
        return;
    }
    for (unsigned int i = 0; i < 8; i++) {
        saida[ancoras[i]] = candidato->tons[(mapa >> i) & 1U];
    }
    for (size_t i = 0; i < 16; i++) {
        unsigned int v = vizinhos[i];
        if (v == 0U) {
            continue;
        }
        unsigned int altos = 0, total = 0;
        for (unsigned int j = 0; j < 8; j++, v >>= 1) {
            total += v & 1U;
            altos += (v & (mapa >> j)) & 1U;
        }
        if (modo == BINARIO || (modo == HIBRIDO && 2U * altos != total)) {
            saida[i] = candidato->tons[2U * altos > total];
        } else {
            unsigned int soma = altos * candidato->tons[1] + (total - altos) * candidato->tons[0];
            saida[i] = (uint8_t)((soma + total / 2U) / total);
        }
    }
}

static Candidato4 mapa_parcial(const uint8_t pixels[16], enum Modo4 modo, const Candidato4 *a2) {
    Candidato4 candidato = {.tons = {a2->tons[0], a2->tons[1]}};
    Candidato4 melhor = {.sse = UINT32_MAX};
    uint8_t saida[16];

    /* Mapa vazio e os mapas distintos obtidos por cortes nos valores das âncoras. */
    for (size_t k = 0; k <= 8; k++) {
        candidato.mapa = 0;
        if (k < 8) {
            for (unsigned int j = 0; j < 8; j++) {
                if (pixels[ancoras[j]] >= pixels[ancoras[k]]) {
                    candidato.mapa |= 1U << j;
                }
            }
        }
        reconstruir4(modo, &candidato, saida);
        candidato.sse = sse4(pixels, saida);
        if (candidato.sse < melhor.sse ||
            (candidato.sse == melhor.sse && candidato.mapa < melhor.mapa)) {
            melhor = candidato;
        }
    }
    return melhor;
}

static Candidato4 quatro_niveis(const uint8_t pixels[16]) {
    uint8_t ordenados[16];
    unsigned int somas[17] = {0}, quadrados[17] = {0};
    unsigned int custo[17][17] = {{0}};
    uint8_t tom[17][17] = {{0}};
    unsigned int dp[5][17];
    size_t anterior[5][17];
    Candidato4 resultado = {0};

    memcpy(ordenados, pixels, sizeof ordenados);
    for (size_t i = 1; i < 16; i++) {
        uint8_t valor = ordenados[i];
        size_t j = i;
        for (; j > 0 && ordenados[j - 1] > valor; j--) {
            ordenados[j] = ordenados[j - 1];
        }
        ordenados[j] = valor;
    }
    for (size_t i = 0; i < 16; i++) {
        unsigned int valor = ordenados[i];
        somas[i + 1] = somas[i] + valor;
        quadrados[i + 1] = quadrados[i] + valor * valor;
    }
    for (unsigned int i = 0; i < 16; i++) {
        for (unsigned int j = i + 1; j <= 16; j++) {
            unsigned int n = j - i;
            unsigned int soma = somas[j] - somas[i];
            unsigned int media = (soma + n / 2U) / n;
            tom[i][j] = (uint8_t)media;
            custo[i][j] = quadrados[j] - quadrados[i] + n * media * media - 2U * media * soma;
        }
    }
    for (size_t j = 0; j <= 16; j++) {
        dp[0][j] = j == 0 ? 0U : UINT32_MAX;
    }
    size_t grupos = 1;
    for (size_t g = 1; g <= 4; g++) {
        for (size_t j = 0; j <= 16; j++) {
            dp[g][j] = UINT32_MAX;
            for (size_t i = 0; i < j; i++) {
                if (dp[g - 1][i] == UINT32_MAX || (i > 0 && ordenados[i - 1] == ordenados[i])) {
                    continue;
                }
                unsigned int sse = dp[g - 1][i] + custo[i][j];
                if (sse < dp[g][j]) {
                    dp[g][j] = sse;
                    anterior[g][j] = i;
                }
            }
        }
        if (dp[g][16] < dp[grupos][16]) {
            grupos = g;
        }
    }
    size_t fim = 16;
    uint8_t limiares[4];
    for (size_t g = grupos; g > 0; g--) {
        size_t inicio = anterior[g][fim];
        resultado.tons[g - 1] = tom[inicio][fim];
        limiares[g - 1] = ordenados[fim - 1];
        fim = inicio;
    }
    for (size_t g = grupos; g < 4; g++) {
        resultado.tons[g] = resultado.tons[grupos - 1];
    }
    for (size_t i = 0; i < 16; i++) {
        unsigned int indice = 0;
        while (pixels[i] > limiares[indice]) {
            indice++;
        }
        resultado.mapa = (resultado.mapa << 2) | indice;
    }
    resultado.sse = dp[grupos][16];
    return resultado;
}

bool analisar8(const uint8_t *pixels, size_t passo, unsigned int maxval,
               unsigned int modos, Analise *analise) {
    if (v0_analisar_macrobloco(pixels, passo, maxval, &analise->v0) != A1_OK) {
        return false;
    }
    for (size_t q = 0; q < 4; q++) {
        uint8_t originais[16], saida[16];
        for (size_t linha = 0; linha < 4; linha++) {
            memcpy(originais + linha * 4, pixels + (q / 2 * 4 + linha) * passo + q % 2 * 4, 4);
        }
        BlocoAMBTC4x4 a2 = analise->v0.detalhado.quadrantes[q];
        Candidato4 *candidatos = analise->quadrantes[q];
        candidatos[A2] = (Candidato4){.tons = {a2.tom_baixo, a2.tom_alto}, .mapa = a2.mapa};
        reconstruir4(A2, &candidatos[A2], saida);
        candidatos[A2].sse = sse4(originais, saida);
        for (enum Modo4 m = BINARIO; m <= HIBRIDO; m++) {
            if (modos & HABILITA(m)) {
                candidatos[m] = mapa_parcial(originais, m, &candidatos[A2]);
            }
        }
        if (modos & HABILITA(QUATRO)) {
            candidatos[QUATRO] = quatro_niveis(originais);
        }
    }
    return true;
}

void reconstruir8(const Analise *analise, const Opcao *opcao, uint8_t saida[64]) {
    if (opcao->modo == SEGURO) {
        memset(saida, analise->v0.seguro.tom, 64);
        return;
    }
    for (size_t q = 0; q < 4; q++) {
        uint8_t pixels[16];
        enum Modo4 modo = opcao->quadrantes[q];
        reconstruir4(modo, &analise->quadrantes[q][modo], pixels);
        for (size_t linha = 0; linha < 4; linha++) {
            memcpy(saida + (q / 2 * 4 + linha) * 8 + q % 2 * 4, pixels + linha * 4, 4);
        }
    }
}

unsigned int montar_referencias(const Analise *analise, unsigned int modos, Opcao saida[2]) {
    saida[0] = (Opcao){.sse = (uint32_t)analise->v0.sse_seguro, .bits = 9, .modo = SEGURO};
    saida[1] = (Opcao){.sse = (uint32_t)analise->v0.sse_detalhado,
                      .bits = analise->v0.custo_detalhado + (modos != 0U), .modo = DETALHADO};
    return 2;
}

static unsigned int bits_id(unsigned int modos) {
    unsigned int total = 0;
    for (enum Modo4 m = BINARIO; m < MODOS4; m++) {
        total += (modos & HABILITA(m)) != 0U;
    }
    return total == 1U ? 1U : total <= 3U ? 2U : 3U;
}

static unsigned int bits4(enum Modo4 modo, const Candidato4 *candidato) {
    if (modo == A2) {
        return candidato->tons[0] == candidato->tons[1] ? A1_BITS_BLOCO_UNIFORME : A1_BITS_BLOCO_DOIS_TONS;
    }
    return modo == QUATRO ? 64U : 24U;
}

unsigned int calcular_custo_misto(const Analise *analise, unsigned int modos,
                                  const uint8_t quadrantes[4]) {
    unsigned int bits = 2U + 4U * bits_id(modos);
    for (size_t q = 0; q < 4; q++) {
        enum Modo4 modo = quadrantes[q];
        bits += bits4(modo, &analise->quadrantes[q][modo]);
    }
    return bits;
}

static void combinar(const Analise *analise, unsigned int modos, unsigned int q,
                     Opcao atual, Opcao por_custo[CUSTO_MAXIMO + 1]) {
    if (q == 4U) {
        if (por_custo[atual.bits].bits == 0U || atual.sse < por_custo[atual.bits].sse) {
            por_custo[atual.bits] = atual;
        }
        return;
    }
    for (enum Modo4 m = A2; m < MODOS4; m++) {
        if (m == A2 || (modos & HABILITA(m))) {
            const Candidato4 *candidato = &analise->quadrantes[q][m];
            Opcao proximo = atual;
            proximo.quadrantes[q] = (uint8_t)m;
            proximo.sse += candidato->sse;
            proximo.bits += bits4(m, candidato);
            combinar(analise, modos, q + 1U, proximo, por_custo);
        }
    }
}

size_t montar_lista(const Analise *analise, unsigned int modos, Opcao saida[CUSTO_MAXIMO + 1]) {
    Opcao refs[2];
    Opcao por_custo[CUSTO_MAXIMO + 1] = {{0}};
    montar_referencias(analise, modos, refs);
    por_custo[refs[1].bits] = refs[1];
    if (modos) {
        Opcao misto = {.bits = 2U + 4U * bits_id(modos), .modo = MISTO};
        combinar(analise, modos, 0, misto, por_custo);
    }
    saida[0] = refs[0];
    size_t n = 1;
    for (unsigned int bits = refs[0].bits + 1U; bits <= CUSTO_MAXIMO; bits++) {
        if (por_custo[bits].bits && por_custo[bits].sse < saida[n - 1].sse) {
            saida[n++] = por_custo[bits];
        }
    }
    return n;
}

uint64_t bytes_previstos(uint64_t bits) {
    return bits / 8U + (bits % 8U != 0U);
}

typedef struct {
    size_t bloco, opcao;
    unsigned int bits;
    uint32_t ganho;
} Promocao;

static bool antes(Promocao a, Promocao b) {
    uint64_t esquerda = (uint64_t)a.ganho * b.bits;
    uint64_t direita = (uint64_t)b.ganho * a.bits;
    if (esquerda != direita) {
        return esquerda > direita;
    }
    if (a.bits != b.bits) {
        return a.bits < b.bits;
    }
    return a.bloco < b.bloco;
}

static Promocao melhor_promocao(Lista lista, size_t bloco, size_t atual, uint64_t folga) {
    Promocao melhor = {.bloco = bloco};
    for (size_t i = atual + 1; i < lista.quantidade; i++) {
        unsigned int delta = lista.opcoes[i].bits - lista.opcoes[atual].bits;
        if (delta > folga) {
            break;
        }
        Promocao p = {bloco, i, delta, lista.opcoes[atual].sse - lista.opcoes[i].sse};
        if (melhor.ganho == 0 || antes(p, melhor)) {
            melhor = p;
        }
    }
    return melhor;
}

static void descer(Promocao *fila, size_t n, size_t i) {
    while (i < n / 2U) {
        size_t filho = i * 2U + 1U;
        if (filho + 1U < n && antes(fila[filho + 1U], fila[filho])) {
            filho++;
        }
        if (!antes(fila[filho], fila[i])) {
            break;
        }
        Promocao temp = fila[i];
        fila[i] = fila[filho];
        fila[filho] = temp;
        i = filho;
    }
}

bool selecionar(const Lista *listas, size_t n, uint64_t cabecalho,
                uint64_t limite_bytes, size_t *escolhas) {
    if (limite_bytes > UINT64_MAX / 8U || bytes_previstos(cabecalho) > limite_bytes ||
        n > SIZE_MAX / sizeof(Promocao)) {
        return false;
    }
    uint64_t folga = limite_bytes * 8U - cabecalho;
    for (size_t i = 0; i < n; i++) {
        if (listas[i].quantidade == 0 || listas[i].opcoes[0].bits > folga) {
            return false;
        }
        folga -= listas[i].opcoes[0].bits;
    }
    Promocao *fila = n ? malloc(n * sizeof *fila) : NULL;
    if (n && !fila) {
        return false;
    }
    size_t tamanho = 0;
    for (size_t i = 0; i < n; i++) {
        escolhas[i] = 0;
        Promocao p = melhor_promocao(listas[i], i, 0, folga);
        if (p.ganho) {
            fila[tamanho++] = p;
        }
    }
    for (size_t i = tamanho / 2U; i > 0; i--) {
        descer(fila, tamanho, i - 1U);
    }
    while (tamanho > 0) {
        Promocao p = fila[0];
        if (p.bits <= folga) {
            escolhas[p.bloco] = p.opcao;
            folga -= p.bits;
        }
        fila[0] = melhor_promocao(listas[p.bloco], p.bloco, escolhas[p.bloco], folga);
        if (fila[0].ganho == 0) {
            fila[0] = fila[--tamanho];
        }
        descer(fila, tamanho, 0);
    }
    free(fila);
    return true;
}
