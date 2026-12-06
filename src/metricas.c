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

#include "metricas.h"

#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define METRICAS_BUFFER_LEITURA 4096U
#define METRICAS_MAX_LINHA_CSV 1024U

/*
 * Decisao inicial da equipe (isolada para facil ajuste caso o professor
 * oriente politica diferente): exige maxval valido e igual nas duas imagens.
 */
static MetricasErro validar_maxval_compativel(const ImagemPGM *original,
                                              const ImagemPGM *reconstruida) {
    if (original->maxval == 0U || original->maxval > 255U ||
        reconstruida->maxval == 0U || reconstruida->maxval > 255U) {
        return METRICAS_ERR_MAXVAL;
    }
    if (original->maxval != reconstruida->maxval) {
        return METRICAS_ERR_MAXVAL;
    }
    return METRICAS_OK;
}

static bool calcular_total_pixels(size_t largura,
                                  size_t altura,
                                  uint64_t *pixels_saida) {
    if (largura == 0U || altura == 0U) {
        return false;
    }
    if (largura > SIZE_MAX / altura) {
        return false;
    }
    if ((uintmax_t)largura > UINT64_MAX / (uintmax_t)altura) {
        return false;
    }
    *pixels_saida = (uint64_t)largura * (uint64_t)altura;
    return true;
}

MetricasErro metricas_calcular(const ImagemPGM *original,
                               const ImagemPGM *reconstruida,
                               uint64_t bytes_bitstream,
                               ResultadoMetricas *resultado_saida) {
    uint64_t total_pixels = 0U;
    uint64_t sse = 0U;
    size_t quantidade;
    size_t i;
    MetricasErro erro_maxval;
    ResultadoMetricas res;

    if (original == NULL || reconstruida == NULL || resultado_saida == NULL ||
        original->pixels == NULL || reconstruida->pixels == NULL) {
        return METRICAS_ERR_ARGUMENTO;
    }
    if (original->largura == 0U || original->altura == 0U ||
        original->largura != reconstruida->largura ||
        original->altura != reconstruida->altura) {
        return METRICAS_ERR_DIMENSOES;
    }
    if (!calcular_total_pixels(original->largura, original->altura, &total_pixels)) {
        return METRICAS_ERR_OVERFLOW;
    }

    erro_maxval = validar_maxval_compativel(original, reconstruida);
    if (erro_maxval != METRICAS_OK) {
        return erro_maxval;
    }

    if (bytes_bitstream == 0U) {
        return METRICAS_ERR_BINARIO_VAZIO;
    }
    if (bytes_bitstream > UINT64_MAX / 8U) {
        return METRICAS_ERR_OVERFLOW;
    }

    quantidade = original->largura * original->altura;
    for (i = 0U; i < quantidade; i++) {
        if (original->pixels[i] > original->maxval ||
            reconstruida->pixels[i] > reconstruida->maxval) {
            return METRICAS_ERR_AMOSTRA;
        }
        // Subtrai com tipo com sinal para evitar underflow em uint8_t.
        int64_t diferenca = (int64_t)original->pixels[i] - (int64_t)reconstruida->pixels[i];
        uint64_t erro_quad = (uint64_t)(diferenca * diferenca);

        if (sse > UINT64_MAX - erro_quad) {
            return METRICAS_ERR_OVERFLOW;
        }
        sse += erro_quad;
    }

    res.largura = original->largura;
    res.altura = original->altura;
    res.total_pixels = total_pixels;
    res.bytes_bitstream = bytes_bitstream;
    res.sse = sse;
    res.mse = (double)sse / (double)total_pixels;
    res.bpp = (double)(bytes_bitstream * 8U) / (double)total_pixels;

    // Trata MSE zero explicitamente antes de qualquer divisao para PSNR.
    if (sse == 0U) {
        res.psnr_infinito = true;
        res.psnr = 0.0;
    } else {
        res.psnr_infinito = false;
        res.psnr = 10.0 * log10((METRICAS_PICO_PSNR * METRICAS_PICO_PSNR) / res.mse);
    }

    *resultado_saida = res;
    return METRICAS_OK;
}

MetricasErro metricas_medir_tamanho_arquivo(const char *caminho,
                                            uint64_t *bytes_saida) {
    FILE *arquivo;
    uint8_t buffer[METRICAS_BUFFER_LEITURA];
    uint64_t total = 0U;
    MetricasErro erro = METRICAS_OK;

    if (bytes_saida != NULL) {
        *bytes_saida = 0U;
    }
    if (caminho == NULL || bytes_saida == NULL || caminho[0] == '\0') {
        return METRICAS_ERR_ARGUMENTO;
    }

    // Conta bytes lidos em C11 padrao, sem depender de stat() nem de fseek/ftell.
    arquivo = fopen(caminho, "rb");
    if (arquivo == NULL) {
        return METRICAS_ERR_IO;
    }

    for (;;) {
        size_t lidos = fread(buffer, 1U, sizeof(buffer), arquivo);
        if (total == 0U) {
            const size_t tam = sizeof(METRICAS_CSV_CABECALHO) - 1U;
            if (lidos > tam &&
                memcmp(buffer, METRICAS_CSV_CABECALHO, tam) == 0 &&
                (buffer[tam] == '\n' ||
                 (lidos > tam + 1U && buffer[tam] == '\r' && buffer[tam + 1U] == '\n'))) {
                erro = METRICAS_ERR_BINARIO_CSV;
                break;
            }
        }
        if (lidos > 0U) {
            if (total > UINT64_MAX - (uint64_t)lidos) {
                erro = METRICAS_ERR_OVERFLOW;
                break;
            }
            total += (uint64_t)lidos;
        }
        if (lidos < sizeof(buffer)) {
            if (ferror(arquivo) != 0) {
                erro = METRICAS_ERR_IO;
            }
            break;
        }
    }

    if (fclose(arquivo) != 0 && erro == METRICAS_OK) {
        erro = METRICAS_ERR_IO;
    }
    if (erro != METRICAS_OK) {
        return erro;
    }
    if (total == 0U) {
        return METRICAS_ERR_BINARIO_VAZIO;
    }

    *bytes_saida = total;
    return METRICAS_OK;
}

bool metricas_respeita_categoria_a(size_t largura,
                                   size_t altura,
                                   uint64_t bytes_bitstream) {
    uint64_t pixels = 0U;

    return bytes_bitstream != 0U &&
           calcular_total_pixels(largura, altura, &pixels) &&
           bytes_bitstream <= pixels / 4U;
}

bool metricas_respeita_categoria_b(size_t largura,
                                   size_t altura,
                                   uint64_t bytes_bitstream) {
    uint64_t pixels = 0U;

    return bytes_bitstream != 0U &&
           calcular_total_pixels(largura, altura, &pixels) &&
           bytes_bitstream <= pixels / 8U;
}

const char *metricas_nome_arquivo(const char *caminho) {
    const char *base;
    const char *p;

    if (caminho == NULL) {
        return "";
    }

    base = caminho;
    for (p = caminho; *p != '\0'; p++) {
        if (*p == '/' || *p == '\\') {
            base = p + 1;
        }
    }

    return base;
}

bool metricas_campo_csv_valido(const char *texto) {
    const char *p;

    if (texto == NULL || texto[0] == '\0') {
        return false;
    }
    for (p = texto; *p != '\0'; p++) {
        if (*p == ',' || *p == '\n' || *p == '\r' || *p == '"') {
            return false;
        }
    }
    return true;
}

MetricasErro metricas_formatar_linha_csv(const char *nome_imagem,
                                         const ResultadoMetricas *resultado,
                                         const char *parametros,
                                         char *buffer,
                                         size_t tamanho_buffer) {
    int escritos;

    if (nome_imagem == NULL || resultado == NULL || parametros == NULL ||
        buffer == NULL || tamanho_buffer == 0U) {
        return METRICAS_ERR_ARGUMENTO;
    }
    if (!metricas_campo_csv_valido(nome_imagem) ||
        !metricas_campo_csv_valido(parametros)) {
        return METRICAS_ERR_CAMPO_CSV;
    }

    // Usa 6 casas em bpp e PSNR individual (e 4 em MSE) na localidade padrao "C".
    if (resultado->psnr_infinito) {
        escritos = snprintf(buffer, tamanho_buffer,
                            "%s,%zu,%zu,%" PRIu64 ",%.6f,%.4f,inf,%s",
                            nome_imagem,
                            resultado->largura,
                            resultado->altura,
                            resultado->bytes_bitstream,
                            resultado->bpp,
                            resultado->mse,
                            parametros);
    } else {
        escritos = snprintf(buffer, tamanho_buffer,
                            "%s,%zu,%zu,%" PRIu64 ",%.6f,%.4f,%.6f,%s",
                            nome_imagem,
                            resultado->largura,
                            resultado->altura,
                            resultado->bytes_bitstream,
                            resultado->bpp,
                            resultado->mse,
                            resultado->psnr,
                            parametros);
    }

    if (escritos < 0 || (size_t)escritos >= tamanho_buffer) {
        return METRICAS_ERR_MEMORIA;
    }

    return METRICAS_OK;
}

static MetricasErro validar_cabecalho_csv(FILE *arquivo) {
    const char *esperado = METRICAS_CSV_CABECALHO;
    size_t pos = 0U;
    int c = fgetc(arquivo);

    if (c == EOF) {
        return ferror(arquivo) != 0 ? METRICAS_ERR_IO : METRICAS_ERR_CSV_VAZIO;
    }
    while (c != EOF && c != '\r' && c != '\n') {
        if (esperado[pos] == '\0' || c != (unsigned char)esperado[pos]) {
            return METRICAS_ERR_CSV_CABECALHO;
        }
        pos++;
        c = fgetc(arquivo);
    }
    if (c == '\r') {
        c = fgetc(arquivo);
    }
    if (ferror(arquivo) != 0) {
        return METRICAS_ERR_IO;
    }
    if (esperado[pos] != '\0') {
        return METRICAS_ERR_CSV_CABECALHO;
    }
    return c == '\n' ? METRICAS_OK : METRICAS_ERR_CSV_INCOMPLETO;
}

static MetricasErro validar_registros_csv(FILE *arquivo) {
    unsigned int colunas = 1U;
    bool campo_preenchido = false;
    int c;

    while ((c = fgetc(arquivo)) != EOF) {
        if (c == '\r') {
            c = fgetc(arquivo);
            if (c != '\n') {
                return ferror(arquivo) != 0 ? METRICAS_ERR_IO : METRICAS_ERR_CSV_INCOMPLETO;
            }
        }
        if (c == '\n') {
            if (colunas != 8U || !campo_preenchido) {
                return METRICAS_ERR_CSV_INCOMPLETO;
            }
            colunas = 1U;
            campo_preenchido = false;
        } else if (c == ',') {
            if (colunas == 8U || !campo_preenchido) {
                return METRICAS_ERR_CSV_INCOMPLETO;
            }
            colunas++;
            campo_preenchido = false;
        } else if (c == 0 || c == '"') {
            return METRICAS_ERR_CSV_INCOMPLETO;
        } else {
            campo_preenchido = true;
        }
    }
    if (ferror(arquivo) != 0) {
        return METRICAS_ERR_IO;
    }
    return colunas == 1U && !campo_preenchido ? METRICAS_OK : METRICAS_ERR_CSV_INCOMPLETO;
}

static MetricasErro escrever_texto_completo(FILE *arquivo, const char *texto) {
    size_t tamanho = strlen(texto);

    if (tamanho > 0U && fwrite(texto, 1U, tamanho, arquivo) != tamanho) {
        return METRICAS_ERR_IO;
    }
    return METRICAS_OK;
}

MetricasErro metricas_anexar_csv(const char *caminho_csv,
                                 const char *nome_imagem,
                                 const ResultadoMetricas *resultado,
                                 const char *parametros) {
    char linha[METRICAS_MAX_LINHA_CSV];
    FILE *arquivo;
    MetricasErro erro;

    if (caminho_csv == NULL || caminho_csv[0] == '\0') {
        return METRICAS_ERR_ARGUMENTO;
    }

    erro = metricas_formatar_linha_csv(nome_imagem, resultado, parametros,
                                       linha, sizeof(linha) - 1U);
    if (erro != METRICAS_OK) {
        return erro;
    }

    arquivo = fopen(caminho_csv, "wbx");
    if (arquivo != NULL) {
        erro = escrever_texto_completo(arquivo, METRICAS_CSV_CABECALHO "\n");
    } else {
        // Abre somente um arquivo existente e apos valida-lo escreve no mesmo fluxo.
        // O chamador deve garantir acesso exclusivo ao CSV durante a operacao.
        arquivo = fopen(caminho_csv, "r+b");
        if (arquivo == NULL) {
            return METRICAS_ERR_IO;
        }
        erro = validar_cabecalho_csv(arquivo);
        if (erro == METRICAS_OK) {
            erro = validar_registros_csv(arquivo);
        }
        // A leitura chegou a EOF, permitindo alternar para escrita no fluxo.
    }

    if (erro == METRICAS_OK) {
        size_t tamanho = strlen(linha);
        linha[tamanho] = '\n';
        if (fwrite(linha, 1U, tamanho + 1U, arquivo) != tamanho + 1U ||
            fflush(arquivo) == EOF) {
            erro = METRICAS_ERR_IO;
        }
    }
    if (fclose(arquivo) != 0 && erro == METRICAS_OK) {
        erro = METRICAS_ERR_IO;
    }
    return erro;
}

const char *metricas_mensagem_erro(MetricasErro erro) {
    switch (erro) {
        case METRICAS_OK:
            return "sem erro";
        case METRICAS_ERR_ARGUMENTO:
            return "argumento nulo ou invalido";
        case METRICAS_ERR_DIMENSOES:
            return "dimensoes invalidas ou diferentes entre original e reconstruida";
        case METRICAS_ERR_MAXVAL:
            return "maxval invalido ou diferente entre original e reconstruida";
        case METRICAS_ERR_OVERFLOW:
            return "overflow no calculo de pixels, SSE ou bits";
        case METRICAS_ERR_BINARIO_VAZIO:
            return "arquivo binario vazio (0 bytes)";
        case METRICAS_ERR_CAMPO_CSV:
            return "campo CSV vazio ou contendo caractere proibido (virgula, aspas ou quebra de linha)";
        case METRICAS_ERR_CSV_CABECALHO:
            return "arquivo CSV existente possui cabecalho incompativel";
        case METRICAS_ERR_CSV_INCOMPLETO:
            return "arquivo CSV existente tem registro incompleto ou malformado";
        case METRICAS_ERR_CSV_VAZIO:
            return "arquivo CSV existente esta vazio (remova-o ou informe um caminho novo)";
        case METRICAS_ERR_IO:
            return "falha de entrada/saida ao abrir, ler ou gravar arquivo";
        case METRICAS_ERR_AMOSTRA:
            return "amostra PGM acima do maxval declarado";
        case METRICAS_ERR_BINARIO_CSV:
            return "arquivo informado como binario comeca pelo cabecalho do CSV de resultados";
        case METRICAS_ERR_MEMORIA:
            return "buffer insuficiente ou falha de memoria";
        default:
            return "erro desconhecido de metricas";
    }
}
