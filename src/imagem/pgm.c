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
/* Compilador: gcc versao 13.3.0                         */
/*********************************************************/

#include "imagem/pgm.h"

#include <ctype.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#define PGM_P2_MAX_LINHA 70U

static ErroPGM consumir_lf_se_presente(FILE *arquivo, bool *encontrou_lf) {
    int caractere_lido = fgetc(arquivo);
    *encontrou_lf = caractere_lido == '\n';
    if (caractere_lido == EOF) {
        return ferror(arquivo) != 0 ? PGM_IO : PGM_OK;
    }
    if (!*encontrou_lf && ungetc(caractere_lido, arquivo) == EOF) {
        return PGM_IO;
    }
    return PGM_OK;
}

static ErroPGM pular_comentario(FILE *arquivo, bool exigir_fim_linha, int *fim) {
    int caractere_lido;

    do {
        caractere_lido = fgetc(arquivo);
    } while (caractere_lido != '\n' && caractere_lido != '\r' && caractere_lido != EOF);

    if (caractere_lido == EOF) {
        if (ferror(arquivo) != 0) {
            return PGM_IO;
        }
        return exigir_fim_linha ? PGM_TRUNCADO : PGM_OK;
    }

    if (fim != NULL) {
        *fim = caractere_lido;
    }
    return PGM_OK;
}

static ErroPGM pular_espacos_e_comentarios(FILE *arquivo, int *primeiro_caractere) {
    int caractere_lido;

    for (;;) {
        caractere_lido = fgetc(arquivo);
        if (caractere_lido == '#') {
            ErroPGM erro = pular_comentario(arquivo, true, NULL);
            if (erro != PGM_OK) {
                return erro;
            }
            continue;
        }
        if (caractere_lido == EOF) {
            return ferror(arquivo) != 0 ? PGM_IO : PGM_TRUNCADO;
        }
        if (!isspace((unsigned char)caractere_lido)) {
            *primeiro_caractere = caractere_lido;
            return PGM_OK;
        }
    }
}

static ErroPGM ler_assinatura(FILE *arquivo, int *formato_saida, bool *cabecalho_crlf) {
    int caractere_lido = 0;
    int digito_formato;
    int separador;
    ErroPGM erro;

    erro = pular_espacos_e_comentarios(arquivo, &caractere_lido);
    if (erro != PGM_OK) {
        return erro;
    }
    if (caractere_lido != 'P') {
        return PGM_FORMATO;
    }

    digito_formato = fgetc(arquivo);
    if (digito_formato == EOF) {
        return ferror(arquivo) != 0 ? PGM_IO : PGM_TRUNCADO;
    }
    if (digito_formato != '2' && digito_formato != '5') {
        return PGM_FORMATO;
    }

    separador = fgetc(arquivo);
    if (separador == EOF) {
        return ferror(arquivo) != 0 ? PGM_IO : PGM_TRUNCADO;
    }
    if (separador == '#') {
        erro = pular_comentario(arquivo, true, &separador);
        if (erro != PGM_OK) {
            return erro;
        }
    } else if (!isspace((unsigned char)separador)) {
        return PGM_FORMATO;
    }

    *formato_saida = digito_formato - '0';
    if (separador == '\r') {
        return consumir_lf_se_presente(arquivo, cabecalho_crlf);
    }
    return PGM_OK;
}

static ErroPGM ler_numero(FILE *arquivo,
                          size_t *valor_saida,
                          ErroPGM erro_estouro,
                          bool exigir_separador,
                          int *separador_saida) {
    int caractere_lido = 0;
    size_t valor_numero = 0U;
    bool estouro = false;
    bool contem_caractere_invalido = false;
    ErroPGM erro;

    erro = pular_espacos_e_comentarios(arquivo, &caractere_lido);
    if (erro != PGM_OK) {
        return erro;
    }

    while (caractere_lido != EOF && !isspace((unsigned char)caractere_lido) && caractere_lido != '#') {
        if (caractere_lido < '0' || caractere_lido > '9') {
            contem_caractere_invalido = true;
        } else if (!estouro) {
            unsigned int digito = (unsigned int)(caractere_lido - '0');
            if (valor_numero > (SIZE_MAX - digito) / 10U) {
                estouro = true;
            } else {
                valor_numero = valor_numero * 10U + digito;
            }
        }
        caractere_lido = fgetc(arquivo);
    }

    if (caractere_lido == EOF && ferror(arquivo) != 0) {
        return PGM_IO;
    }
    if (contem_caractere_invalido) {
        return PGM_FORMATO;
    }
    if (estouro) {
        return erro_estouro;
    }

    if (caractere_lido == '#') {
        erro = pular_comentario(arquivo, exigir_separador, &caractere_lido);
        if (erro != PGM_OK) {
            return erro;
        }
    } else if (caractere_lido == EOF && exigir_separador) {
        return PGM_TRUNCADO;
    }

    *valor_saida = valor_numero;
    if (separador_saida != NULL) {
        *separador_saida = caractere_lido;
    }
    return PGM_OK;
}

static ErroPGM ler_cabecalho_pgm(FILE *arquivo, struct pgm *imagem) {
    size_t colunas = 0U;
    size_t linhas = 0U;
    size_t valor_maxval = 0U;
    bool cabecalho_crlf = false;
    int separador = 0;
    ErroPGM erro = ler_assinatura(arquivo, &imagem->tipo, &cabecalho_crlf);

    if (erro != PGM_OK) {
        return erro;
    }
    erro = ler_numero(arquivo, &colunas, PGM_DIMENSOES, true, NULL);
    if (erro != PGM_OK) {
        return erro;
    }
    erro = ler_numero(arquivo, &linhas, PGM_DIMENSOES, true, NULL);
    if (erro != PGM_OK) {
        return erro;
    }
    if (colunas == 0U || linhas == 0U || colunas > INT_MAX ||
        linhas > INT_MAX || colunas > SIZE_MAX / linhas) {
        return PGM_DIMENSOES;
    }

    erro = ler_numero(arquivo, &valor_maxval, PGM_MAXVAL, true, &separador);
    if (erro != PGM_OK) {
        return erro;
    }
    if (valor_maxval == 0U || valor_maxval > 255U) {
        return PGM_MAXVAL;
    }

    imagem->c = (int)colunas;
    imagem->r = (int)linhas;
    imagem->mv = (int)valor_maxval;

    if (imagem->tipo == PGM_FORMATO_P5 && cabecalho_crlf && separador == '\r') {
        bool encontrou_lf;
        return consumir_lf_se_presente(arquivo, &encontrou_lf);
    }
    return PGM_OK;
}

static ErroPGM ler_raster_p5(FILE *arquivo, struct pgm *imagem, size_t quantidade_pixels) {
    size_t indice_pixel;

    for (indice_pixel = 0U; indice_pixel < quantidade_pixels; indice_pixel++) {
        int amostra_lida = fgetc(arquivo);
        if (amostra_lida == EOF) {
            return ferror(arquivo) != 0 ? PGM_IO : PGM_TRUNCADO;
        }
        if (amostra_lida > imagem->mv) {
            return PGM_AMOSTRA;
        }
        imagem->pData[indice_pixel] = (uint8_t)amostra_lida;
    }

    return PGM_OK;
}

static ErroPGM ler_raster_p2(FILE *arquivo, struct pgm *imagem, size_t quantidade_pixels) {
    size_t indice_pixel;

    for (indice_pixel = 0U; indice_pixel < quantidade_pixels; indice_pixel++) {
        size_t valor_amostra = 0U;
        ErroPGM erro = ler_numero(arquivo, &valor_amostra, PGM_AMOSTRA, false, NULL);
        if (erro != PGM_OK) {
            return erro;
        }
        if (valor_amostra > (size_t)imagem->mv) {
            return PGM_AMOSTRA;
        }
        imagem->pData[indice_pixel] = (uint8_t)valor_amostra;
    }

    return PGM_OK;
}

static ErroPGM verificar_excedente_p5(FILE *arquivo) {

    int caractere_lido = fgetc(arquivo);

    if (caractere_lido == '\n') {
        caractere_lido = fgetc(arquivo);
    }
    if (caractere_lido != EOF) {
        return PGM_EXCEDENTE;
    }
    if (ferror(arquivo) != 0) {
        return PGM_IO;
    }

    return PGM_OK;
}

static ErroPGM verificar_excedente_p2(FILE *arquivo) {
    int caractere_lido;

    while ((caractere_lido = fgetc(arquivo)) != EOF) {
        if (caractere_lido == '#') {
            ErroPGM erro = pular_comentario(arquivo, false, NULL);
            if (erro != PGM_OK) {
                return erro;
            }
        } else if (!isspace((unsigned char)caractere_lido)) {
            return PGM_EXCEDENTE;
        }
    }

    if (ferror(arquivo) != 0) {
        return PGM_IO;
    }

    return PGM_OK;
}

static ErroPGM escrever_raster_p5(FILE *arquivo,
                                  const struct pgm *imagem,
                                  size_t quantidade_pixels) {
    if (fwrite(imagem->pData, 1U, quantidade_pixels, arquivo) != quantidade_pixels) {
        return PGM_IO;
    }
    return PGM_OK;
}

static ErroPGM escrever_raster_p2(FILE *arquivo,
                                  const struct pgm *imagem,
                                  size_t quantidade_pixels) {
    size_t indice_pixel;
    unsigned int largura_linha = 0U;

    for (indice_pixel = 0U; indice_pixel < quantidade_pixels; indice_pixel++) {
        unsigned int valor_pixel = imagem->pData[indice_pixel];
        unsigned int quantidade_digitos = valor_pixel >= 100U ? 3U : (valor_pixel >= 10U ? 2U : 1U);
        bool fim_da_linha = ((indice_pixel + 1U) % (size_t)imagem->c) == 0U;

        if (largura_linha > 0U && largura_linha + 1U + quantidade_digitos > PGM_P2_MAX_LINHA) {
            if (fputc('\n', arquivo) == EOF) {
                return PGM_IO;
            }
            largura_linha = 0U;
        } else if (largura_linha > 0U) {
            if (fputc(' ', arquivo) == EOF) {
                return PGM_IO;
            }
            largura_linha++;
        }

        if (fprintf(arquivo, "%u", valor_pixel) < 0) {
            return PGM_IO;
        }
        largura_linha += quantidade_digitos;

        if (fim_da_linha) {
            if (fputc('\n', arquivo) == EOF) {
                return PGM_IO;
            }
            largura_linha = 0U;
        }
    }

    return PGM_OK;
}

void pgm_liberar(struct pgm *imagem) {
    if (imagem != NULL) {
        free(imagem->pData);
        *imagem = (struct pgm){0};
    }
}

int pgm_dimensoes_trabalho(const struct pgm *imagem) {
    if (imagem == NULL || imagem->c != imagem->r) {
        return 0;
    }
    return imagem->c == 128U || imagem->c == 256U ||
           imagem->c == 512U || imagem->c == 1024U;
}

ErroPGM pgm_ler(const char *caminho, struct pgm *imagem) {
    FILE *arquivo;
    struct pgm nova = {0};
    size_t quantidade_pixels;
    ErroPGM erro;

    if (caminho == NULL || imagem == NULL) {
        return PGM_ARGUMENTO;
    }

    arquivo = fopen(caminho, "rb");
    if (arquivo == NULL) {
        return PGM_IO;
    }

    erro = ler_cabecalho_pgm(arquivo, &nova);
    if (erro != PGM_OK) {
        goto fim;
    }

    quantidade_pixels = (size_t)nova.c * (size_t)nova.r;
    nova.pData = malloc(quantidade_pixels);
    if (nova.pData == NULL) {
        erro = PGM_MEMORIA;
        goto fim;
    }

    if (nova.tipo == PGM_FORMATO_P5) {
        erro = ler_raster_p5(arquivo, &nova, quantidade_pixels);
        if (erro == PGM_OK) {
            erro = verificar_excedente_p5(arquivo);
        }
    } else {
        erro = ler_raster_p2(arquivo, &nova, quantidade_pixels);
        if (erro == PGM_OK) {
            erro = verificar_excedente_p2(arquivo);
        }
    }

fim:
    if (fclose(arquivo) != 0 && erro == PGM_OK) {
        erro = PGM_IO;
    }
    if (erro == PGM_OK) {
        *imagem = nova;
    } else {
        pgm_liberar(&nova);
    }
    return erro;
}

static ErroPGM validar_escrita(const struct pgm *imagem, int formato) {
    size_t quantidade_pixels;
    size_t indice_pixel;

    if (imagem == NULL || imagem->pData == NULL) {
        return PGM_ARGUMENTO;
    }
    if (formato != PGM_FORMATO_P2 && formato != PGM_FORMATO_P5) {
        return PGM_ARGUMENTO;
    }
    if (imagem->c <= 0 || imagem->r <= 0 ||
        (size_t)imagem->c > SIZE_MAX / (size_t)imagem->r) {
        return PGM_DIMENSOES;
    }
    if (imagem->mv <= 0 || imagem->mv > 255) {
        return PGM_MAXVAL;
    }

    quantidade_pixels = (size_t)imagem->c * (size_t)imagem->r;
    for (indice_pixel = 0U; indice_pixel < quantidade_pixels; indice_pixel++) {
        if (imagem->pData[indice_pixel] > imagem->mv) {
            return PGM_AMOSTRA;
        }
    }
    return PGM_OK;
}

static ErroPGM escrever_imagem_validada(FILE *arquivo, const struct pgm *imagem, int formato) {
    if (fprintf(arquivo, "P%d\n%d %d\n%d\n",
                formato, imagem->c, imagem->r, imagem->mv) < 0) {
        return PGM_IO;
    }

    if (formato == PGM_FORMATO_P5) {
        return escrever_raster_p5(arquivo, imagem, (size_t)imagem->c * (size_t)imagem->r);
    }
    return escrever_raster_p2(arquivo, imagem, (size_t)imagem->c * (size_t)imagem->r);
}

ErroPGM pgm_escrever_fluxo(FILE *arquivo, const struct pgm *imagem, int formato) {
    ErroPGM erro;

    if (arquivo == NULL) {
        return PGM_ARGUMENTO;
    }
    erro = validar_escrita(imagem, formato);
    if (erro != PGM_OK) {
        return erro;
    }
    return escrever_imagem_validada(arquivo, imagem, formato);
}

ErroPGM pgm_escrever(const char *caminho, const struct pgm *imagem, int formato) {
    FILE *arquivo;
    ErroPGM erro;

    if (caminho == NULL) {
        return PGM_ARGUMENTO;
    }
    erro = validar_escrita(imagem, formato);
    if (erro != PGM_OK) {
        return erro;
    }

    arquivo = fopen(caminho, "wb");
    if (arquivo == NULL) {
        return PGM_IO;
    }
    erro = escrever_imagem_validada(arquivo, imagem, formato);
    if (fclose(arquivo) != 0) {
        erro = PGM_IO;
    }

    if (erro != PGM_OK) {
        remove(caminho);
    }

    return erro;
}

void readPGMImage(struct pgm *imagem, char *caminho) {
    ErroPGM erro = pgm_ler(caminho, imagem);
    if (erro != PGM_OK) {
        fprintf(stderr, "Erro ao ler PGM '%s': %s.\n",
                caminho != NULL ? caminho : "", pgm_mensagem(erro));
    }
}

void writePGMImage(struct pgm *imagem, char *caminho) {
    ErroPGM erro = pgm_escrever(caminho, imagem, imagem != NULL ? imagem->tipo : 0);
    if (erro != PGM_OK) {
        fprintf(stderr, "Erro ao gravar PGM '%s': %s.\n",
                caminho != NULL ? caminho : "", pgm_mensagem(erro));
    }
}

void viewPGMImage(struct pgm *imagem) {
    size_t quantidade_pixels;

    if (validar_escrita(imagem, imagem != NULL ? imagem->tipo : 0) != PGM_OK) {
        return;
    }
    printf("Tipo: %d\nDimensoes: [%d %d]\nMax: %d\n",
           imagem->tipo, imagem->c, imagem->r, imagem->mv);
    quantidade_pixels = (size_t)imagem->c * (size_t)imagem->r;
    for (size_t indice_pixel = 0U; indice_pixel < quantidade_pixels; indice_pixel++) {
        printf("%u%c", (unsigned int)imagem->pData[indice_pixel],
               (indice_pixel + 1U) % (size_t)imagem->c == 0U ? '\n' : ' ');
    }
}

const char *pgm_mensagem(ErroPGM erro) {
    switch (erro) {
        case PGM_OK:
            return "sucesso";
        case PGM_ARGUMENTO:
            return "argumento invalido";
        case PGM_IO:
            return "erro de E/S";
        case PGM_FORMATO:
            return "formato invalido";
        case PGM_DIMENSOES:
            return "dimensoes invalidas";
        case PGM_MAXVAL:
            return "maxval invalido";
        case PGM_AMOSTRA:
            return "amostra fora da faixa";
        case PGM_TRUNCADO:
            return "arquivo truncado";
        case PGM_MEMORIA:
            return "falha de memoria";
        case PGM_EXCEDENTE:
            return "dados excedentes";
        default:
            return "erro desconhecido";
    }
}
