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
    if (gerarValor(13, 0) != 26) falhas++;
    if (gerarValor(13, 1) != 107) falhas++;
    if (gerarValor(13, 2) != 232) falhas++;
    if (gerarValor(13, 3) != 33) falhas++;
    if (gerarValor(13, 4) != 102) falhas++;
    if (gerarValor(13, 5) != 199) falhas++;
    if (gerarValor(13, 6) != 20) falhas++;
    if (gerarValor(13, 7) != 221) falhas++;
    if (gerarValor(13, 8) != 114) falhas++;
    if (gerarValor(13, 9) != 227) falhas++;
    if (gerarValor(13, 10) != 0) falhas++;
    if (gerarValor(13, 11) != 89) falhas++;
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
            if (benchmarkFalhou) falhas++;
            
            unsigned long long sum_gap = ds_gap0 + ds_gap1 + ds_gap2 + ds_gap3a4 + ds_gap5mais;
            if (sum_gap != ds_totalBlocks) falhas++;

            unsigned long long sum_status = ds_rawCompress + ds_rawEqual + ds_rawExpands + ds_rawInapp + ds_rawUnsupp;
            if (sum_status != ds_totalBlocks) falhas++;
            if (ds_const_mCompress + ds_const_mEqual + ds_const_mExpands + ds_const_mInapp + ds_const_mUnsupp != ds_totalBlocks) falhas++;
            if (ds_apCompress + ds_apEqual + ds_apExpands + ds_apInapp + ds_apUnsupp != ds_totalBlocks) falhas++;
            if (ds_for_mCompress + ds_for_mEqual + ds_for_mExpands + ds_for_mInapp + ds_for_mUnsupp != ds_totalBlocks) falhas++;
            if (ds_deltaCompress + ds_deltaEqual + ds_deltaExpands + ds_deltaInapp + ds_deltaUnsupp != ds_totalBlocks) falhas++;
            if (ds_rleCompress + ds_rleEqual + ds_rleExpands + ds_rleInapp + ds_rleUnsupp != ds_totalBlocks) falhas++;
            if (ds_maskCompress + ds_maskEqual + ds_maskExpands + ds_maskInapp + ds_maskUnsupp != ds_totalBlocks) falhas++;
            if (ds_pal2Compress + ds_pal2Equal + ds_pal2Expands + ds_pal2Inapp + ds_pal2Unsupp != ds_totalBlocks) falhas++;
            if (ds_pal3Compress + ds_pal3Equal + ds_pal3Expands + ds_pal3Inapp + ds_pal3Unsupp != ds_totalBlocks) falhas++;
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
