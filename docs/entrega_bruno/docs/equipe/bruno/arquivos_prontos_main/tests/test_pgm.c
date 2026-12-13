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

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CAMINHO_FIXTURE "build/pgm_fixture.tmp"
#define CAMINHO_SAIDA "build/pgm_saida.tmp"

typedef struct {
    unsigned long verificacoes;
    unsigned long falhas;
} ResultadoTestes;

static void conferir(ResultadoTestes *resultado,
                     bool condicao,
                     const char *descricao) {
    resultado->verificacoes++;
    if (!condicao) {
        resultado->falhas++;
        fprintf(stderr, "FALHA: %s\n", descricao);
    }
}

static bool gravar_fixture(const char *caminho, const void *dados, size_t tamanho) {
    FILE *arquivo = fopen(caminho, "wb");
    if (arquivo == NULL) {
        return false;
    }
    if (tamanho > 0U && fwrite(dados, 1U, tamanho, arquivo) != tamanho) {
        fclose(arquivo);
        return false;
    }
    return fclose(arquivo) == 0;
}

static void testar_caso_erro(ResultadoTestes *resultado,
                             const char *descricao,
                             const void *dados,
                             size_t tamanho,
                             ErroPGM esperado) {
    struct pgm imagem = {0};
    ErroPGM obtido;

    if (!gravar_fixture(CAMINHO_FIXTURE, dados, tamanho)) {
        conferir(resultado, false, "criar fixture temporaria");
        return;
    }

    obtido = pgm_ler(CAMINHO_FIXTURE, &imagem);
    conferir(resultado, obtido == esperado, descricao);
    pgm_liberar(&imagem);
}

static void testar_leitura_p2_e_p5(ResultadoTestes *resultado) {
    const char *p2_comentado =
        "P2\n# inicio\n2 # largura\n2\n# antes do maxval\n15\n"
        "0 # primeiro pixel\n5\n# entre pixels\n10 15 # comentario final\n";
    const unsigned char p5_especiais[] = "P5\n# teste\n3 1\n255\n\x23\x0a\x20";
    const unsigned char p5_mesma_linha[] = "P5 # comentario na mesma linha\n2 1\n255\nAB";
    const unsigned char p5_colado[] = "P5#colado\n2 1\n255\nCD";
    const unsigned char p5_cr_comentario[] = "P5\n# comentario CR\r1 1\n255\nZ";
    struct pgm imagem = {0};

    /* P2 com comentarios no cabecalho e entre pixels, conferindo todos os valores. */
    conferir(resultado,
             gravar_fixture(CAMINHO_FIXTURE, p2_comentado, strlen(p2_comentado)),
             "gravar fixture P2 comentado");
    conferir(resultado,
             pgm_ler(CAMINHO_FIXTURE, &imagem) == PGM_OK,
             "ler P2 com comentarios entre tokens e pixels");
    conferir(resultado,
             imagem.c == 2U && imagem.r == 2U && imagem.mv == 15U &&
             imagem.pData != NULL && imagem.pData[0] == 0U &&
             imagem.pData[1] == 5U && imagem.pData[2] == 10U &&
             imagem.pData[3] == 15U,
             "conferir dimensoes, maxval e pixels lidos de P2");
    pgm_liberar(&imagem);

    /* P2 encerrando diretamente no ultimo digito antes de EOF (sem LF final). */
    conferir(resultado,
             gravar_fixture(CAMINHO_FIXTURE,
                            "P2\n# inicio\n2 # largura\n1\n15\n3 15",
                            strlen("P2\n# inicio\n2 # largura\n1\n15\n3 15")),
             "gravar fixture P2 sem LF apos ultimo pixel");
    conferir(resultado,
             pgm_ler(CAMINHO_FIXTURE, &imagem) == PGM_OK &&
             imagem.c == 2U && imagem.r == 1U && imagem.mv == 15U &&
             imagem.pData != NULL && imagem.pData[0] == 3U && imagem.pData[1] == 15U,
             "ler P2 encerrando no ultimo digito antes de EOF");
    pgm_liberar(&imagem);

    /* P2 com comentario colado no ultimo pixel sem LF final. */
    testar_caso_erro(resultado,
                     "P2 com comentario colado no ultimo pixel sem LF",
                     "P2\n1 1\n15\n7#sem_lf",
                     strlen("P2\n1 1\n15\n7#sem_lf"),
                     PGM_OK);

    /* P5 iniciando pelos bytes '#', LF e espaco (0x23, 0x0A, 0x20). */
    conferir(resultado,
             gravar_fixture(CAMINHO_FIXTURE, p5_especiais, sizeof(p5_especiais) - 1U),
             "gravar fixture P5 com 0x23 0x0A 0x20");
    conferir(resultado,
             pgm_ler(CAMINHO_FIXTURE, &imagem) == PGM_OK,
             "ler P5 com bytes especiais no inicio do raster");
    conferir(resultado,
             imagem.c == 3U && imagem.r == 1U && imagem.mv == 255U &&
             imagem.pData != NULL && imagem.pData[0] == 0x23U &&
             imagem.pData[1] == 0x0AU && imagem.pData[2] == 0x20U,
             "preservar bytes 0x23, 0x0A e 0x20 no raster P5");
    pgm_liberar(&imagem);

    /* P5 com comentario na mesma linha da assinatura (como 4.2.07.pgm e 5.2.10.pgm). */
    conferir(resultado,
             gravar_fixture(CAMINHO_FIXTURE, p5_mesma_linha, sizeof(p5_mesma_linha) - 1U),
             "gravar fixture P5 comentario mesma linha");
    conferir(resultado,
             pgm_ler(CAMINHO_FIXTURE, &imagem) == PGM_OK &&
             imagem.pData != NULL && imagem.pData[0] == 'A' && imagem.pData[1] == 'B',
             "ler P5 com comentario na mesma linha de P5");
    pgm_liberar(&imagem);

    /* P5 com comentario colado na assinatura e comentario terminado em CR. */
    conferir(resultado,
             gravar_fixture(CAMINHO_FIXTURE, p5_colado, sizeof(p5_colado) - 1U),
             "gravar fixture P5 comentario colado");
    conferir(resultado,
             pgm_ler(CAMINHO_FIXTURE, &imagem) == PGM_OK &&
             imagem.pData != NULL && imagem.pData[0] == 'C' && imagem.pData[1] == 'D',
             "ler P5 com comentario colado em P5");
    pgm_liberar(&imagem);

    conferir(resultado,
             gravar_fixture(CAMINHO_FIXTURE, p5_cr_comentario, sizeof(p5_cr_comentario) - 1U),
             "gravar fixture P5 comentario com CR");
    conferir(resultado,
             pgm_ler(CAMINHO_FIXTURE, &imagem) == PGM_OK &&
             imagem.pData != NULL && imagem.pData[0] == 'Z',
             "ler P5 com comentario terminado em CR");
    pgm_liberar(&imagem);
}

static void testar_interface_professor(ResultadoTestes *resultado) {
    char entrada[] = "build/pgm professor entrada.pgm";
    char saida[] = "build/pgm professor saida.pgm";
    const unsigned char arquivo_crlf[] =
        "P5\r\n# cabecalho com CRLF\r\n5 1\r\n180\r\n\x0A\x00\x0D\x0A\x1A";
    const unsigned char raster[] = {0x0A, 0x00, 0x0D, 0x0A, 0x1A};
    const unsigned char separador_cr[] = "P5\n1 1\n180\r\x0A";
    struct pgm imagem = {0};
    struct pgm volta = {0};
    const int tipos[] = {PGM_FORMATO_P2, PGM_FORMATO_P5};

    if (!gravar_fixture(entrada, arquivo_crlf, sizeof(arquivo_crlf) - 1U)) {
        conferir(resultado, false, "gravar P5 com CRLF e caminho com espacos");
        goto fim;
    }
    readPGMImage(&imagem, entrada);
    conferir(resultado, imagem.tipo == 5 && imagem.c == 5 && imagem.r == 1 &&
             imagem.mv == 180 && imagem.pData != NULL &&
             memcmp(imagem.pData, raster, sizeof(raster)) == 0,
             "readPGMImage separa CRLF do cabecalho e preserva bytes do raster");

    for (size_t i = 0U; i < sizeof(tipos) / sizeof(tipos[0]); i++) {
        imagem.tipo = tipos[i];
        remove(saida);
        writePGMImage(&imagem, saida);
        conferir(resultado, pgm_ler(saida, &volta) == PGM_OK &&
                 volta.tipo == tipos[i] && volta.c == 5 && volta.r == 1 &&
                 volta.mv == 180 && memcmp(volta.pData, raster, sizeof(raster)) == 0,
                 "writePGMImage preserva tipo, maxval e raster com caminho com espacos");
        pgm_liberar(&volta);
    }

    testar_caso_erro(resultado, "P5 CRLF truncado rejeitado", arquivo_crlf,
                     sizeof(arquivo_crlf) - 2U, PGM_TRUNCADO);
    conferir(resultado, gravar_fixture(entrada, separador_cr, sizeof(separador_cr) - 1U) &&
             pgm_ler(entrada, &volta) == PGM_OK && volta.pData[0] == 0x0A,
             "P5 com CR isolado no fim do cabecalho preserva pixel inicial LF");
    pgm_liberar(&volta);
    conferir(resultado, volta.tipo == 0 && volta.c == 0 && volta.r == 0 &&
             volta.mv == 0 && volta.pData == NULL, "liberacao zera a struct do professor");

    imagem.c = -1;
    conferir(resultado, pgm_escrever(saida, &imagem, PGM_FORMATO_P5) == PGM_DIMENSOES,
             "rejeitar dimensao negativa na struct do professor");
    imagem.c = 5;
    imagem.mv = -1;
    conferir(resultado, pgm_escrever(saida, &imagem, PGM_FORMATO_P5) == PGM_MAXVAL,
             "rejeitar maxval negativo na struct do professor");
fim:
    pgm_liberar(&imagem);
    remove(entrada);
    remove(saida);
}

static void testar_dados_excedentes(ResultadoTestes *resultado) {
    const unsigned char p5_sem_extra[] = "P5\n1 1\n255\nX";
    const unsigned char p5_um_lf[] = "P5\n1 1\n255\nX\n";
    const unsigned char p5_dois_lf[] = "P5\n1 1\n255\nX\n\n";
    const unsigned char p5_crlf[] = "P5\n1 1\n255\nX\r\n";
    const unsigned char p5_espaco[] = "P5\n1 1\n255\nX ";
    const unsigned char p5_nul[] = {'P', '5', '\n', '1', ' ', '1', '\n', '2', '5', '5', '\n', 'X', '\0'};
    const unsigned char p5_lixo[] = "P5\n1 1\n255\nXab";

    testar_caso_erro(resultado, "P5 sem byte extra", p5_sem_extra, sizeof(p5_sem_extra) - 1U, PGM_OK);
    testar_caso_erro(resultado, "P5 com 1 LF final", p5_um_lf, sizeof(p5_um_lf) - 1U, PGM_OK);
    testar_caso_erro(resultado, "P5 com 2 LFs finais", p5_dois_lf, sizeof(p5_dois_lf) - 1U, PGM_EXCEDENTE);
    testar_caso_erro(resultado, "P5 com CRLF final", p5_crlf, sizeof(p5_crlf) - 1U, PGM_EXCEDENTE);
    testar_caso_erro(resultado, "P5 com espaco extra", p5_espaco, sizeof(p5_espaco) - 1U, PGM_EXCEDENTE);
    testar_caso_erro(resultado, "P5 com byte NUL extra", p5_nul, sizeof(p5_nul), PGM_EXCEDENTE);
    testar_caso_erro(resultado, "P5 com bytes extras", p5_lixo, sizeof(p5_lixo) - 1U, PGM_EXCEDENTE);

    testar_caso_erro(resultado,
                     "P2 com espacos e comentario apos ultimo pixel",
                     "P2\n1 1\n15\n7  # ok\n  \t",
                     strlen("P2\n1 1\n15\n7  # ok\n  \t"),
                     PGM_OK);
    testar_caso_erro(resultado,
                     "P2 com pixel excedente",
                     "P2\n1 1\n15\n7 8\n",
                     strlen("P2\n1 1\n15\n7 8\n"),
                     PGM_EXCEDENTE);
}

static void testar_entradas_invalidas(ResultadoTestes *resultado) {
    const char nul_magic[] = {'P', '2', '\0', 'x', ' ', '1', ' ', '1', '\n', '1', '5', '\n', '7'};
    const char nul_dim[] = {'P', '5', '\n', '1', '\0', 'a', ' ', '1', '\n', '2', '5', '5', '\n', 'X'};
    const char nul_max[] = {'P', '5', '\n', '1', ' ', '1', '\n', '2', '5', '5', '\0', ' ', 'X'};
    const char nul_px[] = {'P', '2', '\n', '1', ' ', '1', '\n', '1', '5', '\n', '\0', 'x', 'y'};
    const char *largura_65_digitos =
        "P2\n10000000000000000000000000000000000000000000000000000000000000000 1\n1\n0\n";

    testar_caso_erro(resultado, "arquivo vazio", "", 0U, PGM_TRUNCADO);
    testar_caso_erro(resultado, "comentario sem LF antes de EOF", "P2\n# sem fim", 12U, PGM_TRUNCADO);
    testar_caso_erro(resultado, "assinatura P3 invalida", "P3\n1 1\n1\n0\n", 11U, PGM_FORMATO);
    testar_caso_erro(resultado, "assinatura P2 com NUL", nul_magic, sizeof(nul_magic), PGM_FORMATO);
    testar_caso_erro(resultado, "dimensao com NUL", nul_dim, sizeof(nul_dim), PGM_FORMATO);
    testar_caso_erro(resultado, "maxval com NUL", nul_max, sizeof(nul_max), PGM_FORMATO);
    testar_caso_erro(resultado, "pixel P2 iniciado por NUL", nul_px, sizeof(nul_px), PGM_FORMATO);
    testar_caso_erro(resultado, "pixel P2 negativo", "P2\n1 1\n15\n-1\n", 13U, PGM_FORMATO);

    testar_caso_erro(resultado, "largura zero", "P2\n0 1\n1\n0\n", 11U, PGM_DIMENSOES);
    testar_caso_erro(resultado, "altura zero", "P2\n1 0\n1\n0\n", 11U, PGM_DIMENSOES);
    testar_caso_erro(resultado,
                     "overflow em largura * altura",
                     "P2\n18446744073709551615 2\n1\n",
                     strlen("P2\n18446744073709551615 2\n1\n"),
                     PGM_DIMENSOES);
    testar_caso_erro(resultado,
                     "overflow em largura com 65 digitos",
                     largura_65_digitos,
                     strlen(largura_65_digitos),
                     PGM_DIMENSOES);

    testar_caso_erro(resultado, "maxval zero", "P5\n1 1\n0\n\x00", 10U, PGM_MAXVAL);
    testar_caso_erro(resultado, "maxval 256", "P5\n1 1\n256\n\x00", 12U, PGM_MAXVAL);
    testar_caso_erro(resultado,
                     "overflow em maxval retorna PGM_MAXVAL",
                     "P2\n1 1\n99999999999999999999\n0\n",
                     strlen("P2\n1 1\n99999999999999999999\n0\n"),
                     PGM_MAXVAL);

    testar_caso_erro(resultado, "amostra P2 > maxval", "P2\n1 1\n15\n16\n", 13U, PGM_AMOSTRA);
    testar_caso_erro(resultado, "amostra P5 > maxval", "P5\n1 1\n10\n\x0b", 11U, PGM_AMOSTRA);
    testar_caso_erro(resultado,
                     "overflow em amostra P2 retorna PGM_AMOSTRA",
                     "P2\n1 1\n255\n99999999999999999999\n",
                     strlen("P2\n1 1\n255\n99999999999999999999\n"),
                     PGM_AMOSTRA);

    testar_caso_erro(resultado, "raster P5 truncado", "P5\n2 1\n255\nX", 12U, PGM_TRUNCADO);
    testar_caso_erro(resultado, "raster P2 truncado", "P2\n2 1\n15\n5", 11U, PGM_TRUNCADO);
}

static size_t maior_linha_arquivo(const char *caminho) {
    FILE *arquivo = fopen(caminho, "rb");
    size_t maxima = 0U;
    size_t atual = 0U;
    int c;

    if (arquivo == NULL) {
        return SIZE_MAX;
    }
    while ((c = fgetc(arquivo)) != EOF) {
        if (c == '\n') {
            if (atual > maxima) {
                maxima = atual;
            }
            atual = 0U;
        } else {
            atual++;
        }
    }
    if (atual > maxima) {
        maxima = atual;
    }
    fclose(arquivo);
    return maxima;
}

static void testar_escrita_reconstrucao_e_contratos(ResultadoTestes *resultado) {
    uint8_t pixels_orig[6] = {0U, 0x23U, 0x0AU, 0x20U, 127U, 200U};
    struct pgm original = {.c = 3U, .r = 2U, .mv = 200U, .pData = pixels_orig};
    struct pgm volta = {0};
    struct pgm imagem = {0};
    int formatos[2] = {PGM_FORMATO_P2, PGM_FORMATO_P5};
    size_t i;

    /* Ida e volta em P2 e P5 comparando metadados e valores dos pixels. */
    for (i = 0U; i < 2U; i++) {
        conferir(resultado,
                 pgm_escrever(CAMINHO_SAIDA, &original, formatos[i]) == PGM_OK,
                 "escrever PGM valido");
        conferir(resultado,
                 pgm_ler(CAMINHO_SAIDA, &volta) == PGM_OK,
                 "reler PGM gravado");
        conferir(resultado,
                 volta.pData != NULL && volta.c == original.c &&
                 volta.r == original.r && volta.mv == original.mv &&
                 memcmp(volta.pData, original.pData, sizeof(pixels_orig)) == 0,
                 "preservar dimensoes, maxval e pixels na ida e volta");
        pgm_liberar(&volta);
    }

    /* Linhas P2 respeitam limite de 70 caracteres mesmo em imagem larga. */
    {
        uint8_t *linha_larga = malloc(256U);
        struct pgm larga = {.c = 256U, .r = 1U, .mv = 255U, .pData = linha_larga};
        conferir(resultado, linha_larga != NULL, "alocar imagem 256x1 para teste P2");
        if (linha_larga != NULL) {
            memset(linha_larga, 200, 256U);
            conferir(resultado,
                     pgm_escrever(CAMINHO_SAIDA, &larga, PGM_FORMATO_P2) == PGM_OK,
                     "escrever P2 256x1");
            conferir(resultado,
                     maior_linha_arquivo(CAMINHO_SAIDA) <= 70U,
                     "linhas P2 respeitam limite de 70 caracteres");
            conferir(resultado,
                     pgm_ler(CAMINHO_SAIDA, &volta) == PGM_OK &&
                     volta.pData != NULL && memcmp(volta.pData, linha_larga, 256U) == 0,
                     "reler P2 com quebra de linha <= 70 chars");
            pgm_liberar(&volta);
            free(linha_larga);
        }
    }

    /* Invariante: falha de pgm_ler nao altera struct previamente carregada. */
    conferir(resultado,
             pgm_escrever(CAMINHO_SAIDA, &original, PGM_FORMATO_P5) == PGM_OK &&
             pgm_ler(CAMINHO_SAIDA, &imagem) == PGM_OK,
             "carregar imagem valida antes de testar falha");
    conferir(resultado,
             gravar_fixture(CAMINHO_FIXTURE, "P5\n2 1\n255\nX", 12U),
             "gravar fixture truncada para invariante");
    conferir(resultado,
             pgm_ler(CAMINHO_FIXTURE, &imagem) == PGM_TRUNCADO &&
             imagem.c == 3U && imagem.r == 2U &&
             imagem.pData != NULL && imagem.pData[1] == 0x23U,
             "struct anterior permanece intacta apos falha de pgm_ler");
    pgm_liberar(&imagem);

    /* Argumentos invalidos, E/S e validacoes na escrita. */
    conferir(resultado, pgm_ler(NULL, &imagem) == PGM_ARGUMENTO, "pgm_ler caminho NULL");
    conferir(resultado, pgm_ler(CAMINHO_SAIDA, NULL) == PGM_ARGUMENTO, "pgm_ler imagem NULL");
    conferir(resultado, pgm_ler("build/nao_existe_pgm.pgm", &imagem) == PGM_IO, "pgm_ler arquivo inexistente");
    conferir(resultado, pgm_escrever(NULL, &original, PGM_FORMATO_P5) == PGM_ARGUMENTO, "pgm_escrever caminho NULL");
    conferir(resultado, pgm_escrever(CAMINHO_SAIDA, NULL, PGM_FORMATO_P5) == PGM_ARGUMENTO, "pgm_escrever imagem NULL");
    conferir(resultado, pgm_escrever(CAMINHO_SAIDA, &original, 3) == PGM_ARGUMENTO, "pgm_escrever formato 3");
    conferir(resultado,
             pgm_escrever("build/dir_inexistente/saida.pgm", &original, PGM_FORMATO_P5) == PGM_IO,
             "pgm_escrever em diretorio inexistente");

    {
        struct pgm sem_pixels = {.c = 2U, .r = 2U, .mv = 255U, .pData = NULL};
        struct pgm dim_zero = {.c = 0U, .r = 2U, .mv = 255U, .pData = pixels_orig};
        struct pgm max_invalido = {.c = 3U, .r = 2U, .mv = 256U, .pData = pixels_orig};
        struct pgm amostra_alta = {.c = 3U, .r = 2U, .mv = 100U, .pData = pixels_orig};

        conferir(resultado, pgm_escrever(CAMINHO_SAIDA, &sem_pixels, PGM_FORMATO_P5) == PGM_ARGUMENTO, "escrever pixels NULL");
        conferir(resultado, pgm_escrever(CAMINHO_SAIDA, &dim_zero, PGM_FORMATO_P5) == PGM_DIMENSOES, "escrever largura zero");
        conferir(resultado, pgm_escrever(CAMINHO_SAIDA, &max_invalido, PGM_FORMATO_P5) == PGM_MAXVAL, "escrever maxval 256");
        conferir(resultado, pgm_escrever(CAMINHO_SAIDA, &amostra_alta, PGM_FORMATO_P5) == PGM_AMOSTRA, "escrever amostra > maxval");

        /* Testes diretos da escrita em fluxo aberto (pgm_escrever_fluxo). */
        conferir(resultado, pgm_escrever_fluxo(NULL, &original, PGM_FORMATO_P5) == PGM_ARGUMENTO, "escrever_fluxo FILE NULL");
        {
            FILE *fluxo = tmpfile();
            conferir(resultado, fluxo != NULL, "abrir tmpfile para pgm_escrever_fluxo");
            if (fluxo != NULL) {
                conferir(resultado, pgm_escrever_fluxo(fluxo, NULL, PGM_FORMATO_P5) == PGM_ARGUMENTO, "escrever_fluxo imagem NULL");
                conferir(resultado, pgm_escrever_fluxo(fluxo, &original, 3) == PGM_ARGUMENTO, "escrever_fluxo formato 3");
                conferir(resultado, pgm_escrever_fluxo(fluxo, &sem_pixels, PGM_FORMATO_P5) == PGM_ARGUMENTO, "escrever_fluxo pixels NULL");
                conferir(resultado, pgm_escrever_fluxo(fluxo, &dim_zero, PGM_FORMATO_P5) == PGM_DIMENSOES, "escrever_fluxo largura zero");
                conferir(resultado, pgm_escrever_fluxo(fluxo, &max_invalido, PGM_FORMATO_P5) == PGM_MAXVAL, "escrever_fluxo maxval 256");
                conferir(resultado, pgm_escrever_fluxo(fluxo, &amostra_alta, PGM_FORMATO_P5) == PGM_AMOSTRA, "escrever_fluxo amostra > maxval");
                conferir(resultado, pgm_escrever_fluxo(fluxo, &original, PGM_FORMATO_P5) == PGM_OK, "escrever_fluxo P5 valido");
                conferir(resultado, pgm_escrever_fluxo(fluxo, &original, PGM_FORMATO_P2) == PGM_OK, "escrever_fluxo P2 valido");
                fclose(fluxo);
            }
        }
        {
            FILE *somente_leitura = fopen(CAMINHO_SAIDA, "rb");
            conferir(resultado, somente_leitura != NULL, "reabrir saida em rb para erro de escrita em fluxo");
            if (somente_leitura != NULL) {
                conferir(resultado, pgm_escrever_fluxo(somente_leitura, &original, PGM_FORMATO_P5) == PGM_IO,
                         "escrever_fluxo detecta erro de E/S em FILE rb");
                fclose(somente_leitura);
            }
        }
    }

    pgm_liberar(NULL);
}

static void testar_dimensoes_e_mensagens(ResultadoTestes *resultado) {
    const int validos[4] = {128U, 256U, 512U, 1024U};
    const int invalidos[4] = {0U, 64U, 300U, 2048U};
    struct pgm retangular = {.c = 256U, .r = 512U, .mv = 255U, .pData = NULL};
    size_t i;

    for (i = 0U; i < 4U; i++) {
        struct pgm quadrada = {.c = validos[i], .r = validos[i], .mv = 255U, .pData = NULL};
        conferir(resultado,
                 pgm_dimensoes_trabalho(&quadrada) == 1,
                 "aceitar lado quadrado oficial do trabalho");
    }
    for (i = 0U; i < 4U; i++) {
        struct pgm quadrada = {.c = invalidos[i], .r = invalidos[i], .mv = 255U, .pData = NULL};
        conferir(resultado,
                 pgm_dimensoes_trabalho(&quadrada) == 0,
                 "rejeitar lado fora do padrao do trabalho");
    }
    conferir(resultado, pgm_dimensoes_trabalho(&retangular) == 0, "rejeitar imagem nao quadrada");
    conferir(resultado, pgm_dimensoes_trabalho(NULL) == 0, "rejeitar imagem NULL em dimensoes");

    for (i = 0U; i <= (size_t)PGM_EXCEDENTE + 1U; i++) {
        conferir(resultado,
                 strlen(pgm_mensagem((ErroPGM)i)) > 0U,
                 "pgm_mensagem retorna texto nao vazio");
    }
}

int main(int argc, char **argv) {
    ResultadoTestes resultado = {0UL, 0UL};
    int i;

    testar_leitura_p2_e_p5(&resultado);
    testar_interface_professor(&resultado);
    testar_dados_excedentes(&resultado);
    testar_entradas_invalidas(&resultado);
    testar_escrita_reconstrucao_e_contratos(&resultado);
    testar_dimensoes_e_mensagens(&resultado);

    for (i = 1; i < argc; i++) {
        struct pgm imagem = {0};
        ErroPGM erro = pgm_ler(argv[i], &imagem);

        resultado.verificacoes++;
        if (erro != PGM_OK) {
            fprintf(stderr, "FALHA (%s): %s\n", argv[i], pgm_mensagem(erro));
            resultado.falhas++;
        } else {
            printf("%s %dx%d maxval=%d\n",
                   argv[i], imagem.c, imagem.r, imagem.mv);
            pgm_liberar(&imagem);
        }
    }

    remove(CAMINHO_FIXTURE);
    remove(CAMINHO_SAIDA);

    printf("TESTE;MODULO=PGM;VERIFICACOES=%lu;FALHAS=%lu;ARQUIVOS=%d\n",
           resultado.verificacoes,
           resultado.falhas,
           argc - 1);

    return resultado.falhas != 0UL ? 1 : 0;
}
