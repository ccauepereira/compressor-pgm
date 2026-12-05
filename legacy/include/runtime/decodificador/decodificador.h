#ifndef RUNTIME_DECODIFICADOR_H
#define RUNTIME_DECODIFICADOR_H
#include <stdio.h>
int decodificadorDecodificar(FILE *arquivo);
int decodificadorReconstruirSemantico(int n,int mode,int x0,int aux,int z1,int z2,int z3);
int decodificadorN(void);int decodificadorValor(int position);int decodificadorErro(void);
#endif
