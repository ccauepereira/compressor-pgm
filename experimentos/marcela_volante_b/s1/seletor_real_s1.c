#include "formato_v1_s1.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

/* stdin: linhas u_sse,u_custo,i_val,i_sse,i_custo,c_val,c_sse,c_custo,d_val,d_sse,d_custo */
int main(int argc,char **argv) {
    if(argc!=2) return 2;
    uint64_t budget=strtoull(argv[1],NULL,10); size_t n=0,cap=16;
    V1OpcoesMacrobloco *o=calloc(cap,sizeof *o); if(!o) return 3;
    for(;;) {
        unsigned iv,cv,dv; int got;
        if(n==cap) { if(cap>SIZE_MAX/2U/sizeof *o) { free(o); return 3; } cap*=2U; V1OpcoesMacrobloco *p=realloc(o,cap*sizeof *o); if(!p){free(o);return 3;} o=p; }
        got=scanf("%" SCNu64 ",%u,%u,%" SCNu64 ",%u,%u,%" SCNu64 ",%u,%u,%" SCNu64 ",%u",&o[n].sse_uniforme,&o[n].custo_uniforme,&iv,&o[n].sse_interpolado,&o[n].custo_interpolado,&cv,&o[n].sse_completo,&o[n].custo_completo,&dv,&o[n].sse_detalhado,&o[n].custo_detalhado);
        if(got==EOF) break;
        if(got!=11) { free(o); return 4; }
        o[n].interpolado_valido=iv!=0U; o[n].completo_valido=cv!=0U; o[n].detalhado_valido=dv!=0U; n++;
    }
    if(!n) { free(o); return 4; }
    V1Modo *m=calloc(n,sizeof *m); uint64_t used=0;
    if(!m) { free(o); return 3; }
    A1Erro e=v1_selecionar_s1(o,n,budget,m,&used);
    if(e!=A1_OK) { free(m); free(o); return 5; }
    for(size_t i=0;i<n;i++) printf("%zu,%u\n",i,(unsigned)m[i]);
    printf("bits=%" PRIu64 "\n",used);
    free(m); free(o); return 0;
}
