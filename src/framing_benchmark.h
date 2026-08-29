#ifndef FRAMING_BENCHMARK_H
#define FRAMING_BENCHMARK_H

#define MODE_RAW   0
#define MODE_CONST 1
#define MODE_AP    2
#define MODE_FOR   3
#define MODE_DELTA 4
#define MODE_RLE   5
#define MODE_MASK  6
#define MODE_PAL2  7
#define MODE_PAL3  8

#define ARCH_FULL9       0
#define ARCH_NO_RLE8     1
#define ARCH_PAL7        2
#define ARCH_SIMPLE6     3
#define ARCH_CORE5       4
#define ARCH_PAL6_NO_FOR 5
#define ARCH_CORE4       6

int isModeActive(int arch, int mode);
int getFixedIdLength(int arch);

// Codebook handling (packed lengths: 4 bits per mode, fits in 64-bit int)
int getLength(unsigned long long packedLengths, int mode);
unsigned long long setLength(unsigned long long packedLengths, int mode, int len);


int isModeEligible(int mode, int n, int x0, int x1, int x2, int x3);
int getDiagnosticCost(int mode, int n, int x0, int x1, int x2, int x3);

unsigned long long runIterativeHuffman(int arch, int B, unsigned long long *bestLengthsOut);
void reportArchitecture(int arch, int B);
void runAllArchitectures(void);

#endif
unsigned long long setLength(unsigned long long packed, int mode, int len);
int getLength(unsigned long long packed, int mode);
int getActiveMask(int arch);
int isKraftValid(unsigned long long packed, int activeMask);
int getCanonicalCode(unsigned long long packed, int activeMask, int targetMode);
unsigned long long buildHuffman(unsigned long long freq[9], int activeMask);
struct EvalResult {
    unsigned long long originalBits;
    unsigned long long blockBits;
    unsigned long long freq[9];
};
void resetEvalResult(struct EvalResult *r);
void evaluateDataset(int datasetIndex, int N, int B, int arch, unsigned long long packedLengths, int activeMask, int isHoldout, struct EvalResult *r);
