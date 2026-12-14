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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum EstadoLeitura {
    ESTADO_CODIGO,
    ESTADO_TEXTO,
    ESTADO_CARACTERE,
    ESTADO_COMENTARIO_LINHA,
    ESTADO_COMENTARIO_BLOCO
};

typedef struct {
    char *texto;
    size_t tamanho;
    size_t capacidade;
    int teve_comentario_removido;
    int linha_anterior_vazia;
    FILE *saida;
} LinhaSaida;

static int linha_acrescentar(LinhaSaida *linha, char caractere) {
    if (linha->tamanho + 1 >= linha->capacidade) {
        size_t nova_capacidade = linha->capacidade == 0 ? 256 : linha->capacidade * 2;
        char *novo_texto = realloc(linha->texto, nova_capacidade);

        if (novo_texto == NULL) {
            return 0;
        }
        linha->texto = novo_texto;
        linha->capacidade = nova_capacidade;
    }
    linha->texto[linha->tamanho++] = caractere;
    return 1;
}

static int linha_so_espacos(const LinhaSaida *linha) {
    size_t i;

    for (i = 0; i < linha->tamanho; i++) {
        if (linha->texto[i] != ' ' && linha->texto[i] != '\t' && linha->texto[i] != '\r') {
            return 0;
        }
    }
    return 1;
}

static void linha_finalizar(LinhaSaida *linha) {
    int vazia = linha_so_espacos(linha);

    if (vazia && linha->teve_comentario_removido) {
        linha->tamanho = 0;
        linha->teve_comentario_removido = 0;
        return;
    }
    while (linha->tamanho > 0 &&
           (linha->texto[linha->tamanho - 1] == ' ' ||
            linha->texto[linha->tamanho - 1] == '\t' ||
            linha->texto[linha->tamanho - 1] == '\r')) {
        linha->tamanho--;
    }
    if (!(vazia && linha->linha_anterior_vazia)) {
        if (linha->tamanho > 0) {
            fwrite(linha->texto, 1, linha->tamanho, linha->saida);
        }
        fputc('\n', linha->saida);
    }
    linha->linha_anterior_vazia = vazia;
    linha->tamanho = 0;
    linha->teve_comentario_removido = 0;
}

static size_t tamanho_continuacao(const char *buf, size_t len, size_t pos) {
    if (pos < len && buf[pos] == '\\') {
        if (pos + 1 < len && buf[pos + 1] == '\n') {
            return 2;
        }
        if (pos + 2 < len && buf[pos + 1] == '\r' && buf[pos + 2] == '\n') {
            return 3;
        }
    }
    return 0;
}

static size_t avancar_continuacoes(const char *buf, size_t len, size_t pos) {
    size_t salto;

    while ((salto = tamanho_continuacao(buf, len, pos)) > 0) {
        pos += salto;
    }
    return pos;
}

static int emitir_trecho(LinhaSaida *linha, const char *buf, size_t inicio, size_t fim) {
    size_t i;

    for (i = inicio; i < fim; i++) {
        if (buf[i] == '\r' && i + 1 < fim && buf[i + 1] == '\n') {
            linha_finalizar(linha);
            i++;
        } else if (buf[i] == '\n') {
            linha_finalizar(linha);
        } else if (!linha_acrescentar(linha, buf[i])) {
            return 0;
        }
    }
    return 1;
}

static int ler_arquivo_inteiro(FILE *entrada, char **buf_saida, size_t *len_saida) {
    char *buf = NULL;
    size_t len = 0;
    size_t cap = 0;
    char bloco[4096];
    size_t lidos;

    while ((lidos = fread(bloco, 1, sizeof(bloco), entrada)) > 0) {
        if (len + lidos > cap) {
            size_t nova_cap = cap == 0 ? 4096 : cap * 2;
            char *novo_buf;

            while (nova_cap < len + lidos) {
                nova_cap *= 2;
            }
            novo_buf = realloc(buf, nova_cap);
            if (novo_buf == NULL) {
                free(buf);
                return 0;
            }
            buf = novo_buf;
            cap = nova_cap;
        }
        memcpy(buf + len, bloco, lidos);
        len += lidos;
    }
    if (ferror(entrada)) {
        free(buf);
        return 0;
    }
    *buf_saida = buf;
    *len_saida = len;
    return 1;
}

static int remover_comentarios(FILE *entrada, FILE *saida) {
    LinhaSaida linha = {NULL, 0, 0, 0, 0, NULL};
    enum EstadoLeitura estado = ESTADO_CODIGO;
    char *buf = NULL;
    size_t len = 0;
    size_t pos = 0;
    int em_cabecalho = 1;
    int ok = 1;

    if (!ler_arquivo_inteiro(entrada, &buf, &len)) {
        fprintf(stderr, "Erro ao ler arquivo de entrada.\n");
        return 0;
    }

    linha.saida = saida;
    while (ok && pos < len) {
        size_t salto;
        size_t prox;
        char c = buf[pos];

        switch (estado) {
        case ESTADO_CODIGO:
            if (c == '/') {
                prox = avancar_continuacoes(buf, len, pos + 1);
                if (prox < len && (buf[prox] == '/' || buf[prox] == '*')) {
                    estado = buf[prox] == '/' ? ESTADO_COMENTARIO_LINHA : ESTADO_COMENTARIO_BLOCO;
                    if (em_cabecalho) {
                        ok = emitir_trecho(&linha, buf, pos, prox + 1);
                    } else {
                        linha.teve_comentario_removido = 1;
                    }
                    pos = prox + 1;
                    break;
                }
            }
            if (c == '\r' && pos + 1 < len && buf[pos + 1] == '\n') {
                linha_finalizar(&linha);
                pos += 2;
                break;
            }
            if (c == '\n') {
                linha_finalizar(&linha);
                pos++;
                break;
            }
            if (c != ' ' && c != '\t' && c != '\r') {
                em_cabecalho = 0;
            }
            if (c == '"') {
                estado = ESTADO_TEXTO;
            } else if (c == '\'') {
                estado = ESTADO_CARACTERE;
            }
            ok = linha_acrescentar(&linha, c);
            pos++;
            break;

        case ESTADO_TEXTO:
        case ESTADO_CARACTERE:
            salto = tamanho_continuacao(buf, len, pos);
            if (salto > 0) {
                ok = linha_acrescentar(&linha, '\\');
                if (ok) {
                    linha_finalizar(&linha);
                }
                pos += salto;
                break;
            }
            if (c == '\\') {
                ok = linha_acrescentar(&linha, '\\');
                pos++;
                while (ok && (salto = tamanho_continuacao(buf, len, pos)) > 0) {
                    ok = linha_acrescentar(&linha, '\\');
                    if (ok) {
                        linha_finalizar(&linha);
                    }
                    pos += salto;
                }
                if (ok && pos < len) {
                    if (buf[pos] == '\r' && pos + 1 < len && buf[pos + 1] == '\n') {
                        linha_finalizar(&linha);
                        pos += 2;
                    } else if (buf[pos] == '\n') {
                        linha_finalizar(&linha);
                        pos++;
                    } else {
                        ok = linha_acrescentar(&linha, buf[pos]);
                        pos++;
                    }
                }
                break;
            }
            if (c == '\r' && pos + 1 < len && buf[pos + 1] == '\n') {
                linha_finalizar(&linha);
                pos += 2;
                break;
            }
            if (c == '\n') {
                linha_finalizar(&linha);
                pos++;
                break;
            }
            ok = linha_acrescentar(&linha, c);
            if ((estado == ESTADO_TEXTO && c == '"') ||
                (estado == ESTADO_CARACTERE && c == '\'')) {
                estado = ESTADO_CODIGO;
            }
            pos++;
            break;

        case ESTADO_COMENTARIO_LINHA:
            salto = tamanho_continuacao(buf, len, pos);
            if (salto > 0) {
                if (em_cabecalho) {
                    ok = linha_acrescentar(&linha, '\\');
                    if (ok) {
                        linha_finalizar(&linha);
                    }
                }
                pos += salto;
                break;
            }
            if (c == '\r' && pos + 1 < len && buf[pos + 1] == '\n') {
                estado = ESTADO_CODIGO;
                linha_finalizar(&linha);
                pos += 2;
                break;
            }
            if (c == '\n') {
                estado = ESTADO_CODIGO;
                linha_finalizar(&linha);
                pos++;
                break;
            }
            if (em_cabecalho) {
                ok = linha_acrescentar(&linha, c);
            }
            pos++;
            break;

        case ESTADO_COMENTARIO_BLOCO:
            if (c == '*') {
                prox = avancar_continuacoes(buf, len, pos + 1);
                if (prox < len && buf[prox] == '/') {
                    if (em_cabecalho) {
                        ok = emitir_trecho(&linha, buf, pos, prox + 1);
                    } else {
                        linha.teve_comentario_removido = 1;
                        if (linha.tamanho > 0 &&
                            linha.texto[linha.tamanho - 1] != ' ' &&
                            linha.texto[linha.tamanho - 1] != '\t') {
                            ok = linha_acrescentar(&linha, ' ');
                        }
                    }
                    estado = ESTADO_CODIGO;
                    pos = prox + 1;
                    break;
                }
            }
            if (c == '\r' && pos + 1 < len && buf[pos + 1] == '\n') {
                if (em_cabecalho) {
                    linha_finalizar(&linha);
                }
                pos += 2;
                break;
            }
            if (c == '\n') {
                if (em_cabecalho) {
                    linha_finalizar(&linha);
                }
                pos++;
                break;
            }
            if (em_cabecalho) {
                ok = linha_acrescentar(&linha, c);
            }
            pos++;
            break;
        }
    }
    if (ok && linha.tamanho > 0) {
        linha_finalizar(&linha);
    }
    free(linha.texto);
    free(buf);
    if (!ok) {
        fprintf(stderr, "Erro: memoria insuficiente.\n");
        return 0;
    }
    if (estado == ESTADO_COMENTARIO_BLOCO) {
        fprintf(stderr, "Erro: comentario de bloco sem fechamento.\n");
        return 0;
    }
    if (ferror(saida)) {
        fprintf(stderr, "Erro ao gravar arquivo de saida.\n");
        return 0;
    }
    return 1;
}

int main(int argc, char **argv) {
    FILE *entrada;
    FILE *saida;
    int ok;

    if (argc != 3) {
        fprintf(stderr, "Uso: %s <fonte.c> <fonte_sem_comentarios.c>\n", argv[0]);
        return 1;
    }
    if (strcmp(argv[1], argv[2]) == 0) {
        fprintf(stderr, "Erro: entrada e saida devem ser arquivos diferentes.\n");
        return 1;
    }
    entrada = fopen(argv[1], "rb");
    if (entrada == NULL) {
        fprintf(stderr, "Erro ao abrir '%s'.\n", argv[1]);
        return 1;
    }
    saida = fopen(argv[2], "wb");
    if (saida == NULL) {
        fprintf(stderr, "Erro ao criar '%s'.\n", argv[2]);
        fclose(entrada);
        return 1;
    }
    ok = remover_comentarios(entrada, saida);
    fclose(entrada);
    if (fclose(saida) != 0) {
        ok = 0;
    }
    return ok ? 0 : 1;
}
