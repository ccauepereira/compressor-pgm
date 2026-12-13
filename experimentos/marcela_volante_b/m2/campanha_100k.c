#include "bancada_m2.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define TOTAL 100000U
#define TOP 40U
#define SEED UINT32_C(20261213)
typedef struct { uint64_t n,ok,fail,opt,opt_zero,rel_inf,viol,gap_sum,gap_max,idle_sum,bytes_sum,time_sum,modes[4],ab[8],rel[8]; double bpp_sum; } Cell;
typedef struct { uint64_t delta,budget,s0,s1,g0,g1; size_t id,n; M2Instancia x; unsigned g,p,s; } Cex;
static Cell stats[2][5][2][5];
static uint64_t pair[2][5][5][3], stage_sum[2][5][5], stage_worse[2][5][5];
static int64_t stage_delta[2][5][5];
static uint64_t stage_count[2][5];
static Cex worst[3][TOP]; static size_t nworst[3];
static uint32_t next(uint32_t *s){*s=*s*UINT32_C(1664525)+UINT32_C(1013904223);return *s>>8;}
static uint32_t between(uint32_t *s,uint32_t a,uint32_t b){return a+next(s)%(b-a+1U);}
static uint64_t ceil8(uint64_t x){return x/8U+(x%8U!=0U);}
static bool generate(uint32_t *r,size_t id,M2Instancia *x){
 bool multi=(id&1U)!=0U; unsigned p=(unsigned)((id/2U)%5U); size_t n=4U+next(r)%3U; uint32_t maxcost=65U;
 *x=(M2Instancia){0};x->quantidade_macroblocos=n;x->bits_cabecalho=(next(r)&1U)?16U:24U;
 for(size_t b=0;b<n;b++){
  M2Macrobloco *m=&x->macroblocos[b];uint32_t ss=b==0U?20000U+(uint32_t)id:(p==4U?100000U:between(r,20000U,120000U));
  m->opcoes[0]=(M2Opcao){(uint32_t)b,V1_UM_TOM,9U,ss};
  if(!multi){uint32_t gain=p==4U?5600U:between(r,1U,ss);m->quantidade=2U;m->opcoes[1]=(M2Opcao){(uint32_t)b,V1_DETALHADO_4X4,65U,ss-gain};}
  else{
   uint32_t ci=p==3U?between(r,28U,52U):43U,cd=p==3U?between(r,54U,77U):65U,cc=p==3U?between(r,78U,112U):91U;
   uint32_t si,sd,sc;if(p==4U){si=ss-(ci-9U)*100U;sd=ss-(cd-9U)*100U;sc=ss-(cc-9U)*100U;}
   else{si=ss-between(r,ss/5U,ss*4U/5U);sd=between(r,0U,ss/3U);sc=(next(r)%4U)==0U?(sd==0U?0U:sd-between(r,0U,sd)):sd+between(r,0U,ss/5U);}
   m->quantidade=4U;m->opcoes[1]=(M2Opcao){(uint32_t)b,V1_INTERPOLADO,ci,si};m->opcoes[2]=(M2Opcao){(uint32_t)b,V1_COMPLETO,cc,sc};m->opcoes[3]=(M2Opcao){(uint32_t)b,V1_DETALHADO_4X4,cd,sd};
   if(ci>maxcost)maxcost=ci;
   if(cd>maxcost)maxcost=cd;
   if(cc>maxcost)maxcost=cc;
  }
 }
 uint64_t base=x->bits_cabecalho+(uint64_t)n*9U;
 uint32_t pct=p==0U?between(r,0U,15U):p==1U?between(r,25U,60U):p==2U?between(r,70U,100U):p==3U?between(r,10U,85U):between(r,30U,70U);
 x->limite_bits=ceil8(base+(uint64_t)(maxcost-9U)*n*pct/100U)*8U;if(x->limite_bits<base)x->limite_bits=ceil8(base)*8U;return true;
}
static bool dominated(const M2Macrobloco*m,size_t i){const M2Opcao*a=&m->opcoes[i];for(size_t j=0;j<m->quantidade;j++)if(j!=i){const M2Opcao*b=&m->opcoes[j];if(b->custo_bits<=a->custo_bits&&b->sse<=a->sse&&(b->custo_bits<a->custo_bits||b->sse<a->sse||j<i))return true;}return false;}
/* Same canonical nondominated candidate set is passed to every selector and oracle. */
static bool common_frontier(const M2Instancia*in,M2Instancia*out){*out=*in;for(size_t b=0;b<in->quantidade_macroblocos;b++){M2Opcao keep[M2_MAX_OPCOES];size_t n=0;for(size_t i=0;i<in->macroblocos[b].quantidade;i++)if(!dominated(&in->macroblocos[b],i))keep[n++]=in->macroblocos[b].opcoes[i];if(n<2U)return false;M2Macrobloco*m=&out->macroblocos[b];memset(m,0,sizeof *m);memcpy(m->opcoes,keep,n*sizeof keep[0]);m->quantidade=n;}return true;}
static unsigned ab_bin(uint64_t x){if(!x)return 0;if(x<10)return 1;if(x<100)return 2;if(x<1000)return 3;if(x<10000)return 4;if(x<100000)return 5;if(x<1000000)return 6;return 7;}
static unsigned rel_bin(uint64_t g,uint64_t o){if(!g)return 0;if(!o)return 7;long double p=100.0L*g/o;if(p<.01L)return 1;if(p<.1L)return 2;if(p<1.L)return 3;if(p<5.L)return 4;if(p<10.L)return 5;if(p<25.L)return 6;return 7;}
static void add(Cell*c,const M2Resultado*r,const M2Resultado*o,uint64_t us,bool ok,uint64_t budget,size_t n){
 c->n++;if(!ok){c->fail++;return;}c->ok++;if(r->sse==o->sse)c->opt++;if(o->sse==0)c->opt_zero++;if(r->bits_uteis>budget||r->bytes_previstos>budget/8U)c->viol++;
 uint64_t g=r->sse>=o->sse?r->sse-o->sse:0;c->gap_sum+=g;if(g>c->gap_max)c->gap_max=g;c->ab[ab_bin(g)]++;if(o->sse==0&&g>0)c->rel_inf++;else c->rel[rel_bin(g,o->sse)]++;c->idle_sum+=r->bits_ociosos;c->bytes_sum+=r->bytes_previstos;c->bpp_sum+=r->bpp_previsto;c->time_sum+=us;for(size_t i=0;i<n;i++)if(r->modos[i]<4)c->modes[r->modos[i]]++;
}
static uint64_t select_timed(const M2Instancia*x,M2Seletor s,M2Resultado*r,bool*ok){clock_t a=clock();*ok=m2_selecionar(x,s,r);clock_t b=clock();return(uint64_t)(1e6*(double)(b-a)/CLOCKS_PER_SEC);}
static void save_worst(unsigned s,Cex c){size_t n=nworst[s],pos=n;if(n==TOP&&c.delta<=worst[s][n-1].delta)return;if(n<TOP)n++;while(pos&&worst[s][pos-1].delta<c.delta){if(pos<TOP)worst[s][pos]=worst[s][pos-1];pos--;}worst[s][pos]=c;nworst[s]=n;}
static const char*gn[]={"A_binario","B_multiopcao"},*pn[]={"apertado","intermediario","abundante","heterogeneo","empates"},*vn[]={"original_canonico","pareto_canonico"},*sn[]={"guloso_v0","guloso_multi","lambda_helper","lambda_reparos_simulado","oraculo_exato"};
int main(int argc,char**argv){
 const char*csv=argc>1?argv[1]:"experimentos/marcela_volante_b/m2/resultados/campanha_100k_resumo.csv";const char*cex=argc>2?argv[2]:"experimentos/marcela_volante_b/m2/resultados/campanha_100k_contraexemplos.csv";const char*phase=argc>3?argv[3]:"experimentos/marcela_volante_b/m2/resultados/campanha_100k_etapas.csv";const char*paired=argc>4?argv[4]:"experimentos/marcela_volante_b/m2/resultados/campanha_100k_pareto_vs_original.csv";
 FILE*out=fopen(csv,"wb"),*cx=fopen(cex,"wb"),*ph=fopen(phase,"wb"),*pa=fopen(paired,"wb");uint32_t state=SEED;uint64_t completed=0,unresolved=0,unique=0;if(!out||!cx||!ph||!pa){perror("outputs");return 2;}
 for(size_t id=0;id<TOTAL;id++){
  unsigned g=(unsigned)(id&1U),p=(unsigned)((id/2U)%5U);M2Instancia raw,filtered[2],sets[2];M2Resultado rs[2][5]={0},opt[2],stages[5];bool ok[2][5]={0};uint64_t us[2][5]={0};generate(&state,id,&raw);unique++;
  M2VisaoCandidatos views[2]={M2_CANDIDATOS_ORIGINAIS,M2_CANDIDATOS_PARETO};
  for(unsigned v=0;v<2;v++){
   if(!m2_filtrar(&raw,views[v],&filtered[v])||!common_frontier(&filtered[v],&sets[v]))return 3;
   clock_t a=clock();bool exact=m2_oraculo_exato(&sets[v],&opt[v]);clock_t b=clock();if(!exact){unresolved++;continue;}completed++;
   if(g==0U)us[v][0]=select_timed(&sets[v],M2_SELETOR_V0,&rs[v][0],&ok[v][0]);
   us[v][1]=select_timed(&sets[v],M2_SELETOR_MULTI,&rs[v][1],&ok[v][1]);
   us[v][2]=select_timed(&sets[v],M2_SELETOR_LAMBDA_HELPER,&rs[v][2],&ok[v][2]);
   us[v][3]=select_timed(&sets[v],M2_SELETOR_LAMBDA_REPAROS,&rs[v][3],&ok[v][3]);rs[v][4]=opt[v];ok[v][4]=true;us[v][4]=(uint64_t)(1e6*(double)(b-a)/CLOCKS_PER_SEC);
   for(unsigned s=(g?1U:0U);s<5;s++)add(&stats[g][p][v][s],&rs[v][s],&opt[v],us[v][s],ok[v][s],sets[v].limite_bits,sets[v].quantidade_macroblocos);
   if(m2_selecionar_lambda_etapas(&sets[v],stages)){stage_count[g][p]++;for(unsigned t=0;t<5;t++){stage_sum[g][p][t]+=stages[t].sse-opt[v].sse;if(t){stage_delta[g][p][t]+=(int64_t)stages[t-1].sse-(int64_t)stages[t].sse;if(stages[t].sse>stages[t-1].sse)stage_worse[g][p][t]++;}}}
  }
  for(unsigned s=(g?1U:0U);s<4;s++)if(ok[0][s]&&ok[1][s]){uint64_t x=rs[0][s].sse,y=rs[1][s].sse;pair[g][p][s][y<x?0:y==x?1:2]++;if(g&&y>x)save_worst(s-1,(Cex){y-x,raw.limite_bits,rs[0][s].sse,rs[1][s].sse,rs[0][s].sse-opt[0].sse,rs[1][s].sse-opt[1].sse,id,raw.quantidade_macroblocos,raw,g,p,s});}
 }
 fputs("grupo,perfil,visao,seletor,n_unicos_oraculo_concluido,otimos_pct,casos_otimo_sse_zero,relative_gap_infinito,media_gap_sse,max_gap_sse,media_bits_ociosos,media_bytes,media_bpp,media_tempo_us,violacoes,abs_0,abs_1_9,abs_10_99,abs_100_999,abs_1k_9k,abs_10k_99k,abs_100k_999k,abs_ge_1m,rel_0,rel_lt_0_01pct,rel_0_01_0_1pct,rel_0_1_1pct,rel_1_5pct,rel_5_10pct,rel_10_25pct,rel_ge_25pct,modo_0,modo_1,modo_2,modo_3,falhas_seletor\n",out);
 for(unsigned g=0;g<2;g++)for(unsigned p=0;p<5;p++)for(unsigned v=0;v<2;v++)for(unsigned s=(g?1U:0U);s<5;s++){Cell*c=&stats[g][p][v][s];fprintf(out,"%s,%s,%s,%s,%"PRIu64",%.6f,%"PRIu64",%"PRIu64",%.3f,%"PRIu64",%.3f,%.3f,%.9f,%.3f,%"PRIu64,gn[g],pn[p],vn[v],sn[s],c->ok,c->ok?100.*c->opt/c->ok:0.,c->opt_zero,c->rel_inf,c->ok?(double)c->gap_sum/c->ok:0.,c->gap_max,c->ok?(double)c->idle_sum/c->ok:0.,c->ok?(double)c->bytes_sum/c->ok:0.,c->ok?c->bpp_sum/c->ok:0.,c->ok?(double)c->time_sum/c->ok:0.,c->viol);for(unsigned k=0;k<8;k++)fprintf(out,",%"PRIu64,c->ab[k]);for(unsigned k=0;k<8;k++)fprintf(out,",%"PRIu64,c->rel[k]);for(unsigned k=0;k<4;k++)fprintf(out,",%"PRIu64,c->modes[k]);fprintf(out,",%"PRIu64"\n",c->fail);}
 fputs("seletor,id,grupo,perfil,delta_sse,orcamento_bits,sse_original,sse_pareto,gap_original,gap_pareto,n,opcoes\n",cx);
 for(unsigned s=0;s<3;s++)for(size_t i=0;i<nworst[s];i++){Cex*c=&worst[s][i];fprintf(cx,"%s,%zu,%s,%s,%"PRIu64",%"PRIu64",%"PRIu64",%"PRIu64",%"PRIu64",%"PRIu64",%zu,\"",sn[s+1],c->id,gn[c->g],pn[c->p],c->delta,c->budget,c->s0,c->s1,c->g0,c->g1,c->n);for(size_t b=0;b<c->n;b++){M2Macrobloco*m=&c->x.macroblocos[b];if(b)fputc(';',cx);fprintf(cx,"b%zu:",b);for(size_t j=0;j<m->quantidade;j++)fprintf(cx,"%s%u/%u/%"PRIu64,j?"|":"",m->opcoes[j].id_modo,m->opcoes[j].custo_bits,m->opcoes[j].sse);}fputs("\"\n",cx);}
 fputs("grupo,perfil,etapa,gap_medio_sse,delta_medio_vs_etapa_anterior,casos_sse_pior\n",ph);
 for(unsigned g=0;g<2;g++)for(unsigned p=0;p<5;p++)for(unsigned t=0;t<5;t++)fprintf(ph,"%s,%s,%s,%.3f,%.3f,%"PRIu64"\n",gn[g],pn[p],t==0?"lambda_helper":t==1?"preenchimento_guloso":t==2?"troca_local_1":t==3?"troca_local_2":"troca_local_3",stage_count[g][p]?(double)stage_sum[g][p][t]/stage_count[g][p]:0.,t&&stage_count[g][p]?(double)stage_delta[g][p][t]/stage_count[g][p]:0.,stage_worse[g][p][t]);
 fputs("grupo,perfil,seletor,pareto_melhora,pareto_empata,pareto_regride,n_instancias\n",pa);
 for(unsigned g=0;g<2;g++)for(unsigned p=0;p<5;p++)for(unsigned s=(g?1U:0U);s<4;s++)fprintf(pa,"%s,%s,%s,%"PRIu64",%"PRIu64",%"PRIu64",%"PRIu64"\n",gn[g],pn[p],sn[s],pair[g][p][s][0],pair[g][p][s][1],pair[g][p][s][2],pair[g][p][s][0]+pair[g][p][s][1]+pair[g][p][s][2]);
 fclose(out);fclose(cx);fclose(ph);fclose(pa);printf("distinct=%"PRIu64"; seed=%u; oracle_completed_views=%"PRIu64"; unresolved_views=%"PRIu64"\n",unique,SEED,completed,unresolved);
 printf("Unique instances encoded by first-block SSE signature; paired comparison counts written per selector and profile.\n");
 return unique==TOTAL?0:4;
}
