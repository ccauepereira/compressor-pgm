#include <stdio.h>
#include "framing_benchmark.h"

unsigned long long setLength(unsigned long long packed, int mode, int len) {
    unsigned long long mask = ~(0xFULL << (mode * 4));
    return (packed & mask) | ((unsigned long long)len << (mode * 4));
}

int getLength(unsigned long long packed, int mode) {
    return (packed >> (mode * 4)) & 0xFULL;
}

int getActiveMask(int arch) {
    int mask = 0;
    for (int i=0; i<9; i++) {
        if (isModeActive(arch, i)) mask |= (1<<i);
    }
    return mask;
}

int isKraftValid(unsigned long long packed, int activeMask) {
    int maxLen = 0;
    for (int i=0; i<9; i++) {
        if ((activeMask & (1<<i))) {
            int len = getLength(packed, i);
            if (len > maxLen) maxLen = len;
        }
    }
    if (maxLen > 8) return 0;
    
    unsigned long long sum = 0;
    for (int i=0; i<9; i++) {
        if ((activeMask & (1<<i))) {
            int len = getLength(packed, i);
            if (len > 0) {
                sum += (1ULL << (maxLen - len));
            } else {
                return 0; // length 0
            }
        }
    }
    return sum <= (1ULL << maxLen);
}

int getCanonicalCode(unsigned long long packed, int activeMask, int targetMode) {
    int currentCode = 0;
    int currentLen = 0;
    
    for (int l = 1; l <= 8; l++) {
        for (int m = 0; m < 9; m++) {
            if ((activeMask & (1<<m))) {
                if (getLength(packed, m) == l) {
                    if (currentLen == 0) {
                        currentLen = l;
                    } else {
                        currentCode = (currentCode + 1) << (l - currentLen);
                        currentLen = l;
                    }
                    if (m == targetMode) return currentCode;
                }
            }
        }
    }
    return -1;
}

unsigned long long buildHuffman(unsigned long long freq[9], int activeMask) {
    unsigned long long w[9];
    int active[9];
    int maskSlot[9];
    int lenSlot[9];
    
    for (int i=0; i<9; i++) {
        w[i] = freq[i];
        active[i] = (activeMask & (1<<i)) ? 1 : 0;
        maskSlot[i] = (1<<i);
        lenSlot[i] = 0;
    }
    
    int activeCount = 0;
    for (int i=0; i<9; i++) {
        if (active[i]) activeCount++;
    }
    
    if (activeCount == 0) return 0;
    if (activeCount == 1) {
        for (int i=0; i<9; i++) {
            if (active[i]) lenSlot[i] = 1;
        }
    }
    
    while (activeCount > 1) {
        int min1 = -1, min2 = -1;
        for (int i=0; i<9; i++) {
            if (active[i]) {
                if (min1 == -1) {
                    min1 = i;
                } else if (w[i] < w[min1] || (w[i] == w[min1] && i < min1)) {
                    min2 = min1;
                    min1 = i;
                } else if (min2 == -1 || w[i] < w[min2] || (w[i] == w[min2] && i < min2)) {
                    min2 = i;
                }
            }
        }
        
        w[min1] += w[min2];
        maskSlot[min1] |= maskSlot[min2];
        active[min2] = 0;
        activeCount--;
        
        for (int i=0; i<9; i++) {
            if (maskSlot[min1] & (1<<i)) {
                lenSlot[i]++;
            }
        }
    }
    
    unsigned long long packed = 0;
    for (int i=0; i<9; i++) {
        if (activeMask & (1<<i)) {
            packed = setLength(packed, i, lenSlot[i]);
        }
    }
    return packed;
}
