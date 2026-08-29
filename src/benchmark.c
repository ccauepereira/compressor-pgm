#include <stdio.h>
#include "custos.h"

int lcg_estado = 37;
int benchmarkFalhou = 0;

int gerarValor(int datasetIndex, int indice) {
    if (datasetIndex == 1) {
        int segmento = indice / 12;
        int variante = segmento % 6;
        if (variante == 0) return 0;
        if (variante == 1) return 1;
        if (variante == 2) return 127;
        if (variante == 3) return 128;
        if (variante == 4) return 254;
        if (variante == 5) return 255;
    } else if (datasetIndex == 2) {
        int posicao = indice % 12;
        int variante = (indice / 12) % 6;
        if (variante == 0) return 0 + posicao;
        if (variante == 1) return 255 - posicao;
        if (variante == 2) return 20 + 2 * posicao;
        if (variante == 3) return 235 - 2 * posicao;
        if (variante == 4) return 5 * posicao;
        if (variante == 5) return 255 - 5 * posicao;
    } else if (datasetIndex == 3) {
        int posicao = indice % 12;
        int variante = (indice / 12) % 6;
        int val = 0;
        if (variante == 0) val = 0 + posicao;
        else if (variante == 1) val = 255 - posicao;
        else if (variante == 2) val = 20 + 2 * posicao;
        else if (variante == 3) val = 235 - 2 * posicao;
        else if (variante == 4) val = 5 * posicao;
        else if (variante == 5) val = 255 - 5 * posicao;
        
        if (posicao == 6) {
            if (variante == 0) val += 3;
            else if (variante == 1) val -= 3;
            else if (variante == 2) val += 3;
            else if (variante == 3) val -= 3;
            else if (variante == 4) val += 3;
            else if (variante == 5) val -= 3;
        }
        return val;
    } else if (datasetIndex == 4) {
        int segmento = indice / 12;
        int base_idx = segmento % 4;
        int base = 0;
        if (base_idx == 0) base = 0;
        else if (base_idx == 1) base = 64;
        else if (base_idx == 2) base = 128;
        else if (base_idx == 3) base = 192;
        
        int posicao = indice % 12;
        int offset_idx = posicao % 8;
        int offset = 0;
        switch(offset_idx) {
            case 0: offset = 0; break;
            case 1: offset = 3; break;
            case 2: offset = 1; break;
            case 3: offset = 2; break;
            case 4: offset = 3; break;
            case 5: offset = 0; break;
            case 6: offset = 2; break;
            case 7: offset = 1; break;
        }
        return base + offset;
    } else if (datasetIndex == 5) {
        int p = indice % 42;
        if (p <= 21) return 100 + p;
        else return 142 - p;
    } else if (datasetIndex == 6) {
        int p = indice % 42;
        int val2;
        if (p <= 21) val2 = 100 + p;
        else val2 = 142 - p;
        if (indice % 97 == 0) val2 = 250;
        else if (indice % 193 == 0) val2 = 0;
        return val2;
    } else if (datasetIndex == 7) {
        int run = indice / 3;
        int simbolo = run % 4;
        if (simbolo == 0) return 10;
        if (simbolo == 1) return 200;
        if (simbolo == 2) return 50;
        if (simbolo == 3) return 150;
    } else if (datasetIndex == 8) {
        int run = indice / 7;
        int simbolo = run % 4;
        if (simbolo == 0) return 10;
        if (simbolo == 1) return 200;
        if (simbolo == 2) return 50;
        if (simbolo == 3) return 150;
    } else if (datasetIndex == 9) {
        if (indice % 2 == 0) return 0;
        return 255;
    } else if (datasetIndex == 10) {
        int g = indice / 5;
        if (g % 2 == 0) return 100;
        return 101;
    } else if (datasetIndex == 11) {
        int m = indice % 3;
        if (m == 0) return 10;
        if (m == 1) return 200;
        if (m == 2) return 50;
    } else if (datasetIndex == 12) {
        int m = indice % 4;
        if (m == 0) return 0;
        if (m == 1) return 255;
        if (m == 2) return 1;
        if (m == 3) return 254;
    } else if (datasetIndex == 13) {
        lcg_estado = (109 * lcg_estado + 89) % 256;
        return lcg_estado;
    } else if (datasetIndex == 14) {
        int variante = (indice / 12) % 6;
        int posicao = indice % 12;
        if (variante == 0) {
            return 65;
        } else if (variante == 1) {
            if (posicao % 2 == 0) return 65;
            return 66;
        } else if (variante == 2) {
            int m = posicao % 3;
            if (m == 0) return 65;
            if (m == 1) return 66;
            return 67;
        } else if (variante == 3) {
            int m = posicao % 4;
            if (m == 0) return 65;
            if (m == 1) return 66;
            if (m == 2) return 67;
            return 68;
        } else if (variante == 4) {
            if (posicao < 4) return 65;
            if (posicao < 7) return 67;
            if (posicao < 9) return 68;
            if (posicao == 9) return 66;
            return 65;
        } else if (variante == 5) {
            int m = posicao % 4;
            if (m == 0) return 67;
            if (m == 1) return 65;
            if (m == 2) return 85;
            return 69;
        }
    } else if (datasetIndex >= 15 && datasetIndex <= 21) {
        // Micro-corpus
        if (datasetIndex == 15) { // CAUE
            if (indice == 0) return 67;
            if (indice == 1) return 65;
            if (indice == 2) return 85;
            if (indice == 3) return 69;
        } else if (datasetIndex == 16) { // AAAA
            return 65;
        } else if (datasetIndex == 17) { // ABCD
            if (indice == 0) return 65;
            if (indice == 1) return 66;
            if (indice == 2) return 67;
            if (indice == 3) return 68;
        } else if (datasetIndex == 18) { // AAAACCCDDB
            if (indice < 4) return 65;
            if (indice < 7) return 67;
            if (indice < 9) return 68;
            if (indice == 9) return 66;
        } else if (datasetIndex == 19) { // AAAAAAAAAA
            return 65;
        } else if (datasetIndex == 20) { // ABABABABAB
            if (indice % 2 == 0) return 65;
            return 66;
        } else if (datasetIndex == 21) { // ABCABCABC
            int m = indice % 3;
            if (m == 0) return 65;
            if (m == 1) return 66;
            return 67;
        }
    }
    return 0;
}

void printDatasetName(int datasetIndex) {
    switch (datasetIndex) {
        case 1: printf("CONST_SEGMENTADO"); break;
        case 2: printf("AP_EXATA"); break;
        case 3: printf("QUASE_AP"); break;
        case 4: printf("FAIXA_ESTREITA"); break;
        case 5: printf("DELTA_SUAVE_TRIANGULAR"); break;
        case 6: printf("SENSOR_COM_PICOS"); break;
        case 7: printf("RUNS_CURTOS"); break;
        case 8: printf("RUNS_LONGOS"); break;
        case 9: printf("PAL2_ALTERNADO_AMPLA"); break;
        case 10: printf("PAL2_AGRUPADO_ESTREITA"); break;
        case 11: printf("PAL3_CICLICA_AMPLA"); break;
        case 12: printf("ADVERSARIAL_4_DISTINTOS"); break;
        case 13: printf("MISTURA_LCG_256"); break;
        case 14: printf("ASCII_ESTRUTURADO"); break;
        case 15: printf("CAUE"); break;
        case 16: printf("AAAA"); break;
        case 17: printf("ABCD"); break;
        case 18: printf("AAAACCCDDB"); break;
        case 19: printf("AAAAAAAAAA"); break;
        case 20: printf("ABABABABAB"); break;
        case 21: printf("ABCABCABC"); break;
        default: printf("DESCONHECIDO"); break;
    }
}

#define DEFINE_MODEL_VARS(name) \
    unsigned long long ds_##name##Wins = 0; \
    unsigned long long ds_##name##Ties = 0; \
    unsigned long long ds_##name##Marginal = 0; \
    unsigned long long ds_##name##Compress = 0; \
    unsigned long long ds_##name##Equal = 0; \
    unsigned long long ds_##name##Expands = 0; \
    unsigned long long ds_##name##Inapp = 0; \
    unsigned long long ds_##name##Unsupp = 0; \
    unsigned long long agg_##name##Wins = 0; \
    unsigned long long agg_##name##Ties = 0; \
    unsigned long long agg_##name##Marginal = 0; \
    unsigned long long agg_##name##Compress = 0; \
    unsigned long long agg_##name##Equal = 0; \
    unsigned long long agg_##name##Expands = 0; \
    unsigned long long agg_##name##Inapp = 0; \
    unsigned long long agg_##name##Unsupp = 0;

DEFINE_MODEL_VARS(raw)
DEFINE_MODEL_VARS(const_m)
DEFINE_MODEL_VARS(ap)
DEFINE_MODEL_VARS(for_m)
DEFINE_MODEL_VARS(delta)
DEFINE_MODEL_VARS(rle)
DEFINE_MODEL_VARS(mask)
DEFINE_MODEL_VARS(pal2)
DEFINE_MODEL_VARS(pal3)

unsigned long long ds_originalBits = 0;
unsigned long long ds_oracleIntrinsicBits = 0;
unsigned long long ds_totalBlocks = 0;
unsigned long long ds_blocksWithTie = 0;
unsigned long long ds_palettePotential = 0;
unsigned long long ds_gap0 = 0, ds_gap1 = 0, ds_gap2 = 0, ds_gap3a4 = 0, ds_gap5mais = 0, ds_maiorGap = 0;

unsigned long long agg_originalBits = 0;
unsigned long long agg_oracleIntrinsicBits = 0;
unsigned long long agg_totalBlocks = 0;
unsigned long long agg_blocksWithTie = 0;
unsigned long long agg_palettePotential = 0;
unsigned long long agg_gap0 = 0, agg_gap1 = 0, agg_gap2 = 0, agg_gap3a4 = 0, agg_gap5mais = 0, agg_maiorGap = 0;

void reset_dataset_vars(void) {
    ds_originalBits = 0; ds_oracleIntrinsicBits = 0; ds_totalBlocks = 0;
    ds_blocksWithTie = 0; ds_palettePotential = 0;
    ds_gap0 = 0; ds_gap1 = 0; ds_gap2 = 0; ds_gap3a4 = 0; ds_gap5mais = 0; ds_maiorGap = 0;

#define RESET_DS(name) \
    ds_##name##Wins = 0; ds_##name##Ties = 0; ds_##name##Marginal = 0; \
    ds_##name##Compress = 0; ds_##name##Equal = 0; ds_##name##Expands = 0; \
    ds_##name##Inapp = 0; ds_##name##Unsupp = 0;

    RESET_DS(raw)
    RESET_DS(const_m)
    RESET_DS(ap)
    RESET_DS(for_m)
    RESET_DS(delta)
    RESET_DS(rle)
    RESET_DS(mask)
    RESET_DS(pal2)
    RESET_DS(pal3)
#undef RESET_DS
}

void reset_agg_vars(void) {
    agg_originalBits = 0; agg_oracleIntrinsicBits = 0; agg_totalBlocks = 0;
    agg_blocksWithTie = 0; agg_palettePotential = 0;
    agg_gap0 = 0; agg_gap1 = 0; agg_gap2 = 0; agg_gap3a4 = 0; agg_gap5mais = 0; agg_maiorGap = 0;

#define RESET_AGG(name) \
    agg_##name##Wins = 0; agg_##name##Ties = 0; agg_##name##Marginal = 0; \
    agg_##name##Compress = 0; agg_##name##Equal = 0; agg_##name##Expands = 0; \
    agg_##name##Inapp = 0; agg_##name##Unsupp = 0;

    RESET_AGG(raw)
    RESET_AGG(const_m)
    RESET_AGG(ap)
    RESET_AGG(for_m)
    RESET_AGG(delta)
    RESET_AGG(rle)
    RESET_AGG(mask)
    RESET_AGG(pal2)
    RESET_AGG(pal3)
#undef RESET_AGG
}

void add_to_agg(void) {
    agg_originalBits += ds_originalBits;
    agg_oracleIntrinsicBits += ds_oracleIntrinsicBits;
    agg_totalBlocks += ds_totalBlocks;
    agg_blocksWithTie += ds_blocksWithTie;
    agg_palettePotential += ds_palettePotential;
    agg_gap0 += ds_gap0; agg_gap1 += ds_gap1; agg_gap2 += ds_gap2;
    agg_gap3a4 += ds_gap3a4; agg_gap5mais += ds_gap5mais;
    if (ds_maiorGap > agg_maiorGap) agg_maiorGap = ds_maiorGap;

#define ADD_AGG(name) \
    agg_##name##Wins += ds_##name##Wins; \
    agg_##name##Ties += ds_##name##Ties; \
    agg_##name##Marginal += ds_##name##Marginal; \
    agg_##name##Compress += ds_##name##Compress; \
    agg_##name##Equal += ds_##name##Equal; \
    agg_##name##Expands += ds_##name##Expands; \
    agg_##name##Inapp += ds_##name##Inapp; \
    agg_##name##Unsupp += ds_##name##Unsupp;

    ADD_AGG(raw)
    ADD_AGG(const_m)
    ADD_AGG(ap)
    ADD_AGG(for_m)
    ADD_AGG(delta)
    ADD_AGG(rle)
    ADD_AGG(mask)
    ADD_AGG(pal2)
    ADD_AGG(pal3)
#undef ADD_AGG
}


void contabilizar_status(int modelo, int cRaw, int cVal) {
    int categoria = 0;
    if (cVal == -1) categoria = 4;
    else if (cVal == -2) categoria = 5;
    else if (cVal < cRaw) categoria = 1;
    else if (cVal == cRaw) categoria = 2;
    else categoria = 3;

    switch (modelo) {
        case 1:
            if (categoria == 1) ds_rawCompress++;
            else if (categoria == 2) ds_rawEqual++;
            else if (categoria == 3) ds_rawExpands++;
            else if (categoria == 4) ds_rawInapp++;
            else ds_rawUnsupp++;
            break;
        case 2:
            if (categoria == 1) ds_const_mCompress++;
            else if (categoria == 2) ds_const_mEqual++;
            else if (categoria == 3) ds_const_mExpands++;
            else if (categoria == 4) ds_const_mInapp++;
            else ds_const_mUnsupp++;
            break;
        case 3:
            if (categoria == 1) ds_apCompress++;
            else if (categoria == 2) ds_apEqual++;
            else if (categoria == 3) ds_apExpands++;
            else if (categoria == 4) ds_apInapp++;
            else ds_apUnsupp++;
            break;
        case 4:
            if (categoria == 1) ds_for_mCompress++;
            else if (categoria == 2) ds_for_mEqual++;
            else if (categoria == 3) ds_for_mExpands++;
            else if (categoria == 4) ds_for_mInapp++;
            else ds_for_mUnsupp++;
            break;
        case 5:
            if (categoria == 1) ds_deltaCompress++;
            else if (categoria == 2) ds_deltaEqual++;
            else if (categoria == 3) ds_deltaExpands++;
            else if (categoria == 4) ds_deltaInapp++;
            else ds_deltaUnsupp++;
            break;
        case 6:
            if (categoria == 1) ds_rleCompress++;
            else if (categoria == 2) ds_rleEqual++;
            else if (categoria == 3) ds_rleExpands++;
            else if (categoria == 4) ds_rleInapp++;
            else ds_rleUnsupp++;
            break;
        case 7:
            if (categoria == 1) ds_maskCompress++;
            else if (categoria == 2) ds_maskEqual++;
            else if (categoria == 3) ds_maskExpands++;
            else if (categoria == 4) ds_maskInapp++;
            else ds_maskUnsupp++;
            break;
        case 8:
            if (categoria == 1) ds_pal2Compress++;
            else if (categoria == 2) ds_pal2Equal++;
            else if (categoria == 3) ds_pal2Expands++;
            else if (categoria == 4) ds_pal2Inapp++;
            else ds_pal2Unsupp++;
            break;
        case 9:
            if (categoria == 1) ds_pal3Compress++;
            else if (categoria == 2) ds_pal3Equal++;
            else if (categoria == 3) ds_pal3Expands++;
            else if (categoria == 4) ds_pal3Inapp++;
            else ds_pal3Unsupp++;
            break;
    }
}

void process_block(int n, int x0, int x1, int x2, int x3) {
    ds_totalBlocks++;
    int cRaw = custoRaw(n);
    int cConst = custoConst(n, x0, x1, x2, x3);
    int cAp = custoAp(n, x0, x1, x2, x3);
    int cFor = custoFor(n, x0, x1, x2, x3);
    int cDelta = custoDelta(n, x0, x1, x2, x3);
    int cRle = custoRle(n, x0, x1, x2, x3);
    int cMask = custoMask(n, x0, x1, x2, x3);
    int cPal2 = custoPal2(n, x0, x1, x2, x3);
    int cPal3 = custoPal3e(n, x0, x1, x2, x3);

    contabilizar_status(1, cRaw, cRaw);
    contabilizar_status(2, cRaw, cConst);
    contabilizar_status(3, cRaw, cAp);
    contabilizar_status(4, cRaw, cFor);
    contabilizar_status(5, cRaw, cDelta);
    contabilizar_status(6, cRaw, cRle);
    contabilizar_status(7, cRaw, cMask);
    contabilizar_status(8, cRaw, cPal2);
    contabilizar_status(9, cRaw, cPal3);

    int bestCost = cRaw;
    if (cConst >= 0 && cConst < bestCost) bestCost = cConst;
    if (cAp >= 0 && cAp < bestCost) bestCost = cAp;
    if (cFor >= 0 && cFor < bestCost) bestCost = cFor;
    if (cDelta >= 0 && cDelta < bestCost) bestCost = cDelta;
    if (cRle >= 0 && cRle < bestCost) bestCost = cRle;
    if (cMask >= 0 && cMask < bestCost) bestCost = cMask;
    if (cPal2 >= 0 && cPal2 < bestCost) bestCost = cPal2;
    if (cPal3 >= 0 && cPal3 < bestCost) bestCost = cPal3;

    if (bestCost > cRaw) benchmarkFalhou = 1;

    ds_oracleIntrinsicBits += bestCost;

    // Ablation sem paletas
    int bestNoPal = cRaw;
    if (cConst >= 0 && cConst < bestNoPal) bestNoPal = cConst;
    if (cAp >= 0 && cAp < bestNoPal) bestNoPal = cAp;
    if (cFor >= 0 && cFor < bestNoPal) bestNoPal = cFor;
    if (cDelta >= 0 && cDelta < bestNoPal) bestNoPal = cDelta;
    if (cRle >= 0 && cRle < bestNoPal) bestNoPal = cRle;
    if (cMask >= 0 && cMask < bestNoPal) bestNoPal = cMask;

    ds_palettePotential += (bestNoPal - bestCost);

    // Contar vencedores
    int numWinners = 0;
    if (cRaw == bestCost) numWinners++;
    if (cConst == bestCost) numWinners++;
    if (cAp == bestCost) numWinners++;
    if (cFor == bestCost) numWinners++;
    if (cDelta == bestCost) numWinners++;
    if (cRle == bestCost) numWinners++;
    if (cMask == bestCost) numWinners++;
    if (cPal2 == bestCost) numWinners++;
    if (cPal3 == bestCost) numWinners++;

    if (numWinners > 1) ds_blocksWithTie++;

    if (cRaw == bestCost) { if (numWinners == 1) ds_rawWins++; else ds_rawTies++; }
    if (cConst == bestCost) { if (numWinners == 1) ds_const_mWins++; else ds_const_mTies++; }
    if (cAp == bestCost) { if (numWinners == 1) ds_apWins++; else ds_apTies++; }
    if (cFor == bestCost) { if (numWinners == 1) ds_for_mWins++; else ds_for_mTies++; }
    if (cDelta == bestCost) { if (numWinners == 1) ds_deltaWins++; else ds_deltaTies++; }
    if (cRle == bestCost) { if (numWinners == 1) ds_rleWins++; else ds_rleTies++; }
    if (cMask == bestCost) { if (numWinners == 1) ds_maskWins++; else ds_maskTies++; }
    if (cPal2 == bestCost) { if (numWinners == 1) ds_pal2Wins++; else ds_pal2Ties++; }
    if (cPal3 == bestCost) { if (numWinners == 1) ds_pal3Wins++; else ds_pal3Ties++; }

        // Calcular Marginals
    int mConst = cRaw;
    if (cAp >= 0 && cAp < mConst) mConst = cAp;
    if (cFor >= 0 && cFor < mConst) mConst = cFor;
    if (cDelta >= 0 && cDelta < mConst) mConst = cDelta;
    if (cRle >= 0 && cRle < mConst) mConst = cRle;
    if (cMask >= 0 && cMask < mConst) mConst = cMask;
    if (cPal2 >= 0 && cPal2 < mConst) mConst = cPal2;
    if (cPal3 >= 0 && cPal3 < mConst) mConst = cPal3;
    if (cConst == bestCost && cConst >= 0) ds_const_mMarginal += (mConst - bestCost);

    int mAp = cRaw;
    if (cConst >= 0 && cConst < mAp) mAp = cConst;
    if (cFor >= 0 && cFor < mAp) mAp = cFor;
    if (cDelta >= 0 && cDelta < mAp) mAp = cDelta;
    if (cRle >= 0 && cRle < mAp) mAp = cRle;
    if (cMask >= 0 && cMask < mAp) mAp = cMask;
    if (cPal2 >= 0 && cPal2 < mAp) mAp = cPal2;
    if (cPal3 >= 0 && cPal3 < mAp) mAp = cPal3;
    if (cAp == bestCost && cAp >= 0) ds_apMarginal += (mAp - bestCost);

    int mFor = cRaw;
    if (cConst >= 0 && cConst < mFor) mFor = cConst;
    if (cAp >= 0 && cAp < mFor) mFor = cAp;
    if (cDelta >= 0 && cDelta < mFor) mFor = cDelta;
    if (cRle >= 0 && cRle < mFor) mFor = cRle;
    if (cMask >= 0 && cMask < mFor) mFor = cMask;
    if (cPal2 >= 0 && cPal2 < mFor) mFor = cPal2;
    if (cPal3 >= 0 && cPal3 < mFor) mFor = cPal3;
    if (cFor == bestCost && cFor >= 0) ds_for_mMarginal += (mFor - bestCost);

    int mDelta = cRaw;
    if (cConst >= 0 && cConst < mDelta) mDelta = cConst;
    if (cAp >= 0 && cAp < mDelta) mDelta = cAp;
    if (cFor >= 0 && cFor < mDelta) mDelta = cFor;
    if (cRle >= 0 && cRle < mDelta) mDelta = cRle;
    if (cMask >= 0 && cMask < mDelta) mDelta = cMask;
    if (cPal2 >= 0 && cPal2 < mDelta) mDelta = cPal2;
    if (cPal3 >= 0 && cPal3 < mDelta) mDelta = cPal3;
    if (cDelta == bestCost && cDelta >= 0) ds_deltaMarginal += (mDelta - bestCost);

    int mRle = cRaw;
    if (cConst >= 0 && cConst < mRle) mRle = cConst;
    if (cAp >= 0 && cAp < mRle) mRle = cAp;
    if (cFor >= 0 && cFor < mRle) mRle = cFor;
    if (cDelta >= 0 && cDelta < mRle) mRle = cDelta;
    if (cMask >= 0 && cMask < mRle) mRle = cMask;
    if (cPal2 >= 0 && cPal2 < mRle) mRle = cPal2;
    if (cPal3 >= 0 && cPal3 < mRle) mRle = cPal3;
    if (cRle == bestCost && cRle >= 0) ds_rleMarginal += (mRle - bestCost);

    int mMask = cRaw;
    if (cConst >= 0 && cConst < mMask) mMask = cConst;
    if (cAp >= 0 && cAp < mMask) mMask = cAp;
    if (cFor >= 0 && cFor < mMask) mMask = cFor;
    if (cDelta >= 0 && cDelta < mMask) mMask = cDelta;
    if (cRle >= 0 && cRle < mMask) mMask = cRle;
    if (cPal2 >= 0 && cPal2 < mMask) mMask = cPal2;
    if (cPal3 >= 0 && cPal3 < mMask) mMask = cPal3;
    if (cMask == bestCost && cMask >= 0) ds_maskMarginal += (mMask - bestCost);

    int mPal2 = cRaw;
    if (cConst >= 0 && cConst < mPal2) mPal2 = cConst;
    if (cAp >= 0 && cAp < mPal2) mPal2 = cAp;
    if (cFor >= 0 && cFor < mPal2) mPal2 = cFor;
    if (cDelta >= 0 && cDelta < mPal2) mPal2 = cDelta;
    if (cRle >= 0 && cRle < mPal2) mPal2 = cRle;
    if (cMask >= 0 && cMask < mPal2) mPal2 = cMask;
    if (cPal3 >= 0 && cPal3 < mPal2) mPal2 = cPal3;
    if (cPal2 == bestCost && cPal2 >= 0) ds_pal2Marginal += (mPal2 - bestCost);

    int mPal3 = cRaw;
    if (cConst >= 0 && cConst < mPal3) mPal3 = cConst;
    if (cAp >= 0 && cAp < mPal3) mPal3 = cAp;
    if (cFor >= 0 && cFor < mPal3) mPal3 = cFor;
    if (cDelta >= 0 && cDelta < mPal3) mPal3 = cDelta;
    if (cRle >= 0 && cRle < mPal3) mPal3 = cRle;
    if (cMask >= 0 && cMask < mPal3) mPal3 = cMask;
    if (cPal2 >= 0 && cPal2 < mPal3) mPal3 = cPal2;
    if (cPal3 == bestCost && cPal3 >= 0) ds_pal3Marginal += (mPal3 - bestCost);

    // Segundo melhor (Gap)
    int secondBest = 999999;
    if (cRaw > bestCost && cRaw < secondBest) secondBest = cRaw;
    if (cConst >= 0 && cConst > bestCost && cConst < secondBest) secondBest = cConst;
    if (cAp >= 0 && cAp > bestCost && cAp < secondBest) secondBest = cAp;
    if (cFor >= 0 && cFor > bestCost && cFor < secondBest) secondBest = cFor;
    if (cDelta >= 0 && cDelta > bestCost && cDelta < secondBest) secondBest = cDelta;
    if (cRle >= 0 && cRle > bestCost && cRle < secondBest) secondBest = cRle;
    if (cMask >= 0 && cMask > bestCost && cMask < secondBest) secondBest = cMask;
    if (cPal2 >= 0 && cPal2 > bestCost && cPal2 < secondBest) secondBest = cPal2;
    if (cPal3 >= 0 && cPal3 > bestCost && cPal3 < secondBest) secondBest = cPal3;

    int gap = 0;
    if (numWinners > 1) {
        gap = 0;
    } else {
        if (secondBest != 999999) {
            gap = secondBest - bestCost;
        }
    }

    if (gap == 0) ds_gap0++;
    else if (gap == 1) ds_gap1++;
    else if (gap == 2) ds_gap2++;
    else if (gap >= 3 && gap <= 4) ds_gap3a4++;
    else ds_gap5mais++;

    if (gap > (int)ds_maiorGap) ds_maiorGap = gap;
}

int validar_dataset(void) {
    unsigned long long statusRaw = ds_rawCompress + ds_rawEqual + ds_rawExpands + ds_rawInapp + ds_rawUnsupp;
    unsigned long long statusConst = ds_const_mCompress + ds_const_mEqual + ds_const_mExpands + ds_const_mInapp + ds_const_mUnsupp;
    unsigned long long statusAp = ds_apCompress + ds_apEqual + ds_apExpands + ds_apInapp + ds_apUnsupp;
    unsigned long long statusFor = ds_for_mCompress + ds_for_mEqual + ds_for_mExpands + ds_for_mInapp + ds_for_mUnsupp;
    unsigned long long statusDelta = ds_deltaCompress + ds_deltaEqual + ds_deltaExpands + ds_deltaInapp + ds_deltaUnsupp;
    unsigned long long statusRle = ds_rleCompress + ds_rleEqual + ds_rleExpands + ds_rleInapp + ds_rleUnsupp;
    unsigned long long statusMask = ds_maskCompress + ds_maskEqual + ds_maskExpands + ds_maskInapp + ds_maskUnsupp;
    unsigned long long statusPal2 = ds_pal2Compress + ds_pal2Equal + ds_pal2Expands + ds_pal2Inapp + ds_pal2Unsupp;
    unsigned long long statusPal3 = ds_pal3Compress + ds_pal3Equal + ds_pal3Expands + ds_pal3Inapp + ds_pal3Unsupp;
    unsigned long long vencedores = ds_rawWins + ds_const_mWins + ds_apWins + ds_for_mWins + ds_deltaWins + ds_rleWins + ds_maskWins + ds_pal2Wins + ds_pal3Wins + ds_blocksWithTie;
    unsigned long long gaps = ds_gap0 + ds_gap1 + ds_gap2 + ds_gap3a4 + ds_gap5mais;

    if (ds_oracleIntrinsicBits > ds_originalBits) return 1;
    if (statusRaw != ds_totalBlocks || statusConst != ds_totalBlocks || statusAp != ds_totalBlocks) return 1;
    if (statusFor != ds_totalBlocks || statusDelta != ds_totalBlocks || statusRle != ds_totalBlocks) return 1;
    if (statusMask != ds_totalBlocks || statusPal2 != ds_totalBlocks || statusPal3 != ds_totalBlocks) return 1;
    if (vencedores != ds_totalBlocks || gaps != ds_totalBlocks) return 1;
    return 0;
}

void runDataset(int B, int datasetIndex, int N, int is_micro) {
    reset_dataset_vars();
    lcg_estado = 37;

    int processados = 0;
    while (processados < N) {
        int n = B;
        if (processados + n > N) {
            n = N - processados;
        }

        int x0 = 0, x1 = 0, x2 = 0, x3 = 0;
        x0 = gerarValor(datasetIndex, processados);
        if (n >= 2) x1 = gerarValor(datasetIndex, processados + 1);
        if (n >= 3) x2 = gerarValor(datasetIndex, processados + 2);
        if (n >= 4) x3 = gerarValor(datasetIndex, processados + 3);

        ds_originalBits += n * 8;
        process_block(n, x0, x1, x2, x3);

        processados += n;
    }

    if (validar_dataset()) {
        benchmarkFalhou = 1;
        printf("ERRO DE INVARIANTE NO DATASET %d B=%d\n", datasetIndex, B);
        return;
    }

    if (!is_micro) {
        add_to_agg();
    }

    // Print results for dataset
    unsigned long long saved = ds_originalBits - ds_oracleIntrinsicBits;
    unsigned long long reductionBP = (saved * 10000) / ds_originalBits;
    unsigned long long bpb = (ds_oracleIntrinsicBits * 1000) / N;
    unsigned long long cr = (ds_originalBits * 1000) / ds_oracleIntrinsicBits;

    printf("RESULT;B=%d;DATASET=%d;N=%d;BLOCKS=%llu;ORIGINAL=%llu;BEST=%llu;SAVED=%llu;REDUCTION=%llu.%02llu%%;BPB=%llu.%03llu;CR=%llu.%03llu\n",
           B, datasetIndex, N, ds_totalBlocks, ds_originalBits, ds_oracleIntrinsicBits, saved,
           reductionBP / 100, reductionBP % 100,
           bpb / 1000, bpb % 1000,
           cr / 1000, cr % 1000);
}

void printAgg(int B) {
    unsigned long long N = agg_originalBits / 8;
    unsigned long long saved = agg_originalBits - agg_oracleIntrinsicBits;
    unsigned long long reductionBP = (saved * 10000) / agg_originalBits;
    unsigned long long bpb = (agg_oracleIntrinsicBits * 1000) / N;
    unsigned long long cr = (agg_originalBits * 1000) / agg_oracleIntrinsicBits;

    printf("====================================================\n");
    printf("RESUMO B = %d\n", B);
    printf("====================================================\n");
    printf("Datasets = 14\n");
    printf("Bytes = %llu\n", N);
    printf("Original Bits = %llu\n", agg_originalBits);
    printf("Blocks = %llu\n", agg_totalBlocks);
    printf("Oracle Intrinsic Bits = %llu\n", agg_oracleIntrinsicBits);
    printf("Bits Saved = %llu\n", saved);
    printf("Reduction = %llu.%02llu %%\n", reductionBP / 100, reductionBP % 100);
    printf("Bits Per Byte = %llu.%03llu\n", bpb / 1000, bpb % 1000);
    printf("Compression Ratio = %llu.%03llu\n", cr / 1000, cr % 1000);
    
    printf("\n--- UNIQUE WINS ---\n");
    printf("RAW: %llu\nCONST: %llu\nAP: %llu\nFoR: %llu\nDELTA: %llu\nRLE: %llu\nMASK: %llu\nPAL2: %llu\nPAL3: %llu\n",
           agg_rawWins, agg_const_mWins, agg_apWins, agg_for_mWins, agg_deltaWins, agg_rleWins, agg_maskWins, agg_pal2Wins, agg_pal3Wins);
           
    printf("\n--- TIE PARTICIPATIONS ---\n");
    printf("RAW: %llu\nCONST: %llu\nAP: %llu\nFoR: %llu\nDELTA: %llu\nRLE: %llu\nMASK: %llu\nPAL2: %llu\nPAL3: %llu\n",
           agg_rawTies, agg_const_mTies, agg_apTies, agg_for_mTies, agg_deltaTies, agg_rleTies, agg_maskTies, agg_pal2Ties, agg_pal3Ties);

    printf("\n--- MARGINAL BITS ---\n");
    printf("RAW: N/A\nCONST: %llu\nAP: %llu\nFoR: %llu\nDELTA: %llu\nRLE: %llu\nMASK: %llu\nPAL2: %llu\nPAL3: %llu\n",
           agg_const_mMarginal, agg_apMarginal, agg_for_mMarginal, agg_deltaMarginal, agg_rleMarginal, agg_maskMarginal, agg_pal2Marginal, agg_pal3Marginal);

    printf("\n--- PALETTE POTENTIAL ---\n");
    printf("Palette Potential: %llu bits\n", agg_palettePotential);

    printf("\n--- GAP DISTRIBUTION ---\n");
    printf("Gap 0 (Ties): %llu\nGap 1: %llu\nGap 2: %llu\nGap 3-4: %llu\nGap 5+: %llu\n",
           agg_gap0, agg_gap1, agg_gap2, agg_gap3a4, agg_gap5mais);
    printf("Maior Gap: %llu\n", agg_maiorGap);
    printf("====================================================\n\n");
}

void runExaustivo(int B) {
    reset_dataset_vars();
    ds_originalBits = 1; // dummy to avoid division by zero
    if (B == 2) {
        for(int x0=0; x0<=255; x0++) {
            for(int x1=0; x1<=255; x1++) {
                process_block(2, x0, x1, 0, 0);
            }
        }
    } else if (B == 3) {
        for(int x0=0; x0<=31; x0++) {
            for(int x1=0; x1<=31; x1++) {
                for(int x2=0; x2<=31; x2++) {
                    process_block(3, x0, x1, x2, 0);
                }
            }
        }
    } else if (B == 4) {
        for(int x0=0; x0<=15; x0++) {
            for(int x1=0; x1<=15; x1++) {
                for(int x2=0; x2<=15; x2++) {
                    for(int x3=0; x3<=15; x3++) {
                        process_block(4, x0, x1, x2, x3);
                    }
                }
            }
        }
    }
    printf("EXAUSTIVO B=%d; BLOCKS=%llu; BEST=%llu; WINS(R/C/A/F/D/RL/M/P2/P3): %llu/%llu/%llu/%llu/%llu/%llu/%llu/%llu/%llu; MARGINAL(C/A/F/D/RL/M/P2/P3): %llu/%llu/%llu/%llu/%llu/%llu/%llu/%llu\n",
           B, ds_totalBlocks, ds_oracleIntrinsicBits,
           ds_rawWins, ds_const_mWins, ds_apWins, ds_for_mWins, ds_deltaWins, ds_rleWins, ds_maskWins, ds_pal2Wins, ds_pal3Wins,
           ds_const_mMarginal, ds_apMarginal, ds_for_mMarginal, ds_deltaMarginal, ds_rleMarginal, ds_maskMarginal, ds_pal2Marginal, ds_pal3Marginal);
}

#ifndef RUN_TESTS
int main(void) {
    printf("INICIANDO BENCHMARK INTRINSECO\n\n");
    
    // Core
    for (int b = 2; b <= 4; b++) {
        reset_agg_vars();
        for (int i = 1; i <= 14; i++) {
            runDataset(b, i, 12000, 0);
            if (benchmarkFalhou) return 1;
        }
        printAgg(b);
    }
    
    printf("\n--- MICRO-CORPUS TEXTUAL ---\n");
    for (int b = 2; b <= 4; b++) {
        runDataset(b, 15, 4, 1);
        runDataset(b, 16, 4, 1);
        runDataset(b, 17, 4, 1);
        runDataset(b, 18, 10, 1);
        runDataset(b, 19, 10, 1);
        runDataset(b, 20, 10, 1);
        runDataset(b, 21, 9, 1);
        if (benchmarkFalhou) return 1;
    }
    
    printf("\n--- DIAGNÓSTICO EXAUSTIVO ---\n");
    runExaustivo(2);
    runExaustivo(3);
    runExaustivo(4);
    
    return 0;
}
#endif
