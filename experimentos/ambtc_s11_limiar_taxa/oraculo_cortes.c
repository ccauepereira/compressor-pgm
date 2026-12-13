#include "ambtc/ambtc.h"
#include "formato/bitstream.h"
#include "imagem/pgm.h"
#include "volante/predicao.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_BITS_LOCAL = 64, MAXVAL = 255, AMOSTRA_REAL = 256 };
static uint64_t class_checks;
typedef struct { uint64_t n, soma, quad; } Grupo;
typedef struct {
    uint32_t sse;
    uint8_t baixo, alto, limiar;
    uint16_t mapa;
    uint8_t valido;
} Escolha;

static unsigned int media(const Grupo *g) {
    return g->n ? (unsigned int)((g->soma + g->n / 2U) / g->n) : 0U;
}

static uint32_t erro_grupo(const Grupo *g, unsigned int tom) {
    return (uint32_t)(g->quad + g->n * tom * tom - 2U * tom * g->soma);
}

static uint32_t erro_raster(const uint8_t pixels[16], uint16_t mapa,
                            unsigned int baixo, unsigned int alto) {
    uint32_t sse = 0U;
    for (unsigned int i = 0U; i < 16U; i++) {
        unsigned int p = pixels[i], r = ((mapa >> (15U - i)) & 1U) ? alto : baixo;
        int d = (int)p - (int)r;
        sse += (uint32_t)(d * d);
    }
    return sse;
}

static unsigned int classe_low(unsigned int low, unsigned int anchor) {
    int d=(int)low-(int)anchor;
    return d>=-4&&d<=3?0U:d>=-16&&d<=15?1U:2U;
}

static unsigned int classe_delta(unsigned int low, unsigned int high) {
    return high-low<=15U?0U:1U;
}

static int validar_reducao_classes(const Grupo g[2], uint8_t anchor) {
    class_checks++;
    uint32_t brute[3][2],fast[3][2];
    for(unsigned int c=0;c<3;c++)for(unsigned int d=0;d<2;d++)brute[c][d]=fast[c][d]=UINT32_MAX;
    for(unsigned int low=0;low<=MAXVAL;low++)for(unsigned int high=low;high<=MAXVAL;high++) {
        unsigned int cl=classe_low(low,anchor),dh=classe_delta(low,high);
        uint32_t e=erro_grupo(&g[0],low)+erro_grupo(&g[1],high);
        if(e<brute[cl][dh])brute[cl][dh]=e;
    }
    for(unsigned int cl=0;cl<3;cl++)for(unsigned int dh=0;dh<2;dh++) {
        for(unsigned int low=0;low<=MAXVAL;low++) {
            if(classe_low(low,anchor)!=cl)continue;
            unsigned int minhi=low+(dh?16U:0U);
            unsigned int maxhi=dh?MAXVAL:(low+15U<MAXVAL?low+15U:MAXVAL);
            if(minhi>MAXVAL||minhi>maxhi)continue;
            unsigned int high=media(&g[1]);
            if(high<minhi)high=minhi;
            if(high>maxhi)high=maxhi;
            uint32_t e=erro_grupo(&g[0],low)+erro_grupo(&g[1],high);
            if(e<fast[cl][dh])fast[cl][dh]=e;
        }
        if(brute[cl][dh]!=fast[cl][dh])return 0;
    }
    return 1;
}

static int confere_serializacao(const Escolha *e, uint8_t ancora,
                                unsigned int *tons_bits, unsigned int *mapa_bits) {
    uint8_t tons[2] = {e->baixo, e->alto};
    unsigned int previsto_tons = predicao_custo_tons(tons, 2U, ancora, true, true);
    unsigned int previsto_mapa = predicao_custo_mapa(e->mapa, 16U, true);
    FILE *f = tmpfile();
    EscritorBits w;
    if (f == NULL) return 0;
    if (iniciar_escritor(&w, f) != BITSTREAM_OK ||
        escrever_bits(&w, 2U, 2U) != BITSTREAM_OK ||
        predicao_escrever_tons(&w, tons, 2U, ancora, true, true) != BITSTREAM_OK ||
        predicao_escrever_mapa(&w, e->mapa, 16U, true) != BITSTREAM_OK ||
        finalizar_escritor(&w) != BITSTREAM_OK) { fclose(f); return 0; }
    *tons_bits = previsto_tons;
    *mapa_bits = previsto_mapa;
    int ok = w.bits_escritos == 2U + previsto_tons + previsto_mapa;
    fclose(f);
    return ok;
}

static void inserir(Escolha tab[MAX_BITS_LOCAL + 1], unsigned int bits,
                    uint32_t sse, unsigned int low, unsigned int high,
                    unsigned int limiar, uint16_t mapa) {
    if (bits <= MAX_BITS_LOCAL && (!tab[bits].valido || sse < tab[bits].sse)) {
        tab[bits] = (Escolha){sse, (uint8_t)low, (uint8_t)high,
                              (uint8_t)limiar, mapa, 1U};
    }
}

static void emitir(const char *cenario, const char *imagem, unsigned int q,
                   const char *classe, unsigned int corte, const Escolha *e,
                   uint8_t ancora, FILE *out) {
    unsigned int tb = predicao_custo_tons((uint8_t[2]){e->baixo,e->alto},
                                          2U, ancora, true, true);
    unsigned int mb = predicao_custo_mapa(e->mapa, 16U, true);
    fprintf(out,"%s,%s,%u,%s,%u,%u,%u,%04X,%u,%u,%u,%u,%u,%u\n",
      cenario,imagem,q,classe,corte,e->limiar,e->sse,e->mapa,e->baixo,e->alto,
      tb,mb,2U,tb+mb+2U);
}

static int analisar(const char *cenario, const char *imagem, unsigned int q,
                    const uint8_t p[16], uint8_t ancora, FILE *out,
                    uint64_t *cortes, uint64_t *fronteira_h1,
                    uint64_t *fronteira_h1t) {
    uint8_t sorted[16];
    Escolha h1[MAX_BITS_LOCAL+1]={0},h1t[MAX_BITS_LOCAL+1]={0};
    BlocoAMBTC4x4 a2={0}; uint32_t a2sse=0U;
    for (unsigned int i=0;i<16U;i++) sorted[i]=p[i];
    for (unsigned int i=1;i<16U;i++) {
        uint8_t x=sorted[i]; unsigned int j=i;
        while(j>0U && sorted[j-1U]>x){sorted[j]=sorted[j-1U];j--;}
        sorted[j]=x;
    }
    if (ambtc_codificar_bloco_4x4_otimo(p,&a2)!=AMBTC_OK ||
        ambtc_calcular_sse_bloco_4x4(p,&a2,&a2sse)!=AMBTC_OK) return 1;
    Escolha h0={a2sse,a2.tom_baixo,a2.tom_alto,0U,a2.mapa,1U};
    unsigned int tbits, mbits;
    if (!confere_serializacao(&h0,ancora,&tbits,&mbits)) return 2;
    emitir(cenario,imagem,q,"H0_A2",0U,&h0,ancora,out);
    for (unsigned int k=1U;k<16U;k++) {
        if(sorted[k-1U]>=sorted[k]) continue;
        uint8_t limiar=sorted[k]; uint16_t mapa=0U;
        Grupo grupos[2]={{0}};
        for(unsigned int i=0;i<16U;i++) {
            unsigned int b=p[i]>=limiar;
            mapa=(uint16_t)((mapa<<1U)|b);
            grupos[b].n++;grupos[b].soma+=p[i];grupos[b].quad+=(uint64_t)p[i]*p[i];
        }
        if(!validar_reducao_classes(grupos,ancora))return 8;
        unsigned int low=media(&grupos[0]),high=media(&grupos[1]);
        uint32_t sse=erro_grupo(&grupos[0],low)+erro_grupo(&grupos[1],high);
        if(sse!=erro_raster(p,mapa,low,high)) return 3;
        Escolha cut={sse,(uint8_t)low,(uint8_t)high,limiar,mapa,1U};
        if(!confere_serializacao(&cut,ancora,&tbits,&mbits)) return 4;
        inserir(h1,2U+tbits+mbits,sse,low,high,limiar,mapa);
        inserir(h1t,2U+tbits+mbits,sse,low,high,limiar,mapa);
        (*cortes)++;
        emitir(cenario,imagem,q,"H1_CORTE",k,&cut,ancora,out);

        /* H1T: otimização por 3 classes do primeiro tom x 2 do delta alto.
           O tom alto é a média do grupo, limitada à classe admissível. */
        for(unsigned int cl=0U;cl<3U;cl++) for(unsigned int dh=0U;dh<2U;dh++) {
            uint32_t best=UINT32_MAX; unsigned int blo=0U,bhi=0U;
            for(unsigned int lo=0U;lo<=MAXVAL;lo++) {
                int d=(int)lo-(int)ancora;
                unsigned int c=d>=-4&&d<=3?0U:d>=-16&&d<=15?1U:2U;
                if(c!=cl)continue;
                unsigned int minhi=lo+(dh?16U:0U);
                unsigned int maxhi=dh?MAXVAL:(lo+15U<MAXVAL?lo+15U:MAXVAL);
                if(minhi>MAXVAL||minhi>maxhi)continue;
                unsigned int hi=media(&grupos[1]);
                if(hi<minhi)hi=minhi;
                if(hi>maxhi)hi=maxhi;
                uint32_t e=erro_grupo(&grupos[0],lo)+erro_grupo(&grupos[1],hi);
                if(e<best){best=e;blo=lo;bhi=hi;}
            }
            if(best==UINT32_MAX)continue;
            Escolha opt={best,(uint8_t)blo,(uint8_t)bhi,limiar,mapa,1U};
            if(best!=erro_raster(p,mapa,blo,bhi))return 5;
            if(!confere_serializacao(&opt,ancora,&tbits,&mbits))return 6;
            inserir(h1t,2U+tbits+mbits,best,blo,bhi,limiar,mapa);
        }
    }
    /* A2 deve continuar candidato em ambas as expansões. */
    inserir(h1,2U+predicao_custo_tons((uint8_t[2]){h0.baixo,h0.alto},2U,ancora,true,true)+
              predicao_custo_mapa(h0.mapa,16U,true),h0.sse,h0.baixo,h0.alto,0U,h0.mapa);
    inserir(h1t,2U+predicao_custo_tons((uint8_t[2]){h0.baixo,h0.alto},2U,ancora,true,true)+
              predicao_custo_mapa(h0.mapa,16U,true),h0.sse,h0.baixo,h0.alto,0U,h0.mapa);
    emitir(cenario,imagem,q,"H1_A2_PRESERVADO",0U,&h0,ancora,out);
    uint32_t best=UINT32_MAX;
    for(unsigned int c=0;c<=MAX_BITS_LOCAL;c++) {
        if(h1[c].valido&&h1[c].sse<best){emitir(cenario,imagem,q,"H1_FRONTEIRA",c,&h1[c],ancora,out);best=h1[c].sse;(*fronteira_h1)++;}
    }
    best=UINT32_MAX;
    for(unsigned int c=0;c<=MAX_BITS_LOCAL;c++) {
        if(h1t[c].valido&&h1t[c].sse<best){emitir(cenario,imagem,q,"H1T_FRONTEIRA",c,&h1t[c],ancora,out);best=h1t[c].sse;(*fronteira_h1t)++;}
    }
    return 0;
}

static void fill_uniform(uint8_t p[16],uint8_t v){memset(p,v,16U);}
static void casos_sinteticos(FILE *f,uint64_t *cuts,uint64_t *fh1,uint64_t *fh1t) {
    const uint8_t fig3[16]={121,114,56,47,37,200,247,255,16,0,12,169,43,5,7,251};
    uint8_t p[16];
    const char *names[]={"uniforme","dois_tons","rampa","borda_horizontal",
      "borda_vertical","diagonal","textura","degraus_custo"};
    for(unsigned int y=0;y<4;y++)for(unsigned int x=0;x<4;x++)p[y*4+x]=(uint8_t)(y*64U+x*12U);
    if(analisar("figura3","sintetica",0U,fig3,128U,f,cuts,fh1,fh1t))exit(10);
    fill_uniform(p,77U);if(analisar(names[0],"sintetica",0U,p,77U,f,cuts,fh1,fh1t))exit(11);
    for(unsigned int i=0;i<16;i++)p[i]=(i<8)?40U:210U;
    if(analisar(names[1],"sintetica",0U,p,128U,f,cuts,fh1,fh1t))exit(12);
    for(unsigned int i=0;i<16;i++)p[i]=(uint8_t)(i*16U);
    if(analisar(names[2],"sintetica",0U,p,120U,f,cuts,fh1,fh1t))exit(13);
    for(unsigned int y=0;y<4;y++)for(unsigned int x=0;x<4;x++)p[y*4+x]=y<2?20U:230U;
    if(analisar(names[3],"sintetica",0U,p,128U,f,cuts,fh1,fh1t))exit(14);
    for(unsigned int y=0;y<4;y++)for(unsigned int x=0;x<4;x++)p[y*4+x]=x<2?20U:230U;
    if(analisar(names[4],"sintetica",0U,p,128U,f,cuts,fh1,fh1t))exit(15);
    for(unsigned int y=0;y<4;y++)for(unsigned int x=0;x<4;x++)p[y*4+x]=(x+y<3)?32U:208U;
    if(analisar(names[5],"sintetica",0U,p,128U,f,cuts,fh1,fh1t))exit(16);
    for(unsigned int i=0;i<16;i++)p[i]=(uint8_t)((i*73U+i*i*19U+17U)%256U);
    if(analisar(names[6],"sintetica",0U,p,128U,f,cuts,fh1,fh1t))exit(17);
    const uint8_t deg[16]={96,99,100,103,111,112,115,116,120,123,124,127,135,136,139,140};
    if(analisar(names[7],"sintetica",0U,deg,100U,f,cuts,fh1,fh1t))exit(18);
}

static int map_tests(void) {
    const uint16_t a=0x3333U,b=0x00FFU;
    uint16_t maps[2]={a,b}; unsigned int expected[2]={17U,9U};
    for(unsigned int i=0;i<2;i++) {
        unsigned int cost=predicao_custo_mapa(maps[i],16U,true);
        FILE *f=tmpfile(); EscritorBits w;
        if(!f||iniciar_escritor(&w,f)!=BITSTREAM_OK||
           predicao_escrever_mapa(&w,maps[i],16U,true)!=BITSTREAM_OK||
           finalizar_escritor(&w)!=BITSTREAM_OK||cost!=expected[i]||w.bits_escritos!=cost) {
            if(f)fclose(f);
            return 1;
        }
        fclose(f);
        printf("MAPA_TESTE;mapa=%04X;custo_api=%u;custo_serializado=%llu;esperado=%u\n",
          maps[i],cost,(unsigned long long)w.bits_escritos,expected[i]);
    }
    return 0;
}

static uint8_t anchor_at(const struct pgm *im,unsigned int x,unsigned int y) {
    unsigned int x0=x/32U*32U,y0=y/32U*32U,sum=0U;
    for(unsigned int dy=0;dy<32;dy++)for(unsigned int dx=0;dx<32;dx++)
      sum+=im->pData[(size_t)(y0+dy)*(size_t)im->c+x0+dx];
    return (uint8_t)((sum+512U)/1024U);
}

int main(int argc,char **argv) {
    if(argc!=3){fprintf(stderr,"uso: %s pasta_pgm saida.csv\n",argv[0]);return 2;}
    FILE *out=fopen(argv[2],"w"); if(!out)return 3;
    fputs("cenario,imagem,quadrante,tipo,indice_corte_ou_bits,limiar,sse,mapa,baixo,alto,bits_tons,bits_mapa,bits_prefixo,bits_total\n",out);
    uint64_t cuts=0U,fh1=0U,fh1t=0U;
    casos_sinteticos(out,&cuts,&fh1,&fh1t);
    const char *names[]={"5.2.10.pgm","4.2.03.pgm","5.1.10.pgm","house.pgm","ruler.512.pgm"};
    uint64_t quadrants=0U;
    for(unsigned int ni=0;ni<5;ni++) {
        char path[1024];snprintf(path,sizeof(path),"%s/%s",argv[1],names[ni]);
        struct pgm im={0};if(pgm_ler(path,&im)!=PGM_OK){fprintf(stderr,"falha PGM %s\n",path);fclose(out);return 4;}
        unsigned int w=(unsigned int)im.c,h=(unsigned int)im.r,nq=(w/4U)*(h/4U);
        for(unsigned int s=0;s<AMOSTRA_REAL;s++) {
            unsigned int idx=(unsigned int)(((uint64_t)s*nq)/AMOSTRA_REAL);
            unsigned int qx=idx%(w/4U),qy=idx/(w/4U),x=4U*qx,y=4U*qy;
            uint8_t p[16];for(unsigned int dy=0;dy<4;dy++)memcpy(p+4U*dy,im.pData+(size_t)(y+dy)*w+x,4U);
            if(analisar("real_amostra",names[ni],s,p,anchor_at(&im,x,y),out,&cuts,&fh1,&fh1t)){
                pgm_liberar(&im);fclose(out);return 5;
            }
            quadrants++;
        }
        pgm_liberar(&im);
    }
    if(fclose(out)!=0)return 6;
    if(map_tests()!=0)return 7;
    printf("ORACULO_CORTES;amostras_reais=%llu;cortes_enumerados=%llu;validacoes_classes_vs_enum=%llu;fronteiras_h1=%llu;fronteiras_h1t=%llu\n",
      (unsigned long long)quadrants,(unsigned long long)cuts,(unsigned long long)class_checks,
      (unsigned long long)fh1,(unsigned long long)fh1t);
    return 0;
}
