#ifndef CODEC08_H
#define CODEC08_H

int codecSetInput(int n, int x0, int x1, int x2, int x3);
int codecEncode(void);
int codecDecode(void);
int codecDecodedN(void);
int codecDecodedValue(int position);
int codecMode(void);
int codecStreamRaw(void);
int codecHeaderBits(void);
int codecIdBits(void);
int codecParameterBits(void);
int codecPayloadBits(void);
int codecLogicalBits(void);
int codecPaddingBits(void);
int codecPhysicalBits(void);
int codecLastError(void);
int codecBitIoSelfTest(void);

#endif
