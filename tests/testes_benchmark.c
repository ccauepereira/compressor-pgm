#include <stdio.h>
#define RUN_TESTS
#include "../src/benchmark.c"

int falhas = 0;

void testar_gerador() {
    // CONST
    if (gerarValor(1, 0) != 0) falhas++;
    if (gerarValor(1, 11) != 0) falhas++;
    if (gerarValor(1, 12) != 1) falhas++;

    // AP
    if (gerarValor(2, 0) != 0 || gerarValor(2, 11) != 11) falhas++; // 0..11
    if (gerarValor(2, 12) != 255 || gerarValor(2, 23) != 244) falhas++; // 255..244
    if (gerarValor(2, 24) != 20 || gerarValor(2, 35) != 42) falhas++; // 20..42
    if (gerarValor(2, 36) != 235 || gerarValor(2, 47) != 213) falhas++; // 235..213
    if (gerarValor(2, 48) != 0 || gerarValor(2, 59) != 55) falhas++; // 0..55
    if (gerarValor(2, 60) != 255 || gerarValor(2, 71) != 200) falhas++; // 255..200

    // QUASE_AP
    if (gerarValor(3, 6) != 9) falhas++;

    // TRIANGULAR
    if (gerarValor(5, 0) != 100 || gerarValor(5, 1) != 101 || gerarValor(5, 21) != 121 || gerarValor(5, 22) != 120 || gerarValor(5, 41) != 101) falhas++;

    // LCG
    lcg_estado = 37;
    int esperados[] = {26, 107, 232, 33, 102, 199, 20, 221, 114, 227, 0, 89};
    for (int i = 0; i < 12; i++) {
        if (gerarValor(13, i) != esperados[i]) {
            printf("LCG FALHOU %d %d\n", gerarValor(13, i), esperados[i]);
            falhas++;
        }
    }
}

void testar_reprodutibilidade() {
    lcg_estado = 37;
    int a = gerarValor(13, 0);
    lcg_estado = 37;
    int b = gerarValor(13, 0);
    if (a != b) falhas++;
}

void testar_contagens() {
    for (int b = 2; b <= 4; b++) {
        reset_agg_vars();
        for (int i = 1; i <= 14; i++) {
            runDataset(b, i, 12000, 0);
            if (ds_originalBits != 12000 * 8) falhas++;
            
            unsigned long long expected_blocks = 0;
            if (b == 2) expected_blocks = 6000;
            if (b == 3) expected_blocks = 4000;
            if (b == 4) expected_blocks = 3000;
            
            if (ds_totalBlocks != expected_blocks) falhas++;
            
            
            if (ds_oracleIntrinsicBits > ds_originalBits) falhas++;
            
            unsigned long long sum_gap = ds_gap0 + ds_gap1 + ds_gap2 + ds_gap3a4 + ds_gap5mais;
            if (sum_gap != ds_totalBlocks) falhas++;

            unsigned long long sum_status = ds_rawCompress + ds_rawEqual + ds_rawExpands + ds_rawInapp + ds_rawUnsupp;
            if (sum_status != ds_totalBlocks) falhas++;
        }
        
        if (agg_originalBits != 1344000) falhas++;
        
        if (b == 2 && agg_totalBlocks != 84000) falhas++;
        if (b == 3 && agg_totalBlocks != 56000) falhas++;
        if (b == 4 && agg_totalBlocks != 42000) falhas++;
        
        if (agg_rleMarginal != 0) { printf("RLE Marginal != 0\n"); falhas++; }
        if (agg_maskMarginal != 0) { printf("MASK Marginal != 0\n"); falhas++; }
        
        if (b == 2) {
            if (agg_apMarginal != 0) { printf("AP Marginal != 0 em B=2\n"); falhas++; }
            if (agg_pal2Marginal != 0) { printf("PAL2 Marginal != 0 em B=2\n"); falhas++; }
        }
        if (b == 3) {
            if (agg_pal3Marginal != 0) { printf("PAL3 Marginal != 0 em B=3\n"); falhas++; }
        }
    }
}

int main(void) {
    testar_gerador();
    testar_reprodutibilidade();
    testar_contagens();
    
    if (falhas == 0) {
        printf("TODOS OS TESTES PASSARAM\n");
        return 0;
    } else {
        printf("FALHAS: %d\n", falhas);
        return 1;
    }
}
