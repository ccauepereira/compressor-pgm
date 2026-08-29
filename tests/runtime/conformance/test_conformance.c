#include <stdio.h>
#include "runtime/comum/inteiros.h"
#include "runtime/comum/spec_1_0.h"
#include "runtime/codificador/codificador.h"
#include "runtime/codificador/estado.h"
#include "runtime/decodificador/decodificador.h"
#include "../reference/oracle.h"
unsigned long long checks,failures,constChecks,apChecks,deltaChecks;
void check(int ok){checks++;if(!ok)failures++;}
int golden(int x0,int x1,int x2,int x3,int path,int mode,int logical,int physical,int e0,int e1,int e2,int e3,int e4,int e5){FILE *file;int a0,a1,a2,a3,a4,a5,ok=1;codificadorDefinirEntrada(4,x0,x1,x2,x3);file=fopen("comprimido.bin","wb");if(file==0)return 0;if(!codificadorCodificar(file))ok=0;fclose(file);if(codificadorCaminho()!=path||codificadorBitsLogicos()!=logical||codificadorBitsFisicos()!=physical)ok=0;if(path==SPEC_STREAM_ADAPTIVE&&codificadorModo()!=mode)ok=0;file=fopen("comprimido.bin","rb");a0=fgetc(file);a1=fgetc(file);a2=fgetc(file);a3=fgetc(file);a4=fgetc(file);a5=fgetc(file);fclose(file);if(a0!=e0||a1!=e1||a2!=e2||a3!=e3||a4!=e4||a5!=e5)ok=0;file=fopen("comprimido.bin","rb");if(!decodificadorDecodificar(file))ok=0;fclose(file);if(decodificadorN()!=4||decodificadorValor(0)!=x0||decodificadorValor(1)!=x1||decodificadorValor(2)!=x2||decodificadorValor(3)!=x3)ok=0;return ok;}
int main(){FILE *file;int n,v,x0,d,dmin,dmax,x1,x2,x3,first0,first1,first2;
    check(golden(42,42,42,42,0,1,19,24,4,37,64,-1,-1,-1));check(golden(100,101,102,103,0,2,26,32,4,76,136,128,-1,-1));check(golden(100,101,100,102,0,3,31,32,4,108,137,24,-1,-1));check(golden(0,255,0,255,1,0,41,48,4,128,127,128,127,128));check(golden(10,200,10,50,1,0,41,48,4,133,100,5,25,0));check(golden(17,203,81,149,1,0,41,48,4,136,229,168,202,128));check(golden(255,0,255,0,1,0,41,48,4,255,128,127,128,0));
    for(v=0;v<256;v++)for(n=1;n<=4;n++){constChecks++;codificadorDefinirEntrada(n,v,v,v,v);check(codificadorCustoConst()==8);check(decodificadorReconstruirSemantico(n,SPEC_MODE_CONST,v,0,0,0,0));check(decodificadorValor(0)==v&&(n<2||decodificadorValor(1)==v)&&(n<3||decodificadorValor(2)==v)&&(n<4||decodificadorValor(3)==v));}
    codificadorDefinirEntrada(4,10,10,10,11);check(codificadorCustoConst()<0);codificadorDefinirEntrada(4,10,10,11,10);check(codificadorCustoConst()<0);codificadorDefinirEntrada(4,10,11,10,10);check(codificadorCustoConst()<0);codificadorDefinirEntrada(4,11,10,10,10);check(codificadorCustoConst()<0);
    for(n=2;n<=4;n++)for(x0=0;x0<256;x0++){dmin=-(x0/(n-1));dmax=(255-x0)/(n-1);for(d=dmin;d<=dmax;d++){x1=x0+d;x2=x1+d;x3=x2+d;apChecks++;codificadorDefinirEntrada(n,x0,x1,x2,x3);check(codificadorCustoAp()>=0);check(decodificadorReconstruirSemantico(n,SPEC_MODE_AP,x0,d-dmin,0,0,0));check(decodificadorValor(0)==x0&&decodificadorValor(1)==x1&&(n<3||decodificadorValor(2)==x2)&&(n<4||decodificadorValor(3)==x3));}}
    check(runtimeZigzag(0)==0);check(runtimeZigzag(1)==2);check(runtimeZigzag(-1)==1);check(runtimeZigzag(2)==4);check(runtimeZigzag(-2)==3);check(runtimeZigzag(255)==510);check(runtimeZigzag(-255)==509);for(d=-255;d<=255;d++){deltaChecks++;check(runtimeUnzigzag(runtimeZigzag(d))==d);}
    codificadorDefinirEntrada(2,0,255,0,0);check(codificadorCustoDelta()<0);codificadorDefinirEntrada(2,255,0,0,0);check(codificadorCustoDelta()<0);
    file=fopen("comprimido.bin","wb");fputc(2,file);fputc(0,file);fputc(31,file);fputc(224,file);fclose(file);file=fopen("comprimido.bin","rb");check(decodificadorDecodificar(file));fclose(file);check(decodificadorN()==2&&decodificadorValor(0)==0&&decodificadorValor(1)==255);
    referenceSelect(4,100,101,102,103);codificadorDefinirEntrada(4,100,101,102,103);codificadorPlanejar();check(refPath==codificadorCaminho()&&refMode==codificadorModo());
    referenceSelect(1,42,0,0,0);codificadorDefinirEntrada(1,42,0,0,0);codificadorPlanejar();check(refPath==SPEC_STREAM_RAW&&refMode==SPEC_MODE_RAW&&codificadorCaminho()==SPEC_STREAM_RAW);
    golden(42,42,42,42,0,1,19,24,4,37,64,-1,-1,-1);file=fopen("comprimido.bin","rb");first0=fgetc(file);first1=fgetc(file);first2=fgetc(file);fclose(file);golden(17,203,81,149,1,0,41,48,4,136,229,168,202,128);golden(42,42,42,42,0,1,19,24,4,37,64,-1,-1,-1);file=fopen("comprimido.bin","rb");check(fgetc(file)==first0);check(fgetc(file)==first1);check(fgetc(file)==first2);fclose(file);
    for(n=0;n<100;n++)check(golden(100,101,102,103,0,2,26,32,4,76,136,128,-1,-1));
    printf("TEST;SUITE=CONFORMANCE;CHECKS=%llu;FAILURES=%llu;CONST=%llu;AP=%llu;DELTA=%llu\n",checks,failures,constChecks,apChecks,deltaChecks);return failures!=0;}
