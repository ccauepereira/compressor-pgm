#include "formato_v1.h"
#include "interpolacao_mapa.h"
#include "pgm.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

static uint64_t sse_bloco(const uint8_t *origem, size_t passo,
                          const MacroblocoV1 *bloco) {
    uint64_t sse = 0U;
    if (bloco->modo == V1_UM_TOM) {
        for (size_t y = 0; y < 8U; ++y) for (size_t x = 0; x < 8U; ++x) {
            int d = (int)origem[y * passo + x] - (int)bloco->tom;
            sse += (uint64_t)(d * d);
        }
    } else if (bloco->modo == V1_DETALHADO_4X4) {
        for (size_t q = 0; q < 4U; ++q) {
            uint8_t recon[16];
            if (ambtc_decodificar_bloco_4x4(&bloco->quadrantes[q], recon) != AMBTC_OK) return UINT64_MAX;
            for (size_t y = 0; y < 4U; ++y) for (size_t x = 0; x < 4U; ++x) {
                size_t oy = (q / 2U) * 4U + y;
                size_t ox = (q % 2U) * 4U + x;
                int d = (int)origem[oy * passo + ox] - (int)recon[y * 4U + x];
                sse += (uint64_t)(d * d);
            }
        }
    } else {
        uint64_t map = bloco->mapa_completo;
        if (bloco->modo == V1_INTERPOLADO) {
            uint8_t small[16];
            for (size_t i = 0; i < 16U; ++i) small[i] = (uint8_t)((bloco->mapa_reduzido >> (15U - (unsigned)i)) & 1U);
            uint8_t full[64];
            mapa_interpolar_4x4_para_8x8(small, full);
            map = 0U;
            for (size_t i = 0; i < 64U; ++i) map = (map << 1U) | (full[i] != 0U);
        }
        for (size_t i = 0; i < 64U; ++i) {
            unsigned bit = (unsigned)((map >> (63U - (unsigned)i)) & UINT64_C(1));
            uint8_t r = bit ? bloco->tom_alto : bloco->tom_baixo;
            int d = (int)origem[(i / 8U) * passo + i % 8U] - (int)r;
            sse += (uint64_t)(d * d);
        }
    }
    return sse;
}

int main(int argc, char **argv) {
    struct pgm im = {0};
    if (argc != 3 || pgm_ler(argv[1], &im) != PGM_OK || !pgm_dimensoes_trabalho(&im)) {
        fprintf(stderr, "uso: %s entrada.pgm candidatos.csv\n", argv[0]); return 2;
    }
    FILE *fp = fopen(argv[2], "w");
    if (!fp) { pgm_liberar(&im); perror(argv[2]); return 2; }
    fputs("imagem,bloco_x,bloco_y,modo,custo_total,sse_previsto,sse_recontado,estruturalmente_valido,elegivel_filtro_original,elegivel_seletor,excluido_pelo_filtro\n", fp);
    uint64_t blocks = 0, reducible = 0, exceptions = 0, excluded = 0, exact = 0;
    for (size_t y = 0; y < (size_t)im.r; y += 8U) for (size_t x = 0; x < (size_t)im.c; x += 8U) {
        V1OpcoesMacrobloco o;
        if (v1_analisar_macrobloco(im.pData + y * (size_t)im.c + x, (size_t)im.c, (unsigned)im.mv, &o) != A1_OK) {
            fclose(fp); pgm_liberar(&im); return 3;
        }
        const MacroblocoV1 *m[4] = {&o.uniforme, &o.interpolado, &o.completo, &o.detalhado};
        uint32_t costs[4] = {o.custo_uniforme,o.custo_interpolado,o.custo_completo,o.custo_detalhado};
        uint64_t pred[4] = {o.sse_uniforme,o.sse_interpolado,o.sse_completo,o.sse_detalhado};
        bool structural[4] = {true,o.interpolado.modo == V1_INTERPOLADO,o.completo.modo == V1_COMPLETO,o.detalhado_valido};
        bool original[4] = {true,structural[1] && o.sse_interpolado <= o.sse_detalhado,structural[2] && o.sse_completo <= o.sse_detalhado,true};
        bool selectable[4] = {true,original[1] && o.sse_interpolado < o.sse_uniforme,original[2] && o.sse_completo < o.sse_uniforme,o.detalhado_valido && o.sse_detalhado < o.sse_uniforme};
        uint64_t distinct[3]; size_t nd = 0; uint32_t frontier = 0;
        for (size_t i=1;i<4;i++) if (selectable[i]) {
            bool seen=false; for(size_t j=0;j<nd;j++) if(distinct[j]==pred[i]) seen=true;
            if(!seen) distinct[nd++]=pred[i];
            bool dominated=false;
            for(size_t j=1;j<4;j++) if(j!=i && selectable[j] && costs[j]<=costs[i] && pred[j]<=pred[i] && (costs[j]<costs[i] || pred[j]<pred[i])) dominated=true;
            if(!dominated) frontier++;
        }
        bool tie = nd <= 1U;
        reducible += tie; exceptions += nd > 1U; exact += frontier <= 1U; blocks++;
        for(size_t i=0;i<4;i++) {
            uint64_t rec = structural[i] ? sse_bloco(im.pData+y*(size_t)im.c+x,(size_t)im.c,m[i]) : UINT64_MAX;
            if(structural[i] && rec != pred[i]) { fclose(fp); pgm_liberar(&im); fprintf(stderr,"SSE divergente bloco %" PRIu64 " modo %zu\n",blocks,i); return 4; }
            if(i>0 && structural[i] && !original[i]) excluded++;
            fprintf(fp,"%s,%zu,%zu,%s,%u,%" PRIu64 ",",argv[1],x/8U,y/8U,(const char*[]){"uniforme","interpolado","completo","detalhado"}[i],costs[i],pred[i]);
            if(rec==UINT64_MAX) fputs("na,",fp); else fprintf(fp,"%" PRIu64 ",",rec);
            fprintf(fp,"%s,%s,%s,%s\n",structural[i]?"true":"false",original[i]?"true":"false",selectable[i]?"true":"false",(i>0&&structural[i]&&!original[i])?"true":"false");
        }
    }
    fclose(fp); pgm_liberar(&im);
    printf("macroblocos=%" PRIu64 ",reduziveis_SSE=%" PRIu64 ",contraexemplos_SSE=%" PRIu64 ",fronteira_nao_uniforme_unica=%" PRIu64 ",candidatos_excluidos=%" PRIu64 "\n",blocks,reducible,exceptions,exact,excluded);
    return 0;
}
