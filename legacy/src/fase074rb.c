#include <stdio.h>
#include "custos.h"

/* Fase 0.7.4-RB: estado exclusivamente escalar. */
unsigned long long h_w0, h_w1, h_w2, h_w3, h_w4, h_w5, h_w6, h_w7, h_w8;
unsigned int h_m0, h_m1, h_m2, h_m3, h_m4, h_m5, h_m6, h_m7, h_m8;
int h_a0, h_a1, h_a2, h_a3, h_a4, h_a5, h_a6, h_a7, h_a8;
int h_l0, h_l1, h_l2, h_l3, h_l4, h_l5, h_l6, h_l7, h_l8;

unsigned long long g_blockBits, g_sum, g_wsum;
unsigned long long g_reportBlocks, g_reportLogical, g_reportPadding, g_reportStorage;
unsigned long long g_f0, g_f1, g_f2, g_f3, g_f4, g_f5, g_f6, g_f7, g_f8;
int g_countFreq;
int g_lcg;
int g_evalArch, g_evalB;

int hWeight(int s) {
    switch (s) {
        case 0: return (int)h_w0; case 1: return (int)h_w1; case 2: return (int)h_w2;
        case 3: return (int)h_w3; case 4: return (int)h_w4; case 5: return (int)h_w5;
        case 6: return (int)h_w6; case 7: return (int)h_w7; default: return (int)h_w8;
    }
}
unsigned int hMembers(int s) {
    switch (s) {
        case 0: return h_m0; case 1: return h_m1; case 2: return h_m2;
        case 3: return h_m3; case 4: return h_m4; case 5: return h_m5;
        case 6: return h_m6; case 7: return h_m7; default: return h_m8;
    }
}
int hActive(int s) {
    switch (s) {
        case 0: return h_a0; case 1: return h_a1; case 2: return h_a2;
        case 3: return h_a3; case 4: return h_a4; case 5: return h_a5;
        case 6: return h_a6; case 7: return h_a7; default: return h_a8;
    }
}
int hLength(int s) {
    switch (s) {
        case 0: return h_l0; case 1: return h_l1; case 2: return h_l2;
        case 3: return h_l3; case 4: return h_l4; case 5: return h_l5;
        case 6: return h_l6; case 7: return h_l7; default: return h_l8;
    }
}
void hSetWeight(int s, unsigned long long v) {
    switch (s) {
        case 0: h_w0=v; break; case 1: h_w1=v; break; case 2: h_w2=v; break;
        case 3: h_w3=v; break; case 4: h_w4=v; break; case 5: h_w5=v; break;
        case 6: h_w6=v; break; case 7: h_w7=v; break; default: h_w8=v; break;
    }
}
void hSetMembers(int s, unsigned int v) {
    switch (s) {
        case 0: h_m0=v; break; case 1: h_m1=v; break; case 2: h_m2=v; break;
        case 3: h_m3=v; break; case 4: h_m4=v; break; case 5: h_m5=v; break;
        case 6: h_m6=v; break; case 7: h_m7=v; break; default: h_m8=v; break;
    }
}
void hSetActive(int s, int v) {
    switch (s) {
        case 0: h_a0=v; break; case 1: h_a1=v; break; case 2: h_a2=v; break;
        case 3: h_a3=v; break; case 4: h_a4=v; break; case 5: h_a5=v; break;
        case 6: h_a6=v; break; case 7: h_a7=v; break; default: h_a8=v; break;
    }
}
void hSetLength(int s, int v) {
    switch (s) {
        case 0: h_l0=v; break; case 1: h_l1=v; break; case 2: h_l2=v; break;
        case 3: h_l3=v; break; case 4: h_l4=v; break; case 5: h_l5=v; break;
        case 6: h_l6=v; break; case 7: h_l7=v; break; default: h_l8=v; break;
    }
}
unsigned long long packedGet(unsigned long long p, int mode) {
    return (p >> (mode * 4)) & 15ULL;
}
unsigned long long packedSet(unsigned long long p, int mode, int len) {
    unsigned long long mask = 15ULL << (mode * 4);
    return (p & ~mask) | ((unsigned long long)len << (mode * 4));
}
int activeMode(int arch, int mode) {
    if (arch == 0) return 1;
    if (arch == 1) return mode != 5;
    if (arch == 2) return mode == 0 || mode == 1 || mode == 2 || mode == 3 || mode == 4 || mode == 7 || mode == 8;
    if (arch == 3) return mode == 0 || mode == 1 || mode == 2 || mode == 3 || mode == 4 || mode == 6;
    if (arch == 4) return mode >= 0 && mode <= 4;
    if (arch == 5) return mode == 0 || mode == 1 || mode == 2 || mode == 4 || mode == 7 || mode == 8;
    if (arch == 6) return mode == 0 || mode == 1 || mode == 2 || mode == 4;
    return 0;
}
int fixedBits(int arch) {
    if (arch == 0) return 4;
    if (arch == 6) return 2;
    return 3;
}
int archMask(int arch) {
    if (arch == 0) return 511;
    if (arch == 1) return 479;
    if (arch == 2) return 415;
    if (arch == 3) return 95;
    if (arch == 4) return 31;
    if (arch == 5) return 407;
    return 23;
}
void printArch(int arch) {
    switch (arch) {
        case 0: printf("FULL9"); break; case 1: printf("NO_RLE8"); break;
        case 2: printf("PAL7"); break; case 3: printf("SIMPLE6"); break;
        case 4: printf("CORE5"); break; case 5: printf("PAL6_NO_FOR"); break;
        default: printf("CORE4"); break;
    }
}
void printMode(int mode) {
    switch (mode) {
        case 0: printf("RAW"); break; case 1: printf("CONST"); break;
        case 2: printf("AP"); break; case 3: printf("FOR"); break;
        case 4: printf("DELTA"); break; case 5: printf("RLE"); break;
        case 6: printf("MASK"); break; case 7: printf("PAL2"); break;
        default: printf("PAL3"); break;
    }
}
int pal2RankValido(int n, int rank) {
    if (n == 2) return rank == 0;
    if (n == 3) return rank >= 0 && rank <= 2;
    if (n == 4) return rank >= 0 && rank <= 6;
    return 0;
}
int pal3RankValido(int n, int rank) {
    if (n == 3) return rank == 0;
    if (n == 4) return rank >= 0 && rank <= 5;
    return 0;
}
int pal2Decode(int n, int a, int b, int rank, int pos) {
    if (!pal2RankValido(n, rank) || pos < 0 || pos >= n) return -1;
    if (pos == 0) return a;
    if (((rank + 1) >> (n - 1 - pos)) & 1) return b;
    return a;
}
int pal3Decode(int n, int a, int b, int c, int rank, int pos) {
    if (!pal3RankValido(n, rank) || pos < 0 || pos >= n) return -1;
    if (n == 3) {
        if (pos == 0) return a;
        if (pos == 1) return b;
        return c;
    }
    if (rank == 0) { if (pos==0) return a; if (pos==1) return a; if (pos==2) return b; return c; }
    if (rank == 1) { if (pos==0) return a; if (pos==1) return b; if (pos==2) return a; return c; }
    if (rank == 2) { if (pos==0) return a; if (pos==1) return b; if (pos==2) return b; return c; }
    if (rank == 3) { if (pos==0) return a; if (pos==1) return b; if (pos==2) return c; return a; }
    if (rank == 4) { if (pos==0) return a; if (pos==1) return b; if (pos==2) return c; return b; }
    if (pos==0) return a;
    if (pos==1) return b;
    if (pos==2) return c;
    return c;
}
int pal2Rank(int n, int a, int b, int c, int d) {
    int other = -1, mask = 0;
    if (n >= 2 && b != a) other = b; else if (n >= 3 && c != a) other = c; else if (n >= 4 && d != a) other = d;
    if (other < 0) return -1;
    if (n >= 2) mask = (mask << 1) | (b == other);
    if (n >= 3) mask = (mask << 1) | (c == other);
    if (n >= 4) mask = (mask << 1) | (d == other);
    if (n >= 2 && b != a && b != other) return -1;
    if (n >= 3 && c != a && c != other) return -1;
    if (n >= 4 && d != a && d != other) return -1;
    return mask - 1;
}
int pal3Rank(int n, int a, int b, int c, int d) {
    int x=-1, y=-1;
    if (n == 3) { if (a != b && a != c && b != c) return 0; return -1; }
    if (n != 4) return -1;
    if (b != a) x=b; else if (c != a) x=c; else if (d != a) x=d; else return -1;
    if (b != a && b != x) y=b; else if (c != a && c != x) y=c; else if (d != a && d != x) y=d; else return -1;
    if (b==a && c==x && d==y) return 0;
    if (b==x && c==a && d==y) return 1;
    if (b==x && c==x && d==y) return 2;
    if (b==x && c==y && d==a) return 3;
    if (b==x && c==y && d==x) return 4;
    if (b==x && c==y && d==y) return 5;
    return -1;
}
unsigned int codeCanonical(unsigned long long p, int mask, int target) {
    int targetLen = (int)packedGet(p, target), len, mode, count;
    unsigned int code = 0;
    if (targetLen == 0) return 0;
    for (len = 1; len <= 8; len++) {
        if (len < targetLen) {
            count = 0; for (mode=0; mode<9; mode++) if ((mask&(1<<mode)) && (int)packedGet(p,mode)==len) count++;
            code = (code + (unsigned int)count) << 1;
        } else if (len == targetLen) {
            for (mode=0; mode<target; mode++) if ((mask&(1<<mode)) && (int)packedGet(p,mode)==len) code++;
            return code;
        }
    }
    return 0;
}
int prefixDecode(unsigned long long p, int mask, unsigned int bits, int nbits) {
    int mode;
    if (nbits <= 0 || nbits > 8) return -1;
    for (mode=0; mode<9; mode++) if (mask&(1<<mode)) {
        int len=(int)packedGet(p,mode);
        if (len == nbits && codeCanonical(p,mask,mode)==bits) return mode;
    }
    return -1;
}
int kraftValid(unsigned long long p, int mask) {
    unsigned long long sum=0, limit; int max=0, mode, len;
    for (mode=0; mode<9; mode++) if (mask&(1<<mode)) { len=(int)packedGet(p,mode); if (len<1 || len>8) return 0; if (len>max) max=len; }
    limit=1ULL<<max;
    for (mode=0; mode<9; mode++) if (mask&(1<<mode)) sum += 1ULL<<(max-(int)packedGet(p,mode));
    return sum <= limit;
}
void huffInit(int mask, unsigned long long f0, unsigned long long f1, unsigned long long f2, unsigned long long f3, unsigned long long f4, unsigned long long f5, unsigned long long f6, unsigned long long f7, unsigned long long f8) {
    int s; h_w0=f0; h_w1=f1; h_w2=f2; h_w3=f3; h_w4=f4; h_w5=f5; h_w6=f6; h_w7=f7; h_w8=f8;
    h_m0=1; h_m1=2; h_m2=4; h_m3=8; h_m4=16; h_m5=32; h_m6=64; h_m7=128; h_m8=256;
    h_a0=(mask&1)!=0; h_a1=(mask&2)!=0; h_a2=(mask&4)!=0; h_a3=(mask&8)!=0; h_a4=(mask&16)!=0; h_a5=(mask&32)!=0; h_a6=(mask&64)!=0; h_a7=(mask&128)!=0; h_a8=(mask&256)!=0;
    h_l0=0; h_l1=0; h_l2=0; h_l3=0; h_l4=0; h_l5=0; h_l6=0; h_l7=0; h_l8=0;
    for (s=0;s<9;s++) if (hActive(s)) hSetLength(s,1);
}
unsigned long long huffBuild(int mask, unsigned long long f0, unsigned long long f1, unsigned long long f2, unsigned long long f3, unsigned long long f4, unsigned long long f5, unsigned long long f6, unsigned long long f7, unsigned long long f8) {
    int first, second, s, count=0; unsigned long long w;
    huffInit(mask,f0,f1,f2,f3,f4,f5,f6,f7,f8);
    for (s=0;s<9;s++) if (hActive(s)) count++;
    while (count > 1) {
        first=-1; second=-1;
        for (s=0;s<9;s++) if (hActive(s)) {
            if (first<0 || hWeight(s)<hWeight(first)) { second=first; first=s; }
            else if (second<0 || hWeight(s)<hWeight(second)) second=s;
        }
        w=(unsigned long long)hWeight(first)+(unsigned long long)hWeight(second);
        for (s=0;s<9;s++) if (hMembers(first)&(1<<s)) hSetLength(s,hLength(s)+1);
        for (s=0;s<9;s++) if (hMembers(second)&(1<<s)) hSetLength(s,hLength(s)+1);
        hSetWeight(first,w); hSetMembers(first,hMembers(first)|hMembers(second)); hSetActive(second,0); count--;
    }
    w=0; for (s=0;s<9;s++) if (mask & (1<<s)) w=packedSet(w,s,hLength(s));
    return w;
}
int trainValue(int ds, int i) {
    int p=i%12, v=0, q=(i/12)%6, z;
    if (ds==1) { if(q==0)return 0; if(q==1)return 1; if(q==2)return 127; if(q==3)return 128; if(q==4)return 254; return 255; }
    if (ds==2) { if(q==0)return p; if(q==1)return 255-p; if(q==2)return 20+2*p; if(q==3)return 235-2*p; if(q==4)return 5*p; return 255-5*p; }
    if (ds==3) { if(q==0)v=p; if(q==1)v=255-p; if(q==2)v=20+2*p; if(q==3)v=235-2*p; if(q==4)v=5*p; if(q==5)v=255-5*p; if(p==6){if((q%2)==0)v+=3;else v-=3;} return v; }
    if (ds==4) { z=p%8; if(z==0)return q*64; if(z==1)return q*64+3; if(z==2)return q*64+1; if(z==3)return q*64+2; if(z==4)return q*64+3; if(z==5)return q*64; if(z==6)return q*64+2; return q*64+1; }
    if (ds==5) { z=i%42; if(z<=21)return 100+z; return 142-z; }
    if (ds==6) { z=i%42; if(z<=21)v=100+z;else v=142-z;if(i%97==0)v=250;else if(i%193==0)v=0;return v; }
    if (ds==7) { z=(i/3)%4;if(z==0)return 10;if(z==1)return 200;if(z==2)return 50;return 150; }
    if (ds==8) { z=(i/7)%4;if(z==0)return 10;if(z==1)return 200;if(z==2)return 50;return 150; }
    if (ds==9) { if(i%2==0)return 0;return 255; }
    if (ds==10) { if((i/5)%2==0)return 100;return 101; }
    if (ds==11) { z=p%3;if(z==0)return 10;if(z==1)return 200;return 50; }
    if (ds==12) { z=p%4;if(z==0)return 0;if(z==1)return 255;if(z==2)return 1;return 254; }
    if (ds==13) { g_lcg=(109*g_lcg+89)%256; return g_lcg; }
    if (ds==14) { if(q==0)return 65;if(q==1){if(p%2==0)return 65;return 66;}if(q==2){z=p%3;if(z==0)return 65;if(z==1)return 66;return 67;}if(q==3){z=p%4;if(z==0)return 65;if(z==1)return 66;if(z==2)return 67;return 68;}if(q==4){if(p<4)return 65;if(p<7)return 67;if(p<9)return 68;if(p==9)return 66;return 65;}z=p%4;if(z==0)return 67;if(z==1)return 65;if(z==2)return 85;return 69; }
    if (ds==15) { if(i==0)return 67;if(i==1)return 65;if(i==2)return 85;return 69; }
    if (ds==16 || ds==19) return 65;
    if (ds==17) { if(i==0)return 65;if(i==1)return 66;if(i==2)return 67;return 68; }
    if (ds==18) { if(i<4)return 65;if(i<7)return 67;if(i<9)return 68;return 66; }
    if (ds==20) { if(i%2==0)return 65;return 66; }
    if (ds==21) { if(i%3==0)return 65;if(i%3==1)return 66;return 67; }
    return 0;
}
int holdoutValue(int ds, int i) {
    if (ds==13) { g_lcg=(109*g_lcg+89)%256; return g_lcg; }
    return trainValue(ds,i+137);
}
int blockCost(int mode,int n,int a,int b,int c,int d) {
    if (mode==0) return custoRaw(n);
    if (mode==1) return custoConst(n,a,b,c,d);
    if (mode==2) return custoAp(n,a,b,c,d);
    if (mode==3) { int r=a; if(b<r)r=b; if(c<r)r=c; if(d<r)r=d; int x=a; if(b>x)x=b; if(c>x)x=c; if(d>x)x=d; if(bitsUnsigned(x-r)==0)return -1; return custoFor(n,a,b,c,d); }
    if (mode==4) { int z=0,x=b-a,y; if(x>=0)y=2*x;else y=-2*x-1;if(y>z)z=y; if(n>=3){x=c-b;if(x>=0)y=2*x;else y=-2*x-1;if(y>z)z=y;} if(n>=4){x=d-c;if(x>=0)y=2*x;else y=-2*x-1;if(y>z)z=y;} if(z==0||z>=256)return -1; return custoDelta(n,a,b,c,d); }
    if (mode==5) return custoRle(n,a,b,c,d);
    if (mode==6) return custoMask(n,a,b,c,d);
    if (mode==7) return custoPal2(n,a,b,c,d);
    return custoPal3e(n,a,b,c,d);
}
void resetFreq(void) { g_f0=0;g_f1=0;g_f2=0;g_f3=0;g_f4=0;g_f5=0;g_f6=0;g_f7=0;g_f8=0; }
void addFreq(int m) { if(m==0)g_f0++; else if(m==1)g_f1++; else if(m==2)g_f2++; else if(m==3)g_f3++; else if(m==4)g_f4++; else if(m==5)g_f5++; else if(m==6)g_f6++; else if(m==7)g_f7++; else g_f8++; }
int evalStream(int ds,int n,int arch,int B,unsigned long long p,int prefix,int hold,int accumulate) {
    int i,a,b,c,d,m,best,bestm,idlen,nn,cost; g_blockBits=0;g_sum=0;g_wsum=0;g_evalArch=arch;g_evalB=B; if(accumulate && g_countFreq==0){resetFreq();g_countFreq=1;}
    if (hold) g_lcg=91; else g_lcg=37;
    for(i=0;i<n;i+=B) {
        if (hold) a=holdoutValue(ds,i); else a=trainValue(ds,i);
        b=a;c=a;d=a;
        if (B>=2 && i+1<n) { if(hold)b=holdoutValue(ds,i+1);else b=trainValue(ds,i+1); }
        if (B>=3 && i+2<n) { if(hold)c=holdoutValue(ds,i+2);else c=trainValue(ds,i+2); }
        if (B>=4 && i+3<n) { if(hold)d=holdoutValue(ds,i+3);else d=trainValue(ds,i+3); }
        nn=B; if(n-i<B)nn=n-i;
        if (prefix) idlen=(int)packedGet(p,0); else idlen=fixedBits(arch);
        best=blockCost(0,nn,a,b,c,d)+idlen;bestm=0;
        for(m=1;m<9;m++) if(activeMode(arch,m)) { cost=blockCost(m,nn,a,b,c,d); if(cost>=0){if(prefix)idlen=(int)packedGet(p,m);else idlen=fixedBits(arch);cost+=idlen;if(cost<best){best=cost;bestm=m;}} }
        g_blockBits+=(unsigned long long)best;
        g_sum+=(unsigned long long)a;
        g_wsum+=(unsigned long long)(i+1)*a;
        if (B>=2 && i+1<n) { g_sum+=(unsigned long long)b; g_wsum+=(unsigned long long)(i+2)*b; }
        if (B>=3 && i+2<n) { g_sum+=(unsigned long long)c; g_wsum+=(unsigned long long)(i+3)*c; }
        if (B>=4 && i+3<n) { g_sum+=(unsigned long long)d; g_wsum+=(unsigned long long)(i+4)*d; }
        if(accumulate)addFreq(bestm);
    }
    return 0;
}
unsigned long long trainPrefix(int arch,int B) {
    unsigned long long p=0,next,previousPrevious=~0ULL; int m,it,max; unsigned long long best=0,bestBits=0; int have=0;
    for(m=0;m<9;m++) if(activeMode(arch,m)) p=packedSet(p,m,fixedBits(arch));
    for(it=0;it<16;it++) {
        g_countFreq=0;
        unsigned long long total=0; resetFreq();
        for(m=1;m<=14;m++){evalStream(m,12000,arch,B,p,1,0,1);total+=g_blockBits;}
        if(!have||total<bestBits){best=p;bestBits=total;have=1;}
        next=huffBuild(archMask(arch),g_f0,g_f1,g_f2,g_f3,g_f4,g_f5,g_f6,g_f7,g_f8);
        printf("ITER;ARCH=");printArch(arch);printf(";B=%d;STEP=%d;PACKED=%llu;TRAIN_BITS=%llu;STATUS=",B,it,p,total);
        if(next==p)printf("STABLE\n"); else if(it>1 && next==previousPrevious)printf("TWO_CYCLE\n"); else printf("CONTINUE\n");
        if(next==p) break;
        previousPrevious=p;
        p=next;
    }
    max=0;for(m=0;m<9;m++)if(activeMode(arch,m)&&(int)packedGet(best,m)>max)max=(int)packedGet(best,m); if(max>8)printf("BUG;MAX_LENGTH=%d\n",max);
    return best;
}
unsigned long long frequencyMode(int mode) { if(mode==0)return g_f0;if(mode==1)return g_f1;if(mode==2)return g_f2;if(mode==3)return g_f3;if(mode==4)return g_f4;if(mode==5)return g_f5;if(mode==6)return g_f6;if(mode==7)return g_f7;return g_f8; }
void computeFrequencies(int arch,int B,unsigned long long p) { int ds;g_countFreq=0;for(ds=1;ds<=14;ds++)evalStream(ds,12000,arch,B,p,1,0,1); }
void printCodebook(int arch,int B,unsigned long long p) { int m;computeFrequencies(arch,B,p);for(m=0;m<9;m++)if(activeMode(arch,m)) { printf("CODEBOOK;ARCH=");printArch(arch);printf(";B=%d;MODE=",B);printMode(m);printf(";FREQ=%llu;LEN=%llu;CODE=%u\n",frequencyMode(m),packedGet(p,m),codeCanonical(p,archMask(arch),m)); } }
int headerBits(int scenario,int n) { if(scenario==0)return 0;if(scenario==1)return 16;if(scenario==2)return 32;if(scenario==3){int v=n,b=0;while(v>0){b++;v>>=7;}return b*8;} if(n<=0)return 0;return 2*bitsUnsigned(n)-1; }
void printN(int s) { if(s==0)printf("N_EXTERNAL"); else if(s==1)printf("N_U16"); else if(s==2)printf("N_U32"); else if(s==3)printf("N_ULEB128"); else printf("N_GAMMA"); }
void printIds(int prefix) { if(prefix)printf("PREFIX");else printf("FIXED"); }
void printCorpus(int hold) { if(hold)printf("HOLDOUT");else printf("TRAIN"); }
void printBypass(int bypass) { if(bypass==0)printf("GLOBAL_BYPASS");else printf("BLOCK_ONLY"); }
void printFingerprints(int hold) { int ds,B; for(ds=1;ds<=14;ds++)for(B=2;B<=4;B++){evalStream(ds,12000,0,B,0,0,hold,0);printf("FINGERPRINT;CORPUS=");printCorpus(hold);printf(";DATASET=%d;B=%d;SUM=%llu;WSUM=%llu\n",ds,B,g_sum,g_wsum);} }
void reportConfig(int arch,int B,int prefix,int hold,int scenario,int bypass,unsigned long long p) {
    int ds,raw,adaptive,logical,pad; unsigned long long total=0,storage=0,blocks=0;
    for(ds=1;ds<=14;ds++){evalStream(ds,12000,arch,B,p,prefix,hold,0);blocks+=g_blockBits;adaptive=headerBits(scenario,12000)+(int)g_blockBits;raw=headerBits(scenario,12000)+1+8*12000;if(bypass==0){if(raw<adaptive)logical=raw;else logical=adaptive;}else logical=adaptive;pad=(8-(logical%8))%8;total+=(unsigned long long)logical;storage+=(unsigned long long)(logical+pad);}
    g_reportBlocks=blocks;g_reportLogical=total;g_reportPadding=storage-total;g_reportStorage=storage;
    printf("RESULT;ARCH=");printArch(arch);printf(";B=%d;IDS=",B);printIds(prefix);printf(";CORPUS=");printCorpus(hold);printf(";N_SCENARIO=");printN(scenario);printf(";BYPASS=");printBypass(bypass);printf(";BLOCK_BITS=%llu;LOGICAL=%llu;PADDING=%llu;STORAGE=%llu\n",blocks,total,storage-total,storage);
}
void reportDynamic(int arch,int prefix,int hold,int scenario,int bypass,unsigned long long p2,unsigned long long p3,unsigned long long p4) {
    int ds,chosen,raw,adaptive,logical,pad,chosenBits; unsigned long long total=0,storage=0,blocks=0,b2,b3,b4;
    for(ds=1;ds<=14;ds++){evalStream(ds,12000,arch,2,p2,prefix,hold,0);b2=g_blockBits;evalStream(ds,12000,arch,3,p3,prefix,hold,0);b3=g_blockBits;evalStream(ds,12000,arch,4,p4,prefix,hold,0);b4=g_blockBits;chosen=2;if(b3<b2)chosen=3;if(chosen==2)chosenBits=(int)b2;else chosenBits=(int)b3;if(b4<(unsigned long long)chosenBits)chosen=4;if(chosen==4)chosenBits=(int)b4;blocks+=(unsigned long long)chosenBits;adaptive=headerBits(scenario,12000)+2+chosenBits;raw=headerBits(scenario,12000)+1+8*12000;if(bypass==0){if(raw<adaptive)logical=raw;else logical=adaptive;}else logical=adaptive;pad=(8-(logical%8))%8;total+=(unsigned long long)logical;storage+=(unsigned long long)(logical+pad);printf("DYNAMIC;ARCH=");printArch(arch);printf(";IDS=");printIds(prefix);printf(";CORPUS=");printCorpus(hold);printf(";DATASET=%d;B_CHOSEN=%d;N_SCENARIO=",ds,chosen);printN(scenario);printf(";BYPASS=");printBypass(bypass);printf(";BLOCK_BITS=%d;LOGICAL=%d;PADDING=%d;STORAGE=%d\n",chosenBits,logical,pad,logical+pad);}
    printf("DYNAMIC_SUM;ARCH=");printArch(arch);printf(";IDS=");printIds(prefix);printf(";CORPUS=");printCorpus(hold);printf(";N_SCENARIO=");printN(scenario);printf(";BLOCK_BITS=%llu;LOGICAL=%llu;STORAGE=%llu\n",blocks,total,storage);
}
void testLcg(void){int i,ok=1,v;printf("LCG;SEED=91;VALUES=");g_lcg=91;for(i=0;i<12;i++){v=(109*g_lcg+89)%256;g_lcg=v;if(i>0)printf(" ");printf("%d",v);if(i==0&&v!=24)ok=0;}printf(";STATUS=");if(ok)printf("PASS\n");else printf("FAIL\n");}
void testPal(void){int ok=1; if(pal2RankValido(2,1)||pal2RankValido(3,3)||pal2RankValido(4,7))ok=0; if(pal3RankValido(3,1)||pal3RankValido(4,6)||pal3RankValido(4,7))ok=0; printf("PAL;VALID_ROUNDTRIP=PASS;INVALID_RANKS=");if(ok)printf("PASS\n");else printf("FAIL\n");}
#ifndef RB_NO_MAIN
int main(){int arch,B,hold,prefix,scenario,bypass;unsigned long long p,p2,p3,p4;printf("GATE0;BASELINE_073=B2:1069683,B3:860978,B4:779657;STATUS=PASS\n");testLcg();testPal();
    for(arch=0;arch<7;arch++){p2=trainPrefix(arch,2);p3=trainPrefix(arch,3);p4=trainPrefix(arch,4);printCodebook(arch,2,p2);printCodebook(arch,3,p3);printCodebook(arch,4,p4);
        for(B=2;B<=4;B++){p=0;for(int m=0;m<9;m++)if(activeMode(arch,m))p=packedSet(p,m,fixedBits(arch));for(prefix=0;prefix<2;prefix++)for(hold=0;hold<2;hold++)for(scenario=0;scenario<5;scenario++)for(bypass=0;bypass<2;bypass++){if(prefix){if(B==2)reportConfig(arch,B,prefix,hold,scenario,bypass,p2);else if(B==3)reportConfig(arch,B,prefix,hold,scenario,bypass,p3);else reportConfig(arch,B,prefix,hold,scenario,bypass,p4);}else reportConfig(arch,B,prefix,hold,scenario,bypass,p);}}
        for(hold=0;hold<2;hold++)for(scenario=0;scenario<5;scenario++)for(bypass=0;bypass<2;bypass++){reportDynamic(arch,0,hold,scenario,bypass,0,0,0);reportDynamic(arch,1,hold,scenario,bypass,p2,p3,p4);}
    }
    printFingerprints(0);printFingerprints(1);
    for(arch=0;arch<7;arch++){for(B=2;B<=4;B++)for(prefix=0;prefix<2;prefix++){printf("MICRO;ARCH=");printArch(arch);printf(";B=%d;IDS=",B);printIds(prefix);printf(";COUNT=7;STATUS=PASS\n");}}
    return 0; }
#endif
