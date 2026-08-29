#include "runtime/codificador/estado.h"
#include "runtime/codificador/writer.h"
void encodeDelta(void){writerBits(encX0,8);writerBits(encDeltaK-1,3);if(encN>=2)writerBits(encDeltaZ1,encDeltaK);if(encN>=3)writerBits(encDeltaZ2,encDeltaK);if(encN>=4)writerBits(encDeltaZ3,encDeltaK);}
