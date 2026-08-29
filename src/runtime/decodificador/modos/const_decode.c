#include "runtime/decodificador/estado.h"
#include "runtime/decodificador/reader.h"
int decodeConst(void){int p,v=readerBits(8);if(v<0)return 0;for(p=0;p<decN;p++)decodificadorDefinirSaida(p,v);return 1;}
