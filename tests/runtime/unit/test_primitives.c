#include <stdio.h>
#include "runtime/codificador/estado.h"
#include "runtime/codificador/writer.h"
#include "runtime/decodificador/estado.h"
#include "runtime/decodificador/reader.h"
int checks,failures;
void check(int condition){checks++;if(!condition)failures++;}
void paddingCase(int bits,int expected){FILE *file=fopen("runtime-test.bin","wb");writerResetar(file);writerBits(0,bits);writerFinalizar();fclose(file);check(encPadding==expected);}
void ulebCase(int value,int e0,int e1,int e2,int count){FILE *file=fopen("runtime-test.bin","wb");int a,b,c;writerResetar(file);writerUleb128(value);writerFinalizar();fclose(file);file=fopen("runtime-test.bin","rb");a=fgetc(file);b=fgetc(file);c=fgetc(file);fclose(file);check(a==e0);if(count>=2)check(b==e1);else check(b==EOF);if(count>=3)check(c==e2);file=fopen("runtime-test.bin","rb");decodificadorResetarEstado();readerResetar(file);check(readerUleb128()==value);fclose(file);}
void crossCase(int v1,int w1,int v2,int w2,int v3,int w3,int v4,int w4){FILE *file=fopen("runtime-test.bin","wb");writerResetar(file);writerBits(v1,w1);writerBits(v2,w2);writerBits(v3,w3);writerBits(v4,w4);writerFinalizar();fclose(file);file=fopen("runtime-test.bin","rb");readerResetar(file);check(readerBits(w1)==v1);check(readerBits(w2)==v2);check(readerBits(w3)==v3);check(readerBits(w4)==v4);check(readerFinalizar());fclose(file);}
int main(){FILE *file;int i,a,b,c,d,e,f;
    file=fopen("runtime-test.bin","wb");writerResetar(file);writerBits(5,3);writerBits(5,5);writerFinalizar();fclose(file);file=fopen("runtime-test.bin","rb");check(fgetc(file)==165);fclose(file);file=fopen("runtime-test.bin","rb");readerResetar(file);check(readerBits(3)==5);check(readerBits(5)==5);check(readerFinalizar());fclose(file);
    for(i=1;i<=8;i++){file=fopen("runtime-test.bin","wb");writerResetar(file);writerBits((1<<i)-1,i);writerFinalizar();fclose(file);file=fopen("runtime-test.bin","rb");readerResetar(file);check(readerBits(i)==(1<<i)-1);check(readerFinalizar());fclose(file);}
    file=fopen("runtime-test.bin","wb");writerResetar(file);writerBits(1,1);writerBits(165,8);writerBits(5,3);writerFinalizar();fclose(file);file=fopen("runtime-test.bin","rb");readerResetar(file);a=readerBits(1);b=readerBits(8);c=readerBits(3);check(a==1&&b==165&&c==5);check(readerFinalizar());fclose(file);
    file=fopen("runtime-test.bin","wb");writerResetar(file);writerBits(5,3);writerBits(165,8);writerBits(2,2);writerFinalizar();fclose(file);file=fopen("runtime-test.bin","rb");readerResetar(file);d=readerBits(3);e=readerBits(8);f=readerBits(2);check(d==5&&e==165&&f==2);check(readerFinalizar());fclose(file);
    crossCase(1,1,165,8,0,0,0,0);crossCase(5,3,165,8,0,0,0,0);crossCase(21,5,165,8,5,3,0,0);crossCase(85,7,2,2,0,0,0,0);crossCase(165,8,90,8,0,0,0,0);crossCase(2,2,85,7,165,8,1,1);
    file=fopen("runtime-test.bin","wb");writerResetar(file);writerBits(7,3);writerBits(0,0);writerFinalizar();fclose(file);check(encWriterLogical==3);
    paddingCase(8,0);paddingCase(9,7);paddingCase(10,6);paddingCase(15,1);paddingCase(16,0);
    ulebCase(1,1,0,0,1);ulebCase(2,2,0,0,1);ulebCase(3,3,0,0,1);ulebCase(4,4,0,0,1);ulebCase(127,127,0,0,1);ulebCase(128,128,1,0,2);ulebCase(255,255,1,0,2);ulebCase(256,128,2,0,2);ulebCase(16383,255,127,0,2);ulebCase(16384,128,128,1,3);
    file=fopen("runtime-test.bin","wb");fputc(128,file);fclose(file);file=fopen("runtime-test.bin","rb");decodificadorResetarEstado();readerResetar(file);check(readerUleb128()<0);fclose(file);
    file=fopen("runtime-test.bin","wb");fputc(255,file);fputc(255,file);fputc(255,file);fputc(255,file);fputc(255,file);fputc(1,file);fclose(file);file=fopen("runtime-test.bin","rb");decodificadorResetarEstado();readerResetar(file);check(readerUleb128()<0);fclose(file);
    file=fopen("runtime-test.bin","wb");writerResetar(file);writerBits(0,2);writerBits(1,2);writerBits(2,2);writerBits(3,2);writerFinalizar();fclose(file);file=fopen("runtime-test.bin","rb");readerResetar(file);check(readerBits(2)==0);check(readerBits(2)==1);check(readerBits(2)==2);check(readerBits(2)==3);check(readerFinalizar());fclose(file);
    printf("TEST;SUITE=PRIMITIVES;CHECKS=%d;FAILURES=%d\n",checks,failures);return failures!=0;}
