#include <stdio.h>
#include "../src/pal_experimental.h"
#include "../src/custos.h"

int testarPal2(int n, int x0, int x1, int x2, int x3) {
    if (calcularK(n, x0, x1, x2, x3) != 2) return 1;
    
    int rank = pal2Rank(n, x0, x1, x2, x3);
    int b = pal2ObterB(n, x0, x1, x2, x3);
    
    int d0 = pal2DecodificarValor(n, x0, b, rank, 0);
    int d1 = n > 1 ? pal2DecodificarValor(n, x0, b, rank, 1) : 0;
    int d2 = n > 2 ? pal2DecodificarValor(n, x0, b, rank, 2) : 0;
    int d3 = n > 3 ? pal2DecodificarValor(n, x0, b, rank, 3) : 0;
    
    if (d0 != x0) return 0;
    if (n > 1 && d1 != x1) return 0;
    if (n > 2 && d2 != x2) return 0;
    if (n > 3 && d3 != x3) return 0;
    return 1;
}

int testarPal3(int n, int x0, int x1, int x2, int x3) {
    if (calcularK(n, x0, x1, x2, x3) != 3) return 1;
    
    int rank = pal3Rank(n, x0, x1, x2, x3);
    int b = pal3ObterB(n, x0, x1, x2, x3);
    int c = pal3ObterC(n, x0, x1, x2, x3);
    
    int d0 = pal3DecodificarValor(n, x0, b, c, rank, 0);
    int d1 = n > 1 ? pal3DecodificarValor(n, x0, b, c, rank, 1) : 0;
    int d2 = n > 2 ? pal3DecodificarValor(n, x0, b, c, rank, 2) : 0;
    int d3 = n > 3 ? pal3DecodificarValor(n, x0, b, c, rank, 3) : 0;
    
    if (d0 != x0) return 0;
    if (n > 1 && d1 != x1) return 0;
    if (n > 2 && d2 != x2) return 0;
    if (n > 3 && d3 != x3) return 0;
    return 1;
}

int main() {
    int erros = 0;
    
    // TESTES OBRIGATORIOS PAL2
    if (!testarPal2(2, 0, 255, 0, 0)) { printf("Erro PAL2: 0 255\n"); erros++; }
    if (!testarPal2(3, 0, 255, 0, 0)) { printf("Erro PAL2: 0 255 0\n"); erros++; }
    if (!testarPal2(3, 0, 255, 255, 0)) { printf("Erro PAL2: 0 255 255\n"); erros++; }
    if (!testarPal2(4, 0, 255, 0, 255)) { printf("Erro PAL2: 0 255 0 255\n"); erros++; }
    if (!testarPal2(4, 10, 10, 20, 20)) { printf("Erro PAL2: 10 10 20 20\n"); erros++; }
    if (!testarPal2(4, 10, 20, 20, 20)) { printf("Erro PAL2: 10 20 20 20\n"); erros++; }
    
    // TESTES OBRIGATORIOS PAL3
    if (!testarPal3(3, 10, 200, 50, 0)) { printf("Erro PAL3: 10 200 50\n"); erros++; }
    if (!testarPal3(4, 10, 10, 200, 50)) { printf("Erro PAL3: 10 10 200 50\n"); erros++; }
    if (!testarPal3(4, 10, 200, 10, 50)) { printf("Erro PAL3: 10 200 10 50\n"); erros++; }
    if (!testarPal3(4, 10, 200, 200, 50)) { printf("Erro PAL3: 10 200 200 50\n"); erros++; }
    if (!testarPal3(4, 10, 200, 50, 10)) { printf("Erro PAL3: 10 200 50 10\n"); erros++; }
    if (!testarPal3(4, 10, 200, 50, 200)) { printf("Erro PAL3: 10 200 50 200\n"); erros++; }
    if (!testarPal3(4, 10, 200, 50, 50)) { printf("Erro PAL3: 10 200 50 50\n"); erros++; }
    
    // EXAUSTIVO
    for (int x0 = 0; x0 < 16; x0++) {
        for (int x1 = 0; x1 < 16; x1++) {
            for (int x2 = 0; x2 < 16; x2++) {
                for (int x3 = 0; x3 < 16; x3++) {
                    int k2 = calcularK(2, x0, x1, x2, x3);
                    int k3 = calcularK(3, x0, x1, x2, x3);
                    int k4 = calcularK(4, x0, x1, x2, x3);
                    
                    if (k2 == 2) if (!testarPal2(2, x0, x1, x2, x3)) erros++;
                    if (k3 == 2) if (!testarPal2(3, x0, x1, x2, x3)) erros++;
                    if (k4 == 2) if (!testarPal2(4, x0, x1, x2, x3)) erros++;
                    
                    if (k3 == 3) if (!testarPal3(3, x0, x1, x2, x3)) erros++;
                    if (k4 == 3) if (!testarPal3(4, x0, x1, x2, x3)) erros++;
                }
            }
        }
    }
    
    if (erros == 0) {
        printf("PAL_OPERATIONAL_FEASIBILITY = PASS\n");
    } else {
        printf("PAL_OPERATIONAL_FEASIBILITY = FAIL (%d erros)\n", erros);
    }
    
    return erros;
}
