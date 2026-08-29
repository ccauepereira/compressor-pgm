#ifndef RUNTIME_CODIFICADOR_ESTADO_H
#define RUNTIME_CODIFICADOR_ESTADO_H

#include <stdio.h>

extern FILE *encArquivo;
extern int encN,encX0,encX1,encX2,encX3;
extern int encPath,encMode,encPayloadBits,encParameterBits,encIdBits;
extern int encApDmin,encApStates,encApBits,encApOffset;
extern int encDeltaK,encDeltaZ1,encDeltaZ2,encDeltaZ3;
extern int encWriterByte,encWriterUsed,encWriterError,encWriterLogical,encWriterBytes;
extern int encLogical,encPadding,encPhysical,encError;

void codificadorResetarEstado(void);
int codificadorDefinirEntrada(int n,int x0,int x1,int x2,int x3);
int codificadorValor(int position);

#endif
