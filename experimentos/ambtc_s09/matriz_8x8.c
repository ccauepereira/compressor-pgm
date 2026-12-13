#include "volante/residual.h"
#include "volante/volante.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { FLG = VOLANTE_PRED_TONS | VOLANTE_PRED_BORDAS | VOLANTE_PRED_MAPAS |
            VOLANTE_PRED_RESIDUAL | VOLANTE_PRED_ESPARSO | VOLANTE_PRED_BASE_AMBTC |
            VOLANTE_PRED_PASSOS_INTERMEDIARIOS };

typedef struct {
    const char *name;
    unsigned int signal, tones, map, residual, total;
    uint32_t base_sse, final_sse;
    int last;
    int valid;
} Candidate;

static void fill(unsigned int kind, uint8_t p[64]) {
    for (unsigned int y=0;y<8;y++) for (unsigned int x=0;x<8;x++) {
        unsigned int i=y*8+x, v=0;
        switch (kind) {
        case 0: v=96; break;
        case 1: v=x<4?32:220; break;
        case 2: v=(x+y<7)?32:220; break;
        case 3: v=32+24*x; break;
        case 4: v=x<4?48:208; v+=(y&1U)?6:0; break;
        default: v=72+((x*37U+y*53U+x*y*11U)%112U); break;
        }
        p[i]=(uint8_t)(v>255?255:v);
    }
}

static Candidate no_residual(const char *name, unsigned int signal, unsigned int tones,
                             unsigned int map, uint32_t sse) {
    return (Candidate){name,signal,tones,map,0U,signal+tones+map,sse,sse,0,1};
}

static Candidate with_residual(const char *name, const uint8_t p[64], const uint8_t prev[64],
                               unsigned int prefix, unsigned int tone_bits, unsigned int map_bits,
                               uint32_t base_sse) {
    int16_t coef[64];
    CandidatoResidual cs[VOLANTE_RES_PASSOS*VOLANTE_RES_TRUNCAMENTOS];
    uint32_t best=UINT32_MAX; unsigned int bestbits=0, bestn=0;
    residual_transformar(p,8,prev,coef);
    for(unsigned int l=0;l<=7;l++) {
        size_t n=residual_analisar(p,8,prev,255,l,FLG,coef,cs);
        for(size_t i=0;i<n;i++) if(cs[i].ultimo && prefix+2U+cs[i].bits<=311U &&
            (cs[i].sse<best || (cs[i].sse==best && prefix+2U+cs[i].bits<bestbits))) {
            best=cs[i].sse; bestbits=prefix+2U+cs[i].bits; bestn=cs[i].ultimo;
        }
    }
    if(best==UINT32_MAX) return (Candidate){0};
    unsigned int signal=5U; /* 3 modo + seletor de base + subtipo residual */
    unsigned int resbits=bestbits-prefix-2U;
    return (Candidate){name,signal,tone_bits,map_bits,resbits,
        signal+tone_bits+map_bits+resbits,base_sse,best,(int)bestn,1};
}

int main(void) {
    static const char *names[]={"uniforme","borda_vertical","borda_diagonal","rampa_suave","duas_regioes","textura"};
    puts("padrao,alternativa,bits_sinalizacao,bits_tons,bits_mapa,bits_residuo,bits_total,sse_base,sse_final,ultimo_coef_nao_zero,fronteira");
    for(unsigned int k=0;k<6;k++) {
        uint8_t p[64],ru[64],ri[64]; VolanteOpcoesMacrobloco o;
        Candidate cs[4]={{0}};
        fill(k,p);
        if(volante_gerar_macrobloco_com_mapas(p,8,255,&o,true)!=VOLANTE_OK) return 2;
        memset(ru,o.uniforme.tom,64);
        if(volante_reconstruir_macrobloco(&o.interpolado,ri,8)!=VOLANTE_OK) return 3;
        uint8_t one[1]={o.uniforme.tom}, tones[2]={o.interpolado.tom_baixo,o.interpolado.tom_alto};
        unsigned int cu=3U+predicao_custo_tons(one,1,128,true,true);
        unsigned int ct=predicao_custo_tons(tones,2,128,true,true);
        unsigned int cm=predicao_custo_mapa(o.interpolado.mapa_reduzido,16,true);
        unsigned int ci=3U+ct+cm;
        cs[0]=no_residual("uniforme_sem_residuo",3U,cu-3U,0U,(uint32_t)o.sse_uniforme);
        if(o.interpolado_valido) cs[1]=no_residual("ambtc_sem_residuo",3U,ct,cm,(uint32_t)o.sse_interpolado);
        if(o.sse_uniforme) cs[2]=with_residual("uniforme_com_residuo",p,ru,cu,cu-3U,0U,(uint32_t)o.sse_uniforme);
        if(o.interpolado_valido) cs[3]=with_residual("ambtc_com_residuo",p,ri,ci,ct,cm,(uint32_t)o.sse_interpolado);
        for(unsigned int i=0;i<4;i++) if(cs[i].valid) {
            int dominated=0;
            for(unsigned int j=0;j<4;j++) if(i!=j && cs[j].valid &&
                cs[j].total<=cs[i].total && cs[j].final_sse<=cs[i].final_sse &&
                (cs[j].total<cs[i].total || cs[j].final_sse<cs[i].final_sse)) dominated=1;
            printf("%s,%s,%u,%u,%u,%u,%u,%u,%u,%d,%s\n",names[k],cs[i].name,
                cs[i].signal,cs[i].tones,cs[i].map,cs[i].residual,cs[i].total,
                cs[i].base_sse,cs[i].final_sse,cs[i].last,dominated?"dominada":"nao_dominada");
        }
    }
    return 0;
}
