#ifndef RUNTIME_CODIFICADOR_H
#define RUNTIME_CODIFICADOR_H

#include <stdio.h>

int codificadorPlanejar(void);
int codificadorCodificar(FILE *arquivo);
int codificadorCustoRaw(void);
int codificadorCustoConst(void);
int codificadorCustoAp(void);
int codificadorCustoDelta(void);
int codificadorCaminho(void);
int codificadorModo(void);
int codificadorBitsLogicos(void);
int codificadorBitsPadding(void);
int codificadorBitsFisicos(void);
int codificadorBitsParametros(void);
int codificadorBitsPayload(void);
int codificadorBitsId(void);
int codificadorErro(void);
int codificadorPlanoApX0(void);
int codificadorPlanoApOffset(void);
int codificadorPlanoDeltaX0(void);
int codificadorPlanoDeltaK(void);
int codificadorPlanoDeltaZ(int position);

#endif
