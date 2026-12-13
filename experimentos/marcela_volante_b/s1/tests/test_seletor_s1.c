#include "../src/formato_v1_s1.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned checks;
#define CHECK(x) do { checks++; if (!(x)) { fprintf(stderr,"falha linha %d: %s\n",__LINE__,#x); exit(1); } } while(0)

static V1OpcoesMacrobloco block(uint64_t usse, uint32_t ucost) {
    V1OpcoesMacrobloco o; memset(&o,0,sizeof o); o.sse_uniforme=usse; o.custo_uniforme=ucost; return o;
}
static void detail(V1OpcoesMacrobloco *o,uint64_t sse,uint32_t cost) {
    o->sse_detalhado=sse; o->custo_detalhado=cost; o->detalhado_valido=true;
}

static void zero_and_exact_budget(void) {
    V1OpcoesMacrobloco o=block(1000,9); V1Modo mode=V1_DETALHADO_4X4; uint64_t bits=999;
    detail(&o,800,20); CHECK(v1_selecionar_s1(&o,1,10,&mode,&bits)==A1_OK); CHECK(mode==V1_UM_TOM && bits==0);
    CHECK(v1_selecionar_s1(&o,1,11,&mode,&bits)==A1_OK); CHECK(mode==V1_DETALHADO_4X4 && bits==11);
}
static void zero_gain_and_cheapest_equal_sse(void) {
    V1OpcoesMacrobloco o=block(1000,9); V1Modo mode; uint64_t bits;
    o.interpolado_valido=true; o.sse_interpolado=1000; o.custo_interpolado=60;
    o.completo_valido=true; o.sse_completo=900; o.custo_completo=40;
    detail(&o,900,30);
    CHECK(v1_selecionar_s1(&o,1,21,&mode,&bits)==A1_OK);
    CHECK(mode==V1_DETALHADO_4X4 && bits==21);
}
static void ratio_tie_and_continue_after_too_expensive(void) {
    V1OpcoesMacrobloco o[2]={block(1000,9),block(1000,9)}; V1Modo m[2]; uint64_t bits;
    detail(&o[0],980,15); /* ganho 20 / 6: melhor razão, mas não cabe */
    detail(&o[1],990,13); /* ganho 10 / 4: cabe depois da primeira recusa */
    CHECK(v1_selecionar_s1(o,2,4,m,&bits)==A1_OK); CHECK(bits==4);
    CHECK(m[0]==V1_UM_TOM && m[1]==V1_DETALHADO_4X4);
    detail(&o[0],980,15); detail(&o[1],980,15);
    CHECK(v1_selecionar_s1(o,2,6,m,&bits)==A1_OK); CHECK(bits==6);
    CHECK(m[0]==V1_DETALHADO_4X4 && m[1]==V1_UM_TOM);
}
static void distinct_uniform_costs(void) {
    V1OpcoesMacrobloco o[2]={block(1000,11),block(1000,9)}; V1Modo m[2]; uint64_t bits;
    detail(&o[0],900,20); /* marginal 9 */
    detail(&o[1],900,20); /* marginal 11 */
    CHECK(v1_selecionar_s1(o,2,9,m,&bits)==A1_OK); CHECK(bits==9);
    CHECK(m[0]==V1_DETALHADO_4X4 && m[1]==V1_UM_TOM);
}
static void test_all_white_and_real_cost_escape(void) {
    uint8_t white[64]; memset(white,255,sizeof white); V1OpcoesMacrobloco o; V1Modo mode; uint64_t bits;
    CHECK(v1_analisar_macrobloco(white,8,255,&o)==A1_OK); CHECK(o.custo_uniforme==11 && o.sse_uniforme==0);
    CHECK(v1_selecionar_s1(&o,1,UINT64_MAX,&mode,&bits)==A1_OK);
    CHECK(mode==V1_UM_TOM && bits==0);
}

int main(void) {
    zero_and_exact_budget(); zero_gain_and_cheapest_equal_sse();
    ratio_tie_and_continue_after_too_expensive(); distinct_uniform_costs();
    test_all_white_and_real_cost_escape();
    printf("S1: %u verificacoes, 0 falhas\n",checks); return 0;
}
