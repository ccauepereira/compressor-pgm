#include "runtime/comum/spec_1_0.h"
#include "runtime/decodificador/estado.h"
FILE *decArquivo;int decN,decOut0,decOut1,decOut2,decOut3,decError;int decReaderByte,decReaderRemaining,decReaderError,decReaderBits;int decParamX0,decParamAux,decParamZ1,decParamZ2,decParamZ3;
void decodificadorResetarEstado(void){decArquivo=0;decN=0;decOut0=0;decOut1=0;decOut2=0;decOut3=0;decError=CODEC_OK;decReaderByte=0;decReaderRemaining=0;decReaderError=0;decReaderBits=0;decParamX0=0;decParamAux=0;decParamZ1=0;decParamZ2=0;decParamZ3=0;}
void decodificadorDefinirSaida(int p,int v){if(p==0)decOut0=v;else if(p==1)decOut1=v;else if(p==2)decOut2=v;else decOut3=v;}
