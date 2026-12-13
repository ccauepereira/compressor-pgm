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

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "formato/bitstream.h"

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

/*
 * Cria um arquivo temporario em memoria/disco via tmpfile contendo exatamente
 * os bytes fornecidos, reposicionado para o inicio.
 */
static FILE *criar_arquivo_com_bytes(const uint8_t *bytes, size_t quantidade) {
    FILE *arquivo = tmpfile();
    if (arquivo == NULL) {
        return NULL;
    }
    if (quantidade > 0U && fwrite(bytes, 1U, quantidade, arquivo) != quantidade) {
        fclose(arquivo);
        return NULL;
    }
    if (fflush(arquivo) == EOF) {
        fclose(arquivo);
        return NULL;
    }
    rewind(arquivo);
    return arquivo;
}

/* Confere se um arquivo a partir do inicio contem exatamente os bytes esperados. */
static bool conferir_bytes_arquivo(FILE *arquivo,
                                   const uint8_t *esperados,
                                   size_t quantidade) {
    size_t indice;

    rewind(arquivo);
    for (indice = 0U; indice < quantidade; indice++) {
        int lido = fgetc(arquivo);
        if (lido == EOF || (uint8_t)lido != esperados[indice]) {
            return false;
        }
    }
    return fgetc(arquivo) == EOF && ferror(arquivo) == 0;
}

static void testar_exemplo_0xb8(ResultadoTestes *resultado) {
    // Cauê: 101 (3 bits) + 11 (2 bits) + padding 000 -> 10111000 = 0xB8.
    const uint8_t esperado[1] = {0xB8U};
    FILE *arquivo;
    EscritorBits escritor;
    LeitorBits leitor;
    uint32_t campo1 = 0U;
    uint32_t campo2 = 0U;

    arquivo = tmpfile();
    verificar(resultado, arquivo != NULL, "abrir tmpfile para exemplo 0xB8");
    if (arquivo == NULL) {
        return;
    }

    verificar(resultado,
              iniciar_escritor(&escritor, arquivo) == BITSTREAM_OK,
              "iniciar escritor para exemplo 0xB8");
    verificar(resultado,
              escrever_bits(&escritor, 5U, 3U) == BITSTREAM_OK,
              "escrever 101 em 3 bits");
    verificar(resultado,
              escrever_bits(&escritor, 3U, 2U) == BITSTREAM_OK,
              "escrever 11 em 2 bits");
    verificar(resultado,
              finalizar_escritor(&escritor) == BITSTREAM_OK,
              "finalizar escritor para exemplo 0xB8");
    verificar(resultado, escritor.bits_escritos == 5U, "5 bits escritos em 0xB8");
    verificar(resultado, escritor.bits_padding == 3U, "3 bits de padding em 0xB8");
    verificar(resultado, escritor.bytes_escritos == 1U, "1 byte fisico em 0xB8");
    verificar(resultado,
              conferir_bytes_arquivo(arquivo, esperado, sizeof(esperado)),
              "bytes em disco iguais a 0xB8");
    fclose(arquivo);

    // Cauê: leitura independente montando o byte 0xB8 diretamente sem o escritor.
    arquivo = criar_arquivo_com_bytes(esperado, sizeof(esperado));
    verificar(resultado, arquivo != NULL, "criar arquivo direto com 0xB8");
    if (arquivo == NULL) {
        return;
    }

    verificar(resultado,
              iniciar_leitor(&leitor, arquivo) == BITSTREAM_OK,
              "iniciar leitor para 0xB8");
    verificar(resultado,
              ler_bits(&leitor, 3U, &campo1) == BITSTREAM_OK && campo1 == 5U,
              "ler 3 bits de 0xB8 == 101 (5)");
    verificar(resultado,
              ler_bits(&leitor, 2U, &campo2) == BITSTREAM_OK && campo2 == 3U,
              "ler 2 bits de 0xB8 == 11 (3)");
    verificar(resultado,
              finalizar_leitor(&leitor, true) == BITSTREAM_OK,
              "finalizar leitor de 0xB8 com EOF estrito");
    verificar(resultado, leitor.bits_lidos == 5U, "5 bits lidos de 0xB8");
    verificar(resultado, leitor.bits_padding_lidos == 3U, "3 bits de padding lidos");
    verificar(resultado, leitor.bytes_lidos == 1U, "1 byte fisico lido de 0xB8");
    fclose(arquivo);
}

static void testar_bloco_ambtc_figura3(ResultadoTestes *resultado) {
    // Cauê: bloco da Figura 3 do PDF: a=194 (0xC2), b=25 (0x19), mapa=0xC711.
    const uint8_t esperado[4] = {0xC2U, 0x19U, 0xC7U, 0x11U};
    const uint8_t mapa_bits[16] = {
        1U, 1U, 0U, 0U,
        0U, 1U, 1U, 1U,
        0U, 0U, 0U, 1U,
        0U, 0U, 0U, 1U
    };
    FILE *arquivo;
    EscritorBits escritor;
    LeitorBits leitor;
    uint8_t tom_a = 0U;
    uint8_t tom_b = 0U;
    uint32_t mapa = 0U;
    size_t i;

    arquivo = tmpfile();
    verificar(resultado, arquivo != NULL, "abrir tmpfile para bloco AMBTC");
    if (arquivo == NULL) {
        return;
    }

    verificar(resultado,
              iniciar_escritor(&escritor, arquivo) == BITSTREAM_OK,
              "iniciar escritor para bloco AMBTC");
    verificar(resultado,
              escrever_byte(&escritor, 194U) == BITSTREAM_OK,
              "escrever tom alto a=194");
    verificar(resultado,
              escrever_byte(&escritor, 25U) == BITSTREAM_OK,
              "escrever tom baixo b=25");
    for (i = 0U; i < 16U; i++) {
        verificar(resultado,
                  escrever_bits(&escritor, mapa_bits[i], 1U) == BITSTREAM_OK,
                  "escrever bit do mapa 4x4");
    }
    verificar(resultado,
              finalizar_escritor(&escritor) == BITSTREAM_OK,
              "finalizar escritor do bloco AMBTC");
    verificar(resultado, escritor.bits_escritos == 32U, "32 bits no bloco AMBTC");
    verificar(resultado, escritor.bits_padding == 0U, "0 bits de padding no bloco");
    verificar(resultado,
              conferir_bytes_arquivo(arquivo, esperado, sizeof(esperado)),
              "bytes do bloco AMBTC iguais a C2 19 C7 11");
    fclose(arquivo);

    arquivo = criar_arquivo_com_bytes(esperado, sizeof(esperado));
    verificar(resultado, arquivo != NULL, "criar arquivo direto C2 19 C7 11");
    if (arquivo == NULL) {
        return;
    }

    verificar(resultado,
              iniciar_leitor(&leitor, arquivo) == BITSTREAM_OK,
              "iniciar leitor do bloco AMBTC");
    verificar(resultado,
              ler_byte(&leitor, &tom_a) == BITSTREAM_OK && tom_a == 194U,
              "ler tom alto a=194");
    verificar(resultado,
              ler_byte(&leitor, &tom_b) == BITSTREAM_OK && tom_b == 25U,
              "ler tom baixo b=25");
    verificar(resultado,
              ler_bits(&leitor, 16U, &mapa) == BITSTREAM_OK && mapa == 0xC711U,
              "ler mapa 4x4 de 16 bits == 0xC711");
    verificar(resultado,
              finalizar_leitor(&leitor, true) == BITSTREAM_OK,
              "finalizar leitor do bloco AMBTC");
    fclose(arquivo);
}

static void testar_cruzamento_de_bytes(ResultadoTestes *resultado) {
    /* Caso A (3 + 5 = 8 bits -> 0xA5, referencia herdada de test_primitives). */
    const uint8_t esperado_a[1] = {0xA5U};
    /* Caso B (3 + 8 + 13 = 24 bits -> 0xB4 0xB9 0x5A). */
    const uint8_t esperado_b[3] = {0xB4U, 0xB9U, 0x5AU};
    /* Caso C (1 + 32 + 3 = 36 bits + 4 padding -> 0xC4 0xD5 0xE6 0xF7 0xA0). */
    const uint8_t esperado_c[5] = {0xC4U, 0xD5U, 0xE6U, 0xF7U, 0xA0U};
    FILE *arquivo;
    EscritorBits escritor;
    LeitorBits leitor;
    uint32_t v1 = 0U;
    uint32_t v2 = 0U;
    uint32_t v3 = 0U;
    uint32_t v_zero = 99U;

    /* Caso A */
    arquivo = tmpfile();
    verificar(resultado, arquivo != NULL, "tmpfile caso A");
    if (arquivo != NULL) {
        verificar(resultado, iniciar_escritor(&escritor, arquivo) == BITSTREAM_OK, "iniciar A");
        verificar(resultado, escrever_bits(&escritor, 5U, 3U) == BITSTREAM_OK, "A: 5 em 3b");
        verificar(resultado, escrever_bits(&escritor, 0U, 0U) == BITSTREAM_OK, "A: 0 em 0b");
        verificar(resultado, escrever_bits(&escritor, 5U, 5U) == BITSTREAM_OK, "A: 5 em 5b");
        verificar(resultado, finalizar_escritor(&escritor) == BITSTREAM_OK, "finalizar A");
        verificar(resultado, conferir_bytes_arquivo(arquivo, esperado_a, sizeof(esperado_a)), "A == 0xA5");

        rewind(arquivo);
        verificar(resultado, iniciar_leitor(&leitor, arquivo) == BITSTREAM_OK, "iniciar leitor A");
        verificar(resultado, ler_bits(&leitor, 3U, &v1) == BITSTREAM_OK && v1 == 5U, "ler A v1");
        verificar(resultado, ler_bits(&leitor, 0U, &v_zero) == BITSTREAM_OK && v_zero == 0U, "ler A 0b");
        verificar(resultado, ler_bits(&leitor, 5U, &v2) == BITSTREAM_OK && v2 == 5U, "ler A v2");
        verificar(resultado, finalizar_leitor(&leitor, true) == BITSTREAM_OK, "finalizar leitor A");
        fclose(arquivo);
    }

    /* Caso B */
    arquivo = tmpfile();
    verificar(resultado, arquivo != NULL, "tmpfile caso B");
    if (arquivo != NULL) {
        verificar(resultado, iniciar_escritor(&escritor, arquivo) == BITSTREAM_OK, "iniciar B");
        verificar(resultado, escrever_bits(&escritor, 5U, 3U) == BITSTREAM_OK, "B: 5 em 3b");
        verificar(resultado, escrever_bits(&escritor, 0xA5U, 8U) == BITSTREAM_OK, "B: 0xA5 em 8b");
        verificar(resultado, escrever_bits(&escritor, 0x195AU, 13U) == BITSTREAM_OK, "B: 0x195A em 13b");
        verificar(resultado, finalizar_escritor(&escritor) == BITSTREAM_OK, "finalizar B");
        verificar(resultado, conferir_bytes_arquivo(arquivo, esperado_b, sizeof(esperado_b)), "B == B4 B9 5A");

        rewind(arquivo);
        verificar(resultado, iniciar_leitor(&leitor, arquivo) == BITSTREAM_OK, "iniciar leitor B");
        verificar(resultado, ler_bits(&leitor, 3U, &v1) == BITSTREAM_OK && v1 == 5U, "ler B v1");
        verificar(resultado, ler_bits(&leitor, 8U, &v2) == BITSTREAM_OK && v2 == 0xA5U, "ler B v2");
        verificar(resultado, ler_bits(&leitor, 13U, &v3) == BITSTREAM_OK && v3 == 0x195AU, "ler B v3");
        verificar(resultado, finalizar_leitor(&leitor, true) == BITSTREAM_OK, "finalizar leitor B");
        fclose(arquivo);
    }

    /* Caso C: campo de 32 bits desalinhado cruzando 5 bytes */
    arquivo = tmpfile();
    verificar(resultado, arquivo != NULL, "tmpfile caso C");
    if (arquivo != NULL) {
        verificar(resultado, iniciar_escritor(&escritor, arquivo) == BITSTREAM_OK, "iniciar C");
        verificar(resultado, escrever_bits(&escritor, 1U, 1U) == BITSTREAM_OK, "C: 1 em 1b");
        verificar(resultado, escrever_bits(&escritor, 0x89ABCDEFU, 32U) == BITSTREAM_OK, "C: 32b");
        verificar(resultado, escrever_bits(&escritor, 2U, 3U) == BITSTREAM_OK, "C: 2 em 3b");
        verificar(resultado, finalizar_escritor(&escritor) == BITSTREAM_OK, "finalizar C");
        verificar(resultado, escritor.bits_escritos == 36U, "C: 36 bits escritos");
        verificar(resultado, escritor.bits_padding == 4U, "C: 4 bits de padding");
        verificar(resultado, escritor.bytes_escritos == 5U, "C: 5 bytes escritos");
        verificar(resultado, conferir_bytes_arquivo(arquivo, esperado_c, sizeof(esperado_c)), "C == C4 D5 E6 F7 A0");

        rewind(arquivo);
        verificar(resultado, iniciar_leitor(&leitor, arquivo) == BITSTREAM_OK, "iniciar leitor C");
        verificar(resultado, ler_bits(&leitor, 1U, &v1) == BITSTREAM_OK && v1 == 1U, "ler C v1");
        verificar(resultado, ler_bits(&leitor, 32U, &v2) == BITSTREAM_OK && v2 == 0x89ABCDEFU, "ler C 32b");
        verificar(resultado, ler_bits(&leitor, 3U, &v3) == BITSTREAM_OK && v3 == 2U, "ler C v3");
        verificar(resultado, finalizar_leitor(&leitor, true) == BITSTREAM_OK, "finalizar leitor C");
        fclose(arquivo);
    }
}

static void testar_alinhamento_intermediario(ResultadoTestes *resultado) {
    /* 101 (3 bits) + alinhamento (5 zeros -> 0xA0) + 0x5C (8 bits). */
    const uint8_t esperado[2] = {0xA0U, 0x5CU};
    const uint8_t padding_ruim[2] = {0xA1U, 0x5CU};
    FILE *arquivo;
    EscritorBits escritor;
    LeitorBits leitor;
    uint32_t campo = 0U;
    uint8_t byte = 0U;

    arquivo = tmpfile();
    verificar(resultado, arquivo != NULL, "tmpfile alinhamento");
    if (arquivo != NULL) {
        verificar(resultado, iniciar_escritor(&escritor, arquivo) == BITSTREAM_OK, "iniciar alinhamento");
        verificar(resultado, escrever_bits(&escritor, 5U, 3U) == BITSTREAM_OK, "escrever 101");
        verificar(resultado, alinhar_escritor_byte(&escritor) == BITSTREAM_OK, "alinhar escritor");
        verificar(resultado, escrever_byte(&escritor, 0x5CU) == BITSTREAM_OK, "escrever 0x5C");
        verificar(resultado, finalizar_escritor(&escritor) == BITSTREAM_OK, "finalizar alinhamento");
        verificar(resultado, escritor.bits_escritos == 11U, "11 bits logicos");
        verificar(resultado, escritor.bits_padding == 5U, "5 bits de padding intermediario");
        verificar(resultado, conferir_bytes_arquivo(arquivo, esperado, sizeof(esperado)), "bytes A0 5C");

        rewind(arquivo);
        verificar(resultado, iniciar_leitor(&leitor, arquivo) == BITSTREAM_OK, "iniciar leitor alinhamento");
        verificar(resultado, ler_bits(&leitor, 3U, &campo) == BITSTREAM_OK && campo == 5U, "ler 101");
        verificar(resultado, alinhar_leitor_byte(&leitor) == BITSTREAM_OK, "alinhar leitor");
        verificar(resultado, ler_byte(&leitor, &byte) == BITSTREAM_OK && byte == 0x5CU, "ler 0x5C");
        verificar(resultado, finalizar_leitor(&leitor, true) == BITSTREAM_OK, "finalizar leitor alinhamento");
        fclose(arquivo);
    }

    arquivo = criar_arquivo_com_bytes(padding_ruim, sizeof(padding_ruim));
    verificar(resultado, arquivo != NULL, "criar arquivo alinhamento ruim");
    if (arquivo != NULL) {
        verificar(resultado, iniciar_leitor(&leitor, arquivo) == BITSTREAM_OK, "iniciar alinhamento ruim");
        verificar(resultado, ler_bits(&leitor, 3U, &campo) == BITSTREAM_OK && campo == 5U, "ler 101 ruim");
        verificar(resultado,
                  alinhar_leitor_byte(&leitor) == BITSTREAM_ERR_PADDING,
                  "rejeitar padding invalido no alinhamento intermediario");
        fclose(arquivo);
    }
}

static void testar_validacoes_largura_e_valor(ResultadoTestes *resultado) {
    FILE *arquivo;
    EscritorBits escritor;
    LeitorBits leitor;
    uint32_t valor = 0U;

    /* Valor 8 nao cabe em 3 bits (faixa valida: 0..7). */
    arquivo = tmpfile();
    verificar(resultado, arquivo != NULL, "tmpfile valor 8 em 3 bits");
    if (arquivo != NULL) {
        verificar(resultado, iniciar_escritor(&escritor, arquivo) == BITSTREAM_OK, "iniciar 8 em 3b");
        verificar(resultado,
                  escrever_bits(&escritor, 8U, 3U) == BITSTREAM_ERR_VALOR_INVALIDO,
                  "rejeitar valor 8 em 3 bits");
        verificar(resultado, escritor.bits_escritos == 0U, "nenhum bit gravado apos valor invalido");
        verificar(resultado,
                  finalizar_escritor(&escritor) == BITSTREAM_ERR_VALOR_INVALIDO,
                  "erro de valor invalido persiste na finalizacao");
        fclose(arquivo);
    }

    /* Valor 1 nao cabe em 0 bits. */
    arquivo = tmpfile();
    verificar(resultado, arquivo != NULL, "criar arquivo temporário");
    if (arquivo != NULL) {
        iniciar_escritor(&escritor, arquivo);
        verificar(resultado,
                  escrever_bits(&escritor, 1U, 0U) == BITSTREAM_ERR_VALOR_INVALIDO,
                  "rejeitar valor 1 em 0 bits");
        fclose(arquivo);
    }

    /* Valor 256 nao cabe em 8 bits. */
    arquivo = tmpfile();
    verificar(resultado, arquivo != NULL, "criar arquivo temporário");
    if (arquivo != NULL) {
        iniciar_escritor(&escritor, arquivo);
        verificar(resultado,
                  escrever_bits(&escritor, 256U, 8U) == BITSTREAM_ERR_VALOR_INVALIDO,
                  "rejeitar valor 256 em 8 bits");
        fclose(arquivo);
    }

    /* Largura 33 excede BITSTREAM_MAX_BITS na escrita e na leitura. */
    arquivo = tmpfile();
    verificar(resultado, arquivo != NULL, "criar arquivo temporário");
    if (arquivo != NULL) {
        iniciar_escritor(&escritor, arquivo);
        verificar(resultado,
                  escrever_bits(&escritor, 0U, 33U) == BITSTREAM_ERR_LARGURA_INVALIDA,
                  "rejeitar largura 33 na escrita");
        rewind(arquivo);
        iniciar_leitor(&leitor, arquivo);
        verificar(resultado,
                  ler_bits(&leitor, 33U, &valor) == BITSTREAM_ERR_LARGURA_INVALIDA,
                  "rejeitar largura 33 na leitura");
        fclose(arquivo);
    }
}

static void testar_leitura_truncada(ResultadoTestes *resultado) {
    const uint8_t um_byte[1] = {0xB8U};
    FILE *arquivo;
    LeitorBits leitor;
    uint32_t valor = 123U;

    /* Pedir 9 bits de um arquivo de 1 byte. */
    arquivo = criar_arquivo_com_bytes(um_byte, sizeof(um_byte));
    verificar(resultado, arquivo != NULL, "criar arquivo temporário");
    if (arquivo != NULL) {
        iniciar_leitor(&leitor, arquivo);
        verificar(resultado,
                  ler_bits(&leitor, 9U, &valor) == BITSTREAM_ERR_EOF && valor == 0U,
                  "leitura truncada ao pedir 9 bits de 1 byte");
        verificar(resultado,
                  finalizar_leitor(&leitor, true) == BITSTREAM_ERR_EOF,
                  "erro EOF preservado na finalizacao");
        fclose(arquivo);
    }

    /* Arquivo vazio ao pedir 1 bit. */
    arquivo = criar_arquivo_com_bytes(um_byte, 0U);
    verificar(resultado, arquivo != NULL, "criar arquivo temporário");
    if (arquivo != NULL) {
        iniciar_leitor(&leitor, arquivo);
        verificar(resultado,
                  ler_bits(&leitor, 1U, &valor) == BITSTREAM_ERR_EOF,
                  "leitura truncada em arquivo vazio");
        fclose(arquivo);
    }

    /* Arquivo vazio finalizado sem ler nada deve ser valido. */
    arquivo = criar_arquivo_com_bytes(um_byte, 0U);
    verificar(resultado, arquivo != NULL, "criar arquivo temporário");
    if (arquivo != NULL) {
        iniciar_leitor(&leitor, arquivo);
        verificar(resultado,
                  finalizar_leitor(&leitor, true) == BITSTREAM_OK,
                  "arquivo vazio valido quando nenhum bit e solicitado");
        fclose(arquivo);
    }

    /* Ler 5 bits com sucesso e depois pedir mais 4 bits de 1 byte. */
    arquivo = criar_arquivo_com_bytes(um_byte, sizeof(um_byte));
    verificar(resultado, arquivo != NULL, "criar arquivo temporário");
    if (arquivo != NULL) {
        iniciar_leitor(&leitor, arquivo);
        verificar(resultado,
                  ler_bits(&leitor, 5U, &valor) == BITSTREAM_OK && valor == 23U,
                  "ler 5 bits iniciais de 0xB8 (10111 == 23)");
        verificar(resultado,
                  ler_bits(&leitor, 4U, &valor) == BITSTREAM_ERR_EOF,
                  "leitura truncada ao pedir mais 4 bits");
        fclose(arquivo);
    }
}

static void testar_padding_e_bytes_extras(ResultadoTestes *resultado) {
    /* Bits invalidos em cada uma das 3 posicoes de padding apos ler 5 bits. */
    const uint8_t casos_padding[3] = {0xB9U, 0xBAU, 0xBCU};
    const uint8_t padding_e_sobra[2] = {0xB9U, 0x00U};
    const uint8_t sobra_zero[2] = {0xB8U, 0x00U};
    const uint8_t sobra_ff[2] = {0xB8U, 0xFFU};
    size_t i;
    FILE *arquivo;
    LeitorBits leitor;
    uint32_t c1 = 0U;
    uint32_t c2 = 0U;

    for (i = 0U; i < 3U; i++) {
        arquivo = criar_arquivo_com_bytes(&casos_padding[i], 1U);
        verificar(resultado, arquivo != NULL, "criar arquivo temporário");
        if (arquivo != NULL) {
            iniciar_leitor(&leitor, arquivo);
            verificar(resultado, ler_bits(&leitor, 3U, &c1) == BITSTREAM_OK && c1 == 5U, "padding: c1");
            verificar(resultado, ler_bits(&leitor, 2U, &c2) == BITSTREAM_OK && c2 == 3U, "padding: c2");
            verificar(resultado,
                      finalizar_leitor(&leitor, true) == BITSTREAM_ERR_PADDING,
                      "rejeitar bit nao-zero no padding");
            fclose(arquivo);
        }
    }

    /* Padding invalido junto com byte extra: erro de padding nao pode ser sobrescrito. */
    arquivo = criar_arquivo_com_bytes(padding_e_sobra, sizeof(padding_e_sobra));
    verificar(resultado, arquivo != NULL, "criar arquivo temporário");
    if (arquivo != NULL) {
        iniciar_leitor(&leitor, arquivo);
        ler_bits(&leitor, 3U, &c1);
        ler_bits(&leitor, 2U, &c2);
        verificar(resultado,
                  finalizar_leitor(&leitor, true) == BITSTREAM_ERR_PADDING,
                  "erro de padding prevalece sobre byte extra");
        fclose(arquivo);
    }

    /* Byte extra 0x00 com EOF estrito. */
    arquivo = criar_arquivo_com_bytes(sobra_zero, sizeof(sobra_zero));
    verificar(resultado, arquivo != NULL, "criar arquivo temporário");
    if (arquivo != NULL) {
        iniciar_leitor(&leitor, arquivo);
        ler_bits(&leitor, 3U, &c1);
        ler_bits(&leitor, 2U, &c2);
        verificar(resultado,
                  finalizar_leitor(&leitor, true) == BITSTREAM_ERR_BYTES_EXTRAS,
                  "rejeitar byte extra 0x00 quando EOF e exigido");
        fclose(arquivo);
    }

    /* Byte extra 0xFF com EOF estrito. */
    arquivo = criar_arquivo_com_bytes(sobra_ff, sizeof(sobra_ff));
    verificar(resultado, arquivo != NULL, "criar arquivo temporário");
    if (arquivo != NULL) {
        iniciar_leitor(&leitor, arquivo);
        ler_bits(&leitor, 3U, &c1);
        ler_bits(&leitor, 2U, &c2);
        verificar(resultado,
                  finalizar_leitor(&leitor, true) == BITSTREAM_ERR_BYTES_EXTRAS,
                  "rejeitar byte extra 0xFF quando EOF e exigido");
        fclose(arquivo);
    }

    /* Byte extra 0xFF permitido quando exigir_fim_arquivo == false. */
    arquivo = criar_arquivo_com_bytes(sobra_ff, sizeof(sobra_ff));
    verificar(resultado, arquivo != NULL, "criar arquivo temporário");
    if (arquivo != NULL) {
        iniciar_leitor(&leitor, arquivo);
        ler_bits(&leitor, 3U, &c1);
        ler_bits(&leitor, 2U, &c2);
        verificar(resultado,
                  finalizar_leitor(&leitor, false) == BITSTREAM_OK,
                  "permitir bytes seguintes quando EOF nao e exigido");
        verificar(resultado,
                  fgetc(arquivo) == 0xFF,
                  "preservar proximo byte intacto no FILE *");
        fclose(arquivo);
    }
}

static void testar_contextos_intercalados(ResultadoTestes *resultado) {
    /*
     * Fluxo A: 101 (3b) + 11 (2b) -> 0xB8 (1 byte, 3 padding).
     * Fluxo B: 010 (3b) + 10101 (5b) + 1100 (4b) -> 01010101 11000000 = 0x55 0xC0.
     */
    const uint8_t esperado_a[1] = {0xB8U};
    const uint8_t esperado_b[2] = {0x55U, 0xC0U};
    FILE *arquivo_a;
    FILE *arquivo_b;
    EscritorBits escritor_a;
    EscritorBits escritor_b;
    LeitorBits leitor_a;
    LeitorBits leitor_b;
    uint32_t a1 = 0U, a2 = 0U;
    uint32_t b1 = 0U, b2 = 0U, b3 = 0U;

    arquivo_a = tmpfile();
    arquivo_b = tmpfile();
    verificar(resultado, arquivo_a != NULL && arquivo_b != NULL, "abrir dois tmpfiles");
    if (arquivo_a == NULL || arquivo_b == NULL) {
        if (arquivo_a != NULL) {
            fclose(arquivo_a);
        }
        if (arquivo_b != NULL) {
            fclose(arquivo_b);
        }
        return;
    }

    verificar(resultado, iniciar_escritor(&escritor_a, arquivo_a) == BITSTREAM_OK, "iniciar escritor A");
    verificar(resultado, iniciar_escritor(&escritor_b, arquivo_b) == BITSTREAM_OK, "iniciar escritor B");

    // Cauê: intercala gravacoes nos dois contextos para garantir independencia total.
    verificar(resultado, escrever_bits(&escritor_a, 5U, 3U) == BITSTREAM_OK, "intercalado A1");
    verificar(resultado, escrever_bits(&escritor_b, 2U, 3U) == BITSTREAM_OK, "intercalado B1");
    verificar(resultado, escrever_bits(&escritor_b, 21U, 5U) == BITSTREAM_OK, "intercalado B2");
    verificar(resultado, escrever_bits(&escritor_a, 3U, 2U) == BITSTREAM_OK, "intercalado A2");
    verificar(resultado, escrever_bits(&escritor_b, 12U, 4U) == BITSTREAM_OK, "intercalado B3");

    verificar(resultado, finalizar_escritor(&escritor_b) == BITSTREAM_OK, "finalizar escritor B");
    verificar(resultado, finalizar_escritor(&escritor_a) == BITSTREAM_OK, "finalizar escritor A");

    verificar(resultado,
              conferir_bytes_arquivo(arquivo_a, esperado_a, sizeof(esperado_a)),
              "arquivo A intacto (0xB8)");
    verificar(resultado,
              conferir_bytes_arquivo(arquivo_b, esperado_b, sizeof(esperado_b)),
              "arquivo B intacto (0x55 0xC0)");

    rewind(arquivo_a);
    rewind(arquivo_b);
    verificar(resultado, iniciar_leitor(&leitor_a, arquivo_a) == BITSTREAM_OK, "iniciar leitor A");
    verificar(resultado, iniciar_leitor(&leitor_b, arquivo_b) == BITSTREAM_OK, "iniciar leitor B");

    verificar(resultado, ler_bits(&leitor_b, 3U, &b1) == BITSTREAM_OK && b1 == 2U, "ler B1");
    verificar(resultado, ler_bits(&leitor_a, 3U, &a1) == BITSTREAM_OK && a1 == 5U, "ler A1");
    verificar(resultado, ler_bits(&leitor_b, 5U, &b2) == BITSTREAM_OK && b2 == 21U, "ler B2");
    verificar(resultado, ler_bits(&leitor_a, 2U, &a2) == BITSTREAM_OK && a2 == 3U, "ler A2");
    verificar(resultado, ler_bits(&leitor_b, 4U, &b3) == BITSTREAM_OK && b3 == 12U, "ler B3");

    verificar(resultado, finalizar_leitor(&leitor_a, true) == BITSTREAM_OK, "finalizar leitor A");
    verificar(resultado, finalizar_leitor(&leitor_b, true) == BITSTREAM_OK, "finalizar leitor B");
    verificar(resultado, leitor_a.bits_lidos == 5U && leitor_b.bits_lidos == 12U, "contadores independentes");

    /* Erro em um contexto nao afeta o outro. */
    rewind(arquivo_a);
    rewind(arquivo_b);
    iniciar_leitor(&leitor_a, arquivo_a);
    iniciar_leitor(&leitor_b, arquivo_b);
    verificar(resultado,
              ler_bits(&leitor_a, 9U, &a1) == BITSTREAM_ERR_EOF,
              "erro induzido no leitor A");
    verificar(resultado,
              ler_bits(&leitor_b, 12U, &b1) == BITSTREAM_OK && b1 == 0x55CU,
              "leitor B segue intacto apos erro no leitor A");
    verificar(resultado,
              finalizar_leitor(&leitor_b, true) == BITSTREAM_OK,
              "finalizar leitor B apos erro no leitor A");

    fclose(arquivo_a);
    fclose(arquivo_b);
}

static void testar_falhas_io_e_contrato(ResultadoTestes *resultado) {
    const char *caminho_io = "build/tmp_bitstream_io.bin";
    FILE *arquivo;
    EscritorBits escritor;
    LeitorBits leitor;
    uint32_t valor = 0U;
    uint8_t byte = 0U;

    /* Ponteiros nulos. */
    verificar(resultado, iniciar_escritor(NULL, NULL) == BITSTREAM_ERR_ARGUMENTO, "iniciar_escritor NULL");
    verificar(resultado, iniciar_leitor(NULL, NULL) == BITSTREAM_ERR_ARGUMENTO, "iniciar_leitor NULL");
    verificar(resultado, iniciar_escritor(&escritor, NULL) == BITSTREAM_ERR_ARGUMENTO, "escritor arquivo NULL");
    verificar(resultado, iniciar_leitor(&leitor, NULL) == BITSTREAM_ERR_ARGUMENTO, "leitor arquivo NULL");
    verificar(resultado, escrever_bits(NULL, 0U, 1U) == BITSTREAM_ERR_ARGUMENTO, "escrever_bits NULL");
    verificar(resultado, escrever_byte(NULL, 0U) == BITSTREAM_ERR_ARGUMENTO, "escrever_byte NULL");
    verificar(resultado, ler_bits(&leitor, 1U, NULL) == BITSTREAM_ERR_ARGUMENTO, "ler_bits saida NULL");
    verificar(resultado, ler_byte(&leitor, NULL) == BITSTREAM_ERR_ARGUMENTO, "ler_byte saida NULL");
    verificar(resultado, ler_byte(NULL, &byte) == BITSTREAM_ERR_ARGUMENTO, "ler_byte leitor NULL");

    /* Uso apos finalizacao. */
    arquivo = tmpfile();
    verificar(resultado, arquivo != NULL, "criar arquivo temporário");
    if (arquivo != NULL) {
        iniciar_escritor(&escritor, arquivo);
        verificar(resultado, finalizar_escritor(&escritor) == BITSTREAM_OK, "finalizar escritor vazio");
        verificar(resultado, escrever_bits(&escritor, 1U, 1U) == BITSTREAM_ERR_ESTADO, "escrever apos finalizar");
        verificar(resultado, finalizar_escritor(&escritor) == BITSTREAM_ERR_ESTADO, "finalizar duas vezes");

        rewind(arquivo);
        iniciar_leitor(&leitor, arquivo);
        verificar(resultado, finalizar_leitor(&leitor, true) == BITSTREAM_OK, "finalizar leitor vazio");
        verificar(resultado, ler_bits(&leitor, 1U, &valor) == BITSTREAM_ERR_ESTADO, "ler apos finalizar");
        fclose(arquivo);
    }

    /* Cria arquivo temporario real para provocar erro de E/S por modo incompativel. */
    arquivo = fopen(caminho_io, "wb");
    verificar(resultado, arquivo != NULL, "criar arquivo para teste de E/S");
    if (arquivo != NULL) {
        /* Leitura em arquivo aberto apenas para escrita deve sinalizar ERR_IO, nao ERR_EOF. */
        iniciar_leitor(&leitor, arquivo);
        verificar(resultado,
                  ler_bits(&leitor, 1U, &valor) == BITSTREAM_ERR_IO,
                  "falha de E/S na leitura diferenciada de EOF");

        clearerr(arquivo);
        iniciar_leitor(&leitor, arquivo);
        verificar(resultado,
                  finalizar_leitor(&leitor, true) == BITSTREAM_ERR_IO,
                  "falha de E/S na checagem de fim do arquivo");
        fclose(arquivo);

        /* Escrita em arquivo aberto apenas para leitura deve sinalizar ERR_IO. */
        arquivo = fopen(caminho_io, "rb");
        verificar(resultado, arquivo != NULL, "reabrir arquivo somente para leitura");
        if (arquivo != NULL) {
            iniciar_escritor(&escritor, arquivo);
            verificar(resultado,
                      escrever_byte(&escritor, 0xAAU) == BITSTREAM_ERR_IO,
                      "falha de E/S ao gravar em arquivo aberto com rb");
            verificar(resultado,
                      escritor.bytes_escritos == 0U,
                      "bytes_escritos nao incrementa em falha de fputc");
            fclose(arquivo);
        }

        remove(caminho_io);
    }

    /* Mensagens de erro nao vazias para todos os codigos. */
    verificar(resultado, strlen(bitstream_mensagem_erro(BITSTREAM_OK)) > 0U, "mensagem OK");
    verificar(resultado, strlen(bitstream_mensagem_erro(BITSTREAM_ERR_ARGUMENTO)) > 0U, "mensagem ARGUMENTO");
    verificar(resultado, strlen(bitstream_mensagem_erro(BITSTREAM_ERR_ESTADO)) > 0U, "mensagem ESTADO");
    verificar(resultado, strlen(bitstream_mensagem_erro(BITSTREAM_ERR_LARGURA_INVALIDA)) > 0U, "mensagem LARGURA");
    verificar(resultado, strlen(bitstream_mensagem_erro(BITSTREAM_ERR_VALOR_INVALIDO)) > 0U, "mensagem VALOR");
    verificar(resultado, strlen(bitstream_mensagem_erro(BITSTREAM_ERR_IO)) > 0U, "mensagem IO");
    verificar(resultado, strlen(bitstream_mensagem_erro(BITSTREAM_ERR_EOF)) > 0U, "mensagem EOF");
    verificar(resultado, strlen(bitstream_mensagem_erro(BITSTREAM_ERR_PADDING)) > 0U, "mensagem PADDING");
    verificar(resultado, strlen(bitstream_mensagem_erro(BITSTREAM_ERR_BYTES_EXTRAS)) > 0U, "mensagem BYTES_EXTRAS");
}

int main(void) {
    ResultadoTestes resultado = {0UL, 0UL};

    testar_exemplo_0xb8(&resultado);
    testar_bloco_ambtc_figura3(&resultado);
    testar_cruzamento_de_bytes(&resultado);
    testar_alinhamento_intermediario(&resultado);
    testar_validacoes_largura_e_valor(&resultado);
    testar_leitura_truncada(&resultado);
    testar_padding_e_bytes_extras(&resultado);
    testar_contextos_intercalados(&resultado);
    testar_falhas_io_e_contrato(&resultado);

    printf("TESTE;MODULO=BITSTREAM;VERIFICACOES=%lu;FALHAS=%lu\n",
           resultado.verificacoes,
           resultado.falhas);

    return resultado.falhas != 0UL ? 1 : 0;
}
