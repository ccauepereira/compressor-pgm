#ifndef RUNTIME_CODIFICADOR_WRITER_H
#define RUNTIME_CODIFICADOR_WRITER_H

#include <stdio.h>
void writerResetar(FILE *arquivo);
void writerBits(int value,int bits);
int writerFinalizar(void);
int writerUleb128(int value);
#endif
