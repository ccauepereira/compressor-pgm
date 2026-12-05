#include "runtime/comum/inteiros.h"
#include "runtime/comum/spec_1_0.h"
#include "runtime/decodificador/estado.h"
#include "runtime/decodificador/reader.h"
int decodeDelta(void){int stored,k,p,z,value,previous;if(decN<2){decError=CODEC_ERR_DELTA;return 0;}decParamX0=readerBits(8);stored=readerBits(3);if(decParamX0<0||stored<0)return 0;k=stored+1;previous=decParamX0;decodificadorDefinirSaida(0,previous);for(p=1;p<decN;p++){z=readerBits(k);if(z<0)return 0;value=previous+runtimeUnzigzag(z);if(value<0||value>255){decError=CODEC_ERR_DELTA;return 0;}decodificadorDefinirSaida(p,value);previous=value;}return 1;}
