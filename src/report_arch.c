#include <stdio.h>
#include "framing_benchmark.h"
#include "custos.h"

// Note: assumes N=12000
void reportArchDataset(int arch, int B, int isHoldout, int isPrefix, unsigned long long packedLengths, const char* archName) {
    int activeMask = getActiveMask(arch);
    
    struct EvalResult total_r;
    resetEvalResult(&total_r);
    
    unsigned long long totalLogical = 0;
    unsigned long long totalStorage = 0;
    
    // N_U16 = 16 bits. L_B = 0. hasBypass = 1. (Standard reporting config)
    int L_N = 16;
    int L_B = 0;
    
    for (int ds = 1; ds <= 14; ds++) {
        struct EvalResult ds_r;
        resetEvalResult(&ds_r);
        evaluateDataset(ds, 12000, B, arch, packedLengths, activeMask, isHoldout, &ds_r);
        
        total_r.blockBits += ds_r.blockBits;
        total_r.originalBits += ds_r.originalBits;
        for(int m=0; m<9; m++) total_r.freq[m] += ds_r.freq[m];
        
        unsigned long long rawPath = L_N + 1 + 8ULL * 12000;
        unsigned long long adaptivePath = L_N + 1 + L_B + ds_r.blockBits;
        
        unsigned long long logical = adaptivePath;
        if (rawPath < adaptivePath) logical = rawPath;
        
        unsigned long long padding = (8ULL - (logical % 8ULL)) % 8ULL;
        unsigned long long storage = logical + padding;
        
        totalLogical += logical;
        totalStorage += storage;
    }
    
    printf("RESULT;ARCH=%s;B=%d;IDS=%s;CORPUS=%s;BLOCK_BITS=%llu;LOGICAL=%llu;STORAGE=%llu\n",
           archName, B, isPrefix ? "PREFIX" : "FIXED",
           isHoldout ? "HOLDOUT" : "TRAIN",
           total_r.blockBits, totalLogical, totalStorage);
           
    // Print prefix codebook if train and prefix
    if (!isHoldout && isPrefix) {
        for (int m = 0; m < 9; m++) {
            if (activeMask & (1<<m)) {
                int len = getLength(packedLengths, m);
                int code = getCanonicalCode(packedLengths, activeMask, m);
                printf("CODE;ARCH=%s;B=%d;MODE=%d;LEN=%d;CODE=%d;FREQ=%llu\n",
                       archName, B, m, len, code, total_r.freq[m]);
            }
        }
    }
}
