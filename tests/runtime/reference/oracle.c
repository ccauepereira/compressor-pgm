#include "runtime/comum/spec_1_0.h"
#include "oracle.h"
int refPath,refMode,refApOffset,refApBits,refDeltaK,refZ1,refZ2,refZ3;
int refBits(int value){int bits=0;while(value>0){bits++;value>>=1;}return bits;}
int refAt(int p,int x0,int x1,int x2,int x3){if(p==0)return x0;if(p==1)return x1;if(p==2)return x2;return x3;}
int refConst(int n,int x0,int x1,int x2,int x3){int p;for(p=1;p<n;p++)if(refAt(p,x0,x1,x2,x3)!=x0)return -1;return 8;}
int refAp(int n,int x0,int x1,int x2,int x3){int p,d,q,dmin,dmax,states;if(n<2)return -1;d=x1-x0;for(p=2;p<n;p++)if(refAt(p,x0,x1,x2,x3)-refAt(p-1,x0,x1,x2,x3)!=d)return -1;q=n-1;dmin=-(x0/q);dmax=(255-x0)/q;states=dmax-dmin+1;refApBits=refBits(states-1);refApOffset=d-dmin;return 8+refApBits;}
int refDelta(int n,int x0,int x1,int x2,int x3){int p,previous,current,d,z,maxz=0;if(n<2)return -1;refZ1=0;refZ2=0;refZ3=0;previous=x0;for(p=1;p<n;p++){current=refAt(p,x0,x1,x2,x3);d=current-previous;if(d>=0)z=2*d;else z=-2*d-1;if(p==1)refZ1=z;else if(p==2)refZ2=z;else refZ3=z;if(z>maxz)maxz=z;previous=current;}if(maxz==0||maxz>=256)return -1;refDeltaK=refBits(maxz);return 11+(n-1)*refDeltaK;}
int referenceSelect(int n,int x0,int x1,int x2,int x3){int cost,best;refMode=SPEC_MODE_RAW;best=8*n;cost=refConst(n,x0,x1,x2,x3);if(cost>=0&&cost<best){best=cost;refMode=SPEC_MODE_CONST;}cost=refAp(n,x0,x1,x2,x3);if(cost>=0&&cost<best){best=cost;refMode=SPEC_MODE_AP;}cost=refDelta(n,x0,x1,x2,x3);if(cost>=0&&cost<best){best=cost;refMode=SPEC_MODE_DELTA;}refPath=SPEC_STREAM_ADAPTIVE;if(8*n<=2+best)refPath=SPEC_STREAM_RAW;return 1;}
