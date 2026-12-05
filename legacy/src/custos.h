#ifndef CUSTOS_H
#define CUSTOS_H

int bitsUnsigned(int v);
int bitsStates(int S);
int potenciaInteira(int base, int expoente);
int calcularK(int n, int x0, int x1, int x2, int x3);

int custoRaw(int n);
int custoConst(int n, int x0, int x1, int x2, int x3);
int custoAp(int n, int x0, int x1, int x2, int x3);
int custoFor(int n, int x0, int x1, int x2, int x3);
int custoDelta(int n, int x0, int x1, int x2, int x3);
int custoRle(int n, int x0, int x1, int x2, int x3);
int custoMask(int n, int x0, int x1, int x2, int x3);
int custoPal2(int n, int x0, int x1, int x2, int x3);
int custoPal3e(int n, int x0, int x1, int x2, int x3);

#endif // CUSTOS_H
