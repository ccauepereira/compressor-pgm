#include <stdio.h>
#include "../src/codec08.h"

void printModeName(int mode) { if(mode==0)printf("RAW");else if(mode==1)printf("CONST");else if(mode==2)printf("AP");else printf("DELTA"); }
void printPercent(int numerator,int denominator) { int bp=numerator*10000/denominator;printf("%d.%02d%%",bp/100,bp%100); }
int main() {
    int n,x0=0,x1=0,x2=0,x3=0,original,change;
    if(scanf("%d",&n)!=1){fprintf(stderr,"entrada invalida\n");return 1;}
    if(n<1||n>4){fprintf(stderr,"N deve estar entre 1 e 4\n");return 1;}
    if(scanf("%d",&x0)!=1||(n>=2&&scanf("%d",&x1)!=1)||(n>=3&&scanf("%d",&x2)!=1)||(n>=4&&scanf("%d",&x3)!=1)||!codecSetInput(n,x0,x1,x2,x3)){fprintf(stderr,"byte invalido\n");return 1;}
    if(!codecEncode()){fprintf(stderr,"falha ao escrever comprimido.bin\n");return 1;}
    original=8*n;printf("N=%d\nORIGINAL_BITS=%d\n",n,original);if(codecStreamRaw())printf("STREAM_PATH=STREAM_RAW\n");else printf("STREAM_PATH=BLOCK_ADAPTIVE\n");printf("MODE=");if(codecStreamRaw())printf("RAW");else printModeName(codecMode());printf("\nHEADER_BITS=%d\nID_BITS=%d\nPARAMETER_BITS=%d\nPAYLOAD_BITS=%d\nLOGICAL_BITS=%d\nPADDING=%d\nPHYSICAL_BITS=%d\nPHYSICAL_BYTES=%d\n",codecHeaderBits(),codecIdBits(),codecParameterBits(),codecPayloadBits(),codecLogicalBits(),codecPaddingBits(),codecPhysicalBits(),codecPhysicalBits()/8);
    if(codecPhysicalBits()<original){change=original-codecPhysicalBits();printf("PHYSICAL_REDUCTION=");printPercent(change,original);printf("\n");}else if(codecPhysicalBits()==original)printf("PHYSICAL_REDUCTION=0.00%%\n");else{change=codecPhysicalBits()-original;printf("EXPANSAO=");printPercent(change,original);printf("\n");}
    return 0;
}
