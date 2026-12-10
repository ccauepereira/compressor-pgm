#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pgm.h"

static unsigned verificacoes = 0U;
static unsigned falhas = 0U;

static void confere(bool condicao, const char *descricao) {
    verificacoes++;
    if (!condicao) {
        falhas++;
        printf("FALHA: %s\n", descricao);
    }
}

static bool mesmas_imagens(const struct pgm *a, const struct pgm *b) {
    size_t n;
    if (a->c != b->c || a->r != b->r || a->mv != b->mv) return false;
    n = (size_t)a->c * (size_t)a->r;
    return memcmp(a->pData, b->pData, n) == 0;
}

static bool ida_e_volta(const char *nome, const struct pgm *original) {
    const char *caminho_p2 = "build/bruno_ida_volta_p2.pgm";
    const char *caminho_p5 = "build/bruno_ida_volta_p5.pgm";
    struct pgm lida_p2 = {0}, lida_p5 = {0};
    bool ok = true;
    char descricao[512];

    remove(caminho_p2);
    remove(caminho_p5);
    snprintf(descricao, sizeof descricao, "%s: gravar P2", nome);
    confere(pgm_escrever(caminho_p2, original, PGM_FORMATO_P2) == PGM_OK, descricao);
    snprintf(descricao, sizeof descricao, "%s: ler P2", nome);
    confere(pgm_ler(caminho_p2, &lida_p2) == PGM_OK, descricao);
    snprintf(descricao, sizeof descricao, "%s: P2 igual ao original", nome);
    ok = lida_p2.pData != NULL && mesmas_imagens(original, &lida_p2);
    confere(ok, descricao);
    if (ok) {
        snprintf(descricao, sizeof descricao, "%s: gravar P5", nome);
        confere(pgm_escrever(caminho_p5, &lida_p2, PGM_FORMATO_P5) == PGM_OK, descricao);
        snprintf(descricao, sizeof descricao, "%s: ler P5", nome);
        confere(pgm_ler(caminho_p5, &lida_p5) == PGM_OK, descricao);
        snprintf(descricao, sizeof descricao, "%s: P5 final igual ao original", nome);
        ok = lida_p5.pData != NULL && mesmas_imagens(original, &lida_p5);
        confere(ok, descricao);
    }
    pgm_liberar(&lida_p2);
    pgm_liberar(&lida_p5);
    remove(caminho_p2);
    remove(caminho_p5);
    printf("IDA_VOLTA;%s;LADO=%dx%d;MAXVAL=%d;%s\n", nome, original->c, original->r, original->mv,
           ok ? "OK" : "FALHA");
    return ok;
}

static void testar_bytes_p2(void) {
    const char *caminho = "build/bruno_p2_exato.pgm";
    const char esperado[] = "P2\n2 1\n15\n3 15\n";
    unsigned char pixels[2] = {3U, 15U};
    struct pgm imagem = {2, 2, 1, 15, NULL};
    char lido[64];
    size_t n;
    FILE *arquivo;

    imagem.pData = pixels;
    remove(caminho);
    confere(pgm_escrever(caminho, &imagem, PGM_FORMATO_P2) == PGM_OK, "P2 exato: gravar");
    arquivo = fopen(caminho, "rb");
    confere(arquivo != NULL, "P2 exato: abrir");
    if (arquivo == NULL) return;
    n = fread(lido, 1U, sizeof lido, arquivo);
    fclose(arquivo);
    remove(caminho);
    confere(n == strlen(esperado) && memcmp(lido, esperado, n) == 0, "P2 exato: 15 bytes esperados");
}

static void testar_sinteticas(void) {
    unsigned char especiais[6] = {0U, 35U, 10U, 32U, 127U, 200U};
    struct pgm imagem = {5, 3, 2, 200, NULL};
    size_t i;

    imagem.pData = especiais;
    ida_e_volta("sintetica_bytes_especiais_3x2_maxval200", &imagem);

    imagem.c = 128;
    imagem.r = 128;
    imagem.mv = 255;
    imagem.pData = malloc(128U * 128U);
    if (imagem.pData == NULL) {
        confere(false, "memoria");
        return;
    }
    for (i = 0U; i < 128U * 128U; i++) imagem.pData[i] = (unsigned char)(i * 37U % 256U);
    ida_e_volta("sintetica_todos_valores_128", &imagem);
    imagem.mv = 180;
    for (i = 0U; i < 128U * 128U; i++) imagem.pData[i] = (unsigned char)(i * 37U % 181U);
    ida_e_volta("sintetica_maxval180_128", &imagem);
    free(imagem.pData);
}

static const char *nome_base(const char *caminho) {
    const char *p = caminho, *nome = caminho;
    for (; *p != '\0'; p++) {
        if (*p == '/' || *p == '\\') nome = p + 1;
    }
    return nome;
}

int main(int argc, char **argv) {
    int i;
    if (argc == 1) {
        testar_bytes_p2();
        testar_sinteticas();
    }
    for (i = 1; i < argc; i++) {
        struct pgm imagem = {0};
        ErroPGM erro = pgm_ler(argv[i], &imagem);
        char descricao[512];
        snprintf(descricao, sizeof descricao, "%s: leitura do original", argv[i]);
        confere(erro == PGM_OK, descricao);
        if (erro != PGM_OK) continue;
        ida_e_volta(nome_base(argv[i]), &imagem);
        pgm_liberar(&imagem);
    }
    printf("TESTE;MODULO=BRUNO_PGM;VERIFICACOES=%u;FALHAS=%u\n", verificacoes, falhas);
    return falhas == 0U ? 0 : 1;
}
