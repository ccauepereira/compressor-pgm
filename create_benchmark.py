with open("src/benchmark.c", "w") as f:
    f.write("""#include <stdio.h>
#include "custos.h"

int lcg_estado = 37;

int gerarValor(int datasetIndex, int indice) {
    if (datasetIndex == 1) {
        int segmento = indice / 12;
        int variante = segmento % 6;
        if (variante == 0) return 0;
        if (variante == 1) return 1;
        if (variante == 2) return 127;
        if (variante == 3) return 128;
        if (variante == 4) return 254;
        if (variante == 5) return 255;
    } else if (datasetIndex == 2) {
        int posicao = indice % 12;
        int variante = (indice / 12) % 6;
        if (variante == 0) return 0 + posicao;
        if (variante == 1) return 255 - posicao;
        if (variante == 2) return 20 + 2 * posicao;
        if (variante == 3) return 235 - 2 * posicao;
        if (variante == 4) return 5 * posicao;
        if (variante == 5) return 255 - 5 * posicao;
    } else if (datasetIndex == 3) {
        int posicao = indice % 12;
        int variante = (indice / 12) % 6;
        int val = 0;
        if (variante == 0) val = 0 + posicao;
        else if (variante == 1) val = 255 - posicao;
        else if (variante == 2) val = 20 + 2 * posicao;
        else if (variante == 3) val = 235 - 2 * posicao;
        else if (variante == 4) val = 5 * posicao;
        else if (variante == 5) val = 255 - 5 * posicao;
        
        if (posicao == 6) {
            if (variante == 0) val += 3;
            else if (variante == 1) val -= 3;
            else if (variante == 2) val += 3;
            else if (variante == 3) val -= 3;
            else if (variante == 4) val += 3;
            else if (variante == 5) val -= 3;
        }
        return val;
    } else if (datasetIndex == 4) {
        int segmento = indice / 12;
        int base_idx = segmento % 4;
        int base = 0;
        if (base_idx == 0) base = 0;
        else if (base_idx == 1) base = 64;
        else if (base_idx == 2) base = 128;
        else if (base_idx == 3) base = 192;
        
        int posicao = indice % 12;
        int offset_idx = posicao % 8;
        int offset = 0;
        switch(offset_idx) {
            case 0: offset = 0; break;
            case 1: offset = 3; break;
            case 2: offset = 1; break;
            case 3: offset = 2; break;
            case 4: offset = 3; break;
            case 5: offset = 0; break;
            case 6: offset = 2; break;
            case 7: offset = 1; break;
        }
        return base + offset;
    } else if (datasetIndex == 5) {
        int p = indice % 42;
        if (p <= 21) return 100 + p;
        else return 142 - p;
    } else if (datasetIndex == 6) {
        int p = indice % 42;
        int val2;
        if (p <= 21) val2 = 100 + p;
        else val2 = 142 - p;
        if (indice % 97 == 0) val2 = 250;
        else if (indice % 193 == 0) val2 = 0;
        return val2;
    } else if (datasetIndex == 7) {
        int run = indice / 3;
        int simbolo = run % 4;
        if (simbolo == 0) return 10;
        if (simbolo == 1) return 200;
        if (simbolo == 2) return 50;
        if (simbolo == 3) return 150;
    } else if (datasetIndex == 8) {
        int run = indice / 7;
        int simbolo = run % 4;
        if (simbolo == 0) return 10;
        if (simbolo == 1) return 200;
        if (simbolo == 2) return 50;
        if (simbolo == 3) return 150;
    } else if (datasetIndex == 9) {
        if (indice % 2 == 0) return 0;
        return 255;
    } else if (datasetIndex == 10) {
        int g = indice / 5;
        if (g % 2 == 0) return 100;
        return 101;
    } else if (datasetIndex == 11) {
        int m = indice % 3;
        if (m == 0) return 10;
        if (m == 1) return 200;
        if (m == 2) return 50;
    } else if (datasetIndex == 12) {
        int m = indice % 4;
        if (m == 0) return 0;
        if (m == 1) return 255;
        if (m == 2) return 1;
        if (m == 3) return 254;
    } else if (datasetIndex == 13) {
        lcg_estado = (109 * lcg_estado + 89) % 256;
        return lcg_estado;
    } else if (datasetIndex == 14) {
        int variante = (indice / 12) % 6;
        int posicao = indice % 12;
        if (variante == 0) {
            return 65;
        } else if (variante == 1) {
            if (posicao % 2 == 0) return 65;
            return 66;
        } else if (variante == 2) {
            int m = posicao % 3;
            if (m == 0) return 65;
            if (m == 1) return 66;
            return 67;
        } else if (variante == 3) {
            int m = posicao % 4;
            if (m == 0) return 65;
            if (m == 1) return 66;
            if (m == 2) return 67;
            return 68;
        } else if (variante == 4) {
            if (posicao < 4) return 65;
            if (posicao < 7) return 67;
            if (posicao < 9) return 68;
            if (posicao == 9) return 66;
            return 65;
        } else if (variante == 5) {
            int m = posicao % 4;
            if (m == 0) return 67;
            if (m == 1) return 65;
            if (m == 2) return 85;
            return 69;
        }
    } else if (datasetIndex >= 15 && datasetIndex <= 21) {
        // Micro-corpus
        if (datasetIndex == 15) { // CAUE
            if (indice == 0) return 67;
            if (indice == 1) return 65;
            if (indice == 2) return 85;
            if (indice == 3) return 69;
        } else if (datasetIndex == 16) { // AAAA
            return 65;
        } else if (datasetIndex == 17) { // ABCD
            if (indice == 0) return 65;
            if (indice == 1) return 66;
            if (indice == 2) return 67;
            if (indice == 3) return 68;
        } else if (datasetIndex == 18) { // AAAACCCDDB
            if (indice < 4) return 65;
            if (indice < 7) return 67;
            if (indice < 9) return 68;
            if (indice == 9) return 66;
        } else if (datasetIndex == 19) { // AAAAAAAAAA
            return 65;
        } else if (datasetIndex == 20) { // ABABABABAB
            if (indice % 2 == 0) return 65;
            return 66;
        } else if (datasetIndex == 21) { // ABCABCABC
            int m = indice % 3;
            if (m == 0) return 65;
            if (m == 1) return 66;
            return 67;
        }
    }
    return 0;
}

void printDatasetName(int datasetIndex) {
    switch (datasetIndex) {
        case 1: printf("CONST_SEGMENTADO"); break;
        case 2: printf("AP_EXATA"); break;
        case 3: printf("QUASE_AP"); break;
        case 4: printf("FAIXA_ESTREITA"); break;
        case 5: printf("DELTA_SUAVE_TRIANGULAR"); break;
        case 6: printf("SENSOR_COM_PICOS"); break;
        case 7: printf("RUNS_CURTOS"); break;
        case 8: printf("RUNS_LONGOS"); break;
        case 9: printf("PAL2_ALTERNADO_AMPLA"); break;
        case 10: printf("PAL2_AGRUPADO_ESTREITA"); break;
        case 11: printf("PAL3_CICLICA_AMPLA"); break;
        case 12: printf("ADVERSARIAL_4_DISTINTOS"); break;
        case 13: printf("MISTURA_LCG_256"); break;
        case 14: printf("ASCII_ESTRUTURADO"); break;
        case 15: printf("CAUE"); break;
        case 16: printf("AAAA"); break;
        case 17: printf("ABCD"); break;
        case 18: printf("AAAACCCDDB"); break;
        case 19: printf("AAAAAAAAAA"); break;
        case 20: printf("ABABABABAB"); break;
        case 21: printf("ABCABCABC"); break;
        default: printf("DESCONHECIDO"); break;
    }
}
""")
