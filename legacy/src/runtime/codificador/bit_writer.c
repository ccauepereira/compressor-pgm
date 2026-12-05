#include "runtime/codificador/estado.h"
#include "runtime/codificador/writer.h"
void writerResetar(FILE *arquivo){encArquivo=arquivo;encWriterByte=0;encWriterUsed=0;encWriterError=0;encWriterLogical=0;encWriterBytes=0;}
void writerBits(int value,int bits){int shift,bit;if(bits<0||bits>16||value<0){encWriterError=1;return;}for(shift=bits-1;shift>=0;shift--){bit=(value>>shift)&1;encWriterByte=(encWriterByte<<1)|bit;encWriterUsed++;encWriterLogical++;if(encWriterUsed==8){if(fputc(encWriterByte,encArquivo)==EOF)encWriterError=1;encWriterByte=0;encWriterUsed=0;encWriterBytes++;}}}
int writerFinalizar(void){encPadding=0;if(encWriterUsed!=0){encPadding=8-encWriterUsed;encWriterByte<<=encPadding;if(fputc(encWriterByte,encArquivo)==EOF)encWriterError=1;encWriterBytes++;encWriterUsed=0;}encPhysical=encWriterBytes*8;return !encWriterError;}
