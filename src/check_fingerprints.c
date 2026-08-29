#include <stdio.h>
#include "framing_benchmark.h"

extern int lcg_estado;
int gerarValor(int datasetIndex, int indice);

int main() {
    for (int ds = 1; ds <= 14; ds++) {
        unsigned long long sum = 0;
        unsigned long long wsum = 0;
        
        lcg_estado = 37;
        for (int i=0; i<12000; i++) {
            int val = gerarValor(ds, i);
            sum += val;
            wsum += (unsigned long long)(i + 1) * val;
        }
        
        printf("TRAIN DS %d: SUM=%llu WSUM=%llu\n", ds, sum, wsum);
        
        unsigned long long hsum = 0;
        unsigned long long hwsum = 0;
        lcg_estado = 91;
        
        for (int i=0; i<12000; i++) {
            int idx = i;
            if (ds != 13) idx += 137;
            int val = gerarValor(ds, idx);
            hsum += val;
            hwsum += (unsigned long long)(i + 1) * val;
        }
        printf("HOLDOUT DS %d: SUM=%llu WSUM=%llu\n", ds, hsum, hwsum);
    }
    return 0;
}
