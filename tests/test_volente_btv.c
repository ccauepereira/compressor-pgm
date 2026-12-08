/*********************************************************/
/* Aluno: Ana Marcela Lucena Pontes                      */
/* Matricula: 20261045050426                             */
/* Aluno: Bruno Vinicius Peregrino Bomfim                */
/* Matricula: 20261045050043                             */
/* Aluno: Ruan Fernandes Azevedo                         */
/* Matricula: 20261045050353                             */
/* Aluno: Cauê Cavalcante Pereira                        */
/* Matricula: 20261045050612                             */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira            */
/* Compilador: gcc versao 13.3.0 [CONFERIR NA ENTREGA]   */
/*********************************************************/

#include "formato_v0.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned int verificacoes;

static void conferir(bool condicao, const char *expressao, int linha) {
    verificacoes++;
    if (!condicao) {
        fprintf(stderr, "VOLENTE: linha %d: %s\n", linha, expressao);
        exit(EXIT_FAILURE);
    }
}
#define CONFERE(expr) conferir((expr), #expr, __LINE__)

static uint64_t oraculo_exato(const VolenteCandidato *itens, size_t n, uint64_t folga,
                              uint64_t *ganho_saida, uint64_t *custo_saida) {
    uint64_t melhor = 0U, custo_melhor = 0U;
    uint64_t combinacoes = UINT64_C(1) << n;
    for (uint64_t mascara = 0U; mascara < combinacoes; mascara++) {
        uint64_t custo = 0U, ganho = 0U;
        for (size_t i = 0U; i < n; i++) {
            if ((mascara & (UINT64_C(1) << i)) != 0U) {
                custo += itens[i].bits_adicionais;
                ganho += (uint64_t)itens[i].ganho_sse;
            }
        }
        if (custo <= folga && ganho > melhor) {
            melhor = ganho;
            custo_melhor = custo;
        }
    }
    *ganho_saida = melhor;
    *custo_saida = custo_melhor;
    return melhor;
}

static void testar_oraculos(void) {
    const VolenteCandidato caso1[] = {
        {0U, 230400, 116U}, {1U, 172800, 101U},
        {2U, 172800, 101U}, {3U, 0, 56U}
    };
    bool escolhas[4];
    uint64_t ganho, custo;
    CONFERE(oraculo_exato(caso1, 4U, 204U, &ganho, &custo) == 345600U);
    CONFERE(ganho == 345600U && custo == 202U);
    CONFERE(volente_selecionar_guloso(caso1, 4U, 204U, escolhas) == VOLENTE_OK);
    CONFERE(escolhas[0] && !escolhas[1] && !escolhas[2] && !escolhas[3]);
    CONFERE(576000U - 230400U == 345600U);
    /* Inclui cabeçalho e base: 168 bits no guloso; o ótimo fecha 254 bits. */
    CONFERE((16U + 36U + 116U) == 168U && ((168U + 7U) / 8U) == 21U);
    CONFERE((16U + 36U + 101U + 101U) == 254U && ((254U + 7U) / 8U) == 32U);
    CONFERE((32U * 8U) - 254U == 2U);

    CONFERE(oraculo_exato(caso1, 4U, 196U, &ganho, &custo) == 230400U);
    CONFERE(ganho == 230400U && custo == 116U);
    CONFERE(volente_selecionar_guloso(caso1, 4U, 196U, escolhas) == VOLENTE_OK);
    CONFERE(escolhas[0] && !escolhas[1] && !escolhas[2]);
    CONFERE((24U + 36U + 116U) == 176U && ((176U + 7U) / 8U) == 22U);

    const VolenteCandidato custos_iguais[] = {
        {3U, 12, 10U}, {2U, 9, 10U}, {1U, 7, 10U}, {0U, 0, 10U}
    };
    CONFERE(oraculo_exato(custos_iguais, 4U, 20U, &ganho, &custo) == 21U);
    CONFERE(volente_selecionar_guloso(custos_iguais, 4U, 20U, escolhas) == VOLENTE_OK);
    CONFERE(escolhas[0] && escolhas[1] && !escolhas[2] && !escolhas[3]);
    CONFERE((576000U - 21U) == 575979U);

    const VolenteCandidato u_quatro[] = {{7U, 1000, 56U}};
    CONFERE(oraculo_exato(u_quatro, 1U, 56U, &ganho, &custo) == 1000U);
    CONFERE(volente_selecionar_guloso(u_quatro, 1U, 56U, escolhas) == VOLENTE_OK && escolhas[0]);
}

static void testar_regras_gulosas(void) {
    bool selecionado[4];
    const VolenteCandidato zeros[] = {{0U, 0, 56U}, {1U, 0, 71U}};
    CONFERE(volente_selecionar_guloso(zeros, 2U, 200U, selecionado) == VOLENTE_OK);
    CONFERE(!selecionado[0] && !selecionado[1]);

    const VolenteCandidato cabimento[] = {{0U, 10, 8U}, {1U, 20, 9U}};
    CONFERE(volente_selecionar_guloso(cabimento, 2U, 8U, selecionado) == VOLENTE_OK);
    CONFERE(selecionado[0] && !selecionado[1]);
    CONFERE(volente_selecionar_guloso(cabimento, 2U, 7U, selecionado) == VOLENTE_OK);
    CONFERE(!selecionado[0] && !selecionado[1]);

    /* 100/20 > 30/7: o caro vem primeiro e precisa ser pulado. */
    const VolenteCandidato continuar[] = {{0U, 100, 20U}, {1U, 30, 7U}};
    CONFERE(volente_selecionar_guloso(continuar, 2U, 7U, selecionado) == VOLENTE_OK);
    CONFERE(!selecionado[0] && selecionado[1]);

    /* O caro tem menor indice (2 < 4) para isolar o desempate por menor custo. */
    const VolenteCandidato empate_custo[] = {{2U, 20, 10U}, {4U, 10, 5U}};
    CONFERE(volente_selecionar_guloso(empate_custo, 2U, 10U, selecionado) == VOLENTE_OK);
    CONFERE(!selecionado[0] && selecionado[1]);
    const VolenteCandidato empate_custo_perm[] = {empate_custo[1], empate_custo[0]};
    CONFERE(volente_selecionar_guloso(empate_custo_perm, 2U, 10U, selecionado) == VOLENTE_OK);
    CONFERE(selecionado[0] && !selecionado[1]);
    const VolenteCandidato empate_indice[] = {{8U, 10, 5U}, {3U, 10, 5U}};
    CONFERE(volente_selecionar_guloso(empate_indice, 2U, 5U, selecionado) == VOLENTE_OK);
    CONFERE(!selecionado[0] && selecionado[1]);

    const VolenteCandidato permutado[] = {empate_indice[1], empate_indice[0]};
    CONFERE(volente_selecionar_guloso(permutado, 2U, 5U, selecionado) == VOLENTE_OK);
    CONFERE(selecionado[0] && !selecionado[1]);

    const VolenteCandidato negativo[] = {{0U, -1, 1U}};
    CONFERE(volente_selecionar_guloso(negativo, 1U, 1U, selecionado) == VOLENTE_ERR_GANHO_NEGATIVO);
    const VolenteCandidato custo_zero[] = {{0U, 1, 0U}};
    CONFERE(volente_selecionar_guloso(custo_zero, 1U, 1U, selecionado) == VOLENTE_ERR_ARGUMENTO);
    const VolenteCandidato ganho_alto[] = {{0U, (int64_t)UINT32_MAX + 1, 1U}};
    CONFERE(volente_selecionar_guloso(ganho_alto, 1U, 1U, selecionado) == VOLENTE_ERR_FAIXA);
    CONFERE(volente_selecionar_guloso(NULL, 0U, 0U, NULL) == VOLENTE_OK);
    CONFERE(volente_selecionar_guloso(NULL, 1U, 0U, selecionado) == VOLENTE_ERR_ARGUMENTO);
    CONFERE(volente_selecionar_guloso(empate_indice, 1U, 0U, NULL) == VOLENTE_ERR_ARGUMENTO);
    const VolenteCandidato limite[] = {
        {1U, (int64_t)UINT32_MAX, UINT32_MAX},
        {0U, (int64_t)UINT32_MAX - 1, UINT32_MAX}
    };
    CONFERE(volente_selecionar_guloso(limite, 2U, UINT32_MAX, selecionado) == VOLENTE_OK);
    CONFERE(selecionado[0] && !selecionado[1]);
}

static void testar_orcamento(void) {
    const struct {
        size_t lado;
        uint64_t limite_bytes;
        uint64_t limite_bits;
        uint64_t macroblocos;
        uint64_t bits_base_255;
        uint64_t folga_255;
        uint64_t bits_base_exp;
        uint64_t folga_exp;
    } casos[] = {
        {128U,  UINT64_C(2048),   UINT64_C(16384),   UINT64_C(256),   UINT64_C(2320),   UINT64_C(14064),  UINT64_C(2328),   UINT64_C(14056)},
        {256U,  UINT64_C(8192),   UINT64_C(65536),   UINT64_C(1024),  UINT64_C(9232),   UINT64_C(56304),  UINT64_C(9240),   UINT64_C(56296)},
        {512U,  UINT64_C(32768),  UINT64_C(262144),  UINT64_C(4096),  UINT64_C(36880),  UINT64_C(225264), UINT64_C(36888),  UINT64_C(225256)},
        {1024U, UINT64_C(131072), UINT64_C(1048576), UINT64_C(16384), UINT64_C(147472), UINT64_C(901104), UINT64_C(147480), UINT64_C(901096)}
    };
    const size_t lados_invalidos[] = {0U, 64U, 127U, 2048U};
    V0Orcamento b = {0};

    for (size_t i = 0U; i < sizeof casos / sizeof casos[0]; i++) {
        CONFERE(v0_calcular_orcamento(casos[i].lado, false, &b) == A1_OK);
        CONFERE(b.limite_bytes == casos[i].limite_bytes);
        CONFERE(b.limite_bits == casos[i].limite_bits);
        CONFERE(b.bits_cabecalho == 16U);
        CONFERE(b.quantidade_macroblocos == casos[i].macroblocos);
        CONFERE(b.bits_base == casos[i].bits_base_255);
        CONFERE(b.folga_bits == casos[i].folga_255);
        CONFERE((b.bits_base + b.folga_bits + 7U) / 8U == b.limite_bytes);

        CONFERE(v0_calcular_orcamento(casos[i].lado, true, &b) == A1_OK);
        CONFERE(b.limite_bytes == casos[i].limite_bytes);
        CONFERE(b.limite_bits == casos[i].limite_bits);
        CONFERE(b.bits_cabecalho == 24U);
        CONFERE(b.quantidade_macroblocos == casos[i].macroblocos);
        CONFERE(b.bits_base == casos[i].bits_base_exp);
        CONFERE(b.folga_bits == casos[i].folga_exp);
        CONFERE((b.bits_base + b.folga_bits + 7U) / 8U == b.limite_bytes);
    }

    V0Orcamento preservado = b;
    for (size_t i = 0U; i < sizeof lados_invalidos / sizeof lados_invalidos[0]; i++) {
        CONFERE(v0_calcular_orcamento(lados_invalidos[i], false, &preservado) == A1_ERR_ARGUMENTO);
        CONFERE(preservado.limite_bytes == b.limite_bytes && preservado.folga_bits == b.folga_bits);
    }
    CONFERE(v0_calcular_orcamento(128U, false, NULL) == A1_ERR_ARGUMENTO);
}

static void testar_orcamento_vs_serializador(void) {
    const size_t lados[] = {128U, 256U, 512U, 1024U};
    const int maxvals[] = {255, 180};
    const char *caminho_ro = "build/v0_test_volente_ro.tmp";

    for (size_t i = 0U; i < sizeof lados / sizeof lados[0]; i++) {
        size_t lado = lados[i];
        size_t total = lado * lado;
        uint8_t *pixels = malloc(total);
        CONFERE(pixels != NULL);
        memset(pixels, 100, total);
        /* Primeiro macrobloco com 4 quadrantes uniformes distintos: promocao de 56 bits. */
        const uint8_t tons[4] = {20U, 40U, 80U, 120U};
        for (size_t y = 0U; y < 8U; y++) {
            for (size_t x = 0U; x < 8U; x++) {
                pixels[y * lado + x] = tons[(y / 4U) * 2U + x / 4U];
            }
        }

        for (size_t m = 0U; m < sizeof maxvals / sizeof maxvals[0]; m++) {
            int mv = maxvals[m];
            bool explicito = (mv != 255);
            V0Orcamento orc = {0};
            struct pgm img = {PGM_FORMATO_P5, (int)lado, (int)lado, mv, pixels};
            struct pgm rec = {0};
            EscritorBits escritor;
            CabecalhoA1 cab_a1 = {A1_VERSAO, lado, A1_LADO_BLOCO, (unsigned int)mv, explicito};
            FILE *f = tmpfile();
            CONFERE(f != NULL);
            CONFERE(v0_calcular_orcamento(lado, explicito, &orc) == A1_OK);

            /* Confere bits do envelope escritos pelo serializador real de cabecalho. */
            CONFERE(iniciar_escritor(&escritor, f) == BITSTREAM_OK);
            CONFERE(a1_escrever_cabecalho(&escritor, &cab_a1) == A1_OK);
            CONFERE(escritor.bits_escritos == orc.bits_cabecalho);
            CONFERE(finalizar_escritor(&escritor) == BITSTREAM_OK);
            CONFERE(fclose(f) == 0);

            /* Confere Base B: bytes fisicos == bits_base/8 e cabecalho == bytes*8 - 9*N. */
            f = tmpfile();
            CONFERE(f != NULL);
            CONFERE(v0_codificar_base(&img, f) == A1_OK);
            CONFERE(fseek(f, 0L, SEEK_END) == 0);
            long tam_base = ftell(f);
            CONFERE(tam_base > 0L);
            CONFERE((uint64_t)tam_base * 8U == orc.bits_base);
            CONFERE((uint64_t)tam_base * 8U - 9U * orc.quantidade_macroblocos == orc.bits_cabecalho);
            CONFERE((uint64_t)tam_base <= orc.limite_bytes);
            CONFERE(fclose(f) == 0);

            /* Confere VOLENTE: 1 promocao (+56 bits = +7 bytes) em todos os lados, incl. 1024x1024. */
            f = tmpfile();
            CONFERE(f != NULL);
            CONFERE(v0_codificar_volente(&img, f) == A1_OK);
            CONFERE(fseek(f, 0L, SEEK_END) == 0);
            long tam_vol = ftell(f);
            CONFERE(tam_vol > 0L);
            CONFERE((uint64_t)tam_vol == (orc.bits_base + 56U + 7U) / 8U);
            CONFERE((uint64_t)tam_vol <= orc.limite_bytes);
            rewind(f);
            CONFERE(formato_decodificar_imagem(f, &rec) == A1_OK);
            CONFERE(rec.c == (int)lado && rec.r == (int)lado && rec.mv == mv);
            CONFERE(memcmp(rec.pData, pixels, total) == 0);
            pgm_liberar(&rec);
            CONFERE(fclose(f) == 0);

            /* Confere arredondamento de padding nao nulo em 128x128: u=3 (+71 bits -> 1 bit de padding). */
            if (lado == 128U) {
                uint8_t orig_p0 = pixels[0];
                pixels[0] = 0U;
                f = tmpfile();
                CONFERE(f != NULL);
                CONFERE(v0_codificar_volente(&img, f) == A1_OK);
                CONFERE(fseek(f, 0L, SEEK_END) == 0);
                long tam_pad = ftell(f);
                CONFERE(tam_pad > 0L);
                CONFERE((uint64_t)tam_pad == (orc.bits_base + 71U + 7U) / 8U);
                CONFERE((uint64_t)tam_pad <= orc.limite_bytes);
                rewind(f);
                CONFERE(formato_decodificar_imagem(f, &rec) == A1_OK);
                CONFERE(rec.c == 128 && rec.r == 128 && rec.mv == mv);
                CONFERE(memcmp(rec.pData, pixels, total) == 0);
                pgm_liberar(&rec);
                CONFERE(fclose(f) == 0);
                pixels[0] = orig_p0;
            }
        }
        free(pixels);
    }

    /* Rejeicao de maxval invalido e amostras acima de maxval sem gravar bytes. */
    {
        uint8_t raster[128U * 128U];
        struct pgm invalida = {PGM_FORMATO_P5, 128, 128, 0, raster};
        FILE *f = tmpfile();
        EscritorBits escritor;
        const CabecalhoA1 cabs_invalidos[] = {
            {A1_VERSAO, 128U, A1_LADO_BLOCO, 255U, true},
            {A1_VERSAO, 128U, A1_LADO_BLOCO, 180U, false},
            {A1_VERSAO, 128U, A1_LADO_BLOCO, 0U, true},
            {A1_VERSAO, 128U, A1_LADO_BLOCO, 256U, true}
        };
        memset(raster, 100, sizeof raster);
        CONFERE(f != NULL);
        CONFERE(iniciar_escritor(&escritor, f) == BITSTREAM_OK);
        for (size_t k = 0U; k < sizeof cabs_invalidos / sizeof cabs_invalidos[0]; k++) {
            CONFERE(a1_escrever_cabecalho(&escritor, &cabs_invalidos[k]) == A1_ERR_MAXVAL);
        }
        CONFERE(escritor.bits_escritos == 0U);
        CONFERE(v0_codificar_volente(&invalida, f) == A1_ERR_MAXVAL);
        invalida.mv = -1;
        CONFERE(v0_codificar_volente(&invalida, f) == A1_ERR_MAXVAL);
        invalida.mv = 256;
        CONFERE(v0_codificar_volente(&invalida, f) == A1_ERR_MAXVAL);
        invalida.mv = 180;
        raster[128U * 128U - 1U] = 181U;
        CONFERE(v0_codificar_volente(&invalida, f) == A1_ERR_TOM_FORA_FAIXA);
        CONFERE(ftell(f) == 0L);
        CONFERE(fclose(f) == 0);

        /* Propagacao de erro real de escrita em fluxo somente leitura. */
        raster[128U * 128U - 1U] = 100U;
        (void)remove(caminho_ro);
        FILE *cria = fopen(caminho_ro, "wb");
        CONFERE(cria != NULL && fclose(cria) == 0);
        FILE *somente_leitura = fopen(caminho_ro, "rb");
        CONFERE(somente_leitura != NULL);
        CONFERE(v0_codificar_volente(&invalida, somente_leitura) == A1_ERR_IO);
        CONFERE(fclose(somente_leitura) == 0);
        CONFERE(remove(caminho_ro) == 0);
    }
}

static void testar_candidato_real(void) {
    uint8_t pixels[64];
    const uint8_t tons[4] = {20U, 40U, 80U, 120U};
    V0OpcoesMacrobloco opcoes;
    for (size_t y = 0U; y < 8U; y++) {
        for (size_t x = 0U; x < 8U; x++) {
            size_t quadrante = (y / 4U) * 2U + x / 4U;
            pixels[y * 8U + x] = tons[quadrante];
        }
    }
    CONFERE(v0_analisar_macrobloco(pixels, 8U, 255U, &opcoes) == A1_OK);
    CONFERE(opcoes.sse_seguro == UINT64_C(94400));
    CONFERE(opcoes.sse_detalhado == 0U && opcoes.custo_detalhado == 65U);
    CONFERE(opcoes.detalhado.modo == V0_DETALHADO);
    for (size_t q = 0U; q < 4U; q++) {
        CONFERE(opcoes.detalhado.quadrantes[q].tom_alto == tons[q]);
        CONFERE(opcoes.detalhado.quadrantes[q].tom_baixo == tons[q]);
    }
    VolenteCandidato c = {0U, 94400, opcoes.custo_detalhado - 9U};
    bool escolha = false;
    uint64_t ganho, custo;
    CONFERE(oraculo_exato(&c, 1U, 56U, &ganho, &custo) == 94400U);
    CONFERE(ganho == 94400U && custo == 56U);
    CONFERE(volente_selecionar_guloso(&c, 1U, 56U, &escolha) == VOLENTE_OK && escolha);
}

static void testar_vetor_b1(void) {
    const uint8_t quadrantes[4][16] = {
        {40,40,40,40,40,40,40,40,40,40,40,40,40,40,40,40},
        {40,40,200,200,40,40,200,200,40,40,200,200,40,40,200,200},
        {20,20,20,20,20,20,20,20,20,20,20,20,62,62,178,178},
        {195,195,195,195,195,195,195,195,195,195,195,195,195,195,195,195}
    };
    uint8_t pixels[64];
    V0OpcoesMacrobloco opcoes;
    for (size_t q = 0U; q < 4U; q++) {
        for (size_t y = 0U; y < 4U; y++) {
            memcpy(pixels + ((q / 2U) * 4U + y) * 8U + (q % 2U) * 4U,
                   quadrantes[q] + y * 4U, 4U);
        }
    }
    CONFERE(v0_analisar_macrobloco(pixels, 8U, 255U, &opcoes) == A1_OK);
    CONFERE(opcoes.seguro.tom == 100U);
    CONFERE(opcoes.sse_seguro == UINT64_C(402656));
    CONFERE(opcoes.sse_detalhado == UINT64_C(3024));
    CONFERE(opcoes.custo_detalhado == 95U);
    uint8_t reconstruidos[16];
    for (size_t q = 0U; q < 4U; q++) {
        CONFERE(ambtc_decodificar_bloco_4x4(&opcoes.detalhado.quadrantes[q], reconstruidos) == AMBTC_OK);
        for (size_t i = 0U; i < 16U; i++) {
            uint8_t esperado = q == 2U ? (i < 14U ? 26U : 178U) : quadrantes[q][i];
            CONFERE(reconstruidos[i] == esperado);
        }
    }
}

int main(void) {
    testar_orcamento();
    testar_orcamento_vs_serializador();
    testar_regras_gulosas();
    testar_oraculos();
    testar_candidato_real();
    testar_vetor_b1();
    printf("VOLENTE BTV: %u verificacoes, 0 falhas\n", verificacoes);
    return EXIT_SUCCESS;
}
