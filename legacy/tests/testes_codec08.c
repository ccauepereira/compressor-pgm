#include <stdio.h>
#include "../src/codec08.h"

int testVector(int x0,int x1,int x2,int x3,int mode,int raw,int logical,int physical,int e0,int e1,int e2,int e3,int e4,int e5) {
    FILE *file;
    int a0,a1,a2,a3,a4,a5,fail=0;
    if(!codecSetInput(4,x0,x1,x2,x3)||!codecEncode())return 1;
    if(codecMode()!=mode||codecStreamRaw()!=raw||codecLogicalBits()!=logical||codecPhysicalBits()!=physical)fail++;
    file=fopen("comprimido.bin","rb");if(file==0)return 1;
    a0=fgetc(file);a1=fgetc(file);a2=fgetc(file);a3=fgetc(file);a4=fgetc(file);a5=fgetc(file);fclose(file);
    if(a0!=e0||a1!=e1||a2!=e2||a3!=e3||a4!=e4||a5!=e5)fail++;
    if(!codecDecode())fail++;
    if(codecDecodedN()!=4||codecDecodedValue(0)!=x0||codecDecodedValue(1)!=x1||codecDecodedValue(2)!=x2||codecDecodedValue(3)!=x3)fail++;
    return fail;
}
int main() {
    FILE *file;
    int fail=0,a0,a1,a2,a3,a4,a5,b0,b1,b2,b3,b4,b5;
    if(!codecBitIoSelfTest())fail++;
    fail+=testVector(42,42,42,42,1,0,19,24,4,37,64,-1,-1,-1);
    fail+=testVector(100,101,102,103,2,0,26,32,4,76,136,128,-1,-1);
    fail+=testVector(100,101,100,102,3,0,31,32,4,108,137,24,-1,-1);
    fail+=testVector(0,255,0,255,0,1,41,48,4,128,127,128,127,128);
    fail+=testVector(10,200,10,50,0,1,41,48,4,133,100,5,25,0);
    fail+=testVector(17,203,81,149,0,1,41,48,4,136,229,168,202,128);
    fail+=testVector(255,0,255,0,0,1,41,48,4,255,128,127,128,0);
    if(!codecSetInput(4,100,101,102,103)||!codecEncode())fail++;
    file=fopen("comprimido.bin","rb");if(file==0)fail++;else{a0=fgetc(file);a1=fgetc(file);a2=fgetc(file);a3=fgetc(file);a4=fgetc(file);a5=fgetc(file);fclose(file);}
    if(!codecEncode())fail++;
    file=fopen("comprimido.bin","rb");if(file==0)fail++;else{b0=fgetc(file);b1=fgetc(file);b2=fgetc(file);b3=fgetc(file);b4=fgetc(file);b5=fgetc(file);fclose(file);}
    if(a0!=b0||a1!=b1||a2!=b2||a3!=b3||a4!=b4||a5!=b5)fail++;
    file=fopen("comprimido.bin","wb");if(file==0)fail++;else{fputc(4,file);fclose(file);if(codecDecode())fail++;}
    file=fopen("comprimido.bin","wb");if(file==0)fail++;else{fputc(4,file);fputc(192,file);fputc(31,file);fputc(192,file);fclose(file);if(codecDecode())fail++;}
    file=fopen("comprimido.bin","wb");if(file==0)fail++;else{fputc(1,file);fputc(69,file);fputc(64,file);fclose(file);if(codecDecode())fail++;}
    if(fail!=0){printf("CODEC_TEST FAIL %d\n",fail);return 1;}
    printf("CODEC_TEST PASS\n");
    return 0;
}
