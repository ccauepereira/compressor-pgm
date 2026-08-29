#include <stdio.h>
#include "framing_benchmark.h"
#include "custos.h"

// Will compile with -DRUN_TESTS and link with benchmark.c
extern int lcg_estado;
int gerarValor(int datasetIndex, int indice);

int isModeActive(int arch, int mode) {
    if (mode == MODE_RAW || mode == MODE_CONST || mode == MODE_AP || mode == MODE_DELTA) return 1;
    if (arch == ARCH_FULL9) return 1;
    if (arch == ARCH_NO_RLE8) return mode != MODE_RLE;
    if (arch == ARCH_PAL7) return mode == MODE_FOR || mode == MODE_PAL2 || mode == MODE_PAL3;
    if (arch == ARCH_SIMPLE6) return mode == MODE_FOR || mode == MODE_MASK;
    if (arch == ARCH_CORE5) return mode == MODE_FOR;
    if (arch == ARCH_PAL6_NO_FOR) return mode == MODE_PAL2 || mode == MODE_PAL3;
    if (arch == ARCH_CORE4) return 0;
    return 0;
}

int getFixedIdLength(int arch) {
    if (arch == ARCH_FULL9) return 4;
    if (arch == ARCH_NO_RLE8) return 3;
    if (arch == ARCH_PAL7) return 3;
    if (arch == ARCH_SIMPLE6) return 3;
    if (arch == ARCH_CORE5) return 3;
    if (arch == ARCH_PAL6_NO_FOR) return 3;
    if (arch == ARCH_CORE4) return 2;
    return 4;
}

int isModeEligible(int mode, int n, int x0, int x1, int x2, int x3) {
    if (mode == MODE_RAW) return 1;
    if (mode == MODE_CONST) {
        if (n == 2 && x1 == x0) return 1;
        if (n == 3 && x1 == x0 && x2 == x0) return 1;
        if (n == 4 && x1 == x0 && x2 == x0 && x3 == x0) return 1;
        return 0;
    }
    if (mode == MODE_AP) {
        if (n < 2) return 0;
        int d = x1 - x0;
        if (n >= 3 && (x2 - x1) != d) return 0;
        if (n >= 4 && (x3 - x2) != d) return 0;
        int k = calcularK(n, x0, x1, x2, x3);
        if (k == 1) return 0; // Constants are handled by CONST
        return 1;
        return 0;
    }
    if (mode == MODE_FOR) {
        int max = x0; int min = x0;
        if (n >= 2) { if (x1 > max) max = x1; if (x1 < min) min = x1; }
        if (n >= 3) { if (x2 > max) max = x2; if (x2 < min) min = x2; }
        if (n >= 4) { if (x3 > max) max = x3; if (x3 < min) min = x3; }
        int R = max - min;
        int kF = bitsUnsigned(R);
        if (kF == 0 || kF > 8) return 0;
        return 1;
    }
    if (mode == MODE_DELTA) {
        int z_max = 0;
        if (n >= 2) {
            int d = x1 - x0; int z = (d >= 0) ? 2*d : -2*d - 1;
            if (z > z_max) z_max = z;
        }
        if (n >= 3) {
            int d = x2 - x1; int z = (d >= 0) ? 2*d : -2*d - 1;
            if (z > z_max) z_max = z;
        }
        if (n >= 4) {
            int d = x3 - x2; int z = (d >= 0) ? 2*d : -2*d - 1;
            if (z > z_max) z_max = z;
        }
        int kD = bitsUnsigned(z_max);
        if (kD == 0 || kD >= 9) return 0;
        return 1;
    }
    if (mode == MODE_RLE) {
        return 1;
    }
    if (mode == MODE_MASK) {
        return 1;
    }
    if (mode == MODE_PAL2) {
        int k = calcularK(n, x0, x1, x2, x3);
        return (k == 2);
    }
    if (mode == MODE_PAL3) {
        int k = calcularK(n, x0, x1, x2, x3);
        return (k == 3);
    }
    return 0;
}

int getDiagnosticCost(int mode, int n, int x0, int x1, int x2, int x3) {
    if (mode == MODE_RAW) return custoRaw(n);
    if (mode == MODE_CONST) return custoConst(n, x0, x1, x2, x3);
    if (mode == MODE_AP) return custoAp(n, x0, x1, x2, x3);
    if (mode == MODE_FOR) return custoFor(n, x0, x1, x2, x3);
    if (mode == MODE_DELTA) return custoDelta(n, x0, x1, x2, x3);
    if (mode == MODE_RLE) return custoRle(n, x0, x1, x2, x3);
    if (mode == MODE_MASK) return custoMask(n, x0, x1, x2, x3);
    if (mode == MODE_PAL2) return custoPal2(n, x0, x1, x2, x3);
    if (mode == MODE_PAL3) return custoPal3e(n, x0, x1, x2, x3);
    return 999999;
}
