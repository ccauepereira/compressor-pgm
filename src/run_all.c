#include <stdio.h>
#include "framing_benchmark.h"

// Forward declarations
void reportArchDataset(int arch, int B, int isHoldout, int isPrefix, unsigned long long packedLengths, const char* archName);
void reportDynamicB(int arch, int isHoldout, int isPrefix, unsigned long long packedB2, unsigned long long packedB3, unsigned long long packedB4, const char* archName);
void reportMicroCorpus(int arch, int B, int isPrefix, unsigned long long packedLengths, const char* archName);

const char* archNames[] = {
    "FULL9",
    "NO_RLE8",
    "PAL7",
    "SIMPLE6",
    "CORE5",
    "PAL6_NO_FOR",
    "CORE4"
};

void runAllArchitectures() {
    for (int arch = 0; arch < 7; arch++) {
        printf("========================================\n");
        printf("ARCH: %s\n", archNames[arch]);
        
        int activeMask = getActiveMask(arch);
        int fixedLen = getFixedIdLength(arch);
        unsigned long long packedFixed = 0;
        for (int i=0; i<9; i++) {
            if (activeMask & (1<<i)) packedFixed = setLength(packedFixed, i, fixedLen);
        }
        
        unsigned long long bestPackedB2, bestPackedB3, bestPackedB4;
        
        for (int B = 2; B <= 4; B++) {
            printf("--- B = %d ---\n", B);
            
            // FIXED
            reportArchDataset(arch, B, 0, 0, packedFixed, archNames[arch]);
            reportArchDataset(arch, B, 1, 0, packedFixed, archNames[arch]);
            
            // PREFIX
            unsigned long long bestPacked;
            runIterativeHuffman(arch, B, &bestPacked);
            
            reportArchDataset(arch, B, 0, 1, bestPacked, archNames[arch]);
            reportArchDataset(arch, B, 1, 1, bestPacked, archNames[arch]);
            
            if (B == 2) bestPackedB2 = bestPacked;
            else if (B == 3) bestPackedB3 = bestPacked;
            else if (B == 4) bestPackedB4 = bestPacked;
        }
        
        printf("--- DYNAMIC B ---\n");
        reportDynamicB(arch, 0, 0, packedFixed, packedFixed, packedFixed, archNames[arch]);
        reportDynamicB(arch, 1, 0, packedFixed, packedFixed, packedFixed, archNames[arch]);
        
        reportDynamicB(arch, 0, 1, bestPackedB2, bestPackedB3, bestPackedB4, archNames[arch]);
        reportDynamicB(arch, 1, 1, bestPackedB2, bestPackedB3, bestPackedB4, archNames[arch]);
        for (int B = 2; B <= 4; B++) {
            reportMicroCorpus(arch, B, 0, packedFixed, archNames[arch]);
            unsigned long long bp = (B==2) ? bestPackedB2 : ((B==3) ? bestPackedB3 : bestPackedB4);
            reportMicroCorpus(arch, B, 1, bp, archNames[arch]);
        }
    }
}

int main() {
    runAllArchitectures();
    return 0;
}
