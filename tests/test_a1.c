/*********************************************************/
/* Aluno: Ana Marcela Lucena Pontes                      */
/* Matricula: [PREENCHER]                                */
/* Aluno: Bruno Vinicius Peregrino Bomfim                */
/* Matricula: [PREENCHER]                                */
/* Aluno: Ruan Fernandes Azevedo                         */
/* Matricula: [PREENCHER]                                */
/* Aluno: Cauê Cavalcante Pereira                        */
/* Matricula: [PREENCHER]                                */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira            */
/* Compilador: gcc versao 13.3.0 [CONFERIR NA ENTREGA]   */
/*********************************************************/

#include "ambtc.h"
#include "bitstream.h"
#include "formato_a0.h"
#include "formato_a1.h"
#include "pgm.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    unsigned long verificacoes;
    unsigned long falhas;
} ResultadoTestes;

static void verificar(ResultadoTestes *resultado,
                      bool condicao,
                      const char *descricao) {
    resultado->verificacoes++;
    if (!condicao) {
        resultado->falhas++;
        fprintf(stderr, "FALHA: %s\n", descricao);
    }
}

static bool arquivo_existe(const char *caminho) {
    FILE *f = fopen(caminho, "rb");
    if (f == NULL) {
        return false;
    }
    fclose(f);
    return true;
}

static bool gravar_bytes(const char *caminho, const uint8_t *dados, size_t tamanho) {
    FILE *f = fopen(caminho, "wb");
    if (f == NULL) {
        return false;
    }
    if (tamanho > 0U && fwrite(dados, 1U, tamanho, f) != tamanho) {
        fclose(f);
        return false;
    }
    return fclose(f) == 0;
}

static bool ler_arquivo_completo(const char *caminho,
                                 uint8_t **dados_saida,
                                 size_t *tamanho_saida) {
    FILE *f;
    long tam_long;
    uint8_t *buffer;

    *dados_saida = NULL;
    *tamanho_saida = 0U;

    f = fopen(caminho, "rb");
    if (f == NULL) {
        return false;
    }
    if (fseek(f, 0L, SEEK_END) != 0) {
        fclose(f);
        return false;
    }
    tam_long = ftell(f);
    if (tam_long < 0L || fseek(f, 0L, SEEK_SET) != 0) {
        fclose(f);
        return false;
    }

    buffer = malloc((size_t)tam_long + 1U);
    if (buffer == NULL) {
        fclose(f);
        return false;
    }
    if (tam_long > 0L && fread(buffer, 1U, (size_t)tam_long, f) != (size_t)tam_long) {
        free(buffer);
        fclose(f);
        return false;
    }
    if (fclose(f) != 0) {
        free(buffer);
        return false;
    }

    *dados_saida = buffer;
    *tamanho_saida = (size_t)tam_long;
    return true;
}

static bool comparar_arquivo_bytes(const char *caminho,
                                   const uint8_t *esperados,
                                   size_t tamanho_esperado) {
    uint8_t *lidos = NULL;
    size_t tamanho_lido = 0U;
    bool igual;

    if (!ler_arquivo_completo(caminho, &lidos, &tamanho_lido)) {
        return false;
    }
    igual = (tamanho_lido == tamanho_esperado) &&
            (tamanho_esperado == 0U || memcmp(lidos, esperados, tamanho_esperado) == 0);
    free(lidos);
    return igual;
}

static FILE *criar_tmpfile_bytes(const uint8_t *dados, size_t tamanho) {
    FILE *f = tmpfile();
    if (f == NULL) {
        return NULL;
    }
    if (tamanho > 0U && fwrite(dados, 1U, tamanho, f) != tamanho) {
        fclose(f);
        return NULL;
    }
    if (fflush(f) == EOF) {
        fclose(f);
        return NULL;
    }
    rewind(f);
    return f;
}

static void colocar_bloco_na_imagem(ImagemPGM *imagem,
                                    size_t origem_y,
                                    size_t origem_x,
                                    const uint8_t pixels_bloco[16]) {
    size_t l;
    size_t c;

    for (l = 0U; l < 4U; l++) {
        for (c = 0U; c < 4U; c++) {
            imagem->pixels[(origem_y + l) * imagem->largura + (origem_x + c)] =
                pixels_bloco[l * 4U + c];
        }
    }
}

static int executar_cli(const char *comando) {
    return system(comando);
}

static void testar_cabecalhos_a1_e_despacho(ResultadoTestes *resultado) {
    const struct {
        size_t lado;
        unsigned int maxval;
        bool explicito;
        uint8_t bytes[3];
        size_t tam;
    } casos[6] = {
        {128U,  255U, false, {0xABU, 0x40U, 0x00U}, 2U},
        {256U,  255U, false, {0xABU, 0x48U, 0x00U}, 2U},
        {512U,  255U, false, {0xABU, 0x50U, 0x00U}, 2U},
        {1024U, 255U, false, {0xABU, 0x58U, 0x00U}, 2U},
        {128U,  180U, true,  {0xABU, 0x41U, 0xB4U}, 3U},
        {512U,  180U, true,  {0xABU, 0x51U, 0xB4U}, 3U}
    };
    size_t i;

    for (i = 0U; i < 6U; i++) {
        CabecalhoA1 cab_in = {A1_VERSAO, casos[i].lado, 4U, casos[i].maxval, casos[i].explicito};
        CabecalhoA1 cab_out = {0U, 0U, 0U, 0U, false};
        CabecalhoA1 cab_auto = {0U, 0U, 0U, 0U, false};
        uint8_t lido_bytes[4] = {0U};
        EscritorBits esc;
        LeitorBits lei;
        FILE *f = tmpfile();

        verificar(resultado, f != NULL, "cabecalho A1: criar tmpfile");
        if (f != NULL) {
            verificar(resultado, iniciar_escritor(&esc, f) == BITSTREAM_OK,
                      "cabecalho A1: iniciar escritor");
            verificar(resultado, a1_escrever_cabecalho(&esc, &cab_in) == A1_OK,
                      "cabecalho A1: escrever");
            verificar(resultado, finalizar_escritor(&esc) == BITSTREAM_OK,
                      "cabecalho A1: finalizar escritor");

            rewind(f);
            verificar(resultado,
                      fread(lido_bytes, 1U, 4U, f) == casos[i].tam &&
                      memcmp(lido_bytes, casos[i].bytes, casos[i].tam) == 0,
                      "cabecalho A1: bytes exatos conferem com o contrato");

            rewind(f);
            iniciar_leitor(&lei, f);
            verificar(resultado,
                      a1_ler_cabecalho(&lei, &cab_out) == A1_OK &&
                      cab_out.versao == A1_VERSAO &&
                      cab_out.lado_imagem == casos[i].lado &&
                      cab_out.lado_bloco == 4U &&
                      cab_out.maxval == casos[i].maxval &&
                      cab_out.maxval_explicito == casos[i].explicito &&
                      finalizar_leitor(&lei, true) == BITSTREAM_OK,
                      "cabecalho A1: leitura dedicada confere");

            rewind(f);
            iniciar_leitor(&lei, f);
            verificar(resultado,
                      a1_ler_cabecalho_auto(&lei, &cab_auto) == A1_OK &&
                      cab_auto.versao == A1_VERSAO &&
                      cab_auto.lado_imagem == casos[i].lado &&
                      cab_auto.maxval == casos[i].maxval &&
                      finalizar_leitor(&lei, true) == BITSTREAM_OK,
                      "cabecalho A1: leitura automatica identifica versao 2");
            fclose(f);
        }
    }

    /* Leitura automatica tambem identifica A0 (AB 20 e AB 31 B4); leitura A1 rejeita A0. */
    {
        const uint8_t cab_a0_2b[2] = {0xABU, 0x20U};
        const uint8_t cab_a0_3b[3] = {0xABU, 0x31U, 0xB4U};
        CabecalhoA1 cab = {0U, 0U, 0U, 0U, false};
        LeitorBits lei;
        FILE *f;

        f = criar_tmpfile_bytes(cab_a0_2b, sizeof(cab_a0_2b));
        verificar(resultado, f != NULL, "cabecalho auto A0 2B: tmpfile");
        if (f != NULL) {
            iniciar_leitor(&lei, f);
            verificar(resultado, a1_ler_cabecalho(&lei, &cab) == A1_ERR_VERSAO,
                      "a1_ler_cabecalho rejeita versao 1 (A0)");
            rewind(f);
            iniciar_leitor(&lei, f);
            verificar(resultado,
                      a1_ler_cabecalho_auto(&lei, &cab) == A1_OK &&
                      cab.versao == A0_VERSAO &&
                      cab.lado_imagem == 128U &&
                      cab.maxval == 255U &&
                      !cab.maxval_explicito,
                      "a1_ler_cabecalho_auto identifica A0 128x128 (AB 20)");
            fclose(f);
        }

        f = criar_tmpfile_bytes(cab_a0_3b, sizeof(cab_a0_3b));
        verificar(resultado, f != NULL, "cabecalho auto A0 3B: tmpfile");
        if (f != NULL) {
            iniciar_leitor(&lei, f);
            verificar(resultado,
                      a1_ler_cabecalho_auto(&lei, &cab) == A1_OK &&
                      cab.versao == A0_VERSAO &&
                      cab.lado_imagem == 512U &&
                      cab.maxval == 180U &&
                      cab.maxval_explicito,
                      "a1_ler_cabecalho_auto identifica A0 512x512 maxval=180 (AB 31 B4)");
            fclose(f);
        }
    }
}

static void testar_vetores_unitarios_payload(ResultadoTestes *resultado) {
    const uint8_t fig3_orig[16] = {
        121U, 114U,  56U,  47U,
         37U, 200U, 247U, 255U,
         16U,   0U,  12U, 169U,
         43U,   5U,   7U, 251U
    };
    const uint8_t fig3_rec_esp[16] = {
        194U, 194U,  25U,  25U,
         25U, 194U, 194U, 194U,
         25U,  25U,  25U, 194U,
         25U,  25U,  25U, 194U
    };
    BlocoAMBTC4x4 bloco_fig3 = {0U, 0U, 0U};
    BlocoAMBTC4x4 bloco_unif = {165U, 165U, 0xFFFFU};
    BlocoAMBTC4x4 bloco_comp = {194U, 25U, 0x38EEU};
    BlocoAMBTC4x4 lido = {0U, 0U, 0U};
    BlocoAMBTC4x4 lido2 = {0U, 0U, 0U};
    uint8_t rec_a0[16];
    uint8_t rec_a1[16];
    EscritorBits esc;
    LeitorBits lei;
    FILE *f;

    verificar(resultado, ambtc_codificar_bloco_4x4(fig3_orig, &bloco_fig3) == AMBTC_OK,
              "vetor 1: codificar Figura 3 pelo nucleo AMBTC");

    /* 1. Figura 3 (primeiro pixel alto): C2 19 71 DC (31 bits + 1 bit zero padding). */
    {
        const uint8_t esp_v1[4] = {0xC2U, 0x19U, 0x71U, 0xDCU};
        uint8_t lido_bytes[8] = {0U};

        f = tmpfile();
        verificar(resultado, f != NULL, "vetor 1: tmpfile escrita");
        if (f != NULL) {
            iniciar_escritor(&esc, f);
            verificar(resultado, a1_escrever_bloco(&esc, &bloco_fig3, 255U) == A1_OK,
                      "vetor 1: escrever bloco Figura 3 em A1");
            verificar(resultado, esc.bits_escritos == 31U, "vetor 1: 31 bits uteis");
            verificar(resultado, finalizar_escritor(&esc) == BITSTREAM_OK,
                      "vetor 1: finalizar escritor");
            verificar(resultado, esc.bits_padding == 1U && esc.bytes_escritos == 4U,
                      "vetor 1: 1 bit de padding e 4 bytes");
            rewind(f);
            verificar(resultado,
                      fread(lido_bytes, 1U, sizeof(lido_bytes), f) == 4U &&
                      memcmp(lido_bytes, esp_v1, 4U) == 0,
                      "vetor 1: bytes exatos C2 19 71 DC");
            fclose(f);
        }

        f = criar_tmpfile_bytes(esp_v1, sizeof(esp_v1));
        verificar(resultado, f != NULL, "vetor 1: tmpfile leitura independente");
        if (f != NULL) {
            iniciar_leitor(&lei, f);
            verificar(resultado, a1_ler_bloco(&lei, 255U, &lido) == A1_OK,
                      "vetor 1: ler C2 19 71 DC");
            verificar(resultado, finalizar_leitor(&lei, true) == BITSTREAM_OK,
                      "vetor 1: padding zero e EOF limpo");
            verificar(resultado,
                      lido.tom_alto == 194U && lido.tom_baixo == 25U && lido.mapa == 0xC711U,
                      "vetor 1: conversao A1 -> AMBTC recupera C711");
            verificar(resultado,
                      ambtc_decodificar_bloco_4x4(&lido, rec_a1) == AMBTC_OK &&
                      memcmp(rec_a1, fig3_rec_esp, 16U) == 0,
                      "vetor 1: 16 pixels reconstruidos conferem com Figura 3(c)");
            fclose(f);
        }
    }

    /* 2. Primeiro pixel baixo (mapa complementar 38EE): 19 C2 71 DC (t0 < t1 valido). */
    {
        const uint8_t esp_v2[4] = {0x19U, 0xC2U, 0x71U, 0xDCU};
        uint8_t lido_bytes[8] = {0U};

        verificar(resultado, ambtc_decodificar_bloco_4x4(&bloco_comp, rec_a0) == AMBTC_OK,
                  "vetor 2: reconstrucao A0 do bloco complementar");

        f = tmpfile();
        verificar(resultado, f != NULL, "vetor 2: tmpfile escrita");
        if (f != NULL) {
            iniciar_escritor(&esc, f);
            verificar(resultado, a1_escrever_bloco(&esc, &bloco_comp, 255U) == A1_OK,
                      "vetor 2: escrever bloco complementar em A1");
            verificar(resultado, finalizar_escritor(&esc) == BITSTREAM_OK,
                      "vetor 2: finalizar escritor");
            rewind(f);
            verificar(resultado,
                      fread(lido_bytes, 1U, sizeof(lido_bytes), f) == 4U &&
                      memcmp(lido_bytes, esp_v2, 4U) == 0,
                      "vetor 2: bytes exatos 19 C2 71 DC");
            fclose(f);
        }

        f = criar_tmpfile_bytes(esp_v2, sizeof(esp_v2));
        verificar(resultado, f != NULL, "vetor 2: tmpfile leitura");
        if (f != NULL) {
            iniciar_leitor(&lei, f);
            verificar(resultado, a1_ler_bloco(&lei, 255U, &lido) == A1_OK,
                      "vetor 2: ler 19 C2 71 DC (t0 < t1 valido)");
            verificar(resultado, finalizar_leitor(&lei, true) == BITSTREAM_OK,
                      "vetor 2: EOF limpo");
            verificar(resultado,
                      lido.tom_alto == 194U && lido.tom_baixo == 25U && lido.mapa == 0x38EEU,
                      "vetor 2: campos AMBTC recuperados com mapa 38EE");
            verificar(resultado,
                      ambtc_decodificar_bloco_4x4(&lido, rec_a1) == AMBTC_OK &&
                      memcmp(rec_a1, rec_a0, 16U) == 0 &&
                      memcmp(rec_a1, fig3_rec_esp, 16U) != 0,
                      "vetor 2: 16 pixels iguais a A0 desse bloco e distintos da Fig 3");
            fclose(f);
        }
    }

    /* 3. Uniforme (A5) -> Nao uniforme (Fig 3): A5 A5 C2 19 71 DC (47 bits + 1 padding). */
    {
        const uint8_t esp_v3[6] = {0xA5U, 0xA5U, 0xC2U, 0x19U, 0x71U, 0xDCU};
        uint8_t lido_bytes[8] = {0U};

        f = tmpfile();
        verificar(resultado, f != NULL, "vetor 3: tmpfile escrita");
        if (f != NULL) {
            iniciar_escritor(&esc, f);
            verificar(resultado,
                      a1_escrever_bloco(&esc, &bloco_unif, 255U) == A1_OK &&
                      a1_escrever_bloco(&esc, &bloco_fig3, 255U) == A1_OK &&
                      esc.bits_escritos == 47U &&
                      finalizar_escritor(&esc) == BITSTREAM_OK &&
                      esc.bits_padding == 1U && esc.bytes_escritos == 6U,
                      "vetor 3: U->N escreve 47 bits + 1 padding = 6 bytes");
            rewind(f);
            verificar(resultado,
                      fread(lido_bytes, 1U, sizeof(lido_bytes), f) == 6U &&
                      memcmp(lido_bytes, esp_v3, 6U) == 0,
                      "vetor 3: bytes exatos A5 A5 C2 19 71 DC");
            fclose(f);
        }

        f = criar_tmpfile_bytes(esp_v3, sizeof(esp_v3));
        verificar(resultado, f != NULL, "vetor 3: tmpfile leitura");
        if (f != NULL) {
            iniciar_leitor(&lei, f);
            verificar(resultado,
                      a1_ler_bloco(&lei, 255U, &lido) == A1_OK &&
                      a1_ler_bloco(&lei, 255U, &lido2) == A1_OK &&
                      finalizar_leitor(&lei, true) == BITSTREAM_OK,
                      "vetor 3: leitura independente U->N");
            verificar(resultado,
                      lido.tom_alto == 165U && lido.tom_baixo == 165U && lido.mapa == 0xFFFFU &&
                      lido2.tom_alto == 194U && lido2.tom_baixo == 25U && lido2.mapa == 0xC711U,
                      "vetor 3: blocos U e N recuperados exatamente");
            fclose(f);
        }
    }

    /* 4. Nao uniforme (Fig 3) -> Uniforme (A5): C2 19 71 DD 4B 4A (bloco U desalinhado). */
    {
        const uint8_t esp_v4[6] = {0xC2U, 0x19U, 0x71U, 0xDDU, 0x4BU, 0x4AU};
        uint8_t lido_bytes[8] = {0U};

        f = tmpfile();
        verificar(resultado, f != NULL, "vetor 4: tmpfile escrita");
        if (f != NULL) {
            iniciar_escritor(&esc, f);
            verificar(resultado,
                      a1_escrever_bloco(&esc, &bloco_fig3, 255U) == A1_OK &&
                      a1_escrever_bloco(&esc, &bloco_unif, 255U) == A1_OK &&
                      esc.bits_escritos == 47U &&
                      finalizar_escritor(&esc) == BITSTREAM_OK &&
                      esc.bits_padding == 1U && esc.bytes_escritos == 6U,
                      "vetor 4: N->U escreve 47 bits + 1 padding = 6 bytes");
            rewind(f);
            verificar(resultado,
                      fread(lido_bytes, 1U, sizeof(lido_bytes), f) == 6U &&
                      memcmp(lido_bytes, esp_v4, 6U) == 0,
                      "vetor 4: bytes exatos C2 19 71 DD 4B 4A");
            fclose(f);
        }

        f = criar_tmpfile_bytes(esp_v4, sizeof(esp_v4));
        verificar(resultado, f != NULL, "vetor 4: tmpfile leitura");
        if (f != NULL) {
            iniciar_leitor(&lei, f);
            verificar(resultado,
                      a1_ler_bloco(&lei, 255U, &lido) == A1_OK &&
                      a1_ler_bloco(&lei, 255U, &lido2) == A1_OK &&
                      finalizar_leitor(&lei, true) == BITSTREAM_OK,
                      "vetor 4: leitura independente N->U cruzando fronteira de byte");
            verificar(resultado,
                      lido.tom_alto == 194U && lido.tom_baixo == 25U && lido.mapa == 0xC711U &&
                      lido2.tom_alto == 165U && lido2.tom_baixo == 165U && lido2.mapa == 0xFFFFU,
                      "vetor 4: segundo bloco lido no meio do byte vale 165");
            fclose(f);
        }
    }

    /* 5. Padding invalido: C2 19 71 DD 4B 4B (bit final de padding = 1). */
    {
        const uint8_t pad_inv[6] = {0xC2U, 0x19U, 0x71U, 0xDDU, 0x4BU, 0x4BU};
        f = criar_tmpfile_bytes(pad_inv, sizeof(pad_inv));
        verificar(resultado, f != NULL, "vetor 5: tmpfile padding invalido");
        if (f != NULL) {
            iniciar_leitor(&lei, f);
            verificar(resultado,
                      a1_ler_bloco(&lei, 255U, &lido) == A1_OK &&
                      a1_ler_bloco(&lei, 255U, &lido2) == A1_OK &&
                      finalizar_leitor(&lei, true) == BITSTREAM_ERR_PADDING,
                      "vetor 5: padding 1 no ultimo bit rejeitado (BITSTREAM_ERR_PADDING)");
            fclose(f);
        }
    }

    /* 6. Forma nao canonica: C2 19 00 00 (t0 != t1 com map15 == 0). */
    {
        const uint8_t nao_canon[4] = {0xC2U, 0x19U, 0x00U, 0x00U};
        f = criar_tmpfile_bytes(nao_canon, sizeof(nao_canon));
        verificar(resultado, f != NULL, "vetor 6: tmpfile nao canonico");
        if (f != NULL) {
            iniciar_leitor(&lei, f);
            verificar(resultado, a1_ler_bloco(&lei, 255U, &lido) == A1_ERR_MAPA_NAO_CANONICO,
                      "vetor 6: C2 19 00 00 rejeitado como nao canonico");
            fclose(f);
        }
    }

    /* 7. Mapa cheio map15 = 0x7FFF: aceito tanto com t0 > t1 quanto com t0 < t1. */
    {
        const uint8_t cheio_gt[4] = {0xC2U, 0x19U, 0xFFU, 0xFEU};
        const uint8_t cheio_lt[4] = {0x19U, 0xC2U, 0xFFU, 0xFEU};
        size_t p;

        f = criar_tmpfile_bytes(cheio_gt, sizeof(cheio_gt));
        verificar(resultado, f != NULL, "vetor 7a: tmpfile map15=7FFF (t0 > t1)");
        if (f != NULL) {
            iniciar_leitor(&lei, f);
            verificar(resultado,
                      a1_ler_bloco(&lei, 255U, &lido) == A1_OK &&
                      finalizar_leitor(&lei, true) == BITSTREAM_OK &&
                      lido.tom_alto == 194U && lido.tom_baixo == 25U && lido.mapa == 0x8000U,
                      "vetor 7a: C2 19 FF FE aceito (mapa AMBTC = 0x8000)");
            ambtc_decodificar_bloco_4x4(&lido, rec_a1);
            {
                bool ok_pix = (rec_a1[0] == 194U);
                for (p = 1U; p < 16U; p++) {
                    if (rec_a1[p] != 25U) {
                        ok_pix = false;
                    }
                }
                verificar(resultado, ok_pix, "vetor 7a: pixel 0 == 194 e pixels 1..15 == 25");
            }
            fclose(f);
        }

        f = criar_tmpfile_bytes(cheio_lt, sizeof(cheio_lt));
        verificar(resultado, f != NULL, "vetor 7b: tmpfile map15=7FFF (t0 < t1)");
        if (f != NULL) {
            iniciar_leitor(&lei, f);
            verificar(resultado,
                      a1_ler_bloco(&lei, 255U, &lido) == A1_OK &&
                      finalizar_leitor(&lei, true) == BITSTREAM_OK &&
                      lido.tom_alto == 194U && lido.tom_baixo == 25U && lido.mapa == 0x7FFFU,
                      "vetor 7b: 19 C2 FF FE aceito (mapa AMBTC = 0x7FFF)");
            ambtc_decodificar_bloco_4x4(&lido, rec_a1);
            {
                bool ok_pix = (rec_a1[0] == 25U);
                for (p = 1U; p < 16U; p++) {
                    if (rec_a1[p] != 194U) {
                        ok_pix = false;
                    }
                }
                verificar(resultado, ok_pix, "vetor 7b: pixel 0 == 25 e pixels 1..15 == 194");
            }
            fclose(f);
        }
    }

    /* 8. Sequencias variadas exercitando todos os desalinhamentos e paddings (0..7 bits). */
    {
        const BlocoAMBTC4x4 seq[11] = {
            {194U,  25U, 0xC711U}, /* 31 bits -> mod 8 = 7 (pad 1) */
            {200U,  40U, 0x38EEU}, /* 62 bits -> mod 8 = 6 (pad 2) */
            { 88U,  88U, 0xFFFFU}, /* 78 bits -> mod 8 = 6 */
            {255U,   0U, 0x8000U}, /* 109 bits -> mod 8 = 5 (pad 3) */
            {255U,   0U, 0x7FFFU}, /* 140 bits -> mod 8 = 4 (pad 4) */
            {  0U,   0U, 0xFFFFU}, /* 156 bits -> mod 8 = 4 */
            {240U,  15U, 0x0001U}, /* 187 bits -> mod 8 = 3 (pad 5) */
            {180U, 179U, 0xAAAAU}, /* 218 bits -> mod 8 = 2 (pad 6) */
            {210U,  10U, 0x5555U}, /* 249 bits -> mod 8 = 1 (pad 7) */
            {120U,  30U, 0xF0F0U}, /* 280 bits -> mod 8 = 0 (pad 0) */
            {255U, 255U, 0xFFFFU}  /* 296 bits -> mod 8 = 0 (pad 0) */
        };
        size_t qtd;

        for (qtd = 1U; qtd <= 11U; qtd++) {
            uint64_t bits_esp = 0U;
            size_t j;

            f = tmpfile();
            verificar(resultado, f != NULL, "vetor 8: tmpfile sequencia");
            if (f != NULL) {
                iniciar_escritor(&esc, f);
                for (j = 0U; j < qtd; j++) {
                    verificar(resultado, a1_escrever_bloco(&esc, &seq[j], 255U) == A1_OK,
                              "vetor 8: escrever bloco na sequencia");
                    bits_esp += (seq[j].tom_alto == seq[j].tom_baixo) ? 16U : 31U;
                }
                verificar(resultado,
                          esc.bits_escritos == bits_esp &&
                          finalizar_escritor(&esc) == BITSTREAM_OK &&
                          esc.bytes_escritos == (bits_esp + 7U) / 8U,
                          "vetor 8: contagem de bits e bytes sem padding intermediario");

                rewind(f);
                iniciar_leitor(&lei, f);
                for (j = 0U; j < qtd; j++) {
                    uint8_t pix_orig[16];
                    uint8_t pix_rec[16];

                    verificar(resultado,
                              a1_ler_bloco(&lei, 255U, &lido) == A1_OK &&
                              ambtc_decodificar_bloco_4x4(&seq[j], pix_orig) == AMBTC_OK &&
                              ambtc_decodificar_bloco_4x4(&lido, pix_rec) == AMBTC_OK &&
                              memcmp(pix_orig, pix_rec, 16U) == 0,
                              "vetor 8: cada bloco da sequencia reconstroi pixels identicos");
                }
                verificar(resultado, finalizar_leitor(&lei, true) == BITSTREAM_OK,
                          "vetor 8: padding final e EOF conferem");
                fclose(f);
            }
        }
    }
}

static void testar_caso_binario_invalido_a1(ResultadoTestes *resultado,
                                            const char *descricao,
                                            const uint8_t *dados,
                                            size_t tamanho,
                                            A1Erro erro_esperado) {
    const char *bin_inv = "build/a1_test_invalido.bin";
    const char *pgm_dest = "build/a1_test_invalido_out.pgm";
    FILE *f;
    ImagemPGM img = {0};
    unsigned int versao = 99U;
    A1Erro obtido;

    f = criar_tmpfile_bytes(dados, tamanho);
    verificar(resultado, f != NULL, "invalido A1: criar tmpfile");
    if (f != NULL) {
        obtido = a1_decodificar_imagem_auto(f, &img, &versao);
        verificar(resultado, obtido == erro_esperado && img.pixels == NULL && versao == 0U,
                  descricao);
        pgm_liberar(&img);
        fclose(f);
    }

    verificar(resultado, gravar_bytes(bin_inv, dados, tamanho), "invalido A1: gravar binario");
    remove(pgm_dest);
    verificar(resultado,
              executar_cli("./decoder build/a1_test_invalido.bin build/a1_test_invalido_out.pgm 2>/dev/null") != 0 &&
              !arquivo_existe(pgm_dest),
              "invalido A1: CLI decoder rejeita e nao cria saida");
    remove(bin_inv);
    remove(pgm_dest);
}

static void testar_imagem_sintetica_128_e_erros(ResultadoTestes *resultado) {
    const uint8_t fig3_orig[16] = {
        121U, 114U,  56U,  47U,
         37U, 200U, 247U, 255U,
         16U,   0U,  12U, 169U,
         43U,   5U,   7U, 251U
    };
    const uint8_t p0_baixo_orig[16] = {
         25U,  25U, 194U, 194U,
        194U,  25U,  25U,  25U,
        194U, 194U, 194U,  25U,
        194U, 194U, 194U,  25U
    };
    const uint8_t um_pixel_p0[16] = {
        210U,  30U,  30U,  30U,
         30U,  30U,  30U,  30U,
         30U,  30U,  30U,  30U,
         30U,  30U,  30U,  30U
    };
    const uint8_t um_pixel_p0_baixo[16] = {
         15U, 225U, 225U, 225U,
        225U, 225U, 225U, 225U,
        225U, 225U, 225U, 225U,
        225U, 225U, 225U, 225U
    };
    const uint8_t xadrez[16] = {
        180U,  40U, 180U,  40U,
         40U, 180U,  40U, 180U,
        180U,  40U, 180U,  40U,
         40U, 180U,  40U, 180U
    };
    const char *pgm_in = "build/a1_test_128_in.pgm";
    const char *bin_a0 = "build/a1_test_128_a0.bin";
    const char *bin_a0_exp = "build/a1_test_128_a0_exp.bin";
    const char *bin_a1 = "build/a1_test_128_a1.bin";
    const char *rec_a0_pgm = "build/a1_test_128_rec_a0.pgm";
    const char *rec_a1_pgm = "build/a1_test_128_rec_a1.pgm";
    const char *rec_a1_p2 = "build/a1_test_128_rec_a1_p2.pgm";
    ImagemPGM orig = {0};
    ImagemPGM rec_a0 = {0};
    ImagemPGM rec_a1 = {0};
    ImagemPGM rec_p2 = {0};
    uint8_t *bytes_a0 = NULL;
    uint8_t *bytes_a1 = NULL;
    size_t tam_a0 = 0U;
    size_t tam_a1 = 0U;
    size_t n_unif = 0U;
    size_t n_dois_tons = 0U;
    size_t bits_teoricos;
    size_t tam_a1_esperado;
    size_t by;
    size_t bx;

    orig.largura = 128U;
    orig.altura = 128U;
    orig.maxval = 255U;
    orig.pixels = malloc(128U * 128U);
    verificar(resultado, orig.pixels != NULL, "128x128 A1: alocar imagem sintetica");
    if (orig.pixels == NULL) {
        return;
    }

    /* Compoe 1024 blocos variados (uniformes, p0 alto, p0 baixo, map15=7FFF, xadrez). */
    for (by = 0U; by < 32U; by++) {
        for (bx = 0U; bx < 32U; bx++) {
            size_t idx = by * 32U + bx;
            uint8_t bloco_unif[16];

            if (idx == 0U) {
                colocar_bloco_na_imagem(&orig, by * 4U, bx * 4U, fig3_orig);
                n_dois_tons++;
            } else if (idx == 1U) {
                colocar_bloco_na_imagem(&orig, by * 4U, bx * 4U, p0_baixo_orig);
                n_dois_tons++;
            } else if (idx == 2U) {
                colocar_bloco_na_imagem(&orig, by * 4U, bx * 4U, um_pixel_p0);
                n_dois_tons++;
            } else if (idx == 3U) {
                colocar_bloco_na_imagem(&orig, by * 4U, bx * 4U, um_pixel_p0_baixo);
                n_dois_tons++;
            } else if (idx == 4U) {
                /* Garante 345 blocos de dois tons (345 % 8 == 1 -> 1 bit de padding final). */
                colocar_bloco_na_imagem(&orig, by * 4U, bx * 4U, xadrez);
                n_dois_tons++;
            } else if (idx % 3U == 0U) {
                if ((idx % 2U) == 0U) {
                    colocar_bloco_na_imagem(&orig, by * 4U, bx * 4U, xadrez);
                } else {
                    colocar_bloco_na_imagem(&orig, by * 4U, bx * 4U, p0_baixo_orig);
                }
                n_dois_tons++;
            } else {
                memset(bloco_unif, (int)((idx * 7U) % 256U), sizeof(bloco_unif));
                colocar_bloco_na_imagem(&orig, by * 4U, bx * 4U, bloco_unif);
                n_unif++;
            }
        }
    }

    bits_teoricos = n_unif * 16U + n_dois_tons * 31U;
    tam_a1_esperado = 2U + (bits_teoricos + 7U) / 8U;
    verificar(resultado, (bits_teoricos % 8U) != 0U,
              "128x128 A1: imagem sintetica exercita padding final nao nulo");

    verificar(resultado, pgm_escrever(pgm_in, &orig, PGM_FORMATO_P5) == PGM_OK,
              "128x128 A1: gravar PGM sintetico");

    /* 1. Encoder A0 padrao, A0 explicito e A1. */
    verificar(resultado,
              executar_cli("./encoder build/a1_test_128_in.pgm build/a1_test_128_a0.bin") == 0,
              "128x128 A1: CLI encoder padrao (A0)");
    verificar(resultado,
              executar_cli("./encoder build/a1_test_128_in.pgm build/a1_test_128_a0_exp.bin --formato a0") == 0,
              "128x128 A1: CLI encoder --formato a0");
    verificar(resultado,
              executar_cli("./encoder build/a1_test_128_in.pgm build/a1_test_128_a1.bin --formato a1") == 0,
              "128x128 A1: CLI encoder --formato a1");

    verificar(resultado, ler_arquivo_completo(bin_a0, &bytes_a0, &tam_a0),
              "128x128 A1: ler binario A0");
    verificar(resultado, ler_arquivo_completo(bin_a1, &bytes_a1, &tam_a1),
              "128x128 A1: ler binario A1");

    if (bytes_a0 != NULL && bytes_a1 != NULL) {
        verificar(resultado, tam_a0 == 4098U && bytes_a0[0] == 0xABU && bytes_a0[1] == 0x20U,
                  "128x128 A1: A0 preserva cabecalho AB 20 e 4098 bytes");
        verificar(resultado, comparar_arquivo_bytes(bin_a0_exp, bytes_a0, tam_a0),
                  "128x128 A1: --formato a0 identico ao padrao");
        verificar(resultado,
                  tam_a1 == tam_a1_esperado &&
                  bytes_a1[0] == 0xABU && bytes_a1[1] == 0x40U &&
                  tam_a1 < tam_a0,
                  "128x128 A1: cabecalho AB 40 e tamanho exato igual a formula teorica");
    }

    /* 2. Mesmo decoder sem flag externa para A0 e A1 (e tambem --p2). */
    verificar(resultado,
              executar_cli("./decoder build/a1_test_128_a0.bin build/a1_test_128_rec_a0.pgm") == 0,
              "128x128 A1: mesmo CLI decoder le A0 sem flag");
    verificar(resultado,
              executar_cli("./decoder build/a1_test_128_a1.bin build/a1_test_128_rec_a1.pgm") == 0,
              "128x128 A1: mesmo CLI decoder le A1 sem flag");
    verificar(resultado,
              executar_cli("./decoder build/a1_test_128_a1.bin build/a1_test_128_rec_a1_p2.pgm --p2") == 0,
              "128x128 A1: CLI decoder le A1 e grava P2 com --p2");

    /* Confere deteccao da versao via API a1_decodificar_imagem_auto. */
    {
        FILE *fa0 = fopen(bin_a0, "rb");
        FILE *fa1 = fopen(bin_a1, "rb");
        ImagemPGM ia0 = {0};
        ImagemPGM ia1 = {0};
        unsigned int va0 = 0U;
        unsigned int va1 = 0U;

        if (fa0 != NULL && fa1 != NULL) {
            verificar(resultado,
                      a1_decodificar_imagem_auto(fa0, &ia0, &va0) == A1_OK && va0 == A0_VERSAO,
                      "128x128 A1: API auto detecta versao 1 em arquivo A0");
            verificar(resultado,
                      a1_decodificar_imagem_auto(fa1, &ia1, &va1) == A1_OK && va1 == A1_VERSAO,
                      "128x128 A1: API auto detecta versao 2 em arquivo A1");
            pgm_liberar(&ia0);
            pgm_liberar(&ia1);
        }
        if (fa0 != NULL) {
            fclose(fa0);
        }
        if (fa1 != NULL) {
            fclose(fa1);
        }
    }

    /* 3. Comparacao de propriedades e TODOS os 16.384 pixels (A0 vs A1 e P5 vs P2). */
    verificar(resultado, pgm_ler(rec_a0_pgm, &rec_a0) == PGM_OK, "128x128 A1: ler PGM rec A0");
    verificar(resultado, pgm_ler(rec_a1_pgm, &rec_a1) == PGM_OK, "128x128 A1: ler PGM rec A1");
    verificar(resultado, pgm_ler(rec_a1_p2, &rec_p2) == PGM_OK, "128x128 A1: ler PGM rec A1 P2");

    if (rec_a0.pixels != NULL && rec_a1.pixels != NULL && rec_p2.pixels != NULL) {
        size_t p;
        size_t diferencas = 0U;

        verificar(resultado,
                  rec_a0.largura == 128U && rec_a0.altura == 128U && rec_a0.maxval == 255U &&
                  rec_a1.largura == 128U && rec_a1.altura == 128U && rec_a1.maxval == 255U &&
                  rec_p2.largura == 128U && rec_p2.altura == 128U && rec_p2.maxval == 255U,
                  "128x128 A1: dimensoes e maxval identicos entre A0, A1 P5 e A1 P2");

        for (p = 0U; p < 128U * 128U; p++) {
            if (rec_a0.pixels[p] != rec_a1.pixels[p] || rec_a0.pixels[p] != rec_p2.pixels[p]) {
                diferencas++;
            }
        }
        verificar(resultado, diferencas == 0U,
                  "128x128 A1: zero diferencas em todos os 16.384 pixels (A0 == A1 == A1 P2)");
    }

    /* 4. Mutacoes de erro sobre o binario A1 valido de 128x128. */
    if (bytes_a1 != NULL && tam_a1 == tam_a1_esperado) {
        uint8_t *mut = malloc(tam_a1 + 4U);
        verificar(resultado, mut != NULL, "erros A1: alocar buffer de mutacao");
        if (mut != NULL) {
            /* Assinatura invalida. */
            memcpy(mut, bytes_a1, tam_a1);
            mut[0] = 0xACU;
            testar_caso_binario_invalido_a1(resultado, "erro A1: assinatura AC",
                                            mut, tam_a1, A1_ERR_ASSINATURA);

            /* Versoes desconhecidas (0, 3, 7). */
            memcpy(mut, bytes_a1, tam_a1);
            mut[1] = 0x00U;
            testar_caso_binario_invalido_a1(resultado, "erro A1: versao 0 (AB 00)",
                                            mut, tam_a1, A1_ERR_VERSAO);
            mut[1] = 0x60U;
            testar_caso_binario_invalido_a1(resultado, "erro A1: versao 3 (AB 60)",
                                            mut, tam_a1, A1_ERR_VERSAO);
            mut[1] = 0xE0U;
            testar_caso_binario_invalido_a1(resultado, "erro A1: versao 7 (AB E0)",
                                            mut, tam_a1, A1_ERR_VERSAO);

            /* Codigo de bloco reservado (AB 42 e AB 46). */
            memcpy(mut, bytes_a1, tam_a1);
            mut[1] = 0x42U;
            testar_caso_binario_invalido_a1(resultado, "erro A1: bloco reservado AB 42",
                                            mut, tam_a1, A1_ERR_BLOCO_NAO_SUPORTADO);
            mut[1] = 0x46U;
            testar_caso_binario_invalido_a1(resultado, "erro A1: bloco reservado AB 46",
                                            mut, tam_a1, A1_ERR_BLOCO_NAO_SUPORTADO);

            /* Cabecalho com maxval invalido (AB 41 00 e AB 41 FF). */
            mut[0] = 0xABU;
            mut[1] = 0x41U;
            mut[2] = 0x00U;
            memcpy(mut + 3U, bytes_a1 + 2U, tam_a1 - 2U);
            testar_caso_binario_invalido_a1(resultado, "erro A1: maxval zero (AB 41 00)",
                                            mut, tam_a1 + 1U, A1_ERR_MAXVAL);
            mut[2] = 0xFFU;
            testar_caso_binario_invalido_a1(resultado, "erro A1: maxval 255 explicito (AB 41 FF)",
                                            mut, tam_a1 + 1U, A1_ERR_MAXVAL);

            /* Tom maior que maxval (AB 41 B4 com bloco 0 contendo C2 = 194 > 180). */
            mut[2] = 0xB4U;
            testar_caso_binario_invalido_a1(resultado, "erro A1: tom 194 > maxval 180",
                                            mut, tam_a1 + 1U, A1_ERR_TOM_FORA_FAIXA);

            /* Cabecalho truncado (vazio, AB, AB 41). */
            testar_caso_binario_invalido_a1(resultado, "erro A1: arquivo vazio",
                                            bytes_a1, 0U, A1_ERR_CABECALHO_TRUNCADO);
            testar_caso_binario_invalido_a1(resultado, "erro A1: somente AB",
                                            bytes_a1, 1U, A1_ERR_CABECALHO_TRUNCADO);
            mut[0] = 0xABU;
            mut[1] = 0x41U;
            testar_caso_binario_invalido_a1(resultado, "erro A1: AB 41 sem byte de maxval",
                                            mut, 2U, A1_ERR_CABECALHO_TRUNCADO);

            /* Payload truncado (no 1o bloco e no ultimo byte). */
            testar_caso_binario_invalido_a1(resultado, "erro A1: payload truncado no bloco 0",
                                            bytes_a1, 4U, A1_ERR_PAYLOAD_TRUNCADO);
            testar_caso_binario_invalido_a1(resultado, "erro A1: payload truncado no ultimo byte",
                                            bytes_a1, tam_a1 - 1U, A1_ERR_PAYLOAD_TRUNCADO);

            /* Forma nao canonica no bloco 0 (C2 19 com map15 = 0). */
            memcpy(mut, bytes_a1, tam_a1);
            mut[2] = 0xC2U;
            mut[3] = 0x19U;
            mut[4] = 0x00U;
            mut[5] = (uint8_t)(mut[5] & 0x01U);
            testar_caso_binario_invalido_a1(resultado, "erro A1: bloco 0 nao canonico (map15=0)",
                                            mut, tam_a1, A1_ERR_MAPA_NAO_CANONICO);

            /* Padding final invalido (ultimo bit de padding alterado de 0 para 1). */
            memcpy(mut, bytes_a1, tam_a1);
            mut[tam_a1 - 1U] = (uint8_t)(mut[tam_a1 - 1U] | 0x01U);
            testar_caso_binario_invalido_a1(resultado, "erro A1: padding final != 0",
                                            mut, tam_a1, A1_ERR_PADDING);

            /* Byte extra apos o fim do fluxo (0x00 e LF). */
            memcpy(mut, bytes_a1, tam_a1);
            mut[tam_a1] = 0x00U;
            testar_caso_binario_invalido_a1(resultado, "erro A1: byte extra 0x00",
                                            mut, tam_a1 + 1U, A1_ERR_BYTES_EXTRAS);
            mut[tam_a1] = '\n';
            testar_caso_binario_invalido_a1(resultado, "erro A1: byte extra LF",
                                            mut, tam_a1 + 1U, A1_ERR_BYTES_EXTRAS);

            free(mut);
        }
    }

    pgm_liberar(&orig);
    pgm_liberar(&rec_a0);
    pgm_liberar(&rec_a1);
    pgm_liberar(&rec_p2);
    free(bytes_a0);
    free(bytes_a1);
    remove(pgm_in);
    remove(bin_a0);
    remove(bin_a0_exp);
    remove(bin_a1);
    remove(rec_a0_pgm);
    remove(rec_a1_pgm);
    remove(rec_a1_p2);
}

static void testar_maxval_customizado_io_e_protecao_a1(ResultadoTestes *resultado) {
    const char *pgm_180 = "build/a1_test_max180.pgm";
    const char *bin_a0 = "build/a1_test_max180_a0.bin";
    const char *bin_a1 = "build/a1_test_max180_a1.bin";
    const char *rec_a0 = "build/a1_test_max180_rec_a0.pgm";
    const char *rec_a1 = "build/a1_test_max180_rec_a1.pgm";
    const char *dest_prot = "build/a1_test_prot_dest.bin";
    const uint8_t sentinela[] = "SENTINELA_A1_INTACTA";
    size_t tam_sent = sizeof(sentinela) - 1U;
    const uint8_t bloco_baixo_180[16] = {
         20U,  20U, 180U, 180U,
        180U,  20U,  20U,  20U,
        180U, 180U, 180U,  20U,
        180U, 180U, 180U,  20U
    };
    ImagemPGM orig = {0};
    ImagemPGM ia0 = {0};
    ImagemPGM ia1 = {0};
    uint8_t *bytes_a1 = NULL;
    size_t tam_a1 = 0U;

    orig.largura = 128U;
    orig.altura = 128U;
    orig.maxval = 180U;
    orig.pixels = malloc(128U * 128U);
    verificar(resultado, orig.pixels != NULL, "maxval 180 A1: alocar");
    if (orig.pixels == NULL) {
        return;
    }

    /* 1 bloco de dois tons (31 bits, p0 baixo -> t0=20 < t1=180) + 1023 uniformes (16 bits). */
    memset(orig.pixels, 90, 128U * 128U);
    colocar_bloco_na_imagem(&orig, 0U, 0U, bloco_baixo_180);

    verificar(resultado, pgm_escrever(pgm_180, &orig, PGM_FORMATO_P5) == PGM_OK,
              "maxval 180 A1: gravar PGM");
    verificar(resultado,
              executar_cli("./encoder build/a1_test_max180.pgm build/a1_test_max180_a0.bin") == 0 &&
              executar_cli("./encoder build/a1_test_max180.pgm build/a1_test_max180_a1.bin --formato a1") == 0,
              "maxval 180 A1: codificar A0 e A1");

    /* Tamanho esperado: 3 (cabecalho AB 41 B4) + ceil((1023*16 + 31)/8) = 3 + 2050 = 2053 B. */
    verificar(resultado,
              ler_arquivo_completo(bin_a1, &bytes_a1, &tam_a1) &&
              tam_a1 == 2053U &&
              bytes_a1[0] == 0xABU && bytes_a1[1] == 0x41U && bytes_a1[2] == 0xB4U,
              "maxval 180 A1: cabecalho AB 41 B4 e tamanho exato 2053 bytes");
    free(bytes_a1);

    verificar(resultado,
              executar_cli("./decoder build/a1_test_max180_a0.bin build/a1_test_max180_rec_a0.pgm") == 0 &&
              executar_cli("./decoder build/a1_test_max180_a1.bin build/a1_test_max180_rec_a1.pgm") == 0 &&
              pgm_ler(rec_a0, &ia0) == PGM_OK &&
              pgm_ler(rec_a1, &ia1) == PGM_OK,
              "maxval 180 A1: decodificar A0 e A1");
    if (ia0.pixels != NULL && ia1.pixels != NULL) {
        verificar(resultado,
                  ia0.largura == 128U && ia0.altura == 128U &&
                  ia1.largura == 128U && ia1.altura == 128U &&
                  ia0.maxval == 180U && ia1.maxval == 180U &&
                  memcmp(ia0.pixels, ia1.pixels, 128U * 128U) == 0 &&
                  memcmp(ia1.pixels, orig.pixels, 128U * 128U) == 0,
                  "maxval 180 A1: preservado e reconstrucao identica a A0 e ao original");
    }
    pgm_liberar(&ia0);
    pgm_liberar(&ia1);

    /* Falhas reproduziveis de E/S na API A1. */
    {
        FILE *rb = fopen(pgm_180, "rb");
        FILE *wb = fopen("build/a1_test_io_wb.tmp", "wb");
        ImagemPGM tmp_img = {0};

        verificar(resultado, rb != NULL && wb != NULL,
                  "IO A1: preparar arquivos somente para leitura e somente para escrita");
        if (rb != NULL) {
            verificar(resultado, a1_codificar_imagem(&orig, rb) == A1_ERR_IO,
                      "IO A1: a1_codificar_imagem detecta erro em FILE rb");
            fclose(rb);
        }
        if (wb != NULL) {
            verificar(resultado, a1_decodificar_imagem_auto(wb, &tmp_img, NULL) == A1_ERR_IO,
                      "IO A1: a1_decodificar_imagem_auto detecta erro em FILE wb");
            pgm_liberar(&tmp_img);
            fclose(wb);
            remove("build/a1_test_io_wb.tmp");
        }
    }

    /* Argumentos invalidos e protecao de arquivos na CLI --formato a1. */
    verificar(resultado,
              executar_cli("./encoder build/a1_test_max180.pgm build/a1_test_arg.bin --formato 2>/dev/null") != 0,
              "CLI A1: rejeita --formato sem valor");
    verificar(resultado,
              executar_cli("./encoder build/a1_test_max180.pgm build/a1_test_arg.bin --formato a2 2>/dev/null") != 0,
              "CLI A1: rejeita formato desconhecido a2");
    verificar(resultado,
              executar_cli("./encoder build/a1_test_max180.pgm build/a1_test_arg.bin --invalido a1 2>/dev/null") != 0,
              "CLI A1: rejeita opcao desconhecida");
    verificar(resultado,
              executar_cli("./encoder build/a1_test_max180.pgm build/a1_test_max180.pgm --formato a1 2>/dev/null") != 0,
              "CLI A1: rejeita entrada == saida");
    verificar(resultado,
              executar_cli("./encoder build/a1_test_max180.pgm build/./a1_test_max180.pgm --formato a1 2>/dev/null") != 0,
              "CLI A1: rejeita alias ./ da entrada");

    verificar(resultado, gravar_bytes(dest_prot, sentinela, tam_sent),
              "CLI A1: criar destino preexistente");
    verificar(resultado,
              executar_cli("./encoder build/a1_test_max180.pgm build/a1_test_prot_dest.bin --formato a1 2>/dev/null") != 0 &&
              comparar_arquivo_bytes(dest_prot, sentinela, tam_sent),
              "CLI A1: recusa destino preexistente e mantem conteudo intacto");

    /* Mensagens de erro nao vazias para todos os codigos A1Erro. */
    {
        size_t i;
        for (i = 0U; i <= (size_t)A1_ERR_MEMORIA + 1U; i++) {
            verificar(resultado, strlen(a1_mensagem_erro((A1Erro)i)) > 0U,
                      "a1_mensagem_erro retorna texto nao vazio");
        }
    }

    pgm_liberar(&orig);
    remove(pgm_180);
    remove(bin_a0);
    remove(bin_a1);
    remove(rec_a0);
    remove(rec_a1);
    remove(dest_prot);
    remove("build/a1_test_arg.bin");
}

static void testar_origem_a0_nao_canonica(ResultadoTestes *resultado) {
    const BlocoAMBTC4x4 invalido = {165U, 165U, 0x0000U};
    BlocoA1 convertido = {12U, 34U, 1U};
    EscritorBits escritor;
    FILE *arquivo = tmpfile();

    verificar(resultado,
              a1_converter_de_ambtc(&invalido, 255U, &convertido) == A1_ERR_MAPA_NAO_CANONICO &&
              convertido.tom_inicial == 12U && convertido.tom_secundario == 34U &&
              convertido.mapa_15 == 1U,
              "A1 recusa bloco A0 uniforme nao canonico sem alterar a saida");
    verificar(resultado, arquivo != NULL, "preparar arquivo para rejeicao antes da escrita");
    if (arquivo != NULL) {
        verificar(resultado, iniciar_escritor(&escritor, arquivo) == BITSTREAM_OK &&
                  a1_escrever_bloco(&escritor, &invalido, 255U) == A1_ERR_MAPA_NAO_CANONICO &&
                  escritor.bits_escritos == 0U && escritor.bytes_escritos == 0U,
                  "A1 nao grava tons se o bloco A0 de origem for invalido");
        fclose(arquivo);
    }
}

static void testar_erros_a0_no_despacho(ResultadoTestes *resultado) {
    const uint8_t cab_a0[] = {0xABU, 0x20U};
    const uint8_t maxval_ausente[] = {0xABU, 0x21U};
    const uint8_t tons_invertidos[] = {0xABU, 0x20U, 0x19U, 0xC2U, 0xC7U, 0x11U};
    const uint8_t uniforme_nao_canonico[] = {0xABU, 0x20U, 5U, 5U, 0U, 0U};
    const uint8_t bloco_truncado[] = {0xABU, 0x20U, 0xC2U, 0x19U, 0xC7U};
    FILE *arquivo = criar_tmpfile_bytes(cab_a0, sizeof(cab_a0));
    ImagemPGM imagem = {7U, 9U, 180U, NULL};

    verificar(resultado, arquivo != NULL, "API estrita A1: preparar cabecalho A0");
    if (arquivo != NULL) {
        verificar(resultado,
                  a1_decodificar_imagem(arquivo, &imagem) == A1_ERR_VERSAO &&
                  imagem.largura == 7U && imagem.altura == 9U &&
                  imagem.maxval == 180U && imagem.pixels == NULL,
                  "API estrita A1: recusa A0 e preserva a estrutura de saida");
        pgm_liberar(&imagem);
        fclose(arquivo);
    }

    testar_caso_binario_invalido_a1(resultado, "despacho A0: maxval ausente",
                                  maxval_ausente, sizeof(maxval_ausente), A1_ERR_CABECALHO_TRUNCADO);
    testar_caso_binario_invalido_a1(resultado, "despacho A0: tons invertidos",
                                  tons_invertidos, sizeof(tons_invertidos), A1_ERR_ORDEM_TONS);
    testar_caso_binario_invalido_a1(resultado, "despacho A0: bloco uniforme nao canonico",
                                  uniforme_nao_canonico, sizeof(uniforme_nao_canonico), A1_ERR_MAPA_NAO_CANONICO);
    testar_caso_binario_invalido_a1(resultado, "despacho A0: mapa incompleto",
                                  bloco_truncado, sizeof(bloco_truncado), A1_ERR_PAYLOAD_TRUNCADO);
}

int main(void) {
    ResultadoTestes resultado = {0UL, 0UL};

    testar_origem_a0_nao_canonica(&resultado);
    testar_erros_a0_no_despacho(&resultado);
    testar_cabecalhos_a1_e_despacho(&resultado);
    testar_vetores_unitarios_payload(&resultado);
    testar_imagem_sintetica_128_e_erros(&resultado);
    testar_maxval_customizado_io_e_protecao_a1(&resultado);

    printf("TESTE;MODULO=A1;VERIFICACOES=%lu;FALHAS=%lu\n",
           resultado.verificacoes,
           resultado.falhas);

    return resultado.falhas != 0UL ? 1 : 0;
}
