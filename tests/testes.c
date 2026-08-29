#include <stdio.h>
#include "../src/custos.h"

int testesExecutados = 0;
int testesPassaram = 0;
int testesFalharam = 0;

void verificar(int esperado, int obtido, const char *nomeTeste) {
    testesExecutados++;
    if (esperado == obtido) {
        testesPassaram++;
        printf("[PASS] %s\n", nomeTeste);
    } else {
        testesFalharam++;
        printf("[FAIL] %s - Esperado: %d, Obtido: %d\n", nomeTeste, esperado, obtido);
    }
}

int main(void) {
    printf("Iniciando testes...\n\n");

    // Caso 1
    verificar(32, custoRaw(4), "Caso 1 - RAW");
    verificar(8, custoConst(4, 42, 42, 42, 42), "Caso 1 - CONST");
    verificar(15, custoAp(4, 42, 42, 42, 42), "Caso 1 - AP");
    verificar(11, custoFor(4, 42, 42, 42, 42), "Caso 1 - FoR");
    verificar(11, custoDelta(4, 42, 42, 42, 42), "Caso 1 - Delta");
    verificar(10, custoRle(4, 42, 42, 42, 42), "Caso 1 - RLE");
    verificar(11, custoMask(4, 42, 42, 42, 42), "Caso 1 - MASK");
    verificar(-1, custoPal2(4, 42, 42, 42, 42), "Caso 1 - PAL2");
    verificar(-1, custoPal3e(4, 42, 42, 42, 42), "Caso 1 - PAL3E");

    // Caso 2
    verificar(32, custoRaw(4), "Caso 2 - RAW");
    verificar(-1, custoConst(4, 100, 101, 102, 103), "Caso 2 - CONST");
    verificar(15, custoAp(4, 100, 101, 102, 103), "Caso 2 - AP");
    verificar(19, custoFor(4, 100, 101, 102, 103), "Caso 2 - FoR");
    verificar(17, custoDelta(4, 100, 101, 102, 103), "Caso 2 - Delta");
    verificar(40, custoRle(4, 100, 101, 102, 103), "Caso 2 - RLE");
    verificar(35, custoMask(4, 100, 101, 102, 103), "Caso 2 - MASK");

    // Caso 3
    verificar(32, custoRaw(4), "Caso 3 - RAW");
    verificar(-1, custoConst(4, 100, 101, 100, 102), "Caso 3 - CONST");
    verificar(-1, custoAp(4, 100, 101, 100, 102), "Caso 3 - AP");
    verificar(19, custoFor(4, 100, 101, 100, 102), "Caso 3 - FoR");
    verificar(20, custoDelta(4, 100, 101, 100, 102), "Caso 3 - Delta");
    verificar(40, custoRle(4, 100, 101, 100, 102), "Caso 3 - RLE");
    verificar(35, custoMask(4, 100, 101, 100, 102), "Caso 3 - MASK");
    verificar(27, custoPal3e(4, 100, 101, 100, 102), "Caso 3 - PAL3E");

    // Caso 4
    verificar(32, custoRaw(4), "Caso 4 - RAW");
    verificar(27, custoFor(4, 10, 10, 10, 20), "Caso 4 - FoR");
    verificar(26, custoDelta(4, 10, 10, 10, 20), "Caso 4 - Delta");
    verificar(20, custoRle(4, 10, 10, 10, 20), "Caso 4 - RLE");
    verificar(19, custoMask(4, 10, 10, 10, 20), "Caso 4 - MASK");
    verificar(19, custoPal2(4, 10, 10, 10, 20), "Caso 4 - PAL2");

    // Caso 5
    verificar(32, custoRaw(4), "Caso 5 - RAW");
    verificar(43, custoFor(4, 0, 255, 0, 255), "Caso 5 - FoR");
    verificar(-2, custoDelta(4, 0, 255, 0, 255), "Caso 5 - Delta");
    verificar(40, custoRle(4, 0, 255, 0, 255), "Caso 5 - RLE");
    verificar(35, custoMask(4, 0, 255, 0, 255), "Caso 5 - MASK");
    verificar(19, custoPal2(4, 0, 255, 0, 255), "Caso 5 - PAL2");

    // Caso 6
    verificar(32, custoRaw(4), "Caso 6 - RAW");
    verificar(43, custoFor(4, 255, 255, 0, 0), "Caso 6 - FoR");
    verificar(-2, custoDelta(4, 255, 255, 0, 0), "Caso 6 - Delta");
    verificar(20, custoRle(4, 255, 255, 0, 0), "Caso 6 - RLE");
    verificar(19, custoMask(4, 255, 255, 0, 0), "Caso 6 - MASK");
    verificar(19, custoPal2(4, 255, 255, 0, 0), "Caso 6 - PAL2");

    // Caso 7
    verificar(27, custoPal3e(4, 10, 200, 10, 50), "Caso 7 - PAL3E");
    verificar(35, custoMask(4, 10, 200, 10, 50), "Caso 7 - MASK");
    verificar(43, custoFor(4, 10, 200, 10, 50), "Caso 7 - FoR");
    
    // Testes de Bloco Parcial (n=2)
    verificar(16, custoRaw(2), "Bloco parcial (n=2) - RAW");
    verificar(8, custoConst(2, 42, 42, 0, 0), "Bloco parcial (n=2) - CONST");
    verificar(16, custoAp(2, 10, 20, 0, 0), "Bloco parcial (n=2) - AP");

    printf("\n========================================\n");
    printf("Resultados dos Testes:\n");
    printf("Testes executados: %d\n", testesExecutados);
    printf("Passaram: %d\n", testesPassaram);
    printf("Falharam: %d\n", testesFalharam);
    printf("========================================\n");

    return testesFalharam == 0 ? 0 : 1;
}
