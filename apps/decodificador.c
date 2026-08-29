#include <stdio.h>
#include "../src/codec08.h"

int main() {
    int n;
    if(!codecDecode()){fprintf(stderr,"DECODE FAIL\n");return 1;}
    n=codecDecodedN();printf("N = %d\nDados:\n%d",n,codecDecodedValue(0));
    if(n>=2)printf(" %d",codecDecodedValue(1));
    if(n>=3)printf(" %d",codecDecodedValue(2));
    if(n>=4)printf(" %d",codecDecodedValue(3));
    printf("\nDECODE OK\n");
    return 0;
}
