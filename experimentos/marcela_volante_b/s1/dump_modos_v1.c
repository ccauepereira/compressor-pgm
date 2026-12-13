#include "formato_interno.h"
#include "formato_v1.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    FILE *fp,*candidates; LeitorBits reader; CabecalhoA1 header;
    if (argc != 3 || (fp=fopen(argv[1],"rb"))==NULL || (candidates=fopen(argv[2],"r"))==NULL) return 2;
    char line[512];
    if (!fgets(line,sizeof line,candidates)) { fclose(fp); fclose(candidates); return 2; }
    if (iniciar_leitor(&reader,fp)!=BITSTREAM_OK || formato_ler_cabecalho(&reader,true,true,true,&header)!=A1_OK) { fclose(fp); return 3; }
    uint64_t count=(uint64_t)(header.lado_imagem/8U)*(uint64_t)(header.lado_imagem/8U);
    uint64_t predicted=0U, modes[4]={0U,0U,0U,0U};
    for (uint64_t i=0;i<count;i++) {
        uint64_t sse[4]; size_t bx,by; char mode_name[32]; unsigned cost;
        for (size_t m=0;m<4U;m++) {
            if (!fgets(line,sizeof line,candidates) ||
                sscanf(line,"%*[^,],%zu,%zu,%31[^,],%u,%" SCNu64 ",",&bx,&by,mode_name,&cost,&sse[m])!=5 ||
                bx!=(size_t)(i%(header.lado_imagem/8U)) || by!=(size_t)(i/(header.lado_imagem/8U))) {
                fclose(fp); fclose(candidates); return 4;
            }
        }
        MacroblocoV1 block;
        if (v1_ler_macrobloco(&reader,header.maxval,&block)!=A1_OK) { fclose(fp); fclose(candidates); return 4; }
        modes[block.modo]++; predicted+=sse[block.modo];
    }
    int ok=finalizar_leitor(&reader,true)==BITSTREAM_OK;
    fclose(fp); fclose(candidates);
    printf("sse_previsto=%" PRIu64 " uniforme=%" PRIu64 " interpolado=%" PRIu64 " completo=%" PRIu64 " detalhado=%" PRIu64 "\n",predicted,modes[0],modes[1],modes[2],modes[3]);
    return ok?0:5;
}
