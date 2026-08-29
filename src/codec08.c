#include <stdio.h>
#include "codec08.h"

/* SPEC 1.0: CORE4, B=4, IDs fixedos: 00 RAW, 01 CONST, 10 AP, 11 DELTA. */
FILE *codecWriter;
FILE *codecReader;
int codecWriterByte, codecWriterUsed, codecWriterError;
int codecReaderByte, codecReaderRemaining, codecReaderError;
int codecInputN, codecIn0, codecIn1, codecIn2, codecIn3;
int codecOutN, codecOut0, codecOut1, codecOut2, codecOut3;
int codecChosenMode, codecChosenRaw;
int codecHeaderCount, codecIdCount, codecParameterCount, codecPayloadCount;
int codecLogicalCount, codecPaddingCount, codecPhysicalCount, codecError;

int codecBitsStates(int states) {
    int bits=0, value=states-1;
    while(value>0) { bits++; value>>=1; }
    return bits;
}
int codecValueAt(int position) {
    if(position==0)return codecIn0;
    if(position==1)return codecIn1;
    if(position==2)return codecIn2;
    return codecIn3;
}
void codecSetOutput(int position,int value) {
    if(position==0)codecOut0=value;
    else if(position==1)codecOut1=value;
    else if(position==2)codecOut2=value;
    else codecOut3=value;
}
int codecSetInput(int n,int x0,int x1,int x2,int x3) {
    codecError=0;
    if(n<1||n>4||x0<0||x0>255||x1<0||x1>255||x2<0||x2>255||x3<0||x3>255) { codecError=1; return 0; }
    codecInputN=n;codecIn0=x0;codecIn1=x1;codecIn2=x2;codecIn3=x3;
    return 1;
}
void codecWriterStart(FILE *file) { codecWriter=file;codecWriterByte=0;codecWriterUsed=0;codecWriterError=0; }
void codecWriteBits(int value,int bits) {
    int shift, bit;
    if(bits<0||bits>16||value<0) { codecWriterError=1; return; }
    for(shift=bits-1;shift>=0;shift--) {
        bit=(value>>shift)&1;
        codecWriterByte=(codecWriterByte<<1)|bit;
        codecWriterUsed++;
        if(codecWriterUsed==8) { if(fputc(codecWriterByte,codecWriter)==EOF)codecWriterError=1;codecWriterByte=0;codecWriterUsed=0; }
    }
}
int codecWriterFinish(void) {
    codecPaddingCount=0;
    if(codecWriterUsed!=0) {
        codecPaddingCount=8-codecWriterUsed;
        codecWriterByte<<=codecPaddingCount;
        if(fputc(codecWriterByte,codecWriter)==EOF)codecWriterError=1;
    }
    if(fclose(codecWriter)!=0)codecWriterError=1;
    codecPhysicalCount=codecLogicalCount+codecPaddingCount;
    return !codecWriterError;
}
void codecReaderStart(FILE *file) { codecReader=file;codecReaderByte=0;codecReaderRemaining=0;codecReaderError=0; }
int codecReadBits(int bits) {
    int result=0, bit, value;
    if(bits<0||bits>16) { codecReaderError=1; return -1; }
    while(bits>0) {
        if(codecReaderRemaining==0) {
            value=fgetc(codecReader);
            if(value==EOF) { codecReaderError=1; return -1; }
            codecReaderByte=value;codecReaderRemaining=8;
        }
        bit=(codecReaderByte>>(codecReaderRemaining-1))&1;
        codecReaderRemaining--;result=(result<<1)|bit;bits--;
    }
    return result;
}
int codecReaderFinish(void) {
    int bit, value;
    while(codecReaderRemaining>0) { bit=(codecReaderByte>>(codecReaderRemaining-1))&1;codecReaderRemaining--;if(bit!=0)codecReaderError=1; }
    value=fgetc(codecReader);
    if(value!=EOF)codecReaderError=1;
    if(fclose(codecReader)!=0)codecReaderError=1;
    return !codecReaderError;
}
int codecConstCost(void) {
    if(codecInputN==1)return 8;
    if(codecInputN==2&&codecIn0==codecIn1)return 8;
    if(codecInputN==3&&codecIn0==codecIn1&&codecIn1==codecIn2)return 8;
    if(codecInputN==4&&codecIn0==codecIn1&&codecIn1==codecIn2&&codecIn2==codecIn3)return 8;
    return -1;
}
int codecApCost(void) {
    int q,d,dmin,dmax,states;
    if(codecInputN<2)return -1;
    d=codecIn1-codecIn0;
    if(codecInputN>=3&&codecIn2-codecIn1!=d)return -1;
    if(codecInputN>=4&&codecIn3-codecIn2!=d)return -1;
    q=codecInputN-1;dmin=-(codecIn0/q);dmax=(255-codecIn0)/q;states=dmax-dmin+1;
    return 8+codecBitsStates(states);
}
int codecDeltaCost(void) {
    int pos,previous,current,d,z,maxz=0,k;
    if(codecInputN<2)return -1;
    previous=codecIn0;
    for(pos=1;pos<codecInputN;pos++) { current=codecValueAt(pos);d=current-previous;if(d>=0)z=2*d;else z=-2*d-1;if(z>maxz)maxz=z;previous=current; }
    if(maxz==0||maxz>=256)return -1;
    k=codecBitsStates(maxz+1);
    return 11+(codecInputN-1)*k;
}
void codecChoose(void) {
    int cost,best;
    codecChosenMode=0;best=8*codecInputN;
    cost=codecConstCost();if(cost>=0&&cost<best){best=cost;codecChosenMode=1;}
    cost=codecApCost();if(cost>=0&&cost<best){best=cost;codecChosenMode=2;}
    cost=codecDeltaCost();if(cost>=0&&cost<best){best=cost;codecChosenMode=3;}
    codecChosenRaw=0;
    if(8*codecInputN<=2+best)codecChosenRaw=1;
}
void codecWriteRaw(void) {
    int pos;
    for(pos=0;pos<codecInputN;pos++)codecWriteBits(codecValueAt(pos),8);
    codecPayloadCount=8*codecInputN;
}
void codecWriteConst(void) { codecWriteBits(codecIn0,8);codecParameterCount=8; }
void codecWriteAp(void) {
    int q=codecInputN-1,d=codecIn1-codecIn0,dmin=-(codecIn0/q),dmax=(255-codecIn0)/q,states=dmax-dmin+1,bits=codecBitsStates(states);
    codecWriteBits(codecIn0,8);codecWriteBits(d-dmin,bits);codecParameterCount=8;codecPayloadCount=bits;
}
void codecWriteDelta(void) {
    int pos,previous=codecIn0,current,d,z,maxz=0,k;
    for(pos=1;pos<codecInputN;pos++) { current=codecValueAt(pos);d=current-previous;if(d>=0)z=2*d;else z=-2*d-1;if(z>maxz)maxz=z;previous=current; }
    k=codecBitsStates(maxz+1);codecWriteBits(codecIn0,8);codecWriteBits(k-1,3);previous=codecIn0;
    for(pos=1;pos<codecInputN;pos++) { current=codecValueAt(pos);d=current-previous;if(d>=0)z=2*d;else z=-2*d-1;codecWriteBits(z,k);previous=current; }
    codecParameterCount=11;codecPayloadCount=(codecInputN-1)*k;
}
int codecEncode(void) {
    codecHeaderCount=9;codecIdCount=0;codecParameterCount=0;codecPayloadCount=0;codecPaddingCount=0;codecPhysicalCount=0;codecError=0;
    codecChoose();codecLogicalCount=codecHeaderCount;
    codecWriter=fopen("comprimido.bin","wb");if(codecWriter==0){codecError=2;return 0;}codecWriterStart(codecWriter);
    codecWriteBits(codecInputN,8);codecWriteBits(codecChosenRaw,1);
    if(codecChosenRaw)codecWriteRaw();
    else { codecWriteBits(codecChosenMode,2);codecIdCount=2;if(codecChosenMode==0)codecWriteRaw();else if(codecChosenMode==1)codecWriteConst();else if(codecChosenMode==2)codecWriteAp();else codecWriteDelta(); }
    codecLogicalCount=codecHeaderCount+codecIdCount+codecParameterCount+codecPayloadCount;
    if(!codecWriterFinish()){codecError=3;return 0;}
    return 1;
}
int codecDecodeRaw(int n) { int pos,value;for(pos=0;pos<n;pos++){value=codecReadBits(8);if(value<0)return 0;codecSetOutput(pos,value);}return 1; }
int codecDecodeConst(int n) { int pos,value=codecReadBits(8);if(value<0)return 0;for(pos=0;pos<n;pos++)codecSetOutput(pos,value);return 1; }
int codecDecodeAp(int n) {
    int q=n-1,x0,dmin,dmax,states,bits,offset,pos,value;
    if(n<2)return 0;
    x0=codecReadBits(8);if(x0<0)return 0;
    dmin=-(x0/q);dmax=(255-x0)/q;states=dmax-dmin+1;bits=codecBitsStates(states);offset=codecReadBits(bits);
    if(offset<0||offset>=states)return 0;
    for(pos=0;pos<n;pos++){value=x0+pos*(offset+dmin);if(value<0||value>255)return 0;codecSetOutput(pos,value);}return 1;
}
int codecDecodeDelta(int n) {
    int x0,k,stored,pos,z,d,previous,value;
    if(n<2)return 0;
    x0=codecReadBits(8);stored=codecReadBits(3);if(x0<0||stored<0)return 0;
    k=stored+1;if(k<1||k>8)return 0;codecSetOutput(0,x0);previous=x0;
    for(pos=1;pos<n;pos++){z=codecReadBits(k);if(z<0)return 0;if((z&1)==0)d=z/2;else d=-(z+1)/2;value=previous+d;if(value<0||value>255)return 0;codecSetOutput(pos,value);previous=value;}return 1;
}
int codecDecode(void) {
    int n,path,mode,ok=1;
    codecError=0;codecReader=fopen("comprimido.bin","rb");if(codecReader==0){codecError=4;return 0;}codecReaderStart(codecReader);
    n=codecReadBits(8);path=codecReadBits(1);if(n<1||n>4||path<0)ok=0;
    if(ok&&path==1)ok=codecDecodeRaw(n);
    else if(ok) { mode=codecReadBits(2);if(mode<0)ok=0;else if(mode==0)ok=codecDecodeRaw(n);else if(mode==1)ok=codecDecodeConst(n);else if(mode==2)ok=codecDecodeAp(n);else if(mode==3)ok=codecDecodeDelta(n);else ok=0; }
    if(!codecReaderFinish())ok=0;
    if(!ok){codecError=5;return 0;}codecOutN=n;return 1;
}
int codecDecodedN(void){return codecOutN;}
int codecDecodedValue(int position){if(position==0)return codecOut0;if(position==1)return codecOut1;if(position==2)return codecOut2;return codecOut3;}
int codecMode(void){return codecChosenMode;}
int codecStreamRaw(void){return codecChosenRaw;}
int codecHeaderBits(void){return codecHeaderCount;}
int codecIdBits(void){return codecIdCount;}
int codecParameterBits(void){return codecParameterCount;}
int codecPayloadBits(void){return codecPayloadCount;}
int codecLogicalBits(void){return codecLogicalCount;}
int codecPaddingBits(void){return codecPaddingCount;}
int codecPhysicalBits(void){return codecPhysicalCount;}
int codecLastError(void){return codecError;}
int codecBitIoSelfTest(void) {
    int a,b,c,d,e,ok=1;
    codecWriter=fopen("codec-bit-test.bin","wb");if(codecWriter==0)return 0;codecWriterStart(codecWriter);codecWriteBits(5,3);codecWriteBits(5,5);codecWriteBits(427,9);codecLogicalCount=17;if(!codecWriterFinish())return 0;
    codecReader=fopen("codec-bit-test.bin","rb");if(codecReader==0)return 0;codecReaderStart(codecReader);a=codecReadBits(3);b=codecReadBits(5);c=codecReadBits(9);d=codecReadBits(7);e=codecReaderFinish();if(a!=5||b!=5||c!=427||d!=0||!e)ok=0;
    return ok;
}
