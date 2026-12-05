#include "runtime/codificador/writer.h"
int writerUleb128(int value){int group;if(value<0)return 0;do{group=value&127;value>>=7;if(value!=0)group|=128;writerBits(group,8);}while(value!=0);return 1;}
