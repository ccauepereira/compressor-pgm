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
    if(archMask(0)!=511||archMask(1)!=479||archMask(2)!=415||archMask(3)!=95||archMask(4)!=31||archMask(5)!=407||archMask(6)!=23)fail++;
    for(n=0;n<7;n++) for(pos=0;pos<9;pos++) {
        int expected=0;
        if(n==0)expected=1;
        else if(n==1&&pos!=5)expected=1;
        else if(n==2&&(pos==0||pos==1||pos==2||pos==3||pos==4||pos==7||pos==8))expected=1;
        else if(n==3&&(pos==0||pos==1||pos==2||pos==3||pos==4||pos==6))expected=1;
        else if(n==4&&pos<=4)expected=1;
        else if(n==5&&(pos==0||pos==1||pos==2||pos==4||pos==7||pos==8))expected=1;
        else if(n==6&&(pos==0||pos==1||pos==2||pos==4))expected=1;
        if(activeMode(n,pos)!=expected)fail++;
    }
    {
        unsigned long long p=0, fixedBlock, prefixBlock, fixedRoute, fixedLogical, fixedPadding, fixedStorage;
        p=packedSet(p,0,2);p=packedSet(p,1,2);p=packedSet(p,2,2);p=packedSet(p,4,2);
        evalStream(10,12000,6,2,p,0,1,0);
        fixedBlock=g_blockBits;
        if(g_evalArch!=6||g_evalB!=2)fail++;
        evalStream(10,12000,6,2,p,1,1,0);
        prefixBlock=g_blockBits;
        if(g_evalArch!=6||g_evalB!=2||fixedBlock!=prefixBlock)fail++;
        reportConfig(6,2,0,1,3,0,p);
        fixedRoute=g_reportBlocks;fixedLogical=g_reportLogical;fixedPadding=g_reportPadding;fixedStorage=g_reportStorage;
        reportConfig(6,2,1,1,3,0,p);
        if(fixedRoute!=g_reportBlocks||fixedLogical!=g_reportLogical||fixedPadding!=g_reportPadding||fixedStorage!=g_reportStorage)fail++;
        evalStream(10,12000,0,2,p,0,1,0);
        if(g_evalArch!=0||g_evalB!=2)fail++;
        evalStream(10,12000,6,3,p,0,1,0);
        if(g_evalArch!=6||g_evalB!=3)fail++;
    }
    if(fail!=0){printf("RB_TEST FAIL %d\n",fail);return 1;}
    printf("RB_TEST PASS\n");
    return 0;
}
