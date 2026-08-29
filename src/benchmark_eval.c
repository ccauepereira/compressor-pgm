#include <stdio.h>
#include "framing_benchmark.h"
#include "custos.h"

extern int lcg_estado;
int gerarValor(int datasetIndex, int indice);


void resetEvalResult(struct EvalResult *r) {
    r->originalBits = 0;
    r->blockBits = 0;
    for(int i=0; i<9; i++) r->freq[i] = 0;
}

void evaluateDataset(int datasetIndex, int N, int B, int arch, unsigned long long packedLengths, int activeMask, int isHoldout, struct EvalResult *r) {
    if (datasetIndex == 13 && isHoldout) {
        lcg_estado = 91;
    } else if (datasetIndex == 13 && !isHoldout) {
        lcg_estado = 37;
    }
    
    int processados = 0;
    while (processados < N) {
        int n = B;
        if (processados + n > N) n = N - processados;
        
        int x0=0, x1=0, x2=0, x3=0;
        int i0 = processados;
        int i1 = processados+1;
        int i2 = processados+2;
        int i3 = processados+3;
        
        if (isHoldout && datasetIndex != 13) {
            i0 += 137; i1 += 137; i2 += 137; i3 += 137;
        }
        
        x0 = gerarValor(datasetIndex, i0);
        if (n >= 2) x1 = gerarValor(datasetIndex, i1);
        if (n >= 3) x2 = gerarValor(datasetIndex, i2);
        if (n >= 4) x3 = gerarValor(datasetIndex, i3);
        
        r->originalBits += n * 8;
        
        int bestCost = -1;
        int bestMode = -1;
        
        for (int m = 0; m < 9; m++) {
            if ((activeMask & (1<<m)) && isModeEligible(m, n, x0, x1, x2, x3)) {
                int cost = getDiagnosticCost(m, n, x0, x1, x2, x3) + getLength(packedLengths, m);
                if (bestCost == -1 || cost < bestCost) {
                    bestCost = cost;
                    bestMode = m;
                }
            }
        }
        
        r->blockBits += bestCost;
        if (bestMode >= 0 && bestMode < 9) {
            r->freq[bestMode]++;
        }
        
        processados += n;
    }
}

unsigned long long runIterativeHuffman(int arch, int B, unsigned long long *bestLengthsOut) {
    int activeMask = getActiveMask(arch);
    int fixedLen = getFixedIdLength(arch);
    unsigned long long currentPacked = 0;
    for (int i=0; i<9; i++) {
        if (activeMask & (1<<i)) currentPacked = setLength(currentPacked, i, fixedLen);
    }
    
    unsigned long long bestPacked = currentPacked;
    unsigned long long bestTrainBlockBits = -1ULL;
    int bestMaxLen = 0;
    
    unsigned long long history[16];
    int it;
    for (it = 0; it < 16; it++) {
        history[it] = currentPacked;
        
        struct EvalResult r;
        resetEvalResult(&r);
        
        for (int ds = 1; ds <= 14; ds++) {
            struct EvalResult ds_r;
            resetEvalResult(&ds_r);
            evaluateDataset(ds, 12000, B, arch, currentPacked, activeMask, 0, &ds_r);
            r.blockBits += ds_r.blockBits;
            for(int m=0; m<9; m++) r.freq[m] += ds_r.freq[m];
        }
        
        int maxLen = 0;
        for (int m = 0; m < 9; m++) {
            if (activeMask & (1<<m)) {
                int l = getLength(currentPacked, m);
                if (l > maxLen) maxLen = l;
            }
        }
        
        int isBetter = 0;
        if (bestTrainBlockBits == -1ULL || r.blockBits < bestTrainBlockBits) {
            isBetter = 1;
        } else if (r.blockBits == bestTrainBlockBits) {
            if (maxLen < bestMaxLen) {
                isBetter = 1;
            } else if (maxLen == bestMaxLen) {
                for(int m=0; m<9; m++) {
                    if (activeMask & (1<<m)) {
                        int l1 = getLength(currentPacked, m);
                        int l2 = getLength(bestPacked, m);
                        if (l1 < l2) { isBetter = 1; break; }
                        if (l1 > l2) { break; }
                    }
                }
            }
        }
        
        if (isBetter || it == 0) {
            bestTrainBlockBits = r.blockBits;
            bestPacked = currentPacked;
            bestMaxLen = maxLen;
        }
        
        unsigned long long nextPacked = buildHuffman(r.freq, activeMask);
        
        if (nextPacked == currentPacked) {
            printf("iterations = %d\nconvergence = STABLE\n", it + 1);
            *bestLengthsOut = bestPacked;
            return bestPacked;
        }
        
        if (it >= 1 && nextPacked == history[it-1]) {
            printf("iterations = %d\nconvergence = TWO_CYCLE\n", it + 1);
            *bestLengthsOut = bestPacked;
            return bestPacked;
        }
        
        currentPacked = nextPacked;
    }
    
    printf("iterations = 16\nconvergence = LIMIT\n");
    *bestLengthsOut = bestPacked;
    return bestPacked;
}
