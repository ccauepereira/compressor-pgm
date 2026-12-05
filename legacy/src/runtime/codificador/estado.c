#include "runtime/comum/spec_1_0.h"
#include "runtime/codificador/estado.h"

FILE *encArquivo;
int encN,encX0,encX1,encX2,encX3;
int encPath,encMode,encPayloadBits,encParameterBits,encIdBits;
int encApDmin,encApStates,encApBits,encApOffset;
int encDeltaK,encDeltaZ1,encDeltaZ2,encDeltaZ3;
int encWriterByte,encWriterUsed,encWriterError,encWriterLogical,encWriterBytes;
int encLogical,encPadding,encPhysical,encError;

void codificadorResetarEstado(void) {
    encArquivo=0;encN=0;encX0=0;encX1=0;encX2=0;encX3=0;
    encPath=SPEC_STREAM_RAW;encMode=SPEC_MODE_RAW;encPayloadBits=0;encParameterBits=0;encIdBits=0;
    encApDmin=0;encApStates=0;encApBits=0;encApOffset=0;encDeltaK=0;encDeltaZ1=0;encDeltaZ2=0;encDeltaZ3=0;
    encWriterByte=0;encWriterUsed=0;encWriterError=0;encWriterLogical=0;encWriterBytes=0;
    encLogical=0;encPadding=0;encPhysical=0;encError=CODEC_OK;
}
int codificadorDefinirEntrada(int n,int x0,int x1,int x2,int x3) {
    codificadorResetarEstado();
    if(n<1||n>SPEC_PROFILE_N_MAX)return encError=CODEC_ERR_N,0;
    if(x0<0||x0>255||(n>=2&&(x1<0||x1>255))||(n>=3&&(x2<0||x2>255))||(n>=4&&(x3<0||x3>255)))return encError=CODEC_ERR_N,0;
    encN=n;encX0=x0;encX1=x1;encX2=x2;encX3=x3;return 1;
}
int codificadorValor(int position){if(position==0)return encX0;if(position==1)return encX1;if(position==2)return encX2;return encX3;}
