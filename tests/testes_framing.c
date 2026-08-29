#include <stdio.h>
#include "../src/framing_benchmark.h"

int testEligibility() {
    int erros = 0;
    
    // FoR k=0
    if (isModeEligible(MODE_FOR, 4, 42, 42, 42, 42)) {
        printf("ERRO: FoR constante elegivel\n");
        erros++;
    }
    
    // Delta k=0
    if (isModeEligible(MODE_DELTA, 4, 42, 42, 42, 42)) {
        printf("ERRO: Delta constante elegivel\n");
        erros++;
    }
    
    // Delta k=9
    if (isModeEligible(MODE_DELTA, 4, 0, 255, 0, 255)) {
        printf("ERRO: Delta k=9 elegivel\n");
        erros++;
    }
    
    // FoR k=8 (should be eligible despite expansion)
    if (!isModeEligible(MODE_FOR, 4, 0, 255, 0, 255)) {
        printf("ERRO: FoR k=8 não elegivel\n");
        erros++;
    }
    
    // CONST k=0 (eligible)
    if (!isModeEligible(MODE_CONST, 4, 42, 42, 42, 42)) {
        printf("ERRO: CONST não elegivel para k=0\n");
        erros++;
    }

    if (erros == 0) {
        printf("OPERATIONAL ELIGIBILITY TESTS PASS\n");
    }
    return erros;
}

int main() {
    testEligibility();
    return 0;
}
