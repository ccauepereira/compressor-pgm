#include <stdio.h>
#include "runtime/decodificador/decodificador.h"
int main(){FILE *arquivo=fopen("comprimido.bin","rb");int n;if(arquivo==0)return 1;if(!decodificadorDecodificar(arquivo)){fclose(arquivo);printf("DECODE FAIL\n");return 1;}if(fclose(arquivo)!=0)return 1;n=decodificadorN();printf("N = %d\nDados:\n%d",n,decodificadorValor(0));if(n>=2)printf(" %d",decodificadorValor(1));if(n>=3)printf(" %d",decodificadorValor(2));if(n>=4)printf(" %d",decodificadorValor(3));printf("\nDECODE OK\n");return 0;}
