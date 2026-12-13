#ifndef FORMATO_V1_S1_H
#define FORMATO_V1_S1_H

#include "formato_v1.h"

/* Selecao S1: uniforme como reserva e uma promocao por bloco. */
A1Erro v1_selecionar_s1(const V1OpcoesMacrobloco *opcoes, size_t quantidade,
                        uint64_t folga_bits, V1Modo *modos_saida,
                        uint64_t *bits_adicionais_saida);

#endif
