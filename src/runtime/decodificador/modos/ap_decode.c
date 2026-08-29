#include "runtime/comum/inteiros.h"
#include "runtime/comum/spec_1_0.h"
#include "runtime/decodificador/estado.h"
#include "runtime/decodificador/reader.h"
int decodeAp(void){int q,dmin,dmax,states,bits,offset,p,value;if(decN<2){decError=CODEC_ERR_AP;return 0;}decParamX0=readerBits(8);if(decParamX0<0)return 0;q=decN-1;dmin=-(decParamX0/q);dmax=(255-decParamX0)/q;states=dmax-dmin+1;bits=runtimeBitsStates(states);offset=readerBits(bits);if(offset<0)return 0;if(offset>=states){decError=CODEC_ERR_AP;return 0;}for(p=0;p<decN;p++){value=decParamX0+p*(offset+dmin);if(value<0||value>255){decError=CODEC_ERR_AP;return 0;}decodificadorDefinirSaida(p,value);}return 1;}
