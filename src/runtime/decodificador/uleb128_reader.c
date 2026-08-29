#include "runtime/comum/spec_1_0.h"
#include "runtime/decodificador/estado.h"
#include "runtime/decodificador/reader.h"
int readerUleb128(void){int group,count=0,shift=0;unsigned int result=0;do{group=readerBits(8);if(group<0)return -1;if(count>=5||(count==4&&(group&240)!=0)){decError=CODEC_ERR_ULEB;return -1;}result|=(unsigned int)(group&127)<<shift;shift+=7;count++;}while((group&128)!=0);if(result>2147483647U){decError=CODEC_ERR_ULEB;return -1;}return (int)result;}
