#include "runtime/comum/spec_1_0.h"
#include "runtime/codificador/codificador.h"
#include "runtime/codificador/estado.h"
#include "runtime/codificador/modos.h"
#include "runtime/codificador/writer.h"
int codificadorCodificar(FILE *arquivo){if(arquivo==0||!codificadorPlanejar()){encError=CODEC_ERR_IO;return 0;}writerResetar(arquivo);if(!writerUleb128(encN)){encError=CODEC_ERR_IO;return 0;}writerBits(encPath,1);if(encPath==SPEC_STREAM_RAW)encodeRaw();else{writerBits(encMode,2);if(encMode==SPEC_MODE_RAW)encodeRaw();else if(encMode==SPEC_MODE_CONST)encodeConst();else if(encMode==SPEC_MODE_AP)encodeAp();else encodeDelta();}if(!writerFinalizar()){encError=CODEC_ERR_IO;return 0;}if(encWriterLogical!=encLogical){encError=CODEC_ERR_IO;return 0;}return 1;}
