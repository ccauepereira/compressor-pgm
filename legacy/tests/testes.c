#include <stdio.h>
#include "../src/custos.h"

int testesExecutados = 0;
int testesPassaram = 0;
int testesFalharam = 0;

void verificar(int esperado, int obtido, int idTeste) {
    testesExecutados++;
    if (esperado == obtido) {
        testesPassaram++;
        printf("[PASS] teste %d\n", idTeste);
    } else {
        testesFalharam++;
        printf("[FAIL] teste %d - Esperado: %d, Obtido: %d\n", idTeste, esperado, obtido);
    }
}

int main(void) {
    printf("Iniciando testes...\n\n");

    // Caso 1
    verificar(32, custoRaw(4), 1);
    verificar(8, custoConst(4, 42, 42, 42, 42), 2);
    verificar(15, custoAp(4, 42, 42, 42, 42), 3);
    verificar(11, custoFor(4, 42, 42, 42, 42), 4);
    verificar(11, custoDelta(4, 42, 42, 42, 42), 5);
    verificar(10, custoRle(4, 42, 42, 42, 42), 6);
    verificar(11, custoMask(4, 42, 42, 42, 42), 7);
    verificar(-1, custoPal2(4, 42, 42, 42, 42), 8);
    verificar(-1, custoPal3e(4, 42, 42, 42, 42), 9);

    // Caso 2
    verificar(32, custoRaw(4), 10);
    verificar(-1, custoConst(4, 100, 101, 102, 103), 11);
    verificar(15, custoAp(4, 100, 101, 102, 103), 12);
    verificar(19, custoFor(4, 100, 101, 102, 103), 13);
    verificar(17, custoDelta(4, 100, 101, 102, 103), 14);
    verificar(40, custoRle(4, 100, 101, 102, 103), 15);
    verificar(35, custoMask(4, 100, 101, 102, 103), 16);

    // Caso 3
    verificar(32, custoRaw(4), 17);
    verificar(-1, custoConst(4, 100, 101, 100, 102), 18);
    verificar(-1, custoAp(4, 100, 101, 100, 102), 19);
    verificar(19, custoFor(4, 100, 101, 100, 102), 20);
    verificar(20, custoDelta(4, 100, 101, 100, 102), 21);
    verificar(40, custoRle(4, 100, 101, 100, 102), 22);
    verificar(35, custoMask(4, 100, 101, 100, 102), 23);
    verificar(27, custoPal3e(4, 100, 101, 100, 102), 24);

    // Caso 4
    verificar(32, custoRaw(4), 25);
    verificar(27, custoFor(4, 10, 10, 10, 20), 26);
    verificar(26, custoDelta(4, 10, 10, 10, 20), 27);
    verificar(20, custoRle(4, 10, 10, 10, 20), 28);
    verificar(19, custoMask(4, 10, 10, 10, 20), 29);
    verificar(19, custoPal2(4, 10, 10, 10, 20), 30);

    // Caso 5
    verificar(32, custoRaw(4), 31);
    verificar(43, custoFor(4, 0, 255, 0, 255), 32);
    verificar(-2, custoDelta(4, 0, 255, 0, 255), 33);
    verificar(40, custoRle(4, 0, 255, 0, 255), 34);
    verificar(35, custoMask(4, 0, 255, 0, 255), 35);
    verificar(19, custoPal2(4, 0, 255, 0, 255), 36);

    // Caso 6
    verificar(32, custoRaw(4), 37);
    verificar(43, custoFor(4, 255, 255, 0, 0), 38);
    verificar(-2, custoDelta(4, 255, 255, 0, 0), 39);
    verificar(20, custoRle(4, 255, 255, 0, 0), 40);
    verificar(19, custoMask(4, 255, 255, 0, 0), 41);
    verificar(19, custoPal2(4, 255, 255, 0, 0), 42);

    // Caso 7
    verificar(27, custoPal3e(4, 10, 200, 10, 50), 43);
    verificar(35, custoMask(4, 10, 200, 10, 50), 44);
    verificar(43, custoFor(4, 10, 200, 10, 50), 45);
    
    // Testes de Bloco Parcial (n=2)
    verificar(16, custoRaw(2), 46);
    verificar(8, custoConst(2, 42, 42, 0, 0), 47);
    verificar(16, custoAp(2, 10, 20, 0, 0), 48);

    printf("\n========================================\n");
    printf("Resultados dos Testes:\n");
    printf("Testes executados: %d\n", testesExecutados);
    printf("Passaram: %d\n", testesPassaram);
    printf("Falharam: %d\n", testesFalharam);
    printf("========================================\n");

    if (testesFalharam == 0) return 0;
    return 1;
}
