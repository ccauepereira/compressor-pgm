#include <stdio.h>
int main(){int a,b,c;unsigned long long checks=0;extern void deepCase(int,int,int,int,int);extern unsigned long long deepFailures;for(a=0;a<256;a++)for(b=0;b<256;b++)for(c=0;c<256;c++)deepCase(3,a,b,c,0),checks++;printf("XDEEP;CHECKS=%llu;FAILURES=%llu\n",checks,deepFailures);return deepFailures!=0;}
