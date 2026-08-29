#include <stdio.h>
#include "framing_benchmark.h"
#include "custos.h"

void reportDynamicB(int arch, int isHoldout, int isPrefix, unsigned long long packedB2, unsigned long long packedB3, unsigned long long packedB4, const char* archName) {
    int activeMask = getActiveMask(arch);
    
    unsigned long long totalLogical = 0;
    unsigned long long totalStorage = 0;
    
    int L_N = 16;
    int L_B = 2;
    int countB2 = 0, countB3 = 0, countB4 = 0;
    
    for (int ds = 1; ds <= 14; ds++) {
        struct EvalResult r2, r3, r4;
        resetEvalResult(&r2); resetEvalResult(&r3); resetEvalResult(&r4);
        
        evaluateDataset(ds, 12000, 2, arch, packedB2, activeMask, isHoldout, &r2);
        evaluateDataset(ds, 12000, 3, arch, packedB3, activeMask, isHoldout, &r3);
        evaluateDataset(ds, 12000, 4, arch, packedB4, activeMask, isHoldout, &r4);
        
        unsigned long long bestBlockBits = r2.blockBits;
        int bestB = 2;
        if (r3.blockBits < bestBlockBits) { bestBlockBits = r3.blockBits; bestB = 3; }
        if (r4.blockBits < bestBlockBits) { bestBlockBits = r4.blockBits; bestB = 4; }
        
        if (bestB == 2) countB2++;
        else if (bestB == 3) countB3++;
        else countB4++;
        
        unsigned long long rawPath = L_N + 1 + 8ULL * 12000;
        unsigned long long adaptivePath = L_N + 1 + L_B + bestBlockBits;
        
        unsigned long long logical = adaptivePath;
        if (rawPath < adaptivePath) logical = rawPath;
        
        unsigned long long padding = (8ULL - (logical % 8ULL)) % 8ULL;
        unsigned long long storage = logical + padding;
        
        totalLogical += logical;
        totalStorage += storage;
    }
    
    printf("DYNAMIC;ARCH=%s;IDS=%s;CORPUS=%s;B2_COUNT=%d;B3_COUNT=%d;B4_COUNT=%d;LOGICAL=%llu;STORAGE=%llu\n",
           archName, isPrefix ? "PREFIX" : "FIXED",
           isHoldout ? "HOLDOUT" : "TRAIN",
           countB2, countB3, countB4, totalLogical, totalStorage);
}
