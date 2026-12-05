#include "runtime/codificador/estado.h"
#include "runtime/codificador/writer.h"
void encodeRaw(void){int p;for(p=0;p<encN;p++)writerBits(codificadorValor(p),8);}
