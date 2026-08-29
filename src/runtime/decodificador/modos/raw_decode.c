#include "runtime/decodificador/estado.h"
#include "runtime/decodificador/reader.h"
int decodeRaw(void){int p,v;for(p=0;p<decN;p++){v=readerBits(8);if(v<0)return 0;decodificadorDefinirSaida(p,v);}return 1;}
