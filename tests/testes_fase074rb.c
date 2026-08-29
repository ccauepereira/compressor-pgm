#include <stdio.h>
#define RB_NO_MAIN
#include "../src/fase074rb.c"

int main() {
    int a,b,c,d,n,r,pos,fail=0;
    for (n=2;n<=4;n++) for(a=0;a<16;a++) for(b=0;b<16;b++) for(c=0;c<16;c++) for(d=0;d<16;d++) {
        r=pal2Rank(n,a,b,c,d);
        if (r>=0) for(pos=0;pos<n;pos++) {
            int expected=a;
            int other=b;
            if (other==a && n>=3) other=c;
            if (other==a && n>=4) other=d;
            if(pos==1)expected=b; else if(pos==2)expected=c; else if(pos==3)expected=d;
            if(pal2Decode(n,a,other,r,pos)!=expected) { if(fail<3)printf("P2 n%d %d %d %d %d r%d p%d got%d exp%d\n",n,a,b,c,d,r,pos,pal2Decode(n,a,other,r,pos),expected); fail++; }
        }
        r=pal3Rank(n,a,b,c,d);
        if (r>=0) for(pos=0;pos<n;pos++) {
            int expected=a;
            int pb=b,pc=c;
            if (pb==a && n>=3) pb=c;
            if (pb==a && n>=4) pb=d;
            if (pc==a || pc==pb) { if (n>=4 && d!=a && d!=pb) pc=d; else pc=pb; }
            if(pos==1)expected=b; else if(pos==2)expected=c; else if(pos==3)expected=d;
            if(pal3Decode(n,a,pb,pc,r,pos)!=expected) { if(fail<3)printf("P3 n%d %d %d %d %d r%d p%d got%d exp%d\n",n,a,b,c,d,r,pos,pal3Decode(n,a,pb,pc,r,pos),expected); fail++; }
        }
    }
    if (pal2RankValido(2,1)||pal2RankValido(3,3)||pal2RankValido(4,7)) fail++;
    if (pal3RankValido(3,1)||pal3RankValido(4,6)||pal3RankValido(4,7)) fail++;
    {
        unsigned long long p=0;
        p=packedSet(p,0,1);p=packedSet(p,1,2);p=packedSet(p,2,3);p=packedSet(p,3,3);
        if(!kraftValid(p,15))fail++;
        for(pos=0;pos<4;pos++) if(prefixDecode(p,15,codeCanonical(p,15,pos), (int)packedGet(p,pos))!=pos) fail++;
        p=0;p=packedSet(p,0,1);p=packedSet(p,1,2);p=packedSet(p,2,2);p=packedSet(p,3,3);
        if(kraftValid(p,15))fail++;
    }
    huffBuild(15,100,50,10,10,0,0,0,0,0);
    if(!kraftValid(packedSet(packedSet(packedSet(packedSet(0,0,hLength(0)),1,hLength(1)),2,hLength(2)),3,hLength(3)),15))fail++;
    if(fail!=0){printf("RB_TEST FAIL %d\n",fail);return 1;}
    printf("RB_TEST PASS\n");
    return 0;
}
