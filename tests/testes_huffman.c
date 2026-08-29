#include <stdio.h>
#include "../src/framing_benchmark.h"

int testPrefixCollision(unsigned long long packed, int activeMask) {
    for (int i=0; i<9; i++) {
        if (activeMask & (1<<i)) {
            for (int j=0; j<9; j++) {
                if (i != j && (activeMask & (1<<j))) {
                    int lenI = getLength(packed, i);
                    int lenJ = getLength(packed, j);
                    if (lenI <= lenJ) {
                        int codeI = getCanonicalCode(packed, activeMask, i);
                        int codeJ = getCanonicalCode(packed, activeMask, j);
                        if ((codeJ >> (lenJ - lenI)) == codeI) return 1;
                    }
                }
            }
        }
    }
    return 0;
}

int main() {
    int erros = 0;
    
    // Kraft tests
    unsigned long long p1 = 0;
    p1 = setLength(p1, 0, 1);
    p1 = setLength(p1, 1, 2);
    p1 = setLength(p1, 2, 3);
    p1 = setLength(p1, 3, 3);
    int mask1 = 15; // 0..3 active
    if (!isKraftValid(p1, mask1)) { printf("Erro Kraft: 1,2,3,3 deveria ser valido\n"); erros++; }
    
    unsigned long long p2 = 0;
    p2 = setLength(p2, 0, 1);
    p2 = setLength(p2, 1, 2);
    p2 = setLength(p2, 2, 2);
    int mask2 = 7;
    if (!isKraftValid(p2, mask2)) { printf("Erro Kraft: 1,2,2 deveria ser valido\n"); erros++; }
    
    unsigned long long p3 = 0;
    p3 = setLength(p3, 0, 1);
    p3 = setLength(p3, 1, 2);
    p3 = setLength(p3, 2, 2);
    p3 = setLength(p3, 3, 3);
    int mask3 = 15;
    if (isKraftValid(p3, mask3)) { printf("Erro Kraft: 1,2,2,3 NAO deveria ser valido\n"); erros++; }
    
    // Huffman build test
    unsigned long long freq[9] = {100, 50, 10, 10, 0, 0, 0, 0, 0};
    int am = 15;
    unsigned long long huff = buildHuffman(freq, am);
    if (!isKraftValid(huff, am)) { printf("Erro: huffman gerou codigo invalido\n"); erros++; }
    if (testPrefixCollision(huff, am)) { printf("Erro: colisao prefixal\n"); erros++; }
    
    // Check known codes
    int c0 = getCanonicalCode(huff, am, 0);
    int c1 = getCanonicalCode(huff, am, 1);
    int c2 = getCanonicalCode(huff, am, 2);
    int c3 = getCanonicalCode(huff, am, 3);
    printf("Huffman lengths: %d %d %d %d\n", getLength(huff, 0), getLength(huff, 1), getLength(huff, 2), getLength(huff, 3));
    printf("Codes: %d %d %d %d\n", c0, c1, c2, c3);
    
    if (erros == 0) printf("HUFFMAN TESTS PASS\n");
    return erros;
}
