/* Oráculo de fronteira por custo: inclui H0/H1/H1T no dual sem tocar o encoder. */
#include "volante/misto.c"

#include <limits.h>
#include <math.h>
#include <stdio.h>

enum { S11_MAX_CUSTO_LOCAL = CUSTO_MAXIMO };
typedef struct {
    uint16_t bits;
    uint32_t sse;
    uint16_t mapa;
    uint8_t baixo, alto, limiar, origem, valido;
} QAlternativa;
typedef struct {
    uint8_t valido;
    uint64_t sse;
    QAlternativa q[4];
} EstadoDP;

static unsigned int media_grupo(uint64_t soma, unsigned int n) {
    return (unsigned int)((soma+n/2U)/n);
}
static uint32_t sse_grupo(uint64_t soma,uint64_t quad,unsigned int n,unsigned int t) {
    return (uint32_t)(quad+(uint64_t)n*t*t-2U*(uint64_t)t*soma);
}
static unsigned int classe_low_s11(unsigned int low,unsigned int anchor) {
    int d=(int)low-(int)anchor;
    return d>=-4&&d<=3?0U:d>=-16&&d<=15?1U:2U;
}
static void guardar_q(QAlternativa table[S11_MAX_CUSTO_LOCAL+1],
                      QAlternativa a) {
    if(a.bits>S11_MAX_CUSTO_LOCAL)return;
    if(!table[a.bits].valido||a.sse<table[a.bits].sse)table[a.bits]=a;
}
static unsigned int custo_q_s11(uint16_t mapa,uint8_t low,uint8_t high,uint8_t anchor) {
    uint8_t tons[2]={low,high};
    return 2U+predicao_custo_tons(tons,2U,anchor,true,true)+
        predicao_custo_mapa(mapa,16U,true);
}

static void gerar_q_alternativas(const uint8_t p[16],uint8_t anchor,
                                  const BlocoAMBTC4x4 *a2,
                                  QAlternativa h1[S11_MAX_CUSTO_LOCAL+1],
                                  QAlternativa h1t[S11_MAX_CUSTO_LOCAL+1]) {
    for(unsigned int c=0;c<=S11_MAX_CUSTO_LOCAL;c++)h1[c].valido=h1t[c].valido=0U;
    uint32_t a2sse=0U;
    (void)ambtc_calcular_sse_bloco_4x4(p,a2,&a2sse);
    unsigned int a2bits=custo_q_s11(a2->mapa,a2->tom_baixo,a2->tom_alto,anchor);
    QAlternativa old={(uint16_t)a2bits,a2sse,a2->mapa,a2->tom_baixo,a2->tom_alto,0U,0U,1U};
    guardar_q(h1,old);guardar_q(h1t,old);
    /* Correção de auditoria S12: inclui a família S10, que otimiza tons
       por classe sobre o mapa A2 fixo, ausente na enumeração S11 original. */
    {
        uint64_t n[2]={0},sum[2]={0},sq[2]={0};
        for(unsigned int i=0;i<16;i++){unsigned int b=(a2->mapa>>(15U-i))&1U;n[b]++;sum[b]+=p[i];sq[b]+=(uint64_t)p[i]*p[i];}
        if(n[0]&&n[1]) for(unsigned int cl=0;cl<3;cl++)for(unsigned int dh=0;dh<2;dh++){
            uint32_t best=UINT32_MAX;unsigned int bl=0,bh=0;
            for(unsigned int lo=0;lo<=255;lo++)if(classe_low_s11(lo,anchor)==cl){
                unsigned int minhi=lo+(dh?16U:0U),maxhi=dh?255U:(lo+15U<255U?lo+15U:255U);
                if(minhi>255U||minhi>maxhi)continue;
                unsigned int hi=media_grupo(sum[1],(unsigned int)n[1]);if(hi<minhi)hi=minhi;if(hi>maxhi)hi=maxhi;
                uint32_t e=sse_grupo(sum[0],sq[0],(unsigned int)n[0],lo)+sse_grupo(sum[1],sq[1],(unsigned int)n[1],hi);
                if(e<best){best=e;bl=lo;bh=hi;}
            }
            if(best!=UINT32_MAX){unsigned int bits=custo_q_s11(a2->mapa,(uint8_t)bl,(uint8_t)bh,anchor);
                QAlternativa opt={(uint16_t)bits,best,a2->mapa,(uint8_t)bl,(uint8_t)bh,0U,2U,1U};guardar_q(h1t,opt);}
        }
    }
    uint8_t sorted[16];memcpy(sorted,p,16U);
    for(unsigned int i=1;i<16;i++){uint8_t x=sorted[i];unsigned int j=i;while(j&&sorted[j-1]>x){sorted[j]=sorted[j-1];j--;}sorted[j]=x;}
    for(unsigned int k=1;k<16;k++) {
        if(sorted[k-1]>=sorted[k])continue;
        unsigned int threshold=sorted[k];uint16_t map=0U;
        uint64_t n[2]={0},sum[2]={0},sq[2]={0};
        for(unsigned int i=0;i<16;i++){unsigned int b=p[i]>=threshold;map=(uint16_t)((map<<1U)|b);n[b]++;sum[b]+=p[i];sq[b]+=(uint64_t)p[i]*p[i];}
        unsigned int low=media_grupo(sum[0],(unsigned int)n[0]);
        unsigned int high=media_grupo(sum[1],(unsigned int)n[1]);
        uint32_t err=sse_grupo(sum[0],sq[0],(unsigned int)n[0],low)+
                     sse_grupo(sum[1],sq[1],(unsigned int)n[1],high);
        unsigned int bits=custo_q_s11(map,(uint8_t)low,(uint8_t)high,anchor);
        QAlternativa mean={(uint16_t)bits,err,map,(uint8_t)low,(uint8_t)high,
                           (uint8_t)threshold,1U,1U};
        guardar_q(h1,mean);guardar_q(h1t,mean);
        for(unsigned int cl=0;cl<3;cl++)for(unsigned int dh=0;dh<2;dh++) {
            uint32_t best=UINT32_MAX;unsigned int bestlow=0,besthigh=0;
            for(unsigned int lo=0;lo<=255;lo++) {
                if(classe_low_s11(lo,anchor)!=cl)continue;
                unsigned int minhi=lo+(dh?16U:0U);
                unsigned int maxhi=dh?255U:(lo+15U<255U?lo+15U:255U);
                if(minhi>255U||minhi>maxhi)continue;
                unsigned int hi=media_grupo(sum[1],(unsigned int)n[1]);
                if(hi<minhi)hi=minhi;
                if(hi>maxhi)hi=maxhi;
                uint32_t e=sse_grupo(sum[0],sq[0],(unsigned int)n[0],lo)+
                           sse_grupo(sum[1],sq[1],(unsigned int)n[1],hi);
                if(e<best){best=e;bestlow=lo;besthigh=hi;}
            }
            if(best==UINT32_MAX)continue;
            unsigned int cb=custo_q_s11(map,(uint8_t)bestlow,(uint8_t)besthigh,anchor);
            QAlternativa opt={(uint16_t)cb,best,map,(uint8_t)bestlow,(uint8_t)besthigh,
                              (uint8_t)threshold,2U,1U};
            guardar_q(h1t,opt);
        }
    }
}

static int combinar_dp(QAlternativa local[4][S11_MAX_CUSTO_LOCAL+1],
                       EstadoDP out[S11_MAX_CUSTO_LOCAL+1]) {
    EstadoDP prev[S11_MAX_CUSTO_LOCAL+1],next[S11_MAX_CUSTO_LOCAL+1];
    memset(prev,0,sizeof(prev));prev[3].valido=1U;prev[3].sse=0U; /* prefixo modo QUADRANTES V6 */
    for(unsigned int q=0;q<4;q++) {
        memset(next,0,sizeof(next));
        for(unsigned int b=0;b<=S11_MAX_CUSTO_LOCAL;b++)if(prev[b].valido) {
            for(unsigned int c=0;c<=S11_MAX_CUSTO_LOCAL;c++)if(local[q][c].valido&&b+c<=S11_MAX_CUSTO_LOCAL) {
                unsigned int sum=b+c;uint64_t err=prev[b].sse+local[q][c].sse;
                if(!next[sum].valido||err<next[sum].sse) {
                    next[sum]=prev[b];next[sum].valido=1U;next[sum].sse=err;
                    next[sum].q[q]=local[q][c];
                }
            }
        }
        memcpy(prev,next,sizeof(prev));
    }
    memcpy(out,prev,sizeof(prev));return 1;
}

static uint64_t minj_options(const BlocoMisto *b,uint64_t lambda) {
    uint64_t best=UINT64_MAX;
    for(unsigned int i=0;i<b->quantidade;i++) {
        Alternativa a=b->opcoes[i];uint64_t j=ESCALA_LAMBDA*(uint64_t)a.sse+lambda*a.bits;
        if(j<best)best=j;
    }
    return best;
}
static uint64_t minj_expanded(const BlocoMisto *b,const EstadoDP dp[S11_MAX_CUSTO_LOCAL+1],
                              uint64_t lambda,unsigned int *choice) {
    uint64_t best=minj_options(b,lambda);*choice=UINT_MAX;
    for(unsigned int c=0;c<=S11_MAX_CUSTO_LOCAL;c++)if(dp[c].valido) {
        uint64_t j=ESCALA_LAMBDA*dp[c].sse+lambda*c;
        if(j<best){best=j;*choice=c;}
    }
    return best;
}
static uint64_t bound_from_j(uint64_t sumj,uint64_t lambda,uint64_t budget) {
    uint64_t paid=lambda*budget;
    if(sumj<=paid)return 0U;
    return (sumj-paid+ESCALA_LAMBDA-1U)/ESCALA_LAMBDA;
}
static double psnr_upper(uint64_t lb,uint64_t pixels) {
    if(lb==0U)return INFINITY;
    return 10.0*log10(255.0*255.0*(double)pixels/(double)lb);
}
static uint64_t lambda_reference(BlocoMisto *blocks,size_t n,uint64_t budget) {
    uint64_t sse=0U,bits=escolher_lambda(blocks,n,0U,&sse);
    if(bits<=budget)return 0U;
    uint64_t low=0U,high=ESCALA_LAMBDA*(64U*255U*255U+1U);
    while(high-low>1U){uint64_t mid=low+(high-low)/2U;bits=escolher_lambda(blocks,n,mid,&sse);if(bits>budget)low=mid;else high=mid;}
    return high;
}
static void write_choices(FILE *f,const char *image,unsigned int mb,const char *variant,
                          int64_t delta_j,const EstadoDP *state) {
    if(!f)return;
    for(unsigned int q=0;q<4;q++)fprintf(f,"%s,%u,%s,%lld,%u,%04X,%u,%u,%u,%u,%u,%u\n",
      image,mb,variant,(long long)delta_j,q,state->q[q].mapa,state->q[q].limiar,state->q[q].baixo,
      state->q[q].alto,state->q[q].bits,state->q[q].sse,state->q[q].origem);
}

static int process_image(const char *dir,const char *name,FILE *summary,FILE *choices) {
    char path[1024];snprintf(path,sizeof(path),"%s/%s",dir,name);
    struct pgm im={0};if(pgm_ler(path,&im)!=PGM_OK)return 1;
    size_t side=(size_t)im.c;OrcamentoVolante budget;
    if(volante_calcular_orcamento(side,im.mv!=255,&budget)!=VOLANTE_OK){pgm_liberar(&im);return 2;}
    size_t grid=side/8U,n=(size_t)budget.quantidade_macroblocos;
    uint8_t anchors[VOLANTE_PRED_MAX_ANCORAS]={0};
    calcular_ancoras(&im,anchors);
    uint64_t fixed=budget.bits_cabecalho+8U+8U*(side/32U)*(side/32U);
    uint64_t teto=budget.limite_bits-fixed;
    BlocoMisto *blocks=calloc(n,sizeof(*blocks));if(!blocks){pgm_liberar(&im);return 3;}
    for(size_t i=0;i<n;i++) {
        size_t y=(i/grid)*8U,x=(i%grid)*8U;
        blocks[i].versao6=true;blocks[i].ajustar_residuo=true;blocks[i].flags=95U;
        blocks[i].ancora=anchors[(y/32U)*(side/32U)+x/32U];
        if(gerar_bloco(im.pData+y*side+x,side,(unsigned int)im.mv,true,true,&blocks[i])!=VOLANTE_OK){
            for(size_t k=0;k<=i;k++)free(blocks[k].opcoes);
            free(blocks);pgm_liberar(&im);return 4;
        }
    }
    uint64_t lambda=lambda_reference(blocks,n,teto);
    VolanteMedidaMista selected={0};
    if(selecionar(blocks,n,teto,&selected)!=VOLANTE_OK){for(size_t i=0;i<n;i++)free(blocks[i].opcoes);free(blocks);pgm_liberar(&im);return 5;}
    uint64_t sumj[3]={0};uint64_t competitive[2]={0};uint64_t newfront[2]={0};
    unsigned int best_mb[2]={0U,0U};int64_t best_delta[2]={INT64_MAX,INT64_MAX};
    EstadoDP best_state[2];
    for(size_t i=0;i<n;i++) {
        uint64_t basej=minj_options(&blocks[i],lambda);sumj[0]+=basej;
        size_t y=(i/grid)*8U,x=(i%grid)*8U;
        QAlternativa qchoices[2][4][S11_MAX_CUSTO_LOCAL+1];
        for(unsigned int q=0;q<4;q++) {
            uint8_t pixels[16];
            for(unsigned int dy=0;dy<4;dy++)memcpy(pixels+4U*dy,im.pData+(y+(q/2U)*4U+dy)*side+x+(q%2U)*4U,4U);
            BlocoAMBTC4x4 a2={0};
            if(ambtc_codificar_bloco_4x4_otimo(pixels,&a2)!=AMBTC_OK){
                for(size_t k=0;k<n;k++)free(blocks[k].opcoes);
                free(blocks);pgm_liberar(&im);return 6;
            }
            gerar_q_alternativas(pixels,blocks[i].ancora,&a2,qchoices[0][q],qchoices[1][q]);
        }
        for(unsigned int v=0;v<2;v++) {
            EstadoDP dp[S11_MAX_CUSTO_LOCAL+1];combinar_dp(qchoices[v],dp);
            unsigned int chosen;
            uint64_t expj=minj_expanded(&blocks[i],dp,lambda,&chosen);sumj[v+1]+=expj;
            if(expj<basej) {
                competitive[v]++;
            }
            uint64_t dpj=UINT64_MAX;unsigned int dpchoice=UINT_MAX;
            for(unsigned int c=0;c<=S11_MAX_CUSTO_LOCAL;c++)if(dp[c].valido) {
                uint64_t candidate=ESCALA_LAMBDA*dp[c].sse+lambda*c;
                if(candidate<dpj){dpj=candidate;dpchoice=c;}
            }
            if(dpj!=UINT64_MAX&&dpchoice!=UINT_MAX) {
                int64_t delta=(int64_t)dpj-(int64_t)basej;
                if(delta<best_delta[v]){best_delta[v]=delta;best_mb[v]=(unsigned int)i;best_state[v]=dp[dpchoice];}
            }
            /* Conta pontos de fronteira adicionais após unir o DP ao menu original. */
            uint32_t basecost[S11_MAX_CUSTO_LOCAL+1],expcost[S11_MAX_CUSTO_LOCAL+1];
            for(unsigned int c=0;c<=S11_MAX_CUSTO_LOCAL;c++)basecost[c]=expcost[c]=UINT32_MAX;
            for(unsigned int j=0;j<blocks[i].quantidade;j++)basecost[blocks[i].opcoes[j].bits]=blocks[i].opcoes[j].sse;
            memcpy(expcost,basecost,sizeof(basecost));
            for(unsigned int c=0;c<=S11_MAX_CUSTO_LOCAL;c++)if(dp[c].valido&&dp[c].sse<expcost[c])expcost[c]=(uint32_t)dp[c].sse;
            uint32_t bestseen=UINT32_MAX;
            for(unsigned int c=0;c<=S11_MAX_CUSTO_LOCAL;c++)if(expcost[c]<bestseen){
                if(basecost[c]==UINT32_MAX||expcost[c]<basecost[c])newfront[v]++;
                bestseen=expcost[c];
            }
        }
    }
    uint64_t lb[3];for(unsigned int i=0;i<3;i++)lb[i]=bound_from_j(sumj[i],lambda,teto);
    double ps[3];for(unsigned int i=0;i<3;i++)ps[i]=psnr_upper(lb[i],(uint64_t)side*side);
    fprintf(summary,"%s,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%.9f,%.9f,%.9f,%llu,%llu,%llu,%llu,%llu,%llu,%llu\n",
      name,(unsigned long long)lambda,(unsigned long long)teto,(unsigned long long)fixed,
      (unsigned long long)selected.sse,(unsigned long long)lb[0],(unsigned long long)lb[1],(unsigned long long)lb[2],
      (unsigned long long)(selected.sse>lb[0]?selected.sse-lb[0]:0U),
      (unsigned long long)(selected.sse>lb[1]?selected.sse-lb[1]:0U),
      (unsigned long long)(selected.sse>lb[2]?selected.sse-lb[2]:0U),
      (unsigned long long)budget.limite_bits,ps[0],ps[1],ps[2],
      (unsigned long long)competitive[0],(unsigned long long)competitive[1],
      (unsigned long long)newfront[0],(unsigned long long)newfront[1],
      (unsigned long long)sumj[0],(unsigned long long)sumj[1],(unsigned long long)sumj[2]);
    if(best_delta[0]!=INT64_MAX)write_choices(choices,name,best_mb[0],"H1",best_delta[0],&best_state[0]);
    if(best_delta[1]!=INT64_MAX)write_choices(choices,name,best_mb[1],"H1T",best_delta[1],&best_state[1]);
    for(size_t i=0;i<n;i++)free(blocks[i].opcoes);
    free(blocks);pgm_liberar(&im);return 0;
}

int main(int argc,char **argv) {
    if(argc!=4){fprintf(stderr,"uso: %s pasta_pgm dual.csv escolhas.csv\n",argv[0]);return 2;}
    FILE *sum=fopen(argv[2],"w"),*choices=fopen(argv[3],"w");
    if(!sum||!choices){if(sum)fclose(sum);if(choices)fclose(choices);return 3;}
    fputs("imagem,lambda_ref,teto_adicional,bits_fixos,sse_ref,lb_h0,lb_h1,lb_h1t,ganho_limite_h0,ganho_limite_h1,ganho_limite_h1t,budget_bits,psnr_upper_h0,psnr_upper_h1,psnr_upper_h1t,macroblocos_competitivos_h1,macroblocos_competitivos_h1t,pontos_fronteira_novos_h1,pontos_fronteira_novos_h1t,sum_min_j_h0,sum_min_j_h1,sum_min_j_h1t\n",sum);
    fputs("imagem,macrobloco,variante,delta_J_vs_frontier_existente,quadrante,mapa,limiar,baixo,alto,bits_locais,sse_local,origem_0_A2_1_H1_2_H1T\n",choices);
    const char *names[]={"5.2.10.pgm","4.2.03.pgm","5.1.10.pgm","house.pgm","ruler.512.pgm"};
    for(unsigned int i=0;i<5;i++)if(process_image(argv[1],names[i],sum,choices)!=0){fclose(sum);fclose(choices);return 4;}
    fclose(sum);fclose(choices);return 0;
}
