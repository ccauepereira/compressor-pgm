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

static bool conferir_bloco_na_imagem(const ImagemPGM *imagem,
                                     size_t origem_y,
                                     size_t origem_x,
                                     const uint8_t esperado[16]) {
    size_t l;
    size_t c;

    for (l = 0U; l < 4U; l++) {
        for (c = 0U; c < 4U; c++) {
            if (imagem->pixels[(origem_y + l) * imagem->largura + (origem_x + c)] !=
                esperado[l * 4U + c]) {
                return false;
            }
        }
    }
    return true;
}

static int executar_cli(const char *comando) {
    return system(comando);
}

/* Monta o vetor binario 128x128 padrao (4.098 bytes): AB 20 + fig3 + 1023 zeros. */
static uint8_t *criar_vetor_128_figura3(size_t *tamanho_saida) {
    const size_t tamanho = 2U + 1024U * 4U;
    uint8_t *buf = malloc(tamanho);
    size_t bloco;

    if (buf == NULL) {
        return NULL;
    }

    buf[0] = 0xABU;
    buf[1] = 0x20U;
    buf[2] = 0xC2U;
    buf[3] = 0x19U;
    buf[4] = 0xC7U;
    buf[5] = 0x11U;

    for (bloco = 1U; bloco < 1024U; bloco++) {
        size_t pos = 2U + bloco * 4U;
        buf[pos] = 0x00U;
        buf[pos + 1U] = 0x00U;
        buf[pos + 2U] = 0xFFU;
        buf[pos + 3U] = 0xFFU;
    }

    *tamanho_saida = tamanho;
    return buf;
}

static void testar_figura3_e_cabecalhos(ResultadoTestes *resultado) {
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
    const uint8_t payload_esp[4] = {0xC2U, 0x19U, 0xC7U, 0x11U};
    BlocoAMBTC4x4 bloco = {0U, 0U, 0U};
    BlocoAMBTC4x4 lido = {0U, 0U, 0U};
    uint8_t rec[16];
    FILE *f;
    EscritorBits esc;
    LeitorBits lei;

    /* 1. Contagens de blocos incluindo 1024x1024 = 65.536 (> UINT16_MAX). */
    verificar(resultado, a0_quantidade_blocos(128U) == 1024U, "blocos 128x128 == 1024");
    verificar(resultado, a0_quantidade_blocos(256U) == 4096U, "blocos 256x256 == 4096");
    verificar(resultado, a0_quantidade_blocos(512U) == 16384U, "blocos 512x512 == 16384");
    verificar(resultado, a0_quantidade_blocos(1024U) == 65536U, "blocos 1024x1024 == 65536");
    verificar(resultado, a0_quantidade_blocos(4U) == 0U, "blocos 4x4 fora do padrao");
    verificar(resultado, a0_quantidade_blocos(0U) == 0U, "blocos 0 fora do padrao");

    /* 2. Payload da Figura 3 isolado: C2 19 C7 11. */
    verificar(resultado, ambtc_codificar_bloco_4x4(fig3_orig, &bloco) == AMBTC_OK,
              "Fig3: codificar bloco");
    verificar(resultado, bloco.tom_alto == 194U && bloco.tom_baixo == 25U && bloco.mapa == 0xC711U,
              "Fig3: tons 194/25 e mapa 0xC711");

    f = tmpfile();
    verificar(resultado, f != NULL, "Fig3: tmpfile escrita");
    if (f != NULL) {
        uint8_t bytes[4] = {0U};
        verificar(resultado, iniciar_escritor(&esc, f) == BITSTREAM_OK, "Fig3: iniciar escritor");
        verificar(resultado, a0_escrever_bloco(&esc, &bloco, 255U) == A0_OK, "Fig3: escrever bloco");
        verificar(resultado, finalizar_escritor(&esc) == BITSTREAM_OK, "Fig3: finalizar escritor");
        rewind(f);
        verificar(resultado, fread(bytes, 1U, 4U, f) == 4U && memcmp(bytes, payload_esp, 4U) == 0,
                  "Fig3: payload exato C2 19 C7 11");
        fclose(f);
    }

    /* Leitura independente do vetor C2 19 C7 11 sem passar pelo encoder. */
    f = criar_tmpfile_bytes(payload_esp, sizeof(payload_esp));
    verificar(resultado, f != NULL, "Fig3: tmpfile leitura");
    if (f != NULL) {
        verificar(resultado, iniciar_leitor(&lei, f) == BITSTREAM_OK, "Fig3: iniciar leitor");
        verificar(resultado, a0_ler_bloco(&lei, 255U, &lido) == A0_OK, "Fig3: ler bloco C2 19 C7 11");
        verificar(resultado, lido.tom_alto == 194U && lido.tom_baixo == 25U && lido.mapa == 0xC711U,
                  "Fig3: campos lidos conferem");
        verificar(resultado, finalizar_leitor(&lei, true) == BITSTREAM_OK, "Fig3: EOF limpo");
        verificar(resultado,
                  ambtc_decodificar_bloco_4x4(&lido, rec) == AMBTC_OK &&
                  memcmp(rec, fig3_rec_esp, 16U) == 0,
                  "Fig3: reconstrucao independente dos 16 pixels");
        fclose(f);
    }

    /* 3. Vetores exatos de cabecalho A0. */
    {
        const struct {
            size_t lado;
            unsigned int maxval;
            bool explicito;
            uint8_t bytes[3];
            size_t tam;
        } casos[6] = {
            {128U,  255U, false, {0xABU, 0x20U, 0x00U}, 2U},
            {256U,  255U, false, {0xABU, 0x28U, 0x00U}, 2U},
            {512U,  255U, false, {0xABU, 0x30U, 0x00U}, 2U},
            {1024U, 255U, false, {0xABU, 0x38U, 0x00U}, 2U},
            {512U,  180U, true,  {0xABU, 0x31U, 0xB4U}, 3U},
            {128U,  180U, true,  {0xABU, 0x21U, 0xB4U}, 3U}
        };
        size_t i;

        for (i = 0U; i < 6U; i++) {
            CabecalhoA0 cab_in = {casos[i].lado, 4U, casos[i].maxval, casos[i].explicito};
            CabecalhoA0 cab_out = {0U, 0U, 0U, false};
            uint8_t lido_bytes[4] = {0U};

            f = tmpfile();
            verificar(resultado, f != NULL, "cabecalho: tmpfile");
            if (f != NULL) {
                iniciar_escritor(&esc, f);
                verificar(resultado, a0_escrever_cabecalho(&esc, &cab_in) == A0_OK,
                          "cabecalho: escrever valido");
                verificar(resultado, finalizar_escritor(&esc) == BITSTREAM_OK,
                          "cabecalho: finalizar escritor");
                rewind(f);
                verificar(resultado,
                          fread(lido_bytes, 1U, 4U, f) == casos[i].tam &&
                          memcmp(lido_bytes, casos[i].bytes, casos[i].tam) == 0,
                          "cabecalho: bytes exatos conferem com o contrato");
                rewind(f);
                iniciar_leitor(&lei, f);
                verificar(resultado,
                          a0_ler_cabecalho(&lei, &cab_out) == A0_OK &&
                          cab_out.lado_imagem == casos[i].lado &&
                          cab_out.lado_bloco == 4U &&
                          cab_out.maxval == casos[i].maxval &&
                          cab_out.maxval_explicito == casos[i].explicito &&
                          finalizar_leitor(&lei, true) == BITSTREAM_OK,
                          "cabecalho: leitura e campos conferem");
                fclose(f);
            }
        }
    }
}

static void testar_arquivo_completo_128(ResultadoTestes *resultado) {
    const uint8_t fig3_orig[16] = {
        121U, 114U,  56U,  47U,
         37U, 200U, 247U, 255U,
         16U,   0U,  12U, 169U,
         43U,   5U,   7U, 251U
    };
    const uint8_t fig3_rec[16] = {
        194U, 194U,  25U,  25U,
         25U, 194U, 194U, 194U,
         25U,  25U,  25U, 194U,
         25U,  25U,  25U, 194U
    };
    const char *pgm_in = "build/a0_test_128_in.pgm";
    const char *bin_ref = "build/a0_test_128_ref.bin";
    const char *bin_enc = "build/a0_test_128_enc.bin";
    const char *pgm_out = "build/a0_test_128_out.pgm";
    size_t tam_vetor = 0U;
    uint8_t *vetor = criar_vetor_128_figura3(&tam_vetor);
    ImagemPGM img = {0};
    ImagemPGM rec = {0};
    size_t y;
    size_t x;
    bool resto_zeros = true;

    verificar(resultado, vetor != NULL && tam_vetor == 4098U, "128x128: vetor esperado tem 4098 bytes");
    if (vetor == NULL) {
        return;
    }

    /* A) Decoder independente a partir de binario montado sem o encoder. */
    verificar(resultado, gravar_bytes(bin_ref, vetor, tam_vetor), "128x128: gravar binario de referencia");
    verificar(resultado,
              executar_cli("./decoder build/a0_test_128_ref.bin build/a0_test_128_out.pgm") == 0,
              "128x128: CLI decoder sobre binario independente");
    verificar(resultado, pgm_ler(pgm_out, &rec) == PGM_OK, "128x128: ler PGM reconstruido");
    verificar(resultado,
              rec.largura == 128U && rec.altura == 128U && rec.maxval == 255U,
              "128x128: dimensoes e maxval 255");
    if (rec.pixels != NULL) {
        verificar(resultado, conferir_bloco_na_imagem(&rec, 0U, 0U, fig3_rec),
                  "128x128: bloco (0,0) reconstruido igual a Figura 3(c)");
        for (y = 0U; y < 128U && resto_zeros; y++) {
            for (x = 0U; x < 128U; x++) {
                if ((y >= 4U || x >= 4U) && rec.pixels[y * 128U + x] != 0U) {
                    resto_zeros = false;
                    break;
                }
            }
        }
        verificar(resultado, resto_zeros, "128x128: todos os demais 1023 blocos sao zero");
    }
    pgm_liberar(&rec);

    /* B) Encoder sobre PGM 128x128 gera exatamente os 4098 bytes esperados. */
    img.largura = 128U;
    img.altura = 128U;
    img.maxval = 255U;
    img.pixels = calloc(128U * 128U, 1U);
    verificar(resultado, img.pixels != NULL, "128x128: alocar imagem original");
    if (img.pixels != NULL) {
        colocar_bloco_na_imagem(&img, 0U, 0U, fig3_orig);
        verificar(resultado, pgm_escrever(pgm_in, &img, PGM_FORMATO_P5) == PGM_OK,
                  "128x128: gravar PGM original");
        verificar(resultado,
                  executar_cli("./encoder build/a0_test_128_in.pgm build/a0_test_128_enc.bin") == 0,
                  "128x128: CLI encoder");
        verificar(resultado, comparar_arquivo_bytes(bin_enc, vetor, tam_vetor),
                  "128x128: encoder gera exatamente os 4098 bytes do vetor");

        /* C) Ordem espacial de blocos em posicoes distintas (0, 1, 31, 32, 1023). */
        {
            uint8_t b1[16];
            uint8_t b31[16];
            uint8_t b32[16];
            const uint8_t b1023[16] = {
                220U,  50U, 220U,  50U,
                 50U, 220U,  50U, 220U,
                220U, 220U,  50U,  50U,
                 50U,  50U, 220U, 220U
            };
            const uint8_t esp_b1[4] = {200U, 200U, 0xFFU, 0xFFU};
            const uint8_t esp_b31[4] = {111U, 111U, 0xFFU, 0xFFU};
            const uint8_t esp_b32[4] = {77U, 77U, 0xFFU, 0xFFU};
            const uint8_t esp_b1023[4] = {220U, 50U, 0xA5U, 0xC3U};
            uint8_t *lido_bin = NULL;
            size_t tam_bin = 0U;

            memset(b1, 200, sizeof(b1));
            memset(b31, 111, sizeof(b31));
            memset(b32, 77, sizeof(b32));

            colocar_bloco_na_imagem(&img, 0U, 4U, b1);
            colocar_bloco_na_imagem(&img, 0U, 124U, b31);
            colocar_bloco_na_imagem(&img, 4U, 0U, b32);
            colocar_bloco_na_imagem(&img, 124U, 124U, b1023);

            verificar(resultado, remove(bin_enc) == 0 && remove(pgm_out) == 0,
                      "128x128 espacial: liberar destinos da etapa anterior");
            verificar(resultado, pgm_escrever(pgm_in, &img, PGM_FORMATO_P5) == PGM_OK,
                      "128x128 espacial: gravar PGM");
            verificar(resultado,
                      executar_cli("./encoder build/a0_test_128_in.pgm build/a0_test_128_enc.bin") == 0,
                      "128x128 espacial: CLI encoder");
            verificar(resultado, ler_arquivo_completo(bin_enc, &lido_bin, &tam_bin) && tam_bin == 4098U,
                      "128x128 espacial: tamanho 4098 bytes");
            if (lido_bin != NULL && tam_bin == 4098U) {
                verificar(resultado, memcmp(lido_bin + 2U + 1U * 4U, esp_b1, 4U) == 0,
                          "128x128 espacial: offset bloco 1 (0,4)");
                verificar(resultado, memcmp(lido_bin + 2U + 31U * 4U, esp_b31, 4U) == 0,
                          "128x128 espacial: offset bloco 31 (0,124)");
                verificar(resultado, memcmp(lido_bin + 2U + 32U * 4U, esp_b32, 4U) == 0,
                          "128x128 espacial: offset bloco 32 (4,0)");
                verificar(resultado, memcmp(lido_bin + 2U + 1023U * 4U, esp_b1023, 4U) == 0,
                          "128x128 espacial: offset bloco 1023 (124,124)");
            }
            free(lido_bin);

            verificar(resultado,
                      executar_cli("./decoder build/a0_test_128_enc.bin build/a0_test_128_out.pgm") == 0 &&
                      pgm_ler(pgm_out, &rec) == PGM_OK,
                      "128x128 espacial: decodificar");
            if (rec.pixels != NULL) {
                verificar(resultado,
                          conferir_bloco_na_imagem(&rec, 0U, 0U, fig3_rec) &&
                          conferir_bloco_na_imagem(&rec, 0U, 4U, b1) &&
                          conferir_bloco_na_imagem(&rec, 0U, 124U, b31) &&
                          conferir_bloco_na_imagem(&rec, 4U, 0U, b32) &&
                          conferir_bloco_na_imagem(&rec, 124U, 124U, b1023),
                          "128x128 espacial: todos os blocos reconstruidos na posicao correta");
            }
            pgm_liberar(&rec);
        }
    }

    pgm_liberar(&img);
    free(vetor);
    remove(pgm_in);
    remove(bin_ref);
    remove(bin_enc);
    remove(pgm_out);
}

static void testar_imagem_1024_65536_blocos(ResultadoTestes *resultado) {
    const uint8_t fig3_orig[16] = {
        121U, 114U,  56U,  47U,
         37U, 200U, 247U, 255U,
         16U,   0U,  12U, 169U,
         43U,   5U,   7U, 251U
    };
    const uint8_t fig3_rec[16] = {
        194U, 194U,  25U,  25U,
         25U, 194U, 194U, 194U,
         25U,  25U,  25U, 194U,
         25U,  25U,  25U, 194U
    };
    const uint8_t ultimo_bloco[16] = {
        240U, 240U, 240U, 240U,
         15U,  15U,  15U,  15U,
        240U, 240U, 240U, 240U,
         15U,  15U,  15U,  15U
    };
    const uint8_t esp_ultimo[4] = {240U, 15U, 0xF0U, 0xF0U};
    const char *pgm_in = "build/a0_test_1024_in.pgm";
    const char *bin_out = "build/a0_test_1024_out.bin";
    const char *pgm_rec = "build/a0_test_1024_rec.pgm";
    uint8_t meio_bloco[16];
    uint8_t penultimo_bloco[16];
    ImagemPGM img = {0};
    ImagemPGM rec = {0};
    uint8_t *bin_bytes = NULL;
    size_t bin_tam = 0U;

    memset(meio_bloco, 123, sizeof(meio_bloco));
    memset(penultimo_bloco, 44, sizeof(penultimo_bloco));

    img.largura = 1024U;
    img.altura = 1024U;
    img.maxval = 255U;
    img.pixels = malloc(1024U * 1024U);
    verificar(resultado, img.pixels != NULL, "1024x1024: alocar 1 MiB");
    if (img.pixels == NULL) {
        return;
    }

    memset(img.pixels, 17, 1024U * 1024U);
    colocar_bloco_na_imagem(&img, 0U, 0U, fig3_orig);
    colocar_bloco_na_imagem(&img, 512U, 0U, meio_bloco);
    colocar_bloco_na_imagem(&img, 1020U, 1016U, penultimo_bloco);
    colocar_bloco_na_imagem(&img, 1020U, 1020U, ultimo_bloco);

    verificar(resultado, pgm_escrever(pgm_in, &img, PGM_FORMATO_P5) == PGM_OK,
              "1024x1024: gravar PGM sintetico");
    verificar(resultado,
              executar_cli("./encoder build/a0_test_1024_in.pgm build/a0_test_1024_out.bin") == 0,
              "1024x1024: CLI encoder (65.536 blocos)");

    verificar(resultado,
              ler_arquivo_completo(bin_out, &bin_bytes, &bin_tam) && bin_tam == 262146U,
              "1024x1024: tamanho fisico exato == 262.146 bytes (2 + 65536*4)");
    if (bin_bytes != NULL && bin_tam == 262146U) {
        verificar(resultado, bin_bytes[0] == 0xABU && bin_bytes[1] == 0x38U,
                  "1024x1024: cabecalho AB 38");
        verificar(resultado,
                  bin_bytes[2] == 0xC2U && bin_bytes[3] == 0x19U &&
                  bin_bytes[4] == 0xC7U && bin_bytes[5] == 0x11U,
                  "1024x1024: bloco 0 == C2 19 C7 11");
        verificar(resultado,
                  memcmp(bin_bytes + 2U + 65535U * 4U, esp_ultimo, 4U) == 0,
                  "1024x1024: bloco 65535 (ultimo) == F0 0F F0 F0");
    }
    free(bin_bytes);

    verificar(resultado,
              executar_cli("./decoder build/a0_test_1024_out.bin build/a0_test_1024_rec.pgm") == 0,
              "1024x1024: CLI decoder");
    verificar(resultado, pgm_ler(pgm_rec, &rec) == PGM_OK, "1024x1024: ler PGM reconstruido");
    if (rec.pixels != NULL) {
        verificar(resultado,
                  rec.largura == 1024U && rec.altura == 1024U && rec.maxval == 255U,
                  "1024x1024: metadados reconstruidos");
        verificar(resultado, conferir_bloco_na_imagem(&rec, 0U, 0U, fig3_rec),
                  "1024x1024: primeiro bloco reconstruido");
        verificar(resultado, conferir_bloco_na_imagem(&rec, 512U, 0U, meio_bloco),
                  "1024x1024: bloco 32768 reconstruido");
        verificar(resultado, conferir_bloco_na_imagem(&rec, 1020U, 1016U, penultimo_bloco),
                  "1024x1024: bloco 65534 reconstruido");
        verificar(resultado, conferir_bloco_na_imagem(&rec, 1020U, 1020U, ultimo_bloco),
                  "1024x1024: bloco 65535 (ultimo) reconstruido sem overflow de 16 bits");
        verificar(resultado, rec.pixels[100U * 1024U + 100U] == 17U,
                  "1024x1024: fundo preservado");
    }

    pgm_liberar(&rec);
    pgm_liberar(&img);
    remove(pgm_in);
    remove(bin_out);
    remove(pgm_rec);
}

static void testar_ida_e_volta_p2_e_p5(ResultadoTestes *resultado) {
    const char *p2_in = "build/a0_test_p2_in.pgm";
    const char *p5_in = "build/a0_test_p5_in.pgm";
    const char *bin_p2 = "build/a0_test_from_p2.bin";
    const char *bin_p5 = "build/a0_test_from_p5.bin";
    const char *rec_p5 = "build/a0_test_rec_p5.pgm";
    const char *rec_p2 = "build/a0_test_rec_p2.pgm";
    const uint8_t bloco_dois_tons[16] = {
        180U,  20U, 180U,  20U,
         20U, 180U,  20U, 180U,
        180U, 180U,  20U,  20U,
         20U,  20U, 180U, 180U
    };
    ImagemPGM orig = {0};
    ImagemPGM out_p5 = {0};
    ImagemPGM out_p2 = {0};
    uint8_t *b_p2 = NULL;
    uint8_t *b_p5 = NULL;
    size_t t_p2 = 0U;
    size_t t_p5 = 0U;
    uint8_t cab_arq[2] = {0U};
    FILE *f;

    orig.largura = 128U;
    orig.altura = 128U;
    orig.maxval = 200U;
    orig.pixels = malloc(128U * 128U);
    verificar(resultado, orig.pixels != NULL, "P2/P5: alocar imagem");
    if (orig.pixels == NULL) {
        return;
    }

    /* Imagem composta apenas de blocos exatos (1 ou 2 tons) -> reconstrucao exata. */
    memset(orig.pixels, 60, 128U * 128U);
    colocar_bloco_na_imagem(&orig, 0U, 0U, bloco_dois_tons);
    colocar_bloco_na_imagem(&orig, 64U, 64U, bloco_dois_tons);

    verificar(resultado, pgm_escrever(p2_in, &orig, PGM_FORMATO_P2) == PGM_OK, "P2/P5: gravar P2");
    verificar(resultado, pgm_escrever(p5_in, &orig, PGM_FORMATO_P5) == PGM_OK, "P2/P5: gravar P5");

    verificar(resultado,
              executar_cli("./encoder build/a0_test_p2_in.pgm build/a0_test_from_p2.bin") == 0,
              "P2/P5: codificar entrada P2");
    verificar(resultado,
              executar_cli("./encoder build/a0_test_p5_in.pgm build/a0_test_from_p5.bin") == 0,
              "P2/P5: codificar entrada P5");

    verificar(resultado,
              ler_arquivo_completo(bin_p2, &b_p2, &t_p2) &&
              ler_arquivo_completo(bin_p5, &b_p5, &t_p5) &&
              t_p2 == 4099U && t_p5 == 4099U && memcmp(b_p2, b_p5, 4099U) == 0,
              "P2/P5: entradas P2 e P5 equivalentes geram o mesmo bitstream (4099 bytes)");
    free(b_p2);
    free(b_p5);

    verificar(resultado,
              executar_cli("./decoder build/a0_test_from_p2.bin build/a0_test_rec_p5.pgm") == 0,
              "P2/P5: decodificar para P5 padrao");
    verificar(resultado,
              executar_cli("./decoder build/a0_test_from_p2.bin build/a0_test_rec_p2.pgm --p2") == 0,
              "P2/P5: decodificar para P2 com --p2");

    f = fopen(rec_p5, "rb");
    verificar(resultado,
              f != NULL && fread(cab_arq, 1U, 2U, f) == 2U &&
              cab_arq[0] == 'P' && cab_arq[1] == '5',
              "P2/P5: saida padrao gravada como P5");
    if (f != NULL) {
        fclose(f);
    }

    f = fopen(rec_p2, "rb");
    verificar(resultado,
              f != NULL && fread(cab_arq, 1U, 2U, f) == 2U &&
              cab_arq[0] == 'P' && cab_arq[1] == '2',
              "P2/P5: saida --p2 gravada como P2");
    if (f != NULL) {
        fclose(f);
    }

    verificar(resultado, pgm_ler(rec_p5, &out_p5) == PGM_OK, "P2/P5: reler reconstruida P5");
    verificar(resultado, pgm_ler(rec_p2, &out_p2) == PGM_OK, "P2/P5: reler reconstruida P2");
    if (out_p5.pixels != NULL && out_p2.pixels != NULL) {
        verificar(resultado,
                  out_p5.largura == 128U && out_p5.altura == 128U && out_p5.maxval == 200U &&
                  memcmp(out_p5.pixels, orig.pixels, 128U * 128U) == 0,
                  "P2/P5: pixels P5 iguais a expectativa independente");
        verificar(resultado,
                  out_p2.largura == 128U && out_p2.altura == 128U && out_p2.maxval == 200U &&
                  memcmp(out_p2.pixels, orig.pixels, 128U * 128U) == 0,
                  "P2/P5: pixels P2 iguais a expectativa independente");
    }

    pgm_liberar(&out_p5);
    pgm_liberar(&out_p2);
    pgm_liberar(&orig);
    remove(p2_in);
    remove(p5_in);
    remove(bin_p2);
    remove(bin_p5);
    remove(rec_p5);
    remove(rec_p2);
}

static void testar_maxval_customizado_e_uniformes(ResultadoTestes *resultado) {
    const char *pgm_180 = "build/a0_test_max180.pgm";
    const char *bin_180 = "build/a0_test_max180.bin";
    const char *rec_180 = "build/a0_test_max180_rec.pgm";
    const char *pgm_255_baixo = "build/a0_test_max255_baixo.pgm";
    const char *bin_255_baixo = "build/a0_test_max255_baixo.bin";
    const char *rec_255_baixo = "build/a0_test_max255_baixo_rec.pgm";
    const uint8_t bloco_valido_180[16] = {
        180U, 180U,  20U,  20U,
         20U, 180U, 180U, 180U,
         20U,  20U,  20U, 180U,
         20U,  20U,  20U, 180U
    };
    const uint8_t esp_bloco0[4] = {0xB4U, 0x14U, 0xC7U, 0x11U};
    uint8_t unif_zero[16];
    uint8_t unif_180[16];
    ImagemPGM img = {0};
    ImagemPGM rec = {0};
    uint8_t *bytes = NULL;
    size_t tam = 0U;

    memset(unif_zero, 0, sizeof(unif_zero));
    memset(unif_180, 180, sizeof(unif_180));

    /* 1. maxval = 180 com tons <= 180 e blocos uniformes (0, 90, 180). */
    img.largura = 128U;
    img.altura = 128U;
    img.maxval = 180U;
    img.pixels = malloc(128U * 128U);
    verificar(resultado, img.pixels != NULL, "maxval 180: alocar");
    if (img.pixels != NULL) {
        memset(img.pixels, 90, 128U * 128U);
        colocar_bloco_na_imagem(&img, 0U, 0U, bloco_valido_180);
        colocar_bloco_na_imagem(&img, 0U, 4U, unif_zero);
        colocar_bloco_na_imagem(&img, 0U, 8U, unif_180);

        verificar(resultado, pgm_escrever(pgm_180, &img, PGM_FORMATO_P5) == PGM_OK,
                  "maxval 180: gravar PGM");
        verificar(resultado,
                  executar_cli("./encoder build/a0_test_max180.pgm build/a0_test_max180.bin") == 0,
                  "maxval 180: CLI encoder");
        verificar(resultado, ler_arquivo_completo(bin_180, &bytes, &tam) && tam == 4099U,
                  "maxval 180: tamanho 4099 bytes (cabecalho 3 B + 4096 B)");
        if (bytes != NULL && tam == 4099U) {
            verificar(resultado, bytes[0] == 0xABU && bytes[1] == 0x21U && bytes[2] == 0xB4U,
                      "maxval 180: cabecalho AB 21 B4");
            verificar(resultado, memcmp(bytes + 3U, esp_bloco0, 4U) == 0,
                      "maxval 180: bloco 0 == B4 14 C7 11");
            verificar(resultado,
                      bytes[7] == 0x00U && bytes[8] == 0x00U &&
                      bytes[9] == 0xFFU && bytes[10] == 0xFFU,
                      "maxval 180: bloco uniforme 0 == 00 00 FF FF");
            verificar(resultado,
                      bytes[11] == 0xB4U && bytes[12] == 0xB4U &&
                      bytes[13] == 0xFFU && bytes[14] == 0xFFU,
                      "maxval 180: bloco uniforme 180 == B4 B4 FF FF");
        }
        free(bytes);

        verificar(resultado,
                  executar_cli("./decoder build/a0_test_max180.bin build/a0_test_max180_rec.pgm") == 0 &&
                  pgm_ler(rec_180, &rec) == PGM_OK,
                  "maxval 180: decodificar");
        if (rec.pixels != NULL) {
            verificar(resultado, rec.maxval == 180U, "maxval 180: preservado pelo decoder");
            verificar(resultado, memcmp(rec.pixels, img.pixels, 128U * 128U) == 0,
                      "maxval 180: pixels e blocos uniformes reconstruidos exatamente");
        }
        pgm_liberar(&rec);

        /* 2. maxval = 255 com maior pixel == 180: decoder preserva 255 sem rebaixar. */
        img.maxval = 255U;
        verificar(resultado, pgm_escrever(pgm_255_baixo, &img, PGM_FORMATO_P5) == PGM_OK,
                  "maxval 255 com pixels <= 180: gravar PGM");
        verificar(resultado,
                  executar_cli("./encoder build/a0_test_max255_baixo.pgm build/a0_test_max255_baixo.bin") == 0 &&
                  executar_cli("./decoder build/a0_test_max255_baixo.bin build/a0_test_max255_baixo_rec.pgm") == 0 &&
                  pgm_ler(rec_255_baixo, &rec) == PGM_OK,
                  "maxval 255 com pixels <= 180: ida e volta");
        verificar(resultado, rec.maxval == 255U,
                  "maxval 255 preservado mesmo quando maior pixel vale 180");
        pgm_liberar(&rec);
    }

    pgm_liberar(&img);
    remove(pgm_180);
    remove(bin_180);
    remove(rec_180);
    remove(pgm_255_baixo);
    remove(bin_255_baixo);
    remove(rec_255_baixo);
}

static void testar_caso_binario_invalido(ResultadoTestes *resultado,
                                         const char *descricao,
                                         const uint8_t *dados,
                                         size_t tamanho,
                                         A0Erro erro_esperado) {
    const char *bin_inv = "build/a0_test_invalido.bin";
    const char *pgm_dest = "build/a0_test_invalido_out.pgm";
    FILE *f;
    ImagemPGM img = {0};
    A0Erro obtido;

    f = criar_tmpfile_bytes(dados, tamanho);
    verificar(resultado, f != NULL, "invalido: criar tmpfile");
    if (f != NULL) {
        obtido = a0_decodificar_imagem(f, &img);
        verificar(resultado, obtido == erro_esperado && img.pixels == NULL, descricao);
        pgm_liberar(&img);
        fclose(f);
    }

    verificar(resultado, gravar_bytes(bin_inv, dados, tamanho), "invalido: gravar arquivo para CLI");
    remove(pgm_dest);
    verificar(resultado,
              executar_cli("./decoder build/a0_test_invalido.bin build/a0_test_invalido_out.pgm 2>/dev/null") != 0 &&
              !arquivo_existe(pgm_dest),
              "invalido: CLI decoder rejeita com codigo != 0 e nao cria saida");
    remove(bin_inv);
    remove(pgm_dest);
}

static void testar_arquivos_e_argumentos_invalidos(ResultadoTestes *resultado) {
    size_t tam_base = 0U;
    uint8_t *base = criar_vetor_128_figura3(&tam_base);
    uint8_t *mut = NULL;
    uint8_t *com_3bytes = NULL;

    verificar(resultado, base != NULL && tam_base == 4098U, "invalidos: vetor base 128x128");
    if (base == NULL) {
        return;
    }

    mut = malloc(tam_base + 2U);
    com_3bytes = malloc(tam_base + 2U);
    verificar(resultado, mut != NULL && com_3bytes != NULL, "invalidos: alocar buffers");
    if (mut == NULL || com_3bytes == NULL) {
        free(base);
        free(mut);
        free(com_3bytes);
        return;
    }

    /* 1. Assinatura incorreta (AB -> AC). */
    memcpy(mut, base, tam_base);
    mut[0] = 0xACU;
    testar_caso_binario_invalido(resultado, "invalido: assinatura AC", mut, tam_base, A0_ERR_ASSINATURA);

    /* 2. Versao desconhecida (AB 20 -> AB 40 e AB 00). */
    memcpy(mut, base, tam_base);
    mut[1] = 0x40U;
    testar_caso_binario_invalido(resultado, "invalido: versao 2 (AB 40)", mut, tam_base, A0_ERR_VERSAO);
    mut[1] = 0x00U;
    testar_caso_binario_invalido(resultado, "invalido: versao 0 (AB 00)", mut, tam_base, A0_ERR_VERSAO);

    /* 3. Codigo de bloco nao suportado na A0 (AB 22 e AB 26). */
    memcpy(mut, base, tam_base);
    mut[1] = 0x22U;
    testar_caso_binario_invalido(resultado, "invalido: bloco 8x8 reservado (AB 22)", mut, tam_base, A0_ERR_BLOCO_NAO_SUPORTADO);
    mut[1] = 0x26U;
    testar_caso_binario_invalido(resultado, "invalido: bloco codigo 11 reservado (AB 26)", mut, tam_base, A0_ERR_BLOCO_NAO_SUPORTADO);

    /* 4. Monta versao com cabecalho de 3 bytes (flag custom_maxval = 1). */
    com_3bytes[0] = 0xABU;
    com_3bytes[1] = 0x21U;
    com_3bytes[2] = 0x00U;
    memcpy(com_3bytes + 3U, base + 2U, tam_base - 2U);
    testar_caso_binario_invalido(resultado, "invalido: maxval zero (AB 21 00)", com_3bytes, tam_base + 1U, A0_ERR_MAXVAL);

    /* 5. custom_maxval = 1 com maxval = 255 (AB 21 FF e AB 31 FF) — rejeitado pelo contrato. */
    com_3bytes[1] = 0x21U;
    com_3bytes[2] = 0xFFU;
    testar_caso_binario_invalido(resultado, "invalido: AB 21 FF (255 explicito)", com_3bytes, tam_base + 1U, A0_ERR_MAXVAL);
    com_3bytes[1] = 0x31U;
    com_3bytes[2] = 0xFFU;
    testar_caso_binario_invalido(resultado, "invalido: AB 31 FF (255 explicito)", com_3bytes, 3U, A0_ERR_MAXVAL);

    /* 6. AB 21 B4 (maxval = 180) com tom 194 (0xC2) no bloco 0. */
    com_3bytes[1] = 0x21U;
    com_3bytes[2] = 0xB4U;
    testar_caso_binario_invalido(resultado, "invalido: tom 194 > maxval 180", com_3bytes, tam_base + 1U, A0_ERR_TOM_FORA_FAIXA);

    com_3bytes[3] = 0xB4U;
    com_3bytes[4] = 0xB5U;
    testar_caso_binario_invalido(resultado, "invalido: tom baixo 181 > maxval 180",
                                com_3bytes, tam_base + 1U, A0_ERR_TOM_FORA_FAIXA);

    /* 7. Bloco com a < b (19 C2 C7 11). */
    memcpy(mut, base, tam_base);
    mut[2] = 0x19U;
    mut[3] = 0xC2U;
    testar_caso_binario_invalido(resultado, "invalido: tom alto menor que baixo (a < b)", mut, tam_base, A0_ERR_ORDEM_TONS);

    /* 8. Mapa nao canonico: tons diferentes com FFFF ou 0000; tons iguais com mapa != FFFF. */
    memcpy(mut, base, tam_base);
    mut[4] = 0xFFU;
    mut[5] = 0xFFU;
    testar_caso_binario_invalido(resultado, "invalido: C2 19 com mapa FFFF", mut, tam_base, A0_ERR_MAPA_NAO_CANONICO);

    memcpy(mut, base, tam_base);
    mut[4] = 0x00U;
    mut[5] = 0x00U;
    testar_caso_binario_invalido(resultado, "invalido: C2 19 com mapa 0000", mut, tam_base, A0_ERR_MAPA_NAO_CANONICO);

    memcpy(mut, base, tam_base);
    mut[2] = 0x50U;
    mut[3] = 0x50U;
    mut[4] = 0x00U;
    mut[5] = 0x00U;
    testar_caso_binario_invalido(resultado, "invalido: bloco uniforme com mapa 0000", mut, tam_base, A0_ERR_MAPA_NAO_CANONICO);

    memcpy(mut, base, tam_base);
    mut[2] = 0x50U;
    mut[3] = 0x50U;
    mut[4] = 0xFFU;
    mut[5] = 0xFEU;
    testar_caso_binario_invalido(resultado, "invalido: bloco uniforme com mapa FFFE", mut, tam_base, A0_ERR_MAPA_NAO_CANONICO);

    /* 9. Cabecalho truncado (vazio, AB, AB 21). */
    testar_caso_binario_invalido(resultado, "invalido: arquivo vazio", base, 0U, A0_ERR_CABECALHO_TRUNCADO);
    testar_caso_binario_invalido(resultado, "invalido: somente AB", base, 1U, A0_ERR_CABECALHO_TRUNCADO);
    com_3bytes[0] = 0xABU;
    com_3bytes[1] = 0x21U;
    testar_caso_binario_invalido(resultado, "invalido: somente AB 21 sem maxval", com_3bytes, 2U, A0_ERR_CABECALHO_TRUNCADO);

    /* 10. Payload truncado durante tons e durante mapa. */
    testar_caso_binario_invalido(resultado, "invalido: truncado durante tons", base, 3U, A0_ERR_PAYLOAD_TRUNCADO);
    testar_caso_binario_invalido(resultado, "invalido: truncado no ultimo byte do mapa", base, tam_base - 1U, A0_ERR_PAYLOAD_TRUNCADO);

    /* 11. Bytes extras (0x00 e LF) apos o payload. */
    memcpy(mut, base, tam_base);
    mut[tam_base] = 0x00U;
    testar_caso_binario_invalido(resultado, "invalido: byte extra 0x00", mut, tam_base + 1U, A0_ERR_BYTES_EXTRAS);
    mut[tam_base] = '\n';
    testar_caso_binario_invalido(resultado, "invalido: byte extra LF", mut, tam_base + 1U, A0_ERR_BYTES_EXTRAS);

    /* 12. Argumentos CLI ausentes/invalidos e PGM fora das dimensoes do trabalho. */
    verificar(resultado, executar_cli("./encoder 2>/dev/null") != 0, "CLI encoder sem argumentos");
    verificar(resultado, executar_cli("./encoder so_um 2>/dev/null") != 0, "CLI encoder com 1 argumento");
    verificar(resultado, executar_cli("./decoder 2>/dev/null") != 0, "CLI decoder sem argumentos");
    verificar(resultado, executar_cli("./decoder a b --invalido 2>/dev/null") != 0, "CLI decoder opcao invalida");

    {
        const char *pgm_4x4 = "build/a0_test_4x4.pgm";
        const char *pgm_ret = "build/a0_test_128x256.pgm";
        uint8_t pix16[16] = {0U};
        ImagemPGM pequena = {4U, 4U, 255U, pix16};
        ImagemPGM retangular = {128U, 256U, 255U, NULL};

        verificar(resultado, pgm_escrever(pgm_4x4, &pequena, PGM_FORMATO_P5) == PGM_OK, "gravar PGM 4x4");
        verificar(resultado,
                  executar_cli("./encoder build/a0_test_4x4.pgm build/a0_test_4x4.bin 2>/dev/null") != 0 &&
                  !arquivo_existe("build/a0_test_4x4.bin"),
                  "CLI encoder rejeita imagem 4x4 fora do padrao");

        retangular.pixels = calloc(128U * 256U, 1U);
        verificar(resultado, retangular.pixels != NULL, "alocar fixture PGM 128x256");
        if (retangular.pixels != NULL) {
            verificar(resultado, pgm_escrever(pgm_ret, &retangular, PGM_FORMATO_P5) == PGM_OK, "gravar PGM 128x256");
            verificar(resultado,
                      executar_cli("./encoder build/a0_test_128x256.pgm build/a0_test_128x256.bin 2>/dev/null") != 0 &&
                      !arquivo_existe("build/a0_test_128x256.bin"),
                      "CLI encoder rejeita imagem retangular 128x256");
            pgm_liberar(&retangular);
        }
        remove(pgm_4x4);
        remove(pgm_ret);
        remove("build/a0_test_4x4.bin");
        remove("build/a0_test_128x256.bin");
    }

    free(base);
    free(mut);
    free(com_3bytes);
}

static void testar_protecao_de_arquivos(ResultadoTestes *resultado) {
    const char *pgm_orig = "build/a0_test_prot.pgm";
    const char *bin_orig = "build/a0_test_prot.bin";
    const char *dest_bin = "build/a0_test_prot_dest.bin";
    const char *dest_pgm = "build/a0_test_prot_dest.pgm";
    const char *invalido_pgm = "build/a0_test_prot_inv.pgm";
    const char *invalido_bin = "build/a0_test_prot_inv.bin";
    const uint8_t sentinela[] = "DADOS_PREEXISTENTES_INTACTOS";
    size_t tam_sent = sizeof(sentinela) - 1U;
    size_t tam_bin = 0U;
    uint8_t *bin_valido = criar_vetor_128_figura3(&tam_bin);
    uint8_t *pgm_bytes = NULL;
    size_t pgm_tam = 0U;
    ImagemPGM img = {0};

    img.largura = 128U;
    img.altura = 128U;
    img.maxval = 255U;
    img.pixels = calloc(128U * 128U, 1U);
    verificar(resultado, img.pixels != NULL && bin_valido != NULL, "protecao: preparar fixtures");
    if (img.pixels == NULL || bin_valido == NULL) {
        pgm_liberar(&img);
        free(bin_valido);
        return;
    }

    verificar(resultado, pgm_escrever(pgm_orig, &img, PGM_FORMATO_P5) == PGM_OK, "protecao: gravar PGM valido");
    verificar(resultado, ler_arquivo_completo(pgm_orig, &pgm_bytes, &pgm_tam), "protecao: ler bytes originais PGM");
    verificar(resultado, gravar_bytes(bin_orig, bin_valido, tam_bin), "protecao: gravar BIN valido");

    /* 1. Mesmo caminho textual na entrada e saida -> rejeita e preserva a entrada. */
    verificar(resultado,
              executar_cli("./encoder build/a0_test_prot.pgm build/a0_test_prot.pgm 2>/dev/null") != 0 &&
              comparar_arquivo_bytes(pgm_orig, pgm_bytes, pgm_tam),
              "protecao: encoder rejeita entrada==saida e preserva entrada");
    verificar(resultado,
              executar_cli("./decoder build/a0_test_prot.bin build/a0_test_prot.bin 2>/dev/null") != 0 &&
              comparar_arquivo_bytes(bin_orig, bin_valido, tam_bin),
              "protecao: decoder rejeita entrada==saida e preserva entrada");

    /* 2. Destino preexistente preservado quando entrada falha. */
    verificar(resultado, gravar_bytes(dest_bin, sentinela, tam_sent), "protecao: criar destino BIN preexistente");
    verificar(resultado, gravar_bytes(invalido_pgm, sentinela, tam_sent), "protecao: criar PGM invalido");
    verificar(resultado,
              executar_cli("./encoder build/a0_test_prot_inv.pgm build/a0_test_prot_dest.bin 2>/dev/null") != 0 &&
              comparar_arquivo_bytes(dest_bin, sentinela, tam_sent),
              "protecao: encoder preserva destino preexistente em entrada invalida");

    verificar(resultado, gravar_bytes(dest_pgm, sentinela, tam_sent), "protecao: criar destino PGM preexistente");
    verificar(resultado, gravar_bytes(invalido_bin, sentinela, tam_sent), "protecao: criar BIN invalido");
    verificar(resultado,
              executar_cli("./decoder build/a0_test_prot_inv.bin build/a0_test_prot_dest.pgm 2>/dev/null") != 0 &&
              comparar_arquivo_bytes(dest_pgm, sentinela, tam_sent),
              "protecao: decoder preserva destino preexistente em bitstream invalido");

    /* 3. Falha de saida em diretorio inexistente. */
    verificar(resultado,
              executar_cli("./encoder build/a0_test_prot.pgm build/dir_inexistente_a0/out.bin 2>/dev/null") != 0,
              "protecao: encoder falha em diretorio de saida inexistente");
    verificar(resultado,
              executar_cli("./decoder build/a0_test_prot.bin build/dir_inexistente_a0/out.pgm 2>/dev/null") != 0,
              "protecao: decoder falha em diretorio de saida inexistente");

    /* 4. Falha simulada de escrita (FILE * aberto somente para leitura). */
    {
        FILE *somente_leitura = fopen(bin_orig, "rb");
        verificar(resultado, somente_leitura != NULL, "protecao: abrir arquivo rb");
        if (somente_leitura != NULL) {
            verificar(resultado, a0_codificar_imagem(&img, somente_leitura) == A0_ERR_IO,
                      "protecao: a0_codificar_imagem detecta erro de escrita em FILE rb");
            fclose(somente_leitura);
        }
    }

    /* 5. A reserva nao pode reutilizar ou remover um nome ocupado. */
    {
        const char *ocupado = "build/a0_test_prot_dest.bin.a0_unit_tmp_0";
        char *caminho_temp = NULL;
        FILE *arquivo_temp = NULL;
        verificar(resultado, gravar_bytes(ocupado, sentinela, tam_sent),
                  "protecao: preparar colisao de temporario");
        verificar(resultado,
                  a0_abrir_temporario(dest_bin, "a0_unit_tmp", &caminho_temp, &arquivo_temp) == A0_OK,
                  "protecao: abrir temporario exclusivo");
        if (arquivo_temp != NULL) {
            bool gravou = fwrite(sentinela, 1U, tam_sent, arquivo_temp) == tam_sent;
            verificar(resultado, fclose(arquivo_temp) == 0 && gravou &&
                      strcmp(caminho_temp, ocupado) != 0,
                      "protecao: escrever no handle exclusivo e pular o nome ocupado");
            verificar(resultado,
                      a0_publicar_temporario(caminho_temp, dest_bin) == A0_ERR_IO &&
                      !arquivo_existe(caminho_temp) &&
                      comparar_arquivo_bytes(dest_bin, sentinela, tam_sent) &&
                      comparar_arquivo_bytes(ocupado, sentinela, tam_sent),
                      "protecao: falha de reserva preserva destino e temporario alheio");
        }
        free(caminho_temp);
        remove(ocupado);
    }

    /* 6. Recusa destinos existentes e aliases, inclusive apos leitura bem-sucedida. */
    verificar(resultado,
              executar_cli("./encoder build/a0_test_prot.pgm build/./a0_test_prot.pgm 2>/dev/null") != 0 &&
              comparar_arquivo_bytes(pgm_orig, pgm_bytes, pgm_tam),
              "protecao: encoder preserva entrada pelo alias ./");
    verificar(resultado,
              executar_cli("./decoder build/a0_test_prot.bin build/./a0_test_prot.bin 2>/dev/null") != 0 &&
              comparar_arquivo_bytes(bin_orig, bin_valido, tam_bin),
              "protecao: decoder preserva entrada pelo alias ./");
    verificar(resultado,
              executar_cli("./encoder build/a0_test_prot.pgm build/a0_test_prot_dest.bin 2>/dev/null") != 0 &&
              comparar_arquivo_bytes(dest_bin, sentinela, tam_sent),
              "protecao: encoder recusa destino existente mesmo com entrada valida");
    verificar(resultado,
              executar_cli("./decoder build/a0_test_prot.bin build/a0_test_prot_dest.pgm 2>/dev/null") != 0 &&
              comparar_arquivo_bytes(dest_pgm, sentinela, tam_sent),
              "protecao: decoder recusa destino existente mesmo com entrada valida");

    verificar(resultado, remove(dest_bin) == 0 && remove(dest_pgm) == 0,
              "protecao: liberar destinos para testar publicacao nova");
    verificar(resultado,
              executar_cli("./encoder build/a0_test_prot.pgm build/a0_test_prot_dest.bin") == 0 &&
              arquivo_existe(dest_bin) && !arquivo_existe("build/a0_test_prot_dest.bin.a0_enc_tmp_0"),
              "protecao: encoder publica destino novo e consome temporario");
    verificar(resultado,
              executar_cli("./decoder build/a0_test_prot.bin build/a0_test_prot_dest.pgm") == 0 &&
              arquivo_existe(dest_pgm) && !arquivo_existe("build/a0_test_prot_dest.pgm.a0_dec_tmp_0"),
              "protecao: decoder publica destino novo e consome temporario");

    /* 7. Mensagens de erro nao vazias para todos os codigos. */
    {
        size_t i;
        for (i = 0U; i <= (size_t)A0_ERR_MEMORIA + 1U; i++) {
            verificar(resultado, strlen(a0_mensagem_erro((A0Erro)i)) > 0U,
                      "a0_mensagem_erro retorna texto nao vazio");
        }
    }

    pgm_liberar(&img);
    free(bin_valido);
    free(pgm_bytes);
    remove(pgm_orig);
    remove(bin_orig);
    remove(dest_bin);
    remove(dest_pgm);
    remove(invalido_pgm);
    remove(invalido_bin);
}

int main(void) {
    ResultadoTestes resultado = {0UL, 0UL};

    testar_figura3_e_cabecalhos(&resultado);
    testar_arquivo_completo_128(&resultado);
    testar_imagem_1024_65536_blocos(&resultado);
    testar_ida_e_volta_p2_e_p5(&resultado);
    testar_maxval_customizado_e_uniformes(&resultado);
    testar_arquivos_e_argumentos_invalidos(&resultado);
    testar_protecao_de_arquivos(&resultado);

    printf("TESTE;MODULO=A0;VERIFICACOES=%lu;FALHAS=%lu\n",
           resultado.verificacoes,
           resultado.falhas);

    return resultado.falhas != 0UL ? 1 : 0;
}
