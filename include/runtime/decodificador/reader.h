#ifndef RUNTIME_DECODIFICADOR_READER_H
#define RUNTIME_DECODIFICADOR_READER_H
#include <stdio.h>
void readerResetar(FILE *arquivo);
int readerBits(int bits);
int readerFinalizar(void);
int readerUleb128(void);
#endif
