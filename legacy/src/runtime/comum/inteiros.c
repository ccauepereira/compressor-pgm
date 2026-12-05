#include "runtime/comum/inteiros.h"

int runtimeBitsUnsigned(int value) { int bits=0;while(value>0){bits++;value>>=1;}return bits; }
int runtimeBitsStates(int states) { if(states<=1)return 0;return runtimeBitsUnsigned(states-1); }
int runtimeZigzag(int delta) { if(delta>=0)return 2*delta;return -2*delta-1; }
int runtimeUnzigzag(int value) { if((value&1)==0)return value/2;return -(value+1)/2; }
