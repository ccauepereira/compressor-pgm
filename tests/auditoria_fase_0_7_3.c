#include <stdio.h>
#include "../src/custos.h"

int falhas = 0;
int verificacoes = 0;

void checar(int condicao, int id) {
    verificacoes++;
    if (!condicao) {
        falhas++;
        printf("FALHA %d\n", id);
    }
}

int melhor(int raw, int constante, int ap, int for_m, int delta, int rle, int mask, int pal2, int pal3) {
    int custo = raw;
    if (constante >= 0 && constante < custo) custo = constante;
    if (ap >= 0 && ap < custo) custo = ap;
    if (for_m >= 0 && for_m < custo) custo = for_m;
    if (delta >= 0 && delta < custo) custo = delta;
    if (rle >= 0 && rle < custo) custo = rle;
    if (mask >= 0 && mask < custo) custo = mask;
    if (pal2 >= 0 && pal2 < custo) custo = pal2;
    if (pal3 >= 0 && pal3 < custo) custo = pal3;
    return custo;
}

void checar_bloco(int n, int x0, int x1, int x2, int x3) {
    int raw = custoRaw(n);
    int constante = custoConst(n, x0, x1, x2, x3);
    int ap = custoAp(n, x0, x1, x2, x3);
    int for_m = custoFor(n, x0, x1, x2, x3);
    int delta = custoDelta(n, x0, x1, x2, x3);
    int rle = custoRle(n, x0, x1, x2, x3);
    int mask = custoMask(n, x0, x1, x2, x3);
    int pal2 = custoPal2(n, x0, x1, x2, x3);
    int pal3 = custoPal3e(n, x0, x1, x2, x3);
    int custo = melhor(raw, constante, ap, for_m, delta, rle, mask, pal2, pal3);
    checar(custo <= raw, 1);
}

void checar_lcg(void) {
    int estado = 37;
    int i;
    unsigned long long soma = 0;
    unsigned long long ponderada = 0;
    for (i = 0; i < 12000; i++) {
        estado = (109 * estado + 89) % 256;
        soma += estado;
        ponderada += (unsigned long long)(i + 1) * estado;
    }
    checar(soma == 1529168, 10);
    checar(ponderada == 9175037280ULL, 11);

    estado = 37;
    checar((estado = (109 * estado + 89) % 256) == 26, 12);
    checar((estado = (109 * estado + 89) % 256) == 107, 13);
    checar((estado = (109 * estado + 89) % 256) == 232, 14);
}

void checar_ablation(void) {
    int todos;
    int sem_paletas;
    todos = melhor(32, -1, -1, 43, -2, 40, 35, 19, -1);
    sem_paletas = melhor(32, -1, -1, 43, -2, 40, 35, -1, -1);
    checar(todos == 19 && sem_paletas == 32, 20);

    todos = melhor(32, -1, -1, 43, -2, 40, 35, -1, 27);
    sem_paletas = melhor(32, -1, -1, 43, -2, 40, 35, -1, -1);
    checar(todos == 27 && sem_paletas == 32, 21);

    todos = melhor(32, -1, -1, 27, 26, 20, 19, 19, -1);
    sem_paletas = melhor(32, -1, -1, 27, 26, 20, 19, -1, -1);
    checar(todos == 19 && sem_paletas == 19, 22);
}

void checar_exaustivo_b4(void) {
    int x0;
    int x1;
    int x2;
    int x3;
    int delta_unico = 0;
    for (x0 = 0; x0 <= 15; x0++) {
        for (x1 = 0; x1 <= 15; x1++) {
            for (x2 = 0; x2 <= 15; x2++) {
                for (x3 = 0; x3 <= 15; x3++) {
                    int raw = custoRaw(4);
                    int constante = custoConst(4, x0, x1, x2, x3);
                    int ap = custoAp(4, x0, x1, x2, x3);
                    int for_m = custoFor(4, x0, x1, x2, x3);
                    int delta = custoDelta(4, x0, x1, x2, x3);
                    int rle = custoRle(4, x0, x1, x2, x3);
                    int mask = custoMask(4, x0, x1, x2, x3);
                    int pal2 = custoPal2(4, x0, x1, x2, x3);
                    int pal3 = custoPal3e(4, x0, x1, x2, x3);
                    int custo = melhor(raw, constante, ap, for_m, delta, rle, mask, pal2, pal3);
                    int vencedores = 0;
                    if (raw == custo) vencedores++;
                    if (constante == custo) vencedores++;
                    if (ap == custo) vencedores++;
                    if (for_m == custo) vencedores++;
                    if (delta == custo) vencedores++;
                    if (rle == custo) vencedores++;
                    if (mask == custo) vencedores++;
                    if (pal2 == custo) vencedores++;
                    if (pal3 == custo) vencedores++;
                    if (delta == custo && vencedores == 1) delta_unico++;
                    checar(custo <= raw, 30);
                }
            }
        }
    }
    checar(delta_unico == 51033, 31);
}

int main(void) {
    checar_bloco(4, 0, 255, 0, 255);
    checar_bloco(4, 10, 200, 10, 50);
    checar_bloco(4, 10, 10, 20, 20);
    checar_lcg();
    checar_ablation();
    checar_exaustivo_b4();
    printf("Verificacoes independentes: %d\n", verificacoes);
    printf("Falhas: %d\n", falhas);
    if (falhas == 0) return 0;
    return 1;
}
