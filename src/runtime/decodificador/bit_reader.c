#include "runtime/comum/spec_1_0.h"
#include "runtime/decodificador/estado.h"
#include "runtime/decodificador/reader.h"
void readerResetar(FILE *arquivo){decArquivo=arquivo;decReaderByte=0;decReaderRemaining=0;decReaderError=0;decReaderBits=0;}
int readerBits(int bits){int result=0,value,bit;if(bits<0||bits>16){decReaderError=1;decError=CODEC_ERR_EOF;return -1;}while(bits>0){if(decReaderRemaining==0){value=fgetc(decArquivo);if(value==EOF){decReaderError=1;decError=CODEC_ERR_EOF;return -1;}decReaderByte=value;decReaderRemaining=8;}bit=(decReaderByte>>(decReaderRemaining-1))&1;decReaderRemaining--;decReaderBits++;result=(result<<1)|bit;bits--;}return result;}
int readerFinalizar(void){int bit,value;while(decReaderRemaining>0){bit=(decReaderByte>>(decReaderRemaining-1))&1;decReaderRemaining--;if(bit!=0){decReaderError=1;decError=CODEC_ERR_PADDING;}}value=fgetc(decArquivo);if(value!=EOF){decReaderError=1;decError=CODEC_ERR_TRAILING;}return !decReaderError;}
