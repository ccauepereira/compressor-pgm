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
#include <stdlib.h>
#include <string.h>

static unsigned int verificacoes;

static void verificar(bool condicao, const char *expressao, int linha) {
    verificacoes++;
    if (!condicao) {
        fprintf(stderr, "V0: falha na linha %d: %s\n", linha, expressao);
        exit(EXIT_FAILURE);
    }
}

#define CONFERE(expr) verificar((expr), #expr, __LINE__)

static const uint8_t original[4][16] = {
    {40,40,40,40, 40,40,40,40, 40,40,40,40, 40,40,40,40},
    {40,40,200,200, 40,40,200,200, 40,40,200,200, 40,40,200,200},
    {20,20,20,20, 20,20,20,20, 20,20,20,20, 62,62,178,178},
    {195,195,195,195, 195,195,195,195, 195,195,195,195, 195,195,195,195}
};

static const uint8_t payload_base[] = {0x32, 0x00};
static const uint8_t payload_detalhado[] = {
    0x94, 0x14, 0x14, 0x64, 0x33, 0x33, 0x1A, 0xB2, 0x00, 0x07, 0x87, 0x86
};

static FILE *arquivo_temporario(void) {
    FILE *arquivo = tmpfile();
    CONFERE(arquivo != NULL);
    return arquivo;
}

static void fechar(FILE *arquivo) {
    CONFERE(fclose(arquivo) == 0);
}

static void conferir_payload(FILE *arquivo, const uint8_t *esperado, size_t tamanho) {
    for (size_t i = 0U; i < tamanho; i++) {
        CONFERE(fgetc(arquivo) == esperado[i]);
    }
    CONFERE(fgetc(arquivo) == EOF && feof(arquivo));
}

static uint8_t pixel_detalhado(size_t q, size_t i) {
    return q == 2U ? (i >= 14U ? 178U : 26U) : original[q][i];
}

static uint32_t erro_quadratico(uint8_t original_pixel, uint8_t reconstruido) {
    int32_t delta = (int32_t)original_pixel - (int32_t)reconstruido;
    return (uint32_t)(delta * delta);
}

static MacroblocoV0 criar_detalhado(void) {
    MacroblocoV0 detalhado = {.modo = V0_DETALHADO};
    for (size_t q = 0U; q < 4U; q++) {
        CONFERE(ambtc_codificar_bloco_4x4_otimo(original[q], &detalhado.quadrantes[q]) == AMBTC_OK);
    }
    return detalhado;
}

static void conferir_detalhado(const MacroblocoV0 *bloco) {
    uint32_t sse = 0U;
    CONFERE(bloco->modo == V0_DETALHADO);
    for (size_t q = 0U; q < 4U; q++) {
        uint8_t rec[16];
        CONFERE(ambtc_decodificar_bloco_4x4(&bloco->quadrantes[q], rec) == AMBTC_OK);
        for (size_t i = 0U; i < 16U; i++) {
            CONFERE(rec[i] == pixel_detalhado(q, i));
            sse += erro_quadratico(original[q][i], rec[i]);
        }
    }
    CONFERE(sse == 3024U);
}

static void testar_vetores(void) {
    uint8_t pixels[64];
    uint32_t soma = 0U, sse = 0U;
    MacroblocoV0 blocos[2] = {{.modo = V0_UM_TOM}, criar_detalhado()};
    const uint8_t *payloads[] = {payload_base, payload_detalhado};
    const unsigned int comprimentos[] = {9U, 95U};

    for (size_t q = 0U; q < 4U; q++) {
        for (size_t y = 0U; y < 4U; y++) {
            memcpy(pixels + ((q / 2U) * 4U + y) * 8U + q % 2U * 4U,
                   original[q] + y * 4U, 4U);
        }
    }
    CONFERE(v0_calcular_tom(pixels, 8U, 255U, &blocos[0].tom) == A1_OK);
    for (size_t i = 0U; i < sizeof pixels; i++) {
        soma += pixels[i];
        sse += erro_quadratico(pixels[i], blocos[0].tom);
    }
    CONFERE(soma == 6400U && blocos[0].tom == 100U && sse == 402656U);

    for (size_t modo = 0U; modo < 2U; modo++) {
        for (unsigned int deslocamento = 0U; deslocamento < 8U; deslocamento++) {
            EscritorBits escritor;
            LeitorBits leitor;
            MacroblocoV0 obtido;
            FILE *arquivo = arquivo_temporario();
            uint8_t esperado[13] = {0};
            unsigned int bits = deslocamento + comprimentos[modo];
            uint32_t prefixo = (UINT32_C(1) << deslocamento) - 1U;

            /* Oráculo: desloca o vetor de bytes fixos e precede com bits 1. */
            for (unsigned int i = 0U; i < bits; i++) {
                unsigned int bit = 1U;
                if (i >= deslocamento) {
                    unsigned int j = i - deslocamento;
                    bit = ((unsigned int)payloads[modo][j / 8U] >> (7U - j % 8U)) & 1U;
                }
                esperado[i / 8U] |= (uint8_t)(bit << (7U - i % 8U));
            }
            CONFERE(iniciar_escritor(&escritor, arquivo) == BITSTREAM_OK);
            if (deslocamento != 0U) {
                CONFERE(escrever_bits(&escritor, prefixo, deslocamento) == BITSTREAM_OK);
            }
            CONFERE(v0_escrever_macrobloco(&escritor, &blocos[modo], 255U) == A1_OK);
            CONFERE(escritor.bits_escritos == bits);
            CONFERE(finalizar_escritor(&escritor) == BITSTREAM_OK);
            rewind(arquivo);
            conferir_payload(arquivo, esperado, (bits + 7U) / 8U);

            rewind(arquivo);
            CONFERE(iniciar_leitor(&leitor, arquivo) == BITSTREAM_OK);
            if (deslocamento != 0U) {
                uint32_t lido;
                CONFERE(ler_bits(&leitor, deslocamento, &lido) == BITSTREAM_OK && lido == prefixo);
            }
            CONFERE(v0_ler_macrobloco(&leitor, 255U, &obtido) == A1_OK);
            CONFERE(leitor.bits_lidos == bits && finalizar_leitor(&leitor, true) == BITSTREAM_OK);
            if (modo == 0U) {
                CONFERE(obtido.modo == V0_UM_TOM && obtido.tom == 100U);
            } else {
                conferir_detalhado(&obtido);
            }
            fechar(arquivo);
        }
    }
}

static void testar_faixa_e_argumentos(void) {
    uint8_t pixels[64] = {0}, tom = 99U;
    MacroblocoV0 quadrantes = {.modo = V0_DETALHADO};
    const uint8_t tons[] = {0, 40, 100, 180};
    const uint8_t esperado[] = {0x80, 0x00, 0x14, 0x14, 0x32, 0x32, 0x5A, 0x5A, 0x00};
    FILE *arquivo = arquivo_temporario();
    EscritorBits escritor;
    LeitorBits leitor;
    MacroblocoV0 lido;

    CONFERE(v0_calcular_tom(pixels, 8U, 180U, &tom) == A1_OK && tom == 0U);
    memset(pixels, 180, sizeof pixels);
    CONFERE(v0_calcular_tom(pixels, 8U, 180U, &tom) == A1_OK && tom == 180U);
    pixels[63] = 181U;
    CONFERE(v0_calcular_tom(pixels, 8U, 180U, &tom) == A1_ERR_TOM_FORA_FAIXA && tom == 180U);
    memset(pixels, 10, 32U);
    memset(pixels + 32U, 11, 32U);
    CONFERE(v0_calcular_tom(pixels, 8U, 180U, &tom) == A1_OK && tom == 11U);
    CONFERE(v0_calcular_tom(NULL, 8U, 180U, &tom) == A1_ERR_ARGUMENTO);
    CONFERE(v0_calcular_tom(pixels, 7U, 180U, &tom) == A1_ERR_ARGUMENTO);
    CONFERE(v0_calcular_tom(pixels, SIZE_MAX, 180U, &tom) == A1_ERR_ARGUMENTO);
    CONFERE(v0_calcular_tom(pixels, 8U, 0U, &tom) == A1_ERR_MAXVAL);
    CONFERE(v0_calcular_tom(pixels, 8U, 256U, &tom) == A1_ERR_MAXVAL);
    CONFERE(v0_calcular_tom(pixels, 8U, 180U, NULL) == A1_ERR_ARGUMENTO);
    CONFERE(v0_codificar_base(NULL, arquivo) == A1_ERR_ARGUMENTO);
    CONFERE(formato_decodificar_imagem(arquivo, NULL) == A1_ERR_ARGUMENTO);

    for (size_t q = 0U; q < 4U; q++) {
        quadrantes.quadrantes[q] = (BlocoAMBTC4x4){tons[q], tons[q], 0xFFFFU};
    }
    CONFERE(iniciar_escritor(&escritor, arquivo) == BITSTREAM_OK);
    CONFERE(v0_escrever_macrobloco(NULL, &quadrantes, 180U) == A1_ERR_ARGUMENTO);
    CONFERE(v0_escrever_macrobloco(&escritor, NULL, 180U) == A1_ERR_ARGUMENTO);
    CONFERE(v0_escrever_macrobloco(&escritor, &quadrantes, 179U) == A1_ERR_TOM_FORA_FAIXA);
    MacroblocoV0 invalido = {.modo = (V0Modo)2};
    CONFERE(v0_escrever_macrobloco(&escritor, &invalido, 180U) == A1_ERR_ARGUMENTO);
    invalido = (MacroblocoV0){.modo = V0_UM_TOM, .tom = 181U};
    CONFERE(v0_escrever_macrobloco(&escritor, &invalido, 180U) == A1_ERR_TOM_FORA_FAIXA);
    CONFERE(escritor.bits_escritos == 0U);
    CONFERE(v0_escrever_macrobloco(&escritor, &quadrantes, 180U) == A1_OK);
    CONFERE(escritor.bits_escritos == 65U);
    CONFERE(finalizar_escritor(&escritor) == BITSTREAM_OK);
    rewind(arquivo);
    conferir_payload(arquivo, esperado, sizeof esperado);
    rewind(arquivo);
    CONFERE(iniciar_leitor(&leitor, arquivo) == BITSTREAM_OK);
    CONFERE(v0_ler_macrobloco(NULL, 180U, &lido) == A1_ERR_ARGUMENTO);
    CONFERE(v0_ler_macrobloco(&leitor, 180U, NULL) == A1_ERR_ARGUMENTO);
    CONFERE(v0_ler_macrobloco(&leitor, 0U, &lido) == A1_ERR_MAXVAL);
    CONFERE(v0_ler_macrobloco(&leitor, 180U, &lido) == A1_OK);
    for (size_t q = 0U; q < 4U; q++) {
        CONFERE(lido.quadrantes[q].tom_alto == tons[q] && lido.quadrantes[q].tom_baixo == tons[q]);
    }
    CONFERE(finalizar_leitor(&leitor, true) == BITSTREAM_OK);
    fechar(arquivo);

    arquivo = arquivo_temporario();
    CONFERE(iniciar_escritor(&escritor, arquivo) == BITSTREAM_OK);
    for (size_t q = 0U; q < 4U; q++) {
        quadrantes.quadrantes[q] = (BlocoAMBTC4x4){180U, 0U, 0x3333U};
    }
    CONFERE(v0_escrever_macrobloco(&escritor, &quadrantes, 180U) == A1_OK);
    CONFERE(escritor.bits_escritos == 125U);
    CONFERE(finalizar_escritor(&escritor) == BITSTREAM_OK && escritor.bits_padding == 3U);
    rewind(arquivo);
    CONFERE(iniciar_leitor(&leitor, arquivo) == BITSTREAM_OK);
    CONFERE(v0_ler_macrobloco(&leitor, 180U, &lido) == A1_OK);
    for (size_t q = 0U; q < 4U; q++) {
        CONFERE(lido.quadrantes[q].tom_alto == 180U && lido.quadrantes[q].tom_baixo == 0U);
        CONFERE(lido.quadrantes[q].mapa == 0x3333U);
    }
    CONFERE(finalizar_leitor(&leitor, true) == BITSTREAM_OK);
    fechar(arquivo);

    /* Regressao: v0_codificar_base rejeita amostra > maxval, dimensoes e maxval invalidos sem escrever bytes. */
    {
        uint8_t raster[128U * 128U];
        struct pgm invalida = {PGM_FORMATO_P5, 128, 128, 180, raster};
        memset(raster, 180, sizeof raster);
        raster[sizeof raster - 1U] = 181U;
        arquivo = arquivo_temporario();
        CONFERE(v0_codificar_base(&invalida, arquivo) == A1_ERR_TOM_FORA_FAIXA);
        CONFERE(ftell(arquivo) == 0L);
        raster[sizeof raster - 1U] = 180U;
        invalida.r = 64;
        CONFERE(v0_codificar_base(&invalida, arquivo) == A1_ERR_DIMENSOES);
        CONFERE(ftell(arquivo) == 0L);
        invalida.r = 128;
        invalida.mv = 0;
        CONFERE(v0_codificar_base(&invalida, arquivo) == A1_ERR_MAXVAL);
        invalida.mv = 256;
        CONFERE(v0_codificar_base(&invalida, arquivo) == A1_ERR_MAXVAL);
        CONFERE(ftell(arquivo) == 0L);
        fechar(arquivo);
    }
}

static void testar_dimensoes(void) {
    const int lados[] = {128, 256, 512, 1024};
    const uint8_t controles[] = {0x62, 0x6A, 0x72, 0x7A};
    const long tamanhos[] = {290L, 1154L, 4610L, 18434L};
    for (size_t i = 0U; i < 4U; i++) {
        size_t n = (size_t)lados[i] * (size_t)lados[i];
        struct pgm entrada = {PGM_FORMATO_P5, lados[i], lados[i], 255, malloc(n)};
        struct pgm saida = {0};
        FILE *arquivo = arquivo_temporario();
        CONFERE(entrada.pData != NULL);
        memset(entrada.pData, 255, n);
        CONFERE(v0_codificar_base(&entrada, arquivo) == A1_OK);
        CONFERE(ftell(arquivo) == tamanhos[i]);
        rewind(arquivo);
        CONFERE(fgetc(arquivo) == 0xAB && fgetc(arquivo) == controles[i]);
        rewind(arquivo);
        CONFERE(formato_decodificar_imagem(arquivo, &saida) == A1_OK);
        CONFERE(saida.c == lados[i] && saida.r == lados[i] && saida.mv == 255);
        CONFERE(memcmp(entrada.pData, saida.pData, n) == 0);
        pgm_liberar(&entrada);
        pgm_liberar(&saida);
        fechar(arquivo);
    }
}

static void testar_erro(const uint8_t *dados, size_t tamanho, A1Erro erro) {
    struct pgm preservada = {0};
    FILE *arquivo = arquivo_temporario();
    preservada.c = 17;
    CONFERE(fwrite(dados, 1U, tamanho, arquivo) == tamanho);
    rewind(arquivo);
    CONFERE(formato_decodificar_imagem(arquivo, &preservada) == erro);
    CONFERE(preservada.pData == NULL && preservada.c == 17);
    fechar(arquivo);
}

static void confira_tom_rec(const struct pgm *img, size_t y, size_t x, uint8_t tom) {
    CONFERE(img->pData[y * (size_t)img->c + x] == tom);
}

static bool existe(const char *caminho) {
    FILE *arquivo = fopen(caminho, "rb");
    if (arquivo == NULL) {
        return false;
    }
    fechar(arquivo);
    return true;
}

static void testar_misto_e_erros(void) {
    const char *caminho = "build/v0_test_misto.bin";
    const char *destino = "build/v0_test_misto.pgm";
    const uint8_t cabecalho[] = {0xAB, 0x62};
    const uint8_t mapa_zero[] = {0xAB, 0x62, 0x80, 0x81, 0x00, 0x00}; /* modo 1, tons 1 e 2, mapa 0 */
    const uint8_t tom_invalido[] = {0xAB, 0x63, 0xB4, 0x5A, 0x80}; /* modo 0, tom 181 */
    uint8_t dados[302];
    MacroblocoV0 detalhado = criar_detalhado();
    EscritorBits escritor;
    struct pgm rec = {0};

    (void)remove(caminho);
    (void)remove(destino);
    FILE *arquivo = fopen(caminho, "wbx");
    CONFERE(arquivo != NULL);
    CONFERE(fwrite(cabecalho, 1U, sizeof cabecalho, arquivo) == sizeof cabecalho);
    CONFERE(iniciar_escritor(&escritor, arquivo) == BITSTREAM_OK);
    for (size_t i = 0U; i < 256U; i++) {
        MacroblocoV0 base = {.modo = V0_UM_TOM, .tom = (uint8_t)i};
        CONFERE(v0_escrever_macrobloco(&escritor, i == 17U ? &detalhado : &base, 255U) == A1_OK);
    }
    CONFERE(escritor.bits_escritos == 2390U);
    CONFERE(finalizar_escritor(&escritor) == BITSTREAM_OK && escritor.bits_padding == 2U);
    fechar(arquivo);
    CONFERE(system("./decoder build/v0_test_misto.bin build/v0_test_misto.pgm") == 0);
    CONFERE(pgm_ler(destino, &rec) == PGM_OK && rec.c == 128 && rec.r == 128 && rec.mv == 255);
    for (size_t y = 0U; y < 128U; y++) {
        for (size_t x = 0U; x < 128U; x++) {
            size_t bloco = (y / 8U) * 16U + x / 8U;
            size_t q = ((y % 8U) / 4U) * 2U + (x % 8U) / 4U;
            uint8_t tom = bloco == 17U ? pixel_detalhado(q, y % 4U * 4U + x % 4U) : (uint8_t)bloco;
            confira_tom_rec(&rec, y, x, tom);
        }
    }
    pgm_liberar(&rec);
    arquivo = fopen(caminho, "rb");
    CONFERE(arquivo != NULL);
    CONFERE(fread(dados, 1U, sizeof dados - 1U, arquivo) == sizeof dados - 1U);
    CONFERE(fgetc(arquivo) == EOF && feof(arquivo));
    CONFERE(iniciar_escritor(&escritor, arquivo) == BITSTREAM_OK);
    MacroblocoV0 base = {.modo = V0_UM_TOM};
    CONFERE(v0_escrever_macrobloco(&escritor, &base, 255U) == A1_ERR_IO);
    fechar(arquivo);

    const size_t valido = sizeof dados - 1U;
    testar_erro(dados, 0U, A1_ERR_CABECALHO_TRUNCADO);
    testar_erro(dados, 1U, A1_ERR_CABECALHO_TRUNCADO);
    testar_erro(dados, 2U, A1_ERR_PAYLOAD_TRUNCADO);
    testar_erro(dados, 27U, A1_ERR_PAYLOAD_TRUNCADO); /* termina dentro do modo detalhado */
    testar_erro(dados, valido - 1U, A1_ERR_PAYLOAD_TRUNCADO);
    dados[valido - 1U] |= 1U;
    testar_erro(dados, valido, A1_ERR_PADDING);
    dados[valido - 1U] &= 0xFEU;
    dados[valido] = 0U;
    testar_erro(dados, sizeof dados, A1_ERR_BYTES_EXTRAS);
    dados[0] = 0xAAU;
    testar_erro(dados, valido, A1_ERR_ASSINATURA);
    dados[0] = 0xABU;
    dados[1] = 0xA2U; /* Versao 5 reservada; versao 4 pertence ao V1. */
    testar_erro(dados, valido, A1_ERR_VERSAO);
    const uint8_t codigos_invalidos[] = {0x60, 0x64, 0x66, 0x42, 0x22};
    for (size_t i = 0U; i < sizeof codigos_invalidos; i++) {
        dados[1] = codigos_invalidos[i];
        testar_erro(dados, valido, A1_ERR_BLOCO_NAO_SUPORTADO);
    }
    dados[1] = 0x63U;
    testar_erro(dados, 2U, A1_ERR_CABECALHO_TRUNCADO);
    dados[2] = 0U;
    testar_erro(dados, 3U, A1_ERR_MAXVAL);
    dados[2] = 255U;
    testar_erro(dados, 3U, A1_ERR_MAXVAL);
    testar_erro(mapa_zero, sizeof mapa_zero, A1_ERR_MAPA_NAO_CANONICO);
    testar_erro(tom_invalido, sizeof tom_invalido, A1_ERR_TOM_FORA_FAIXA);

    CONFERE(system("./decoder build/v0_test_misto.bin build/v0_test_misto.pgm") != 0);
    CONFERE(pgm_ler(destino, &rec) == PGM_OK);
    confira_tom_rec(&rec, 8U, 8U, 40U);
    pgm_liberar(&rec);
    CONFERE(remove(destino) == 0);
    arquivo = fopen(caminho, "wb");
    CONFERE(arquivo != NULL && formato_decodificar_imagem(arquivo, &rec) == A1_ERR_IO);
    CONFERE(fwrite(mapa_zero, 1U, sizeof mapa_zero, arquivo) == sizeof mapa_zero);
    fechar(arquivo);
    CONFERE(system("./decoder build/v0_test_misto.bin build/v0_test_misto.pgm") != 0 && !existe(destino));
    CONFERE(remove(caminho) == 0);
}

static uint8_t amostra_sintetica(size_t y, size_t x, unsigned int maxval) {
    if (y < 64U && x < 64U) {
        return (uint8_t)(maxval / 4U);
    }
    if (y < 64U) {
        return (uint8_t)((x - 64U) * maxval / 63U);
    }
    if (x < 64U) {
        return (uint8_t)(x < 29U ? 0U : maxval);
    }
    return (uint8_t)((17U * x + 29U * y + (x * y) % 47U) % (maxval + 1U));
}

static void testar_cli_base(int maxval, uint64_t sse_esperado, const char *linha_esperada) {
    const char *origem = "build/v0_test_entrada.pgm";
    const char *binario = "build/v0_test_base.bin";
    const char *destino = "build/v0_test_base.pgm";
    const char *csv = "build/v0_test_resultados.csv";
    uint8_t pixels[128U * 128U];
    struct pgm img = {PGM_FORMATO_P5, 128, 128, maxval, pixels};
    struct pgm rec = {0};
    uint64_t sse = 0U;
    unsigned int cabecalho = maxval == 255 ? 2U : 3U;
    unsigned int tamanho = cabecalho + 288U;

    (void)remove(origem);
    (void)remove(binario);
    (void)remove(destino);
    (void)remove(csv);
    for (size_t y = 0U; y < 128U; y++) {
        for (size_t x = 0U; x < 128U; x++) {
            pixels[y * 128U + x] = amostra_sintetica(y, x, (unsigned int)maxval);
        }
    }
    CONFERE(pgm_escrever(origem, &img, PGM_FORMATO_P5) == PGM_OK);
    CONFERE(system("./encoder build/v0_test_entrada.pgm build/v0_test_base.bin --formato v0 --corte media") != 0);
    CONFERE(system("./encoder build/v0_test_entrada.pgm build/v0_test_base.bin --corte otimo --formato v0") != 0);
    CONFERE(system("./encoder build/v0_test_entrada.pgm build/v0_test_base.bin --formato v0 --modo detalhado") != 0);
    CONFERE(system("./encoder build/v0_test_entrada.pgm build/v0_test_base.bin --formato v0 --formato a1") != 0);
    CONFERE(!existe(binario));
    CONFERE(system("./encoder build/v0_test_entrada.pgm build/v0_test_base.bin --formato v0") == 0);
    CONFERE(system("./encoder build/v0_test_entrada.pgm build/v0_test_base.bin --formato v0") != 0);
    CONFERE(system("./decoder build/v0_test_base.bin build/v0_test_base.pgm --formato") != 0);
    CONFERE(!existe(destino));
    CONFERE(system("./decoder build/v0_test_base.bin build/v0_test_base.pgm") == 0);
    CONFERE(pgm_ler(destino, &rec) == PGM_OK && rec.c == 128 && rec.r == 128 && rec.mv == maxval);
    CONFERE(system("./avaliador build/v0_test_entrada.pgm build/v0_test_base.pgm build/v0_test_base.bin "
                   "--csv build/v0_test_resultados.csv --parametros variante=V0-Base-B") == 0);
    FILE *csv_arquivo = fopen(csv, "r");
    char linha[256];
    CONFERE(csv_arquivo != NULL);
    CONFERE(fgets(linha, sizeof linha, csv_arquivo) != NULL &&
            strcmp(linha, "imagem,largura,altura,bytes,bpp,mse,psnr,parametros\n") == 0);
    CONFERE(fgets(linha, sizeof linha, csv_arquivo) != NULL && strcmp(linha, linha_esperada) == 0);
    CONFERE(fgetc(csv_arquivo) == EOF && feof(csv_arquivo));
    fechar(csv_arquivo);

    uint8_t bytes[291];
    FILE *arquivo = fopen(binario, "rb");
    CONFERE(arquivo != NULL);
    CONFERE(fread(bytes, 1U, sizeof bytes, arquivo) == tamanho && fgetc(arquivo) == EOF);
    CONFERE(bytes[0] == 0xAB && bytes[1] == (maxval == 255 ? 0x62 : 0x63));
    if (maxval != 255) {
        CONFERE(bytes[2] == (uint8_t)maxval);
    }
    CONFERE(8U * tamanho <= 128U * 128U);
    fechar(arquivo);
    size_t pos = (size_t)cabecalho * 8U;
    for (size_t y = 0U; y < 128U; y += 8U) {
        for (size_t x = 0U; x < 128U; x += 8U) {
            unsigned int soma = 0U, codigo = 0U;
            for (size_t dy = 0U; dy < 8U; dy++) {
                for (size_t dx = 0U; dx < 8U; dx++) {
                    soma += pixels[(y + dy) * 128U + x + dx];
                }
            }
            for (unsigned int bit = 0U; bit < 9U; bit++, pos++) {
                codigo = 2U * codigo + (((unsigned int)bytes[pos / 8U] >> (7U - pos % 8U)) & 1U);
            }
            unsigned int tom = (unsigned int)((double)soma / 64.0 + 0.5);
            CONFERE(codigo == tom); /* o nono bit do código (flag) é sempre 0 */
            for (size_t dy = 0U; dy < 8U; dy++) {
                for (size_t dx = 0U; dx < 8U; dx++) {
                    size_t i = (y + dy) * 128U + x + dx;
                    CONFERE(rec.pData[i] == tom);
                    sse += erro_quadratico(pixels[i], rec.pData[i]);
                }
            }
        }
    }
    CONFERE(pos == 8U * tamanho && sse == sse_esperado);
    printf("V0 sintetica maxval=%d: %u bytes, SSE=%" PRIu64 "\n", maxval, tamanho, sse);
    pgm_liberar(&rec);
    CONFERE(remove(origem) == 0 && remove(binario) == 0 && remove(destino) == 0 && remove(csv) == 0);
}

static void testar_cli_volente(void) {
    const char *origem = "build/v0_test_volente_entrada.pgm";
    const char *base_bin = "build/v0_test_volente_base.bin";
    const char *volente_bin = "build/v0_test_volente.bin";
    const char *base_pgm = "build/v0_test_volente_base.pgm";
    const char *volente_pgm = "build/v0_test_volente.pgm";
    const char *protegido = "build/v0_test_volente_existente.bin";
    uint8_t pixels[128U * 128U];
    struct pgm entrada = {PGM_FORMATO_P5, 128, 128, 255, pixels};
    struct pgm base = {0}, volante = {0};
    uint64_t sse_base = 0U, sse_volente = 0U;
    for (size_t i = 0U; i < sizeof pixels; i++) {
        pixels[i] = 128U;
    }
    const uint8_t tons[] = {20U, 40U, 80U, 120U};
    for (size_t y = 0U; y < 8U; y++) {
        for (size_t x = 0U; x < 8U; x++) {
            pixels[y * 128U + x] = tons[(y / 4U) * 2U + x / 4U];
        }
    }
    CONFERE(pgm_escrever(origem, &entrada, PGM_FORMATO_P5) == PGM_OK);
    CONFERE(system("./encoder build/v0_test_volente_entrada.pgm build/v0_test_volente_base.bin --formato v0") == 0);
    CONFERE(system("./encoder build/v0_test_volente_entrada.pgm build/v0_test_volente.bin --formato v0 --volente guloso") == 0);
    CONFERE(system("./decoder build/v0_test_volente_base.bin build/v0_test_volente_base.pgm") == 0);
    CONFERE(system("./decoder build/v0_test_volente.bin build/v0_test_volente.pgm") == 0);
    CONFERE(pgm_ler(base_pgm, &base) == PGM_OK && pgm_ler(volente_pgm, &volante) == PGM_OK);
    CONFERE(base.c == 128 && base.r == 128 && base.mv == 255);
    CONFERE(volante.c == 128 && volante.r == 128 && volante.mv == 255);
    for (size_t i = 0U; i < sizeof pixels; i++) {
        sse_base += erro_quadratico(pixels[i], base.pData[i]);
        sse_volente += erro_quadratico(pixels[i], volante.pData[i]);
    }
    CONFERE(sse_base == UINT64_C(94400) && sse_volente == 0U);
    CONFERE(sse_volente <= sse_base);
    FILE *arquivo = fopen(volente_bin, "rb");
    CONFERE(arquivo != NULL);
    CONFERE(fgetc(arquivo) == 0xAB && fgetc(arquivo) == 0x62);
    LeitorBits leitor;
    uint32_t modo = 0U;
    CONFERE(iniciar_leitor(&leitor, arquivo) == BITSTREAM_OK);
    CONFERE(ler_bits(&leitor, 1U, &modo) == BITSTREAM_OK && modo == V0_DETALHADO);
    CONFERE(fclose(arquivo) == 0);
    long base_bytes = 0L, volante_bytes = 0L;
    arquivo = fopen(base_bin, "rb");
    CONFERE(arquivo != NULL && fseek(arquivo, 0L, SEEK_END) == 0);
    base_bytes = ftell(arquivo);
    CONFERE(fclose(arquivo) == 0);
    arquivo = fopen(volente_bin, "rb");
    CONFERE(arquivo != NULL && fseek(arquivo, 0L, SEEK_END) == 0);
    volante_bytes = ftell(arquivo);
    CONFERE(fclose(arquivo) == 0);
    CONFERE(base_bytes == 290L && volante_bytes == 297L);
    CONFERE(8L * volante_bytes <= 128L * 128L);
    FILE *existente = fopen(protegido, "wb");
    CONFERE(existente != NULL && fwrite("KEEP", 1U, 4U, existente) == 4U);
    CONFERE(fclose(existente) == 0);
    CONFERE(system("./encoder build/v0_test_volente_entrada.pgm build/v0_test_volente_existente.bin --formato v0 --volente guloso") != 0);
    existente = fopen(protegido, "rb");
    char preservado[5] = {0};
    CONFERE(existente != NULL && fread(preservado, 1U, 4U, existente) == 4U);
    CONFERE(fgetc(existente) == EOF && fclose(existente) == 0);
    CONFERE(memcmp(preservado, "KEEP", 4U) == 0);
    CONFERE(remove(protegido) == 0);
    pgm_liberar(&base);
    pgm_liberar(&volante);
    CONFERE(remove(origem) == 0 && remove(base_bin) == 0 && remove(volente_bin) == 0);
    CONFERE(remove(base_pgm) == 0 && remove(volente_pgm) == 0);

    /* Cabeçalho com maxval explícito segue o mesmo orçamento e custo de 56 bits. */
    entrada.mv = 180;
    CONFERE(pgm_escrever(origem, &entrada, PGM_FORMATO_P5) == PGM_OK);
    CONFERE(system("./encoder build/v0_test_volente_entrada.pgm build/v0_test_volente.bin --formato v0 --volente guloso") == 0);
    CONFERE(system("./decoder build/v0_test_volente.bin build/v0_test_volente.pgm") == 0);
    arquivo = fopen(volente_bin, "rb");
    CONFERE(arquivo != NULL && fgetc(arquivo) == 0xAB && fgetc(arquivo) == 0x63 && fgetc(arquivo) == 180);
    CONFERE(fclose(arquivo) == 0);
    arquivo = fopen(volente_bin, "rb");
    CONFERE(arquivo != NULL && fseek(arquivo, 0L, SEEK_END) == 0 && ftell(arquivo) == 298L);
    CONFERE(fclose(arquivo) == 0);
    CONFERE(pgm_ler(volente_pgm, &volante) == PGM_OK && volante.mv == 180);
    pgm_liberar(&volante);
    CONFERE(remove(origem) == 0 && remove(volente_bin) == 0 && remove(volente_pgm) == 0);
}

int main(void) {
    testar_vetores();
    testar_faixa_e_argumentos();
    testar_dimensoes();
    testar_misto_e_erros();
    testar_cli_base(255, UINT64_C(30362664),
                    "v0_test_entrada.pgm,128,128,290,0.141602,1853.1899,15.451604,variante=V0-Base-B\n");
    testar_cli_base(180, UINT64_C(15131414),
                    "v0_test_entrada.pgm,128,128,291,0.142090,923.5482,18.476208,variante=V0-Base-B\n");
    testar_cli_volente();
    printf("V0: %u verificacoes, 0 falhas\n", verificacoes);
    return EXIT_SUCCESS;
}
