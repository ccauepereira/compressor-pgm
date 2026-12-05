#include "custos.h"

int bitsUnsigned(int v) {
    if (v == 0) return 0;
    int b = 0;
    while (v > 0) {
        b++;
        v >>= 1;
    }
    return b;
}

int bitsStates(int S) {
    if (S <= 1) return 0;
    int b = 0;
    int val = S - 1;
    while (val > 0) {
        b++;
        val >>= 1;
    }
    return b;
}

int potenciaInteira(int base, int expoente) {
    int res = 1;
    for (int i = 0; i < expoente; i++) {
        res *= base;
    }
    return res;
}

int calcularK(int n, int x0, int x1, int x2, int x3) {
    int K = 1;
    if (n >= 2) {
        if (x1 != x0) K++;
    }
    if (n >= 3) {
        if (x2 != x0 && x2 != x1) K++;
    }
    if (n >= 4) {
        if (x3 != x0 && x3 != x1 && x3 != x2) K++;
    }
    return K;
}

int custoRaw(int n) {
    return 8 * n;
}

int custoConst(int n, int x0, int x1, int x2, int x3) {
    if (n == 1) return 8;
    if (n == 2 && x0 == x1) return 8;
    if (n == 3 && x0 == x1 && x1 == x2) return 8;
    if (n >= 4 && x0 == x1 && x1 == x2 && x2 == x3) return 8;
    return -1;
}

int custoAp(int n, int x0, int x1, int x2, int x3) {
    if (n < 2) return -1;
    
    int d = 0;
    if (n >= 2) d = x1 - x0;
    
    if (n >= 3 && (x2 - x1) != d) return -1;
    if (n >= 4 && (x3 - x2) != d) return -1;
    
    int q = n - 1;
    int d_min = -(x0 / q);
    int d_max = (255 - x0) / q;
    
    int S_d = d_max - d_min + 1;
    int b_d = bitsStates(S_d);
    
    return 8 + b_d;
}

int custoFor(int n, int x0, int x1, int x2, int x3) {
    int minimo = x0;
    int maximo = x0;
    
    if (n >= 2) {
        if (x1 < minimo) minimo = x1;
        if (x1 > maximo) maximo = x1;
    }
    if (n >= 3) {
        if (x2 < minimo) minimo = x2;
        if (x2 > maximo) maximo = x2;
    }
    if (n >= 4) {
        if (x3 < minimo) minimo = x3;
        if (x3 > maximo) maximo = x3;
    }
    
    int R = maximo - minimo;
    int k_F = bitsUnsigned(R);
    return 11 + n * k_F;
}

int custoDelta(int n, int x0, int x1, int x2, int x3) {
    int z_max = 0;
    
    if (n >= 2) {
        int d = x1 - x0;
        int z;
        if (d >= 0) z = 2 * d;
        else z = -2 * d - 1;
        if (z > z_max) z_max = z;
    }
    if (n >= 3) {
        int d = x2 - x1;
        int z;
        if (d >= 0) z = 2 * d;
        else z = -2 * d - 1;
        if (z > z_max) z_max = z;
    }
    if (n >= 4) {
        int d = x3 - x2;
        int z;
        if (d >= 0) z = 2 * d;
        else z = -2 * d - 1;
        if (z > z_max) z_max = z;
    }
    
    int k_D = bitsUnsigned(z_max);
    
    if (k_D >= 9) return -2;
    
    return 11 + (n - 1) * k_D;
}

int custoRle(int n, int x0, int x1, int x2, int x3) {
    int R = 1;
    
    if (n >= 2 && x1 != x0) R++;
    if (n >= 3 && x2 != x1) R++;
    if (n >= 4 && x3 != x2) R++;
    
    int b_L = bitsStates(n);
    return R * (8 + b_L);
}

int custoMask(int n, int x0, int x1, int x2, int x3) {
    int C = 0;
    
    if (n >= 2 && x1 != x0) C++;
    if (n >= 3 && x2 != x1) C++;
    if (n >= 4 && x3 != x2) C++;
    
    return 8 + (n - 1) + 8 * C;
}

int custoPal2(int n, int x0, int x1, int x2, int x3) {
    if (n < 1) return -1;
    int K = calcularK(n, x0, x1, x2, x3);
    if (K != 2) return -1;
    
    int S = (1 << (n - 1)) - 1; // 2^(n-1) - 1
    int structuralBits = bitsStates(S);
    
    return 16 + structuralBits;
}

int custoPal3e(int n, int x0, int x1, int x2, int x3) {
    if (n < 1) return -1;
    int K = calcularK(n, x0, x1, x2, x3);
    if (K != 3) return -1;
    
    int term1 = potenciaInteira(3, n);
    int term2 = 3 * potenciaInteira(2, n);
    int S = (term1 - term2 + 3) / 6;
    
    int structuralBits = bitsStates(S);
    
    return 24 + structuralBits;
}
