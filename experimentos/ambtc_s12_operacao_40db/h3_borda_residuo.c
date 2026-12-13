/* Oráculo local H3: geometria de borda como base, sem alterar a gramática. */
#include "volante/predicao.h"
#include "volante/residual.h"
#include "imagem/pgm.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { unsigned int bits; uint32_t sse; uint8_t passo,limiar,ultimo; } Opt;
static unsigned int proj(unsigned int d,unsigned int x,unsigned int y){
 static const uint8_t w[8][3]={{1,0,0},{0,1,0},{1,1,0},{1,1,1},{2,1,0},{2,1,1},{1,2,0},{1,2,1}};
 return w[d][0]*x+w[d][1]*(w[d][2]?7U-y:y);
}
static void base_borda(const uint8_t *p,size_t stride,const BordaVolante *b,uint8_t out[64],int64_t *sumdiff){
 int64_t s=0;
 for(unsigned int y=0;y<8;y++)for(unsigned int x=0;x<8;x++){
  unsigned int z=proj(b->direcao,x,y); uint8_t v=(z>=b->inicio&&z<=b->fim)?b->tom[1]:b->tom[0];
  out[y*8U+x]=v;s+=(int)p[y*stride+x]-(int)v;
 }
 *sumdiff=s;
}
static int run(const char *path,FILE *out){
 struct pgm im={0};if(pgm_ler(path,&im)!=PGM_OK)return 1;
 size_t side=(size_t)im.c,grid=side/8U,ag=side/32U;
 uint8_t anchors[VOLANTE_PRED_MAX_ANCORAS]={0};
 for(size_t ay=0;ay<side/32U;ay++)for(size_t ax=0;ax<side/32U;ax++){
  unsigned int sum=0;for(size_t dy=0;dy<32U;dy++)for(size_t dx=0;dx<32U;dx++)sum+=im.pData[(ay*32U+dy)*side+ax*32U+dx];
  anchors[ay*(side/32U)+ax]=(uint8_t)((sum+512U)/1024U);
 }
 for(size_t mb=0;mb<grid*grid;mb++){
  size_t y=(mb/grid)*8U,x=(mb%grid)*8U;const uint8_t *p=im.pData+y*side+x;
  BordaVolante b=predicao_analisar_borda(p,side);uint8_t pred[64];int64_t dc;
  base_borda(p,side,&b,pred,&dc);
  int16_t coef[64];residual_transformar(p,side,pred,coef);
  uint8_t anchor=anchors[(y/32U)*ag+x/32U];
  unsigned int tonebits=predicao_custo_tons(b.tom,2U,anchor,true,false);
  CandidatoResidual cand[VOLANTE_RES_PASSOS*VOLANTE_RES_TRUNCAMENTOS];
  Opt best[160];for(size_t i=0;i<160;i++){best[i].bits=UINT_MAX;best[i].sse=UINT32_MAX;}
  for(unsigned int lim=0;lim<=7;lim++){
   size_t n=residual_analisar(p,side,pred,(unsigned int)im.mv,lim,95U,coef,cand);
   for(size_t i=0;i<n;i++)if(cand[i].ultimo){
    unsigned int cost=3U+1U+2U+13U+tonebits+cand[i].bits;
    if(cost<160U&&cand[i].sse<best[cost].sse)best[cost]=(Opt){cost,cand[i].sse,cand[i].passo,(uint8_t)lim,cand[i].ultimo};
   }
  }
  uint32_t seen=UINT32_MAX;
  for(unsigned int c=0;c<160;c++)if(best[c].sse<seen){
   seen=best[c].sse;
   fprintf(out,"%s,%zu,%zu,%zu,%u,%u,%u,%u,%u,%u,%u,%u,%u,%lld\n",path,mb,x,y,c,best[c].sse,
      best[c].passo,best[c].limiar,best[c].ultimo,b.sse,b.direcao,b.inicio,b.fim,(long long)dc);
  }
 }
 pgm_liberar(&im);return 0;
}
int main(int argc,char **argv){
 if(argc<3)return 2;
 FILE *f=fopen(argv[1],"w");
 if(!f)return 3;
 fputs("imagem,macrobloco,x,y,bits_sintaxe_estimados,sse,passo,criterio,ultimo,sse_base_geometrica,direcao,inicio,fim,dc_residual\n",f);
 int rc=0;for(int i=2;i<argc;i++)if(run(argv[i],f))rc=1;fclose(f);return rc;
}
