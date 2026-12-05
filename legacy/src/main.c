#include <stdio.h>
#include "custos.h"

void imprimirCusto(int modelo, int custo) {
    switch (modelo) {
        case 1: printf("RAW       = "); break;
        case 2: printf("CONST     = "); break;
        case 3: printf("AP        = "); break;
        case 4: printf("FOR       = "); break;
        case 5: printf("DELTA     = "); break;
        case 6: printf("RLE       = "); break;
        case 7: printf("MASK      = "); break;
        case 8: printf("PAL2      = "); break;
        case 9: printf("PAL3E     = "); break;
        default: printf("DESCONHECIDO = "); break;
    }
    if (custo == -1) {
        printf("INAPLICAVEL\n");
    } else if (custo == -2) {
        printf("PERFIL_NAO_SUPORTADO\n");
    } else {
        printf("%d\n", custo);
    }
}

int main(void) {
    int N;
    if (scanf("%d", &N) != 1) {
        return 1;
    }
    
    if (N <= 0) {
        return 1;
    }
    
    int lidos = 0;
    int bloco_id = 1;
    
    while (lidos < N) {
        int n = N - lidos;
        if (n > 4) n = 4;
        
        int x0 = 0, x1 = 0, x2 = 0, x3 = 0;
        
        if (n >= 1) { if (scanf("%d", &x0) != 1) return 1; if (x0 < 0 || x0 > 255) return 1; }
        if (n >= 2) { if (scanf("%d", &x1) != 1) return 1; if (x1 < 0 || x1 > 255) return 1; }
        if (n >= 3) { if (scanf("%d", &x2) != 1) return 1; if (x2 < 0 || x2 > 255) return 1; }
        if (n >= 4) { if (scanf("%d", &x3) != 1) return 1; if (x3 < 0 || x3 > 255) return 1; }
        
        lidos += n;
        
        printf("========================================\n");
        printf("BLOCO %d\n", bloco_id++);
        printf("n = %d\n\n", n);
        
        if (n >= 1) printf("x0 = %d\n", x0);
        if (n >= 2) printf("x1 = %d\n", x1);
        if (n >= 3) printf("x2 = %d\n", x2);
        if (n >= 4) printf("x3 = %d\n", x3);
        
        printf("\nORIGINAL = %d bits\n\n", 8 * n);
        
        int cRaw = custoRaw(n);
        int cConst = custoConst(n, x0, x1, x2, x3);
        int cAp = custoAp(n, x0, x1, x2, x3);
        int cFor = custoFor(n, x0, x1, x2, x3);
        int cDelta = custoDelta(n, x0, x1, x2, x3);
        int cRle = custoRle(n, x0, x1, x2, x3);
        int cMask = custoMask(n, x0, x1, x2, x3);
        int cPal2 = custoPal2(n, x0, x1, x2, x3);
        int cPal3e = custoPal3e(n, x0, x1, x2, x3);
        
        imprimirCusto(1, cRaw);
        imprimirCusto(2, cConst);
        imprimirCusto(3, cAp);
        imprimirCusto(4, cFor);
        imprimirCusto(5, cDelta);
        imprimirCusto(6, cRle);
        imprimirCusto(7, cMask);
        imprimirCusto(8, cPal2);
        imprimirCusto(9, cPal3e);
        
        int menorCusto = cRaw;
        if (cConst >= 0 && cConst < menorCusto) menorCusto = cConst;
        if (cAp >= 0 && cAp < menorCusto) menorCusto = cAp;
        if (cFor >= 0 && cFor < menorCusto) menorCusto = cFor;
        if (cDelta >= 0 && cDelta < menorCusto) menorCusto = cDelta;
        if (cRle >= 0 && cRle < menorCusto) menorCusto = cRle;
        if (cMask >= 0 && cMask < menorCusto) menorCusto = cMask;
        if (cPal2 >= 0 && cPal2 < menorCusto) menorCusto = cPal2;
        if (cPal3e >= 0 && cPal3e < menorCusto) menorCusto = cPal3e;
        
        int empates = 0;
        if (cRaw == menorCusto) empates++;
        if (cConst == menorCusto) empates++;
        if (cAp == menorCusto) empates++;
        if (cFor == menorCusto) empates++;
        if (cDelta == menorCusto) empates++;
        if (cRle == menorCusto) empates++;
        if (cMask == menorCusto) empates++;
        if (cPal2 == menorCusto) empates++;
        if (cPal3e == menorCusto) empates++;
        
        printf("\n");
        if (empates == 1) {
            printf("VENCEDOR:\n");
        } else {
            printf("VENCEDORES:\n");
        }
        
        int first = 1;
        if (cRaw == menorCusto) { if (!first) printf(" "); printf("RAW"); first = 0; }
        if (cConst == menorCusto) { if (!first) printf(" "); printf("CONST"); first = 0; }
        if (cAp == menorCusto) { if (!first) printf(" "); printf("AP"); first = 0; }
        if (cFor == menorCusto) { if (!first) printf(" "); printf("FOR"); first = 0; }
        if (cDelta == menorCusto) { if (!first) printf(" "); printf("DELTA"); first = 0; }
        if (cRle == menorCusto) { if (!first) printf(" "); printf("RLE"); first = 0; }
        if (cMask == menorCusto) { if (!first) printf(" "); printf("MASK"); first = 0; }
        if (cPal2 == menorCusto) { if (!first) printf(" "); printf("PAL2"); first = 0; }
        if (cPal3e == menorCusto) { if (!first) printf(" "); printf("PAL3E"); first = 0; }
        printf("\n");
        
        if (menorCusto < cRaw) {
            int economia = cRaw - menorCusto;
            int percentualCentesimos = (economia * 10000) / cRaw;
            printf("\nECONOMIA:\n%d bits\n%d.%02d %%\n", economia,
                   percentualCentesimos / 100, percentualCentesimos % 100);
        } else if (menorCusto == cRaw) {
            printf("\nECONOMIA:\n0 bits\n0 %%\n");
        } else {
            int piora = menorCusto - cRaw;
            int percentualCentesimos = (piora * 10000) / cRaw;
            printf("\nEXPANSÃO:\n%d bits\n%d.%02d %%\n", piora,
                   percentualCentesimos / 100, percentualCentesimos % 100);
        }
        
        printf("========================================\n");
    }
    
    return 0;
}
