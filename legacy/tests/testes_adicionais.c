#include <stdio.h>
#include "../src/custos.h"

int verificacoes = 0;
int falhas = 0;

void checar(int condicao, int id) {
    verificacoes++;
    if (!condicao) {
        falhas++;
        printf("[FAIL] verificacao adicional %d\n", id);
    }
}

void checarParciais(void) {
    checar(custoConst(1, 7, 0, 0, 0) == custoConst(1, 7, 999, -999, 12345), 1001);
    checar(custoAp(1, 7, 0, 0, 0) == custoAp(1, 7, 999, -999, 12345), 1002);
    checar(custoFor(1, 7, 0, 0, 0) == custoFor(1, 7, 999, -999, 12345), 1003);
    checar(custoDelta(1, 7, 0, 0, 0) == custoDelta(1, 7, 999, -999, 12345), 1004);
    checar(custoRle(1, 7, 0, 0, 0) == custoRle(1, 7, 999, -999, 12345), 1005);
    checar(custoMask(1, 7, 0, 0, 0) == custoMask(1, 7, 999, -999, 12345), 1006);
    checar(custoPal2(1, 7, 0, 0, 0) == custoPal2(1, 7, 999, -999, 12345), 1007);
    checar(custoPal3e(1, 7, 0, 0, 0) == custoPal3e(1, 7, 999, -999, 12345), 1008);

    checar(custoConst(2, 7, 8, 0, 0) == custoConst(2, 7, 8, -999, 12345), 1011);
    checar(custoAp(2, 7, 8, 0, 0) == custoAp(2, 7, 8, -999, 12345), 1012);
    checar(custoFor(2, 7, 8, 0, 0) == custoFor(2, 7, 8, -999, 12345), 1013);
    checar(custoDelta(2, 7, 8, 0, 0) == custoDelta(2, 7, 8, -999, 12345), 1014);
    checar(custoRle(2, 7, 8, 0, 0) == custoRle(2, 7, 8, -999, 12345), 1015);
    checar(custoMask(2, 7, 8, 0, 0) == custoMask(2, 7, 8, -999, 12345), 1016);
    checar(custoPal2(2, 7, 8, 0, 0) == custoPal2(2, 7, 8, -999, 12345), 1017);
    checar(custoPal3e(2, 7, 8, 0, 0) == custoPal3e(2, 7, 8, -999, 12345), 1018);

    checar(custoConst(3, 7, 8, 9, 0) == custoConst(3, 7, 8, 9, 12345), 1021);
    checar(custoAp(3, 7, 8, 9, 0) == custoAp(3, 7, 8, 9, 12345), 1022);
    checar(custoFor(3, 7, 8, 9, 0) == custoFor(3, 7, 8, 9, 12345), 1023);
    checar(custoDelta(3, 7, 8, 9, 0) == custoDelta(3, 7, 8, 9, 12345), 1024);
    checar(custoRle(3, 7, 8, 9, 0) == custoRle(3, 7, 8, 9, 12345), 1025);
    checar(custoMask(3, 7, 8, 9, 0) == custoMask(3, 7, 8, 9, 12345), 1026);
    checar(custoPal2(3, 7, 8, 9, 0) == custoPal2(3, 7, 8, 9, 12345), 1027);
    checar(custoPal3e(3, 7, 8, 9, 0) == custoPal3e(3, 7, 8, 9, 12345), 1028);
}

void checarOuroEExtremos(void) {
    checar(bitsUnsigned(0) == 0, 2001);
    checar(bitsUnsigned(1) == 1, 2002);
    checar(bitsUnsigned(2) == 2, 2003);
    checar(bitsUnsigned(3) == 2, 2004);
    checar(bitsUnsigned(4) == 3, 2005);
    checar(bitsUnsigned(7) == 3, 2006);
    checar(bitsUnsigned(8) == 4, 2007);
    checar(bitsUnsigned(255) == 8, 2008);
    checar(bitsUnsigned(509) == 9, 2009);
    checar(bitsUnsigned(510) == 9, 2010);
    checar(bitsStates(1) == 0, 2011);
    checar(bitsStates(2) == 1, 2012);
    checar(bitsStates(3) == 2, 2013);
    checar(bitsStates(4) == 2, 2014);
    checar(bitsStates(5) == 3, 2015);
    checar(bitsStates(6) == 3, 2016);
    checar(bitsStates(7) == 3, 2017);
    checar(bitsStates(8) == 3, 2018);
    checar(bitsStates(9) == 4, 2019);
    checar(bitsStates(86) == 7, 2020);
    checar(bitsStates(128) == 7, 2021);
    checar(bitsStates(256) == 8, 2022);

    checar(custoAp(4, 0, 85, 170, 255) == 15, 2031);
    checar(custoAp(4, 255, 170, 85, 0) == 15, 2032);
    checar(custoDelta(4, 17, 203, 81, 149) == -2, 2033);
    checar(custoDelta(2, 0, 255, 0, 0) == -2, 2034);
    checar(custoDelta(2, 255, 0, 0, 0) == -2, 2035);
    checar(custoFor(4, 1, 2, 4, 8) == 23, 2036);
    checar(custoDelta(4, 1, 2, 4, 8) == 23, 2037);
    checar(custoRle(4, 10, 10, 20, 20) == 20, 2038);
    checar(custoMask(4, 10, 10, 20, 20) == 19, 2039);
    checar(custoPal2(4, 10, 10, 20, 20) == 19, 2040);
    checar(custoRle(4, 10, 20, 20, 20) == 20, 2041);
    checar(custoMask(4, 10, 20, 20, 20) == 19, 2042);
    checar(custoPal2(4, 10, 20, 20, 20) == 19, 2043);
    checar(custoPal3e(3, 10, 20, 30, 999) == 24, 2044);

    checar(calcularK(4, 1, 1, 2, 3) == 3, 2051);
    checar(calcularK(4, 1, 2, 1, 3) == 3, 2052);
    checar(calcularK(4, 1, 2, 3, 1) == 3, 2053);
    checar(calcularK(4, 1, 2, 3, 4) == 4, 2054);

    checar(custoRaw(1) == 8 && custoConst(1, 0, 999, 999, 999) == 8, 2061);
    checar(custoRaw(1) == 8 && custoConst(1, 255, 999, 999, 999) == 8, 2062);
    checar(custoRaw(2) == 16 && custoAp(2, 0, 255, 999, 999) == 16, 2063);
    checar(custoRaw(2) == 16 && custoAp(2, 255, 0, 999, 999) == 16, 2064);
    checar(custoRaw(3) == 24 && custoAp(3, 0, 1, 2, 999) >= 0, 2065);
    checar(custoRaw(3) == 24 && custoDelta(3, 0, 255, 0, 999) == -2, 2066);
}

void checarExaustivo(void) {
    int x0;
    int x1;
    int x2;
    int x3;
    for (x0 = 0; x0 < 16; x0++) {
        for (x1 = 0; x1 < 16; x1++) {
            for (x2 = 0; x2 < 16; x2++) {
                for (x3 = 0; x3 < 16; x3++) {
                    int k = calcularK(4, x0, x1, x2, x3);
                    int apEsperada = 0;
                    int menor = custoRaw(4);
                    int custo;
                    if (x1 - x0 == x2 - x1 && x2 - x1 == x3 - x2) apEsperada = 1;

                    checar(custoRaw(4) == 32, 3001);
                    checar(custoConst(4, x0, x1, x2, x3) >= 0 || custoConst(4, x0, x1, x2, x3) == -1, 3002);
                    checar((custoAp(4, x0, x1, x2, x3) >= 0) == apEsperada, 3003);
                    checar(custoFor(4, x0, x1, x2, x3) >= 0, 3004);
                    checar(custoDelta(4, x0, x1, x2, x3) >= 0 || custoDelta(4, x0, x1, x2, x3) == -2, 3005);
                    checar(custoRle(4, x0, x1, x2, x3) >= 0, 3006);
                    checar(custoMask(4, x0, x1, x2, x3) >= 0, 3007);
                    checar((custoPal2(4, x0, x1, x2, x3) >= 0) == (k == 2), 3008);
                    checar((custoPal3e(4, x0, x1, x2, x3) >= 0) == (k == 3), 3009);

                    custo = custoConst(4, x0, x1, x2, x3); if (custo >= 0 && custo < menor) menor = custo;
                    custo = custoAp(4, x0, x1, x2, x3); if (custo >= 0 && custo < menor) menor = custo;
                    custo = custoFor(4, x0, x1, x2, x3); if (custo >= 0 && custo < menor) menor = custo;
                    custo = custoDelta(4, x0, x1, x2, x3); if (custo >= 0 && custo < menor) menor = custo;
                    custo = custoRle(4, x0, x1, x2, x3); if (custo >= 0 && custo < menor) menor = custo;
                    custo = custoMask(4, x0, x1, x2, x3); if (custo >= 0 && custo < menor) menor = custo;
                    custo = custoPal2(4, x0, x1, x2, x3); if (custo >= 0 && custo < menor) menor = custo;
                    custo = custoPal3e(4, x0, x1, x2, x3); if (custo >= 0 && custo < menor) menor = custo;
                    checar(menor <= custoRaw(4), 3010);
                }
            }
        }
    }
}

void checarApN2(void) {
    int x0;
    int x1;
    for (x0 = 0; x0 <= 255; x0++) {
        for (x1 = 0; x1 <= 255; x1++) {
            checar(custoAp(2, x0, x1, -999, 12345) == 16, 4001);
        }
    }
}

int main(void) {
    checarParciais();
    checarOuroEExtremos();
    checarExaustivo();
    checarApN2();
    printf("Verificacoes adicionais: %d\n", verificacoes);
    printf("Falhas adicionais: %d\n", falhas);
    if (falhas == 0) return 0;
    return 1;
}
