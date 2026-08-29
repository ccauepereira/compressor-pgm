import re
with open("src/benchmark.c", "r") as f:
    code = f.read()

# I will replace the CALC_MARGINAL macro with something better.
# Or just write explicit code.
code = code.split("// Calcular Marginals")[0]

code += """    // Calcular Marginals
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
"""

with open("src/benchmark.c", "w") as f:
    f.write(code)
