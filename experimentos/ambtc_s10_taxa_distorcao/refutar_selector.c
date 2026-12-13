/* Chama a função estática selecionar da fonte Misto incluída nesta TU. */
#include "../../src/volante/misto.c"

#include <stdio.h>

static uint64_t oraculo(const Alternativa *a,unsigned int na,const Alternativa *b,
                        unsigned int nb,unsigned int teto) {
    uint64_t melhor=UINT64_MAX;
    for(unsigned int i=0;i<na;i++) for(unsigned int j=0;j<nb;j++)
        if((unsigned int)a[i].bits+b[j].bits<=teto &&
           (uint64_t)a[i].sse+b[j].sse<melhor) melhor=(uint64_t)a[i].sse+b[j].sse;
    return melhor;
}

static int executar(const char *rotulo,const Alternativa *a,unsigned int na,
                    const Alternativa *b,unsigned int nb,uint64_t seletor_esperado) {
    BlocoMisto blocos[2]={0};
    VolanteMedidaMista medida={0};
    blocos[0].opcoes=(Alternativa *)a;blocos[0].quantidade=na;
    blocos[1].opcoes=(Alternativa *)b;blocos[1].quantidade=nb;
    VolanteErro erro=selecionar(blocos,2U,2U,&medida);
    uint64_t opt=oraculo(a,na,b,nb,2U);
    printf("%s;seletor=%llu;oraculo=%llu;bits=%llu;erro=%d\n",rotulo,
      (unsigned long long)medida.sse,
      (unsigned long long)opt,(unsigned long long)medida.bits,(int)erro);
    return erro!=VOLANTE_OK || medida.sse!=seletor_esperado || opt!=56U || medida.bits!=2U;
}

int main(void) {
    const Alternativa a0[]={{30,0,MISTO_QUADRANTES},{27,2,MISTO_QUADRANTES}};
    const Alternativa a1[]={{30,0,MISTO_QUADRANTES},{28,1,MISTO_QUADRANTES},{27,2,MISTO_QUADRANTES}};
    const Alternativa b[]={{30,0,MISTO_QUADRANTES},{26,2,MISTO_QUADRANTES}};
    int fail=executar("referencia",a0,2U,b,2U,56U);
    fail|=executar("com_alternativa_A_1bit_28sse",a1,3U,b,2U,57U);
    return fail;
}
