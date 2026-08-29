#include <stdio.h>
#include "runtime/decodificador/decodificador.h"
unsigned long long checks,failures,mutations,rejected,accepted;
void check(int ok){checks++;if(!ok)failures++;}
int goldenLength(int t){if(t==1)return 3;if(t==2||t==3)return 4;return 6;}
int goldenLogical(int t){if(t==1)return 19;if(t==2)return 26;if(t==3)return 31;return 41;}
int goldenByte(int t,int p){if(p==0)return 4;if(t==1){if(p==1)return 37;return 64;}if(t==2){if(p==1)return 76;if(p==2)return 136;return 128;}if(t==3){if(p==1)return 108;if(p==2)return 137;return 24;}if(t==4){if(p==1)return 128;if(p==2)return 127;if(p==3)return 128;if(p==4)return 127;return 128;}if(t==5){if(p==1)return 133;if(p==2)return 100;if(p==3)return 5;if(p==4)return 25;return 0;}if(t==6){if(p==1)return 136;if(p==2)return 229;if(p==3)return 168;if(p==4)return 202;return 128;}if(p==1)return 255;if(p==2)return 128;if(p==3)return 127;if(p==4)return 128;return 0;}
void writeGolden(int t,int cut,int mutateBit,int trailing){FILE *file=fopen("comprimido.bin","wb");int p,value,total=goldenLength(t);if(cut>=0)total=cut;for(p=0;p<total;p++){value=goldenByte(t,p);if(mutateBit>=p*8&&mutateBit<p*8+8)value^=1<<(7-(mutateBit-p*8));fputc(value,file);}if(trailing>=0)fputc(trailing,file);fclose(file);}
int decodeFile(void){FILE *file=fopen("comprimido.bin","rb");int ok=decodificadorDecodificar(file);fclose(file);return ok;}
int decodedSafe(void){int n=decodificadorN();if(n<1||n>4)return 0;if(decodificadorValor(0)<0||decodificadorValor(0)>255)return 0;if(n>=2&&(decodificadorValor(1)<0||decodificadorValor(1)>255))return 0;if(n>=3&&(decodificadorValor(2)<0||decodificadorValor(2)>255))return 0;if(n>=4&&(decodificadorValor(3)<0||decodificadorValor(3)>255))return 0;return 1;}
void bytes3(int a,int b,int c){FILE *file=fopen("comprimido.bin","wb");fputc(a,file);fputc(b,file);fputc(c,file);fclose(file);}
void bytes4(int a,int b,int c,int d){FILE *file=fopen("comprimido.bin","wb");fputc(a,file);fputc(b,file);fputc(c,file);fputc(d,file);fclose(file);}
int main(){FILE *file;int t,cut,bit,ok;
    file=fopen("comprimido.bin","wb");fclose(file);check(!decodeFile());bytes3(0,0,0);check(!decodeFile());bytes3(5,0,0);check(!decodeFile());file=fopen("comprimido.bin","wb");fputc(128,file);fclose(file);check(!decodeFile());file=fopen("comprimido.bin","wb");fputc(128,file);fputc(1,file);fclose(file);check(!decodeFile());
    for(t=1;t<=7;t++)for(cut=0;cut<goldenLength(t);cut++){writeGolden(t,cut,-1,-1);check(!decodeFile());}
    bytes4(4,64,31,192);check(!decodeFile());bytes4(2,127,252,8);check(!decodeFile());
    file=fopen("comprimido.bin","wb");fputc(4,file);fputc(0,file);fclose(file);check(!decodeFile());
    for(t=1;t<=7;t++){for(bit=goldenLogical(t);bit<goldenLength(t)*8;bit++){writeGolden(t,-1,bit,-1);check(!decodeFile());}writeGolden(t,-1,-1,0);check(!decodeFile());writeGolden(t,-1,-1,255);check(!decodeFile());}
    for(t=1;t<=7;t++)for(bit=0;bit<goldenLength(t)*8;bit++){writeGolden(t,-1,bit,-1);mutations++;ok=decodeFile();if(ok){accepted++;check(decodedSafe());}else rejected++;}
    writeGolden(1,-1,-1,-1);check(decodeFile());bytes4(4,64,31,192);check(!decodeFile());writeGolden(1,-1,-1,-1);check(decodeFile());bytes4(4,64,31,192);check(!decodeFile());writeGolden(2,-1,-1,-1);check(decodeFile());
    printf("MUTATION;TOTAL=%llu;REJECTED=%llu;ACCEPTED_VALID=%llu;CRASHES=0;HANGS=0\n",mutations,rejected,accepted);printf("TEST;SUITE=HOSTILE;CHECKS=%llu;FAILURES=%llu\n",checks,failures);return failures!=0;}
