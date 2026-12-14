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
        fwrite(linha->texto, 1, linha->tamanho, linha->saida);
        fputc('\n', linha->saida);
    }
    linha->linha_anterior_vazia = vazia;
    linha->tamanho = 0;
    linha->teve_comentario_removido = 0;
}

static int remover_comentarios(FILE *entrada, FILE *saida) {
    LinhaSaida linha = {NULL, 0, 0, 0, 0, NULL};
    enum EstadoLeitura estado = ESTADO_CODIGO;
    int em_cabecalho = 1;
    int caractere;
    int anterior = 0;
    int ok = 1;

    linha.saida = saida;
    while (ok && (caractere = fgetc(entrada)) != EOF) {
        switch (estado) {
        case ESTADO_CODIGO:
            if (caractere == '/') {
                int seguinte = fgetc(entrada);

                if (seguinte == '/' || seguinte == '*') {
                    estado = seguinte == '/' ? ESTADO_COMENTARIO_LINHA : ESTADO_COMENTARIO_BLOCO;
                    if (em_cabecalho) {
                        ok = linha_acrescentar(&linha, '/') && linha_acrescentar(&linha, (char)seguinte);
                    } else {
                        linha.teve_comentario_removido = 1;
                    }
                    anterior = 0;
                    break;
                }
                if (seguinte != EOF) {
                    ungetc(seguinte, entrada);
                }
            }
            if (caractere == '\n') {
                linha_finalizar(&linha);
                break;
            }
            if (caractere != ' ' && caractere != '\t' && caractere != '\r') {
                em_cabecalho = 0;
            }
            if (caractere == '"') {
                estado = ESTADO_TEXTO;
            } else if (caractere == '\'') {
                estado = ESTADO_CARACTERE;
            }
            ok = linha_acrescentar(&linha, (char)caractere);
            break;
        case ESTADO_TEXTO:
        case ESTADO_CARACTERE:
            ok = linha_acrescentar(&linha, (char)caractere);
            if (caractere == '\\') {
                int escapado = fgetc(entrada);

                if (escapado != EOF) {
                    ok = ok && linha_acrescentar(&linha, (char)escapado);
                }
            } else if ((estado == ESTADO_TEXTO && caractere == '"') ||
                       (estado == ESTADO_CARACTERE && caractere == '\'')) {
                estado = ESTADO_CODIGO;
            }
            break;
        case ESTADO_COMENTARIO_LINHA:
            /* A barra invertida une as linhas antes da análise dos comentários em C. */
            if (!em_cabecalho && caractere == '\n' && anterior == '\\') {
                break;
            }
            if (caractere == '\n') {
                estado = ESTADO_CODIGO;
                linha_finalizar(&linha);
            } else if (em_cabecalho) {
                ok = linha_acrescentar(&linha, (char)caractere);
            }
            break;
        case ESTADO_COMENTARIO_BLOCO:
            if (em_cabecalho) {
                ok = linha_acrescentar(&linha, (char)caractere);
            }
            if (caractere == '\n') {
                if (em_cabecalho) {
                    linha.tamanho--;
                } else {
                    linha.teve_comentario_removido = 1;
                }
                linha_finalizar(&linha);
            } else if (anterior == '*' && caractere == '/') {
                estado = ESTADO_CODIGO;
                if (!em_cabecalho && linha.tamanho > 0 &&
                    linha.texto[linha.tamanho - 1] != ' ') {
                    ok = linha_acrescentar(&linha, ' ');
                }
                caractere = 0;
            }
            break;
        }
        anterior = caractere;
    }
    if (ok && linha.tamanho > 0) {
        linha_finalizar(&linha);
    }
    free(linha.texto);
    if (!ok) {
        fprintf(stderr, "Erro: memoria insuficiente.\n");
        return 0;
    }
    if (estado == ESTADO_COMENTARIO_BLOCO) {
        fprintf(stderr, "Erro: comentario de bloco sem fechamento.\n");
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
