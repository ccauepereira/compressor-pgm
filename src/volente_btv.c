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

#include "volente_btv.h"

#include <stdlib.h>

typedef struct {
    size_t posicao;
    VolenteCandidato candidato;
} CandidatoOrdenado;

static int comparar_candidatos(const void *a_ptr, const void *b_ptr) {
    const CandidatoOrdenado *a = a_ptr;
    const CandidatoOrdenado *b = b_ptr;
    // Multiplica em cruz para comparar razões exatas. Cada fator cabe em 32 bits.
    uint64_t esquerda = (uint64_t)a->candidato.ganho_sse *
                        (uint64_t)b->candidato.bits_adicionais;
    uint64_t direita = (uint64_t)b->candidato.ganho_sse *
                       (uint64_t)a->candidato.bits_adicionais;
    if (esquerda != direita) {
        return esquerda > direita ? -1 : 1;
    }
    // Razões iguais favorecem a promoção mais barata e depois o menor índice raster.
    if (a->candidato.bits_adicionais != b->candidato.bits_adicionais) {
        return a->candidato.bits_adicionais < b->candidato.bits_adicionais ? -1 : 1;
    }
    if (a->candidato.indice != b->candidato.indice) {
        return a->candidato.indice < b->candidato.indice ? -1 : 1;
    }
    /* Torna a ordem total mesmo diante de índices duplicados em testes inválidos. */
    if (a->posicao != b->posicao) {
        return a->posicao < b->posicao ? -1 : 1;
    }
    return 0;
}

VolenteErro volente_selecionar_guloso(const VolenteCandidato *candidatos,
                                      size_t quantidade, uint64_t folga_bits,
                                      bool *selecionados) {
    CandidatoOrdenado *ordem;
    size_t elegiveis = 0U;
    uint64_t restante = folga_bits;

    if ((quantidade != 0U && (candidatos == NULL || selecionados == NULL)) ||
        quantidade > SIZE_MAX / sizeof *ordem) {
        return VOLENTE_ERR_ARGUMENTO;
    }
    // Parte do modo seguro para todos. Só ganhos positivos entram na ordenação.
    for (size_t i = 0U; i < quantidade; i++) {
        selecionados[i] = false;
        if (candidatos[i].ganho_sse < 0) {
            return VOLENTE_ERR_GANHO_NEGATIVO;
        }
        if ((uint64_t)candidatos[i].ganho_sse > UINT32_MAX ||
            candidatos[i].bits_adicionais > UINT32_MAX) {
            return VOLENTE_ERR_FAIXA;
        }
        if (candidatos[i].ganho_sse > 0 && candidatos[i].bits_adicionais == 0U) {
            return VOLENTE_ERR_ARGUMENTO;
        }
        if (candidatos[i].ganho_sse > 0) {
            elegiveis++;
        }
    }
    ordem = elegiveis == 0U ? NULL : malloc(elegiveis * sizeof *ordem);
    if (elegiveis != 0U && ordem == NULL) {
        return VOLENTE_ERR_MEMORIA;
    }
    size_t n = 0U;
    for (size_t i = 0U; i < quantidade; i++) {
        if (candidatos[i].ganho_sse == 0) {
            continue;
        }
        ordem[n].posicao = i;
        ordem[n].candidato = candidatos[i];
        n++;
    }
    if (elegiveis > 1U) {
        qsort(ordem, elegiveis, sizeof *ordem, comparar_candidatos);
    }
    for (size_t i = 0U; i < elegiveis; i++) {
        size_t indice = ordem[i].posicao;
        uint64_t custo = ordem[i].candidato.bits_adicionais;
        // Uma promoção só consome a folga global se couber. A próxima pode custar menos.
        if (custo <= restante) {
            selecionados[indice] = true;
            restante -= custo;
        }
    }
    free(ordem);
    return VOLENTE_OK;
}
