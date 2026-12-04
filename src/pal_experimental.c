#include "pal_experimental.h"

int pal2ObterB(int n, int x0, int x1, int x2, int x3) {
    if (n >= 2 && x1 != x0) return x1;
    if (n >= 3 && x2 != x0) return x2;
    if (n >= 4 && x3 != x0) return x3;
    return -1;
}

int pal2Rank(int n, int x0, int x1, int x2, int x3) {
    int b = pal2ObterB(n, x0, x1, x2, x3);
    int mask = 0;
    
    if (n >= 2) {
        int bit = 0;
        if (x1 == b) bit = 1;
        mask = (mask << 1) | bit;
    }
    if (n >= 3) {
        int bit = 0;
        if (x2 == b) bit = 1;
        mask = (mask << 1) | bit;
    }
    if (n >= 4) {
        int bit = 0;
        if (x3 == b) bit = 1;
        mask = (mask << 1) | bit;
    }
    
    return mask - 1;
}

int pal2DecodificarValor(int n, int a, int b, int rank, int posicao) {
    if (posicao == 0) return a;
    
    int mask = rank + 1;
    int shift = n - 1 - posicao;
    int bit = (mask >> shift) & 1;
    
    if (bit) return b;
    return a;
}

int pal3ObterB(int n, int x0, int x1, int x2, int x3) {
    if (n >= 2 && x1 != x0) return x1;
    if (n >= 3 && x2 != x0) return x2;
    if (n >= 4 && x3 != x0) return x3;
    return -1;
}

int pal3ObterC(int n, int x0, int x1, int x2, int x3) {
    int a = x0;
    int b = pal3ObterB(n, x0, x1, x2, x3);
    if (n >= 3 && x2 != a && x2 != b) return x2;
    if (n >= 4 && x3 != a && x3 != b) return x3;
    return -1;
}

int pal3Rank(int n, int x0, int x1, int x2, int x3) {
    if (n == 3) return 0;
    if (n == 4) {
        int a = x0;
        int b = pal3ObterB(n, x0, x1, x2, x3);
        int c = pal3ObterC(n, x0, x1, x2, x3);
        
        if (x1 == a && x2 == b && x3 == c) return 0;
        if (x1 == b && x2 == a && x3 == c) return 1;
        if (x1 == b && x2 == b && x3 == c) return 2;
        if (x1 == b && x2 == c && x3 == a) return 3;
        if (x1 == b && x2 == c && x3 == b) return 4;
        if (x1 == b && x2 == c && x3 == c) return 5;
    }
    return -1;
}

int pal3DecodificarValor(int n, int a, int b, int c, int rank, int posicao) {
    if (posicao == 0) return a;
    if (n == 3) {
        if (posicao == 1) return b;
        if (posicao == 2) return c;
    }
    if (n == 4) {
        if (rank == 0) {
            if (posicao == 1) return a;
            if (posicao == 2) return b;
            if (posicao == 3) return c;
        } else if (rank == 1) {
            if (posicao == 1) return b;
            if (posicao == 2) return a;
            if (posicao == 3) return c;
        } else if (rank == 2) {
            if (posicao == 1) return b;
            if (posicao == 2) return b;
            if (posicao == 3) return c;
        } else if (rank == 3) {
            if (posicao == 1) return b;
            if (posicao == 2) return c;
            if (posicao == 3) return a;
        } else if (rank == 4) {
            if (posicao == 1) return b;
            if (posicao == 2) return c;
            if (posicao == 3) return b;
        } else if (rank == 5) {
            if (posicao == 1) return b;
            if (posicao == 2) return c;
            if (posicao == 3) return c;
        }
    }
    return -1;
}
