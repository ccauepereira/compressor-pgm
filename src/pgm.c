/*********************************************************/
/* Aluno: [PREENCHER: nome(s) da equipe]                 */
/* Matricula: [PREENCHER: matricula(s) da equipe]        */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira            */
/* Compilador: gcc versao 13.3.0 [CONFERIR NA ENTREGA]   */
/*********************************************************/

#include "pgm.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

/* Limite recomendado pela especificacao Netpbm para linhas em P2. */
#define PGM_P2_MAX_LINHA 70U

static ErroPGM pular_comentario(FILE *arquivo, bool exigir_fim_linha) {
    int c;

    // Cauê: na especificacao PGM, comentarios terminam em LF ou CR.
    do {
        c = fgetc(arquivo);
    } while (c != '\n' && c != '\r' && c != EOF);

    if (c == EOF) {
        if (ferror(arquivo) != 0) {
            return PGM_IO;
        }
        return exigir_fim_linha ? PGM_TRUNCADO : PGM_OK;
    }

    return PGM_OK;
}

static ErroPGM pular_espacos_e_comentarios(FILE *arquivo, int *primeiro_char) {
    int c;

    for (;;) {
        c = fgetc(arquivo);
        if (c == '#') {
            ErroPGM erro = pular_comentario(arquivo, true);
            if (erro != PGM_OK) {
                return erro;
            }
            continue;
        }
        if (c == EOF) {
            return ferror(arquivo) != 0 ? PGM_IO : PGM_TRUNCADO;
        }
        if (!isspace((unsigned char)c)) {
            *primeiro_char = c;
            return PGM_OK;
        }
    }
}

static ErroPGM ler_assinatura(FILE *arquivo, int *formato_saida) {
    int c = 0;
    int segundo;
    int separador;
    ErroPGM erro;

    erro = pular_espacos_e_comentarios(arquivo, &c);
    if (erro != PGM_OK) {
        return erro;
    }
    if (c != 'P') {
        return PGM_FORMATO;
    }

    segundo = fgetc(arquivo);
    if (segundo == EOF) {
        return ferror(arquivo) != 0 ? PGM_IO : PGM_TRUNCADO;
    }
    if (segundo != '2' && segundo != '5') {
        return PGM_FORMATO;
    }

    // Cauê: exige delimitador valido apos P2/P5 (rejeita NUL ou sufixos).
    separador = fgetc(arquivo);
    if (separador == EOF) {
        return ferror(arquivo) != 0 ? PGM_IO : PGM_TRUNCADO;
    }
    if (separador == '#') {
        erro = pular_comentario(arquivo, true);
        if (erro != PGM_OK) {
            return erro;
        }
    } else if (!isspace((unsigned char)separador)) {
        return PGM_FORMATO;
    }

    *formato_saida = segundo - '0';
    return PGM_OK;
}

static ErroPGM ler_numero(FILE *arquivo,
                          size_t *valor_saida,
                          ErroPGM erro_estouro,
                          bool exigir_separador) {
    int c = 0;
    size_t valor = 0U;
    bool estouro = false;
    bool invalido = false;
    ErroPGM erro;

    erro = pular_espacos_e_comentarios(arquivo, &c);
    if (erro != PGM_OK) {
        return erro;
    }

    // Cauê: consome todo o token ate espaco, '#' ou EOF, rejeitando NUL e nao-digitos.
    while (c != EOF && !isspace((unsigned char)c) && c != '#') {
        if (c < '0' || c > '9') {
            invalido = true;
        } else if (!estouro) {
            unsigned int digito = (unsigned int)(c - '0');
            if (valor > (SIZE_MAX - digito) / 10U) {
                estouro = true;
            } else {
                valor = valor * 10U + digito;
            }
        }
        c = fgetc(arquivo);
    }

    if (c == EOF && ferror(arquivo) != 0) {
        return PGM_IO;
    }
    if (invalido) {
        return PGM_FORMATO;
    }
    if (estouro) {
        return erro_estouro;
    }

    if (c == '#') {
        erro = pular_comentario(arquivo, exigir_separador);
        if (erro != PGM_OK) {
            return erro;
        }
    } else if (c == EOF && exigir_separador) {
        return PGM_TRUNCADO;
    }

    *valor_saida = valor;
    return PGM_OK;
}

static ErroPGM ler_cabecalho_pgm(FILE *arquivo,
                                 ImagemPGM *imagem,
                                 int *formato_saida) {
    size_t maximo = 0U;
    ErroPGM erro;

    erro = ler_assinatura(arquivo, formato_saida);
    if (erro != PGM_OK) {
        return erro;
    }

    erro = ler_numero(arquivo, &imagem->largura, PGM_DIMENSOES, true);
    if (erro != PGM_OK) {
        return erro;
    }

    erro = ler_numero(arquivo, &imagem->altura, PGM_DIMENSOES, true);
    if (erro != PGM_OK) {
        return erro;
    }

    if (imagem->largura == 0U || imagem->altura == 0U ||
        imagem->largura > SIZE_MAX / imagem->altura) {
        return PGM_DIMENSOES;
    }

    // Cauê: o unico caractere de espaco apos maxval encerra o cabecalho P5.
    erro = ler_numero(arquivo, &maximo, PGM_MAXVAL, true);
    if (erro != PGM_OK) {
        return erro;
    }

    if (maximo == 0U || maximo > 255U) {
        return PGM_MAXVAL;
    }

    imagem->maxval = (unsigned int)maximo;
    return PGM_OK;
}

static ErroPGM ler_raster_p5(FILE *arquivo, ImagemPGM *imagem, size_t quantidade) {
    size_t i;

    for (i = 0U; i < quantidade; i++) {
        int c = fgetc(arquivo);
        if (c == EOF) {
            return ferror(arquivo) != 0 ? PGM_IO : PGM_TRUNCADO;
        }
        if ((unsigned int)c > imagem->maxval) {
            return PGM_AMOSTRA;
        }
        imagem->pixels[i] = (uint8_t)c;
    }

    return PGM_OK;
}

static ErroPGM ler_raster_p2(FILE *arquivo, ImagemPGM *imagem, size_t quantidade) {
    size_t i;

    for (i = 0U; i < quantidade; i++) {
        size_t valor = 0U;
        ErroPGM erro = ler_numero(arquivo, &valor, PGM_AMOSTRA, false);
        if (erro != PGM_OK) {
            return erro;
        }
        if (valor > imagem->maxval) {
            return PGM_AMOSTRA;
        }
        imagem->pixels[i] = (uint8_t)valor;
    }

    return PGM_OK;
}

static ErroPGM verificar_excedente_p5(FILE *arquivo) {
    // Cauê: quatro imagens oficiais e cinco exemplos possuem um unico LF apos o raster.
    int c = fgetc(arquivo);

    if (c == '\n') {
        c = fgetc(arquivo);
    }
    if (c != EOF) {
        return PGM_EXCEDENTE;
    }
    if (ferror(arquivo) != 0) {
        return PGM_IO;
    }

    return PGM_OK;
}

static ErroPGM verificar_excedente_p2(FILE *arquivo) {
    int c;

    while ((c = fgetc(arquivo)) != EOF) {
        if (c == '#') {
            ErroPGM erro = pular_comentario(arquivo, false);
            if (erro != PGM_OK) {
                return erro;
            }
        } else if (!isspace((unsigned char)c)) {
            return PGM_EXCEDENTE;
        }
    }

    if (ferror(arquivo) != 0) {
        return PGM_IO;
    }

    return PGM_OK;
}

static ErroPGM escrever_raster_p5(FILE *arquivo,
                                  const ImagemPGM *imagem,
                                  size_t quantidade) {
    if (fwrite(imagem->pixels, 1U, quantidade, arquivo) != quantidade) {
        return PGM_IO;
    }
    return PGM_OK;
}

static ErroPGM escrever_raster_p2(FILE *arquivo,
                                  const ImagemPGM *imagem,
                                  size_t quantidade) {
    size_t i;
    unsigned int largura_linha = 0U;

    for (i = 0U; i < quantidade; i++) {
        unsigned int pixel = imagem->pixels[i];
        unsigned int digitos = pixel >= 100U ? 3U : (pixel >= 10U ? 2U : 1U);
        bool fim_fileira = ((i + 1U) % imagem->largura) == 0U;

        // Cauê: mantem linhas P2 dentro do limite de 70 caracteres do Netpbm.
        if (largura_linha > 0U && largura_linha + 1U + digitos > PGM_P2_MAX_LINHA) {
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

        if (fprintf(arquivo, "%u", pixel) < 0) {
            return PGM_IO;
        }
        largura_linha += digitos;

        if (fim_fileira) {
            if (fputc('\n', arquivo) == EOF) {
                return PGM_IO;
            }
            largura_linha = 0U;
        }
    }

    return PGM_OK;
}

void pgm_liberar(ImagemPGM *imagem) {
    if (imagem != NULL) {
        free(imagem->pixels);
        imagem->largura = 0U;
        imagem->altura = 0U;
        imagem->maxval = 0U;
        imagem->pixels = NULL;
    }
}

int pgm_dimensoes_trabalho(const ImagemPGM *imagem) {
    if (imagem == NULL || imagem->largura != imagem->altura) {
        return 0;
    }
    return imagem->largura == 128U || imagem->largura == 256U ||
           imagem->largura == 512U || imagem->largura == 1024U;
}

ErroPGM pgm_ler(const char *caminho, ImagemPGM *imagem) {
    FILE *arquivo;
    ImagemPGM nova = {0};
    size_t quantidade;
    int formato = 0;
    ErroPGM erro;

    if (caminho == NULL || imagem == NULL) {
        return PGM_ARGUMENTO;
    }

    arquivo = fopen(caminho, "rb");
    if (arquivo == NULL) {
        return PGM_IO;
    }

    erro = ler_cabecalho_pgm(arquivo, &nova, &formato);
    if (erro != PGM_OK) {
        goto fim;
    }

    quantidade = nova.largura * nova.altura;
    nova.pixels = malloc(quantidade);
    if (nova.pixels == NULL) {
        erro = PGM_MEMORIA;
        goto fim;
    }

    if (formato == PGM_FORMATO_P5) {
        erro = ler_raster_p5(arquivo, &nova, quantidade);
        if (erro == PGM_OK) {
            erro = verificar_excedente_p5(arquivo);
        }
    } else {
        erro = ler_raster_p2(arquivo, &nova, quantidade);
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

static ErroPGM validar_escrita(const ImagemPGM *imagem, int formato) {
    size_t quantidade;
    size_t i;

    if (imagem == NULL || imagem->pixels == NULL) {
        return PGM_ARGUMENTO;
    }
    if (formato != PGM_FORMATO_P2 && formato != PGM_FORMATO_P5) {
        return PGM_ARGUMENTO;
    }
    if (imagem->largura == 0U || imagem->altura == 0U ||
        imagem->largura > SIZE_MAX / imagem->altura) {
        return PGM_DIMENSOES;
    }
    if (imagem->maxval == 0U || imagem->maxval > 255U) {
        return PGM_MAXVAL;
    }

    quantidade = imagem->largura * imagem->altura;
    for (i = 0U; i < quantidade; i++) {
        if (imagem->pixels[i] > imagem->maxval) {
            return PGM_AMOSTRA;
        }
    }
    return PGM_OK;
}

static ErroPGM escrever_imagem_validada(FILE *arquivo, const ImagemPGM *imagem, int formato) {
    if (fprintf(arquivo, "P%d\n%zu %zu\n%u\n",
                formato, imagem->largura, imagem->altura, imagem->maxval) < 0) {
        return PGM_IO;
    }

    if (formato == PGM_FORMATO_P5) {
        return escrever_raster_p5(arquivo, imagem, imagem->largura * imagem->altura);
    }
    return escrever_raster_p2(arquivo, imagem, imagem->largura * imagem->altura);
}

ErroPGM pgm_escrever_fluxo(FILE *arquivo, const ImagemPGM *imagem, int formato) {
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

ErroPGM pgm_escrever(const char *caminho, const ImagemPGM *imagem, int formato) {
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

    // Cauê: remove arquivo parcial se a gravacao falhar apos a abertura.
    if (erro != PGM_OK) {
        remove(caminho);
    }

    return erro;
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
