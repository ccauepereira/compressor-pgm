#include "ambtc/ambtc.h"
#include "imagem/pgm.h"
#include "volante/predicao.h"
#include "volante/volante.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { MAX_CUSTO = 40, AMOSTRAS = 256 };
typedef struct { uint32_t sse; uint8_t low, high; int valid; } Choice;
typedef struct { uint64_t n, sum, squares; } Group;

static unsigned int rounded_mean(const Group *g) {
    return g->n ? (unsigned int)((g->sum + g->n / 2U) / g->n) : 0U;
}
static unsigned int clampu(unsigned int x,unsigned int lo,unsigned int hi) {
    return x<lo?lo:x>hi?hi:x;
}
static uint32_t group_sse(const Group *g,unsigned int t) {
    if (!g->n) return 0U;
    return (uint32_t)(g->squares+g->n*t*t-2U*t*g->sum);
}
static uint32_t pair_sse(const Group g[2],unsigned int lo,unsigned int hi) {
    return group_sse(&g[0],lo)+group_sse(&g[1],hi);
}
static unsigned int total_cost(uint16_t map,uint8_t lo,uint8_t hi,uint8_t anchor) {
    uint8_t tones[2]={lo,hi};
    return 2U+predicao_custo_mapa(map,16U,true)+
        predicao_custo_tons(tones,2U,anchor,true,true);
}
static void insert_choice(Choice table[MAX_CUSTO],unsigned int cost,uint32_t sse,
                          uint8_t lo,uint8_t hi) {
    if(cost<MAX_CUSTO && (!table[cost].valid || sse<table[cost].sse))
        table[cost]=(Choice){sse,lo,hi,1};
}
static unsigned int tone_class(unsigned int lo,unsigned int anchor) {
    int d=(int)lo-(int)anchor;
    return d>=-4 && d<=3 ? 0U : d>=-16 && d<=15 ? 1U : 2U;
}
static uint64_t exact_evaluations=0U,class_evaluations=0U;
static clock_t exact_ticks=0,fast_ticks=0;

static int analyze_quadrant(const uint8_t pixels[16],uint8_t maxval,uint8_t anchor,
                            const char *image,unsigned int sample,unsigned int x,unsigned int y,
                            FILE *out,uint64_t *checked,uint64_t *opportunities,
                            uint64_t *relevant) {
    BlocoAMBTC4x4 a2; uint32_t a2sse; Group g[2]={{0}};
    Choice exact[MAX_CUSTO]={0}, fast[MAX_CUSTO]={0};
    if(ambtc_codificar_bloco_4x4_otimo(pixels,&a2)!=AMBTC_OK ||
       ambtc_calcular_sse_bloco_4x4(pixels,&a2,&a2sse)!=AMBTC_OK) return 1;
    for(unsigned int i=0;i<16;i++) {
        unsigned int bit=(a2.mapa>>(15U-i))&1U, p=pixels[i];
        g[bit].n++; g[bit].sum+=p; g[bit].squares+=p*p;
    }
    if(!g[0].n || !g[1].n) return 0; /* mapa uniforme: A2 já é canônico */

    /* Oráculo exato: todos os pares ordenados lo<=hi<=maxval, custo via API. */
    clock_t t0=clock();
    for(unsigned int lo=0;lo<=maxval;lo++) for(unsigned int hi=lo;hi<=maxval;hi++) {
        unsigned int c=total_cost(a2.mapa,(uint8_t)lo,(uint8_t)hi,anchor);
        insert_choice(exact,c,pair_sse(g,lo,hi),(uint8_t)lo,(uint8_t)hi);
        exact_evaluations++;
    }
    if(t0!=(clock_t)-1) exact_ticks+=clock()-t0;
    /* Otimização: seis classes de custo (3 classes do primeiro tom × 2 do delta).
       Para cada lo, o melhor hi é a média alta arredondada, limitada ao intervalo
       permitido pela classe de delta; o SSE separa-se por grupo. */
    t0=clock();
    for(unsigned int cl=0;cl<3;cl++) for(unsigned int ch=0;ch<2;ch++)
      for(unsigned int lo=0;lo<=maxval;lo++) {
        if(tone_class(lo,anchor)!=cl) continue;
        unsigned int minhi=lo+(ch?16U:0U), maxhi=ch?maxval:(lo+15U<maxval?lo+15U:maxval);
        if(minhi>maxval || minhi>maxhi) continue;
        unsigned int hi=clampu(rounded_mean(&g[1]),minhi,maxhi);
        uint8_t l=(uint8_t)lo,h=(uint8_t)hi;
        unsigned int api_cost=total_cost(a2.mapa,l,h,anchor);
        insert_choice(fast,api_cost,pair_sse(g,lo,hi),l,h);
        class_evaluations++;
      }
    if(t0!=(clock_t)-1) fast_ticks+=clock()-t0;
    for(unsigned int c=0;c<MAX_CUSTO;c++) {
        if(exact[c].valid!=fast[c].valid || (exact[c].valid && exact[c].sse!=fast[c].sse)) {
            fprintf(stderr,"oraculo divergiu: %s sample=%u custo=%u exato=%u rapido=%u\n",
              image,sample,c,exact[c].valid?exact[c].sse:UINT32_MAX,
              fast[c].valid?fast[c].sse:UINT32_MAX); return 2;
        }
    }
    (*checked)++;
    uint8_t a2lo=a2.tom_baixo,a2hi=a2.tom_alto;
    unsigned int a2cost=total_cost(a2.mapa,a2lo,a2hi,anchor), nondom=0U, cheaper=0U;
    uint32_t min_delta=UINT32_MAX; unsigned int max_saving=0U;
    char frontier[512]={0}; size_t used=0;
    for(unsigned int c=0;c<MAX_CUSTO;c++) if(exact[c].valid) {
        int dominated=0;
        for(unsigned int d=0;d<MAX_CUSTO;d++) if(d!=c && exact[d].valid &&
           d<=c && exact[d].sse<=exact[c].sse && (d<c || exact[d].sse<exact[c].sse)) dominated=1;
        if(!dominated) {
            Choice z=exact[c]; nondom++;
            BlocoAMBTC4x4 trial={z.high,z.low,a2.mapa}; uint32_t raster_sse=0U;
            if(z.low>z.high || z.high>maxval ||
               ambtc_calcular_sse_bloco_4x4(pixels,&trial,&raster_sse)!=AMBTC_OK ||
               raster_sse!=z.sse) return 3;
            int n=snprintf(frontier+used,sizeof(frontier)-used,"%s%u:%u:%u/%u",
                used?";":"",c,z.sse,z.low,z.high);
            if(n>0 && (size_t)n<sizeof(frontier)-used) used+=(size_t)n;
            if(c<a2cost && exact[c].sse>=a2sse) {
                unsigned int save=a2cost-c; uint32_t delta=exact[c].sse-a2sse;
                cheaper++;
                if(save>max_saving) max_saving=save;
                if(save>=4U && delta<min_delta) min_delta=delta;
            }
        }
    }
    if(cheaper) (*opportunities)++;
    if(min_delta<=16U) (*relevant)++;
    fprintf(out,"%s,%u,%u,%u,%u,%u,%04X,%u,%u,%u,%u,%u,%u,%u,%u,\"%s\"\n",
      image,sample,x,y,anchor,maxval,a2.mapa,a2lo,a2hi,a2sse,a2cost,nondom,cheaper,
      max_saving,min_delta==UINT32_MAX?UINT32_MAX:min_delta,frontier);
    return 0;
}

static uint8_t anchor_for(const struct pgm *im,unsigned int x,unsigned int y) {
    unsigned int x0=(x/32U)*32U,y0=(y/32U)*32U,sum=0;
    for(unsigned int dy=0;dy<32U;dy++) for(unsigned int dx=0;dx<32U;dx++)
      sum+=im->pData[(size_t)(y0+dy)*(size_t)im->c+x0+dx];
    return (uint8_t)((sum+512U)/1024U);
}

static int directed(void) {
    uint8_t p[16]; const uint16_t map=0x00FFU;
    const uint8_t pairs[3][2]={{100,116},{100,115},{101,116}};
    for(unsigned int i=0;i<8;i++) p[i]=100U;
    for(unsigned int i=8;i<16;i++) p[i]=116U;
    unsigned int mapbits=predicao_custo_mapa(map,16U,true),prefix=2U;
    for(unsigned int i=0;i<3;i++) {
        BlocoAMBTC4x4 b={pairs[i][1],pairs[i][0],map}; uint32_t sse=0;
        uint8_t tones[2]={pairs[i][0],pairs[i][1]};
        if(ambtc_calcular_sse_bloco_4x4(p,&b,&sse)!=AMBTC_OK) return 1;
        unsigned int tbits=predicao_custo_tons(tones,2U,100U,true,true);
        printf("TESTE_DIRIGIDO;tons=%u/%u;mapa=%04X;bits_tons=%u;bits_mapa=%u;prefixo=%u;bits_total=%u;SSE=%u\n",
          b.tom_baixo,b.tom_alto,b.mapa,tbits,mapbits,prefix,prefix+mapbits+tbits,sse);
        if(i==0 && !(tbits==13U && mapbits==9U && prefix+mapbits+tbits==24U && sse==0U)) return 2;
        if(i>0 && !(tbits==9U && mapbits==9U && prefix+mapbits+tbits==20U && sse==8U)) return 3;
    }
    return 0;
}

static int process(const char *path,const char *name,FILE *out,uint64_t *checked,
                   uint64_t *opportunities,uint64_t *relevant) {
    struct pgm im={0};
    if(pgm_ler(path,&im)!=PGM_OK) return 1;
    unsigned int w=(unsigned int)im.c,h=(unsigned int)im.r,nq=(w/4U)*(h/4U);
    for(unsigned int s=0;s<AMOSTRAS;s++) {
        unsigned int idx=(unsigned int)(((uint64_t)s*nq)/AMOSTRAS);
        unsigned int qx=idx%(w/4U),qy=idx/(w/4U),x=qx*4U,y=qy*4U;
        uint8_t p[16];
        for(unsigned int dy=0;dy<4;dy++) memcpy(p+dy*4U,im.pData+(size_t)(y+dy)*w+x,4U);
        if(analyze_quadrant(p,(uint8_t)im.mv,anchor_for(&im,x,y),name,s,x,y,out,
                            checked,opportunities,relevant)!=0) { pgm_liberar(&im);return 2; }
    }
    pgm_liberar(&im); return 0;
}

int main(int argc,char **argv) {
    const char *names[]={"5.2.10.pgm","4.2.03.pgm","5.1.10.pgm","house.pgm","ruler.512.pgm"};
    uint64_t checked=0,opps=0,rel=0;
    if(argc!=3) { fprintf(stderr,"uso: %s diretorio_pgm saida.csv\n",argv[0]);return 2; }
    if(directed()!=0) return 5;
    FILE *out=fopen(argv[2],"w"); if(!out) return 3;
    fputs("imagem,sample,x,y,ancora,maxval,mapa,a2_baixo,a2_alto,sse_a2,bits_a2,n_fronteira,n_mais_baratas,max_economia_bits,min_delta_sse_com_economia_ge4,fronteira_custo:sse:baixo/alto\n",out);
    for(unsigned int i=0;i<5;i++) {
        char path[1024]; snprintf(path,sizeof(path),"%s/%s",argv[1],names[i]);
        if(process(path,names[i],out,&checked,&opps,&rel)!=0) { fclose(out);return 4; }
    }
    fclose(out);
    fprintf(stderr,"quadrantes_com_2_grupos=%llu oportunidades_taxa=%llu economias_ge4_com_delta_sse_le16=%llu\n",
      (unsigned long long)checked,(unsigned long long)opps,(unsigned long long)rel);
    fprintf(stderr,"avaliacoes_exatas=%llu;avaliacoes_classes=%llu;cpu_exata_s=%.6f;cpu_classes_s=%.6f\n",
      (unsigned long long)exact_evaluations,(unsigned long long)class_evaluations,
      (double)exact_ticks/CLOCKS_PER_SEC,(double)fast_ticks/CLOCKS_PER_SEC);
    return 0;
}
