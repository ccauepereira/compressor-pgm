#ifndef MAPA_PARCIAL_MODELO_H
#define MAPA_PARCIAL_MODELO_H

#include "formato_v0.h"

enum Modo4 { A2, BINARIO, INTERPOLADO, HIBRIDO, QUATRO, MODOS4 };
enum Modo8 { SEGURO, DETALHADO, MISTO, MODOS8 };

#define HABILITA(modo) (1U << (modo))
/* 2 bits de prefixo, quatro vezes (3 bits de ID + 64 bits de corpo). */
#define CUSTO_MAXIMO 270U

typedef struct {
    uint8_t tons[4];
    uint32_t mapa;
    uint32_t sse;
} Candidato4;

typedef struct {
    V0OpcoesMacrobloco v0;
    Candidato4 quadrantes[4][MODOS4];
} Analise;

typedef struct {
    uint32_t sse;
    unsigned int bits;
    enum Modo8 modo;
    uint8_t quadrantes[4];
} Opcao;

typedef struct {
    const Opcao *opcoes; /* Primeiro item é seguro. Custos crescentes, SSE decrescente. */
    size_t quantidade;
} Lista;

void reconstruir4(enum Modo4 modo, const Candidato4 *candidato, uint8_t saida[16]);
bool analisar8(const uint8_t *pixels, size_t passo, unsigned int maxval,
               unsigned int modos, Analise *analise);
void reconstruir8(const Analise *analise, const Opcao *opcao, uint8_t saida[64]);
unsigned int montar_referencias(const Analise *analise, unsigned int modos, Opcao saida[2]);
unsigned int calcular_custo_misto(const Analise *analise, unsigned int modos,
                                   const uint8_t quadrantes[4]);
size_t montar_lista(const Analise *analise, unsigned int modos, Opcao saida[CUSTO_MAXIMO + 1]);
uint64_t bytes_previstos(uint64_t bits);
bool selecionar(const Lista *listas, size_t n, uint64_t cabecalho,
                uint64_t limite_bytes, size_t *escolhas);

#endif
