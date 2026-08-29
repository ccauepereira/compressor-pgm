#include <stdio.h>
#include "framing_benchmark.h"

void reportMicroCorpus(int arch, int B, int isPrefix, unsigned long long packedLengths, const char* archName) {
    int activeMask = getActiveMask(arch);
    
    int ds_indices[] = {15, 16, 17, 18, 19, 20, 21};
    int N_vals[] = {4, 4, 4, 10, 10, 10, 9};
    const char* names[] = {"CAUE", "AAAA", "ABCD", "AAAACCCDDB", "AAAAAAAAAA", "ABABABABAB", "ABCABCABC"};
    
    // Test for N_U16
    int L_N = 16;
    
    for (int i=0; i<7; i++) {
        struct EvalResult r;
        resetEvalResult(&r);
        
        evaluateDataset(ds_indices[i], N_vals[i], B, arch, packedLengths, activeMask, 0, &r);
        
        unsigned long long rawPath = L_N + 1 + 8ULL * N_vals[i];
        unsigned long long adaptivePath = L_N + 1 + 0 + r.blockBits; // L_B = 0
        
        unsigned long long logical = adaptivePath;
        int bypass = 0;
        if (rawPath < adaptivePath) { logical = rawPath; bypass = 1; }
        
        unsigned long long padding = (8ULL - (logical % 8ULL)) % 8ULL;
        unsigned long long storage = logical + padding;
        
        printf("MICRO;ARCH=%s;B=%d;IDS=%s;STRING=%s;N=%d;BLOCK_BITS=%llu;LOGICAL=%llu;STORAGE=%llu;BYPASS=%d\n",
               archName, B, isPrefix ? "PREFIX" : "FIXED", names[i], N_vals[i],
               r.blockBits, logical, storage, bypass);
    }
}
