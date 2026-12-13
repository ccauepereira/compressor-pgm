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

#include "volante/passarinho.h"

#include <stdlib.h>
#include <string.h>

#define MAX_BITS_MODO (1U + 4U * VOLANTE_BITS_QUADRANTE_DOIS_TONS)

typedef struct {
    size_t bloco;
    VolanteModo modo;
    uint32_t libera;
    uint64_t perda;
} Doador;

typedef struct {
    VolanteModo modo;
    const Doador *doador;
    uint64_t ganho;
    uint64_t folga_final;
} Troca;

static int comparar_doadores(const void *a, const void *b) {
    const Doador *x = a;
    const Doador *y = b;

    if (x->libera != y->libera) {
        return x->libera < y->libera ? -1 : 1;
    }
    if (x->perda != y->perda) {
        return x->perda < y->perda ? -1 : 1;
    }
    if (x->bloco != y->bloco) {
        return x->bloco < y->bloco ? -1 : 1;
    }
    return (x->modo > y->modo) - (x->modo < y->modo);
}

static size_t organizar_doadores(const PassarinhoBloco *blocos, size_t quantidade,
                                 const VolanteModo *modos, Doador *doadores) {
    size_t total = 0U;

    for (size_t i = 0U; i < quantidade; i++) {
        PassarinhoOpcao atual = blocos[i].modo[modos[i]];
        for (VolanteModo m = VOLANTE_UM_TOM; m < PASSARINHO_MODOS; m++) {
            PassarinhoOpcao opcao = blocos[i].modo[m];
            if (opcao.bits != 0U && opcao.bits < atual.bits && opcao.sse >= atual.sse) {
                doadores[total++] = (Doador){i, m, atual.bits - opcao.bits,
                                            opcao.sse - atual.sse};
            }
        }
    }
    qsort(doadores, total, sizeof(*doadores), comparar_doadores);
    return total;
}

static void propor(Troca *melhor, VolanteModo modo, const Doador *doador,
                   uint64_t ganho, uint64_t folga_final) {
    /* Em empate: menos bits, menos blocos, menor modo do receptor.
     * Entre doadores restantes prevalece a ordem determinística das faixas. */
    if (ganho < melhor->ganho) {
        return;
    }
    if (ganho == melhor->ganho) {
        if (folga_final < melhor->folga_final) {
            return;
        }
        if (folga_final == melhor->folga_final) {
            bool usa_par = doador != NULL;
            bool melhor_usa_par = melhor->doador != NULL;
            if ((usa_par && !melhor_usa_par) ||
                (usa_par == melhor_usa_par && modo >= melhor->modo)) {
                return;
            }
        }
    }
    *melhor = (Troca){modo, doador, ganho, folga_final};
}

/* Economias de SSE igual ou menor valem sozinhas. Faça-as antes de
 * fotografar os doadores, para que a ordem raster não esconda a folga. */
static bool aplicar_economias(const PassarinhoBloco *blocos, size_t quantidade,
                               VolanteModo *modos, PassarinhoResultado *res) {
    bool mudou = false;
    for (size_t i = 0U; i < quantidade; i++) {
        PassarinhoOpcao atual = blocos[i].modo[modos[i]];
        PassarinhoOpcao melhor = atual;
        VolanteModo modo = modos[i];

        for (VolanteModo m = VOLANTE_UM_TOM; m < PASSARINHO_MODOS; m++) {
            PassarinhoOpcao o = blocos[i].modo[m];
            if (o.bits == 0U || o.bits >= atual.bits || o.sse > atual.sse) {
                continue;
            }
            if (o.sse < melhor.sse || (o.sse == melhor.sse && o.bits < melhor.bits)) {
                modo = m;
                melhor = o;
            }
        }
        if (modo != modos[i]) {
            modos[i] = modo;
            res->bits_depois -= atual.bits - melhor.bits;
            res->sse_depois -= atual.sse - melhor.sse;
            res->trocas_simples++;
            res->economias++;
            mudou = true;
        }
    }
    return mudou;
}

static bool executar_rodada(const PassarinhoBloco *blocos, size_t quantidade,
                           uint64_t limite, VolanteModo *modos, Doador *doadores,
                           bool *movidos, PassarinhoResultado *res) {
    size_t inicio[MAX_BITS_MODO];
    size_t fim[MAX_BITS_MODO];
    size_t faixas = 0U;
    size_t total = organizar_doadores(blocos, quantidade, modos, doadores);
    bool mudou = false;

    memset(movidos, 0, quantidade * sizeof(*movidos));
    for (size_t i = 0U; i < total;) {
        inicio[faixas] = i;
        uint32_t libera = doadores[i].libera;
        do {
            i++;
        } while (i < total && doadores[i].libera == libera);
        fim[faixas++] = i;
    }

    for (size_t i = 0U; i < quantidade; i++) {
        if (movidos[i]) {
            continue;
        }
        uint64_t folga = limite - res->bits_depois;
        PassarinhoOpcao atual = blocos[i].modo[modos[i]];
        Troca melhor = {0};
        for (VolanteModo m = VOLANTE_UM_TOM; m < PASSARINHO_MODOS; m++) {
            PassarinhoOpcao opcao = blocos[i].modo[m];
            if (opcao.bits == 0U || opcao.sse >= atual.sse) {
                continue;
            }
            uint64_t ganho = atual.sse - opcao.sse;
            /* Remover o modo atual antes de inserir o novo evita somas
             * de deltas assinados e mantém a folga em unidade de bits. */
            uint64_t disponivel = folga + atual.bits;
            if (opcao.bits <= disponivel) {
                propor(&melhor, m, NULL, ganho, disponivel - opcao.bits);
                continue;
            }

            uint64_t faltam = opcao.bits - disponivel;
            for (size_t f = 0U; f < faixas; f++) {
                size_t j = inicio[f];
                if (j == fim[f] || doadores[j].libera < faltam) {
                    continue;
                }
                /* Atualiza a cabeça para descartar doadores já usados.
                 * Um receptor não pode doar para si mesmo. */
                while (j < fim[f] && movidos[doadores[j].bloco]) {
                    j++;
                }
                inicio[f] = j;
                while (j < fim[f] && (doadores[j].bloco == i || movidos[doadores[j].bloco])) {
                    j++;
                }
                if (j < fim[f] && doadores[j].perda < ganho) {
                    propor(&melhor, m, &doadores[j], ganho - doadores[j].perda,
                           doadores[j].libera - faltam);
                }
            }
        }
        if (melhor.ganho == 0U) {
            continue;
        }
        if (melhor.doador != NULL) {
            modos[melhor.doador->bloco] = melhor.doador->modo;
            movidos[melhor.doador->bloco] = true;
            res->trocas_duplas++;
        } else {
            res->trocas_simples++;
        }
        modos[i] = melhor.modo;
        movidos[i] = true;
        res->bits_depois = limite - melhor.folga_final;
        res->sse_depois -= melhor.ganho;
        mudou = true;
    }
    return mudou;
}

VolanteErro passarinho_refinar(const PassarinhoBloco *blocos, size_t quantidade,
                              uint64_t bits_fixos, uint64_t limite_bits,
                              unsigned int rodada_limite, VolanteModo *modos,
                              PassarinhoResultado *resultado) {
    Doador *doadores;
    bool *movidos;
    PassarinhoResultado res = {0};

    if (blocos == NULL || modos == NULL || resultado == NULL || quantidade == 0U ||
        bits_fixos > limite_bits || rodada_limite > PASSARINHO_MAX_RODADAS ||
        quantidade > SIZE_MAX / 3U / sizeof(*doadores) ||
        quantidade > SIZE_MAX / sizeof(*blocos) ||
        quantidade > SIZE_MAX / sizeof(*movidos) ||
        quantidade > SIZE_MAX / (PASSARINHO_MAX_RODADAS * 2U)) {
        return VOLANTE_ERR_ARGUMENTO;
    }

    res.bits_antes = bits_fixos;
    for (size_t i = 0U; i < quantidade; i++) {
        if ((unsigned int)modos[i] >= PASSARINHO_MODOS ||
            blocos[i].modo[modos[i]].bits == 0U) {
            return VOLANTE_ERR_ARGUMENTO;
        }
        for (size_t m = 0U; m < PASSARINHO_MODOS; m++) {
            if (blocos[i].modo[m].bits > MAX_BITS_MODO) {
                return VOLANTE_ERR_ARGUMENTO;
            }
        }
        PassarinhoOpcao atual = blocos[i].modo[modos[i]];
        if (atual.bits > limite_bits - res.bits_antes ||
            atual.sse > UINT64_MAX - res.sse_antes) {
            return VOLANTE_ERR_ARGUMENTO;
        }
        res.bits_antes += atual.bits;
        res.sse_antes += atual.sse;
    }
    res.bits_depois = res.bits_antes;
    res.sse_depois = res.sse_antes;
    if (rodada_limite != 0U) {
        doadores = malloc(quantidade * 3U * sizeof(*doadores));
        movidos = malloc(quantidade * sizeof(*movidos));
        if (doadores == NULL || movidos == NULL) {
            free(movidos);
            free(doadores);
            return VOLANTE_ERR_MEMORIA;
        }
        for (unsigned int r = 0U; r < rodada_limite; r++) {
            res.rodadas++;
            bool economizou = aplicar_economias(blocos, quantidade, modos, &res);
            bool trocou = executar_rodada(blocos, quantidade, limite_bits, modos, doadores, movidos, &res);
            if (!economizou && !trocou) {
                res.convergiu = true;
                break;
            }
        }
        free(movidos);
        free(doadores);
    }
    *resultado = res;
    return VOLANTE_OK;
}
