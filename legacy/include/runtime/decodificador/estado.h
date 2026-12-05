#ifndef RUNTIME_DECODIFICADOR_ESTADO_H
#define RUNTIME_DECODIFICADOR_ESTADO_H
#include <stdio.h>
extern FILE *decArquivo;
extern int decN,decOut0,decOut1,decOut2,decOut3,decError;
extern int decReaderByte,decReaderRemaining,decReaderError,decReaderBits;
extern int decParamX0,decParamAux,decParamZ1,decParamZ2,decParamZ3;
void decodificadorResetarEstado(void);
void decodificadorDefinirSaida(int position,int value);
#endif
