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

#include "formato_a0.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define A0_MAX_TENTATIVAS_TEMP 1000U

static bool lado_para_codigo(size_t lado_imagem, uint32_t *codigo_saida) {
    switch (lado_imagem) {
        case 128U:
            *codigo_saida = 0U;
            return true;
        case 256U:
            *codigo_saida = 1U;
            return true;
        case 512U:
            *codigo_saida = 2U;
            return true;
        case 1024U:
            *codigo_saida = 3U;
            return true;
        default:
            return false;
    }
}

static bool codigo_para_lado(uint32_t codigo, size_t *lado_saida) {
    switch (codigo) {
        case 0U:
            *lado_saida = 128U;
            return true;
        case 1U:
            *lado_saida = 256U;
            return true;
        case 2U:
            *lado_saida = 512U;
            return true;
        case 3U:
            *lado_saida = 1024U;
            return true;
        default:
            return false;
    }
}

static A0Erro mapear_erro_escrita_bitstream(BitstreamErro erro) {
    if (erro == BITSTREAM_OK) {
        return A0_OK;
    }
    if (erro == BITSTREAM_ERR_IO) {
        return A0_ERR_IO;
    }
    return A0_ERR_ARGUMENTO;
}

static A0Erro mapear_erro_leitura_bitstream(BitstreamErro erro, A0Erro erro_eof) {
    if (erro == BITSTREAM_OK) {
        return A0_OK;
    }
    if (erro == BITSTREAM_ERR_EOF) {
        return erro_eof;
    }
    if (erro == BITSTREAM_ERR_BYTES_EXTRAS) {
        return A0_ERR_BYTES_EXTRAS;
    }
    if (erro == BITSTREAM_ERR_IO) {
        return A0_ERR_IO;
    }
    return A0_ERR_ARGUMENTO;
}

static void extrair_bloco_4x4(const struct pgm *imagem,
                              size_t origem_y,
                              size_t origem_x,
                              uint8_t pixels_bloco[AMBTC_PIXELS_BLOCO_4X4]) {
    size_t linha;
    size_t coluna;

    for (linha = 0U; linha < A0_LADO_BLOCO; linha++) {
        size_t inicio_linha = (origem_y + linha) * (size_t)imagem->c + origem_x;
        for (coluna = 0U; coluna < A0_LADO_BLOCO; coluna++) {
            pixels_bloco[linha * A0_LADO_BLOCO + coluna] = imagem->pData[inicio_linha + coluna];
        }
    }
}

static void gravar_bloco_4x4(struct pgm *imagem,
                             size_t origem_y,
                             size_t origem_x,
                             const uint8_t pixels_bloco[AMBTC_PIXELS_BLOCO_4X4]) {
    size_t linha;
    size_t coluna;

    for (linha = 0U; linha < A0_LADO_BLOCO; linha++) {
        size_t inicio_linha = (origem_y + linha) * (size_t)imagem->c + origem_x;
        for (coluna = 0U; coluna < A0_LADO_BLOCO; coluna++) {
            imagem->pData[inicio_linha + coluna] = pixels_bloco[linha * A0_LADO_BLOCO + coluna];
        }
    }
}

size_t a0_quantidade_blocos(size_t lado_imagem) {
    uint32_t codigo = 0U;
    size_t blocos_por_lado;

    if (!lado_para_codigo(lado_imagem, &codigo)) {
        return 0U;
    }

    // Usa size_t para suportar 1024x1024 (65.536 blocos > UINT16_MAX).
    blocos_por_lado = lado_imagem / A0_LADO_BLOCO;
    if (blocos_por_lado > SIZE_MAX / blocos_por_lado) {
        return 0U;
    }
    return blocos_por_lado * blocos_por_lado;
}

A0Erro a0_escrever_cabecalho(EscritorBits *escritor, const CabecalhoA0 *cabecalho) {
    uint32_t codigo_lado = 0U;
    uint32_t flag_maxval;
    BitstreamErro erro_bs;

    if (escritor == NULL || cabecalho == NULL) {
        return A0_ERR_ARGUMENTO;
    }
    if (!lado_para_codigo(cabecalho->lado_imagem, &codigo_lado)) {
        return A0_ERR_DIMENSOES;
    }
    if (cabecalho->lado_bloco != A0_LADO_BLOCO) {
        return A0_ERR_BLOCO_NAO_SUPORTADO;
    }
    if (cabecalho->maxval == 0U || cabecalho->maxval > A0_MAXVAL_PADRAO) {
        return A0_ERR_MAXVAL;
    }
    if ((cabecalho->maxval == A0_MAXVAL_PADRAO && cabecalho->maxval_explicito) ||
        (cabecalho->maxval != A0_MAXVAL_PADRAO && !cabecalho->maxval_explicito)) {
        return A0_ERR_MAXVAL;
    }

    flag_maxval = cabecalho->maxval_explicito ? 1U : 0U;

    erro_bs = escrever_byte(escritor, (uint8_t)A0_ASSINATURA);
    if (erro_bs != BITSTREAM_OK) {
        return mapear_erro_escrita_bitstream(erro_bs);
    }

    // Monta o byte de controle em ordem MSB-first: versao(3), lado(2), bloco(2), flag(1).
    erro_bs = escrever_bits(escritor, A0_VERSAO, 3U);
    if (erro_bs != BITSTREAM_OK) {
        return mapear_erro_escrita_bitstream(erro_bs);
    }
    erro_bs = escrever_bits(escritor, codigo_lado, 2U);
    if (erro_bs != BITSTREAM_OK) {
        return mapear_erro_escrita_bitstream(erro_bs);
    }
    erro_bs = escrever_bits(escritor, A0_CODIGO_BLOCO_4X4, 2U);
    if (erro_bs != BITSTREAM_OK) {
        return mapear_erro_escrita_bitstream(erro_bs);
    }
    erro_bs = escrever_bits(escritor, flag_maxval, 1U);
    if (erro_bs != BITSTREAM_OK) {
        return mapear_erro_escrita_bitstream(erro_bs);
    }

    if (cabecalho->maxval_explicito) {
        erro_bs = escrever_byte(escritor, (uint8_t)cabecalho->maxval);
        if (erro_bs != BITSTREAM_OK) {
            return mapear_erro_escrita_bitstream(erro_bs);
        }
    }

    return A0_OK;
}

A0Erro a0_ler_cabecalho(LeitorBits *leitor, CabecalhoA0 *cabecalho_saida) {
    uint8_t assinatura = 0U;
    uint32_t versao = 0U;
    uint32_t codigo_lado = 0U;
    uint32_t codigo_bloco = 0U;
    uint32_t flag_maxval = 0U;
    size_t lado_imagem = 0U;
    unsigned int maxval = A0_MAXVAL_PADRAO;
    BitstreamErro erro_bs;

    if (leitor == NULL || cabecalho_saida == NULL) {
        return A0_ERR_ARGUMENTO;
    }

    erro_bs = ler_byte(leitor, &assinatura);
    if (erro_bs != BITSTREAM_OK) {
        return mapear_erro_leitura_bitstream(erro_bs, A0_ERR_CABECALHO_TRUNCADO);
    }
    if (assinatura != (uint8_t)A0_ASSINATURA) {
        return A0_ERR_ASSINATURA;
    }

    // Confere a versao antes de interpretar os demais bits do byte de controle.
    erro_bs = ler_bits(leitor, 3U, &versao);
    if (erro_bs != BITSTREAM_OK) {
        return mapear_erro_leitura_bitstream(erro_bs, A0_ERR_CABECALHO_TRUNCADO);
    }
    if (versao != A0_VERSAO) {
        return A0_ERR_VERSAO;
    }

    erro_bs = ler_bits(leitor, 2U, &codigo_lado);
    if (erro_bs != BITSTREAM_OK) {
        return mapear_erro_leitura_bitstream(erro_bs, A0_ERR_CABECALHO_TRUNCADO);
    }
    erro_bs = ler_bits(leitor, 2U, &codigo_bloco);
    if (erro_bs != BITSTREAM_OK) {
        return mapear_erro_leitura_bitstream(erro_bs, A0_ERR_CABECALHO_TRUNCADO);
    }
    erro_bs = ler_bits(leitor, 1U, &flag_maxval);
    if (erro_bs != BITSTREAM_OK) {
        return mapear_erro_leitura_bitstream(erro_bs, A0_ERR_CABECALHO_TRUNCADO);
    }

    if (codigo_bloco != A0_CODIGO_BLOCO_4X4) {
        return A0_ERR_BLOCO_NAO_SUPORTADO;
    }
    if (!codigo_para_lado(codigo_lado, &lado_imagem)) {
        return A0_ERR_DIMENSOES;
    }

    if (flag_maxval != 0U) {
        uint8_t maxval_byte = 0U;

        erro_bs = ler_byte(leitor, &maxval_byte);
        if (erro_bs != BITSTREAM_OK) {
            return mapear_erro_leitura_bitstream(erro_bs, A0_ERR_CABECALHO_TRUNCADO);
        }
        // Contrato A0: maxval explicito deve estar em 1..254 (255 e somente implicito).
        if (maxval_byte == 0U || maxval_byte == (uint8_t)A0_MAXVAL_PADRAO) {
            return A0_ERR_MAXVAL;
        }
        maxval = (unsigned int)maxval_byte;
    }

    cabecalho_saida->lado_imagem = lado_imagem;
    cabecalho_saida->lado_bloco = A0_LADO_BLOCO;
    cabecalho_saida->maxval = maxval;
    cabecalho_saida->maxval_explicito = (flag_maxval != 0U);
    return A0_OK;
}

A0Erro a0_validar_bloco(const BlocoAMBTC4x4 *bloco, unsigned int maxval) {
    if (bloco == NULL) {
        return A0_ERR_ARGUMENTO;
    }
    if (maxval == 0U || maxval > A0_MAXVAL_PADRAO) {
        return A0_ERR_MAXVAL;
    }
    if ((unsigned int)bloco->tom_alto > maxval || (unsigned int)bloco->tom_baixo > maxval) {
        return A0_ERR_TOM_FORA_FAIXA;
    }
    if (bloco->tom_alto < bloco->tom_baixo) {
        return A0_ERR_ORDEM_TONS;
    }

    // Regras canonicas da camada de arquivo A0 para consistencia entre tons e mapa.
    if (bloco->tom_alto == bloco->tom_baixo) {
        if (bloco->mapa != 0xFFFFU) {
            return A0_ERR_MAPA_NAO_CANONICO;
        }
    } else {
        if (bloco->mapa == 0x0000U || bloco->mapa == 0xFFFFU) {
            return A0_ERR_MAPA_NAO_CANONICO;
        }
    }

    return A0_OK;
}

A0Erro a0_escrever_bloco(EscritorBits *escritor,
                         const BlocoAMBTC4x4 *bloco,
                         unsigned int maxval) {
    A0Erro erro_validacao;
    BitstreamErro erro_bs;

    if (escritor == NULL || bloco == NULL) {
        return A0_ERR_ARGUMENTO;
    }

    erro_validacao = a0_validar_bloco(bloco, maxval);
    if (erro_validacao != A0_OK) {
        return erro_validacao;
    }

    // Ordem A0: tom alto (8 bits), tom baixo (8 bits), mapa (16 bits MSB-first).
    erro_bs = escrever_byte(escritor, bloco->tom_alto);
    if (erro_bs != BITSTREAM_OK) {
        return mapear_erro_escrita_bitstream(erro_bs);
    }
    erro_bs = escrever_byte(escritor, bloco->tom_baixo);
    if (erro_bs != BITSTREAM_OK) {
        return mapear_erro_escrita_bitstream(erro_bs);
    }
    erro_bs = escrever_bits(escritor, (uint32_t)bloco->mapa, 16U);
    if (erro_bs != BITSTREAM_OK) {
        return mapear_erro_escrita_bitstream(erro_bs);
    }

    return A0_OK;
}

A0Erro a0_ler_bloco(LeitorBits *leitor,
                    unsigned int maxval,
                    BlocoAMBTC4x4 *bloco_saida) {
    BlocoAMBTC4x4 bloco = {0U, 0U, 0U};
    uint32_t mapa_lido = 0U;
    BitstreamErro erro_bs;
    A0Erro erro_validacao;

    if (leitor == NULL || bloco_saida == NULL) {
        return A0_ERR_ARGUMENTO;
    }
    if (maxval == 0U || maxval > A0_MAXVAL_PADRAO) {
        return A0_ERR_MAXVAL;
    }

    erro_bs = ler_byte(leitor, &bloco.tom_alto);
    if (erro_bs != BITSTREAM_OK) {
        return mapear_erro_leitura_bitstream(erro_bs, A0_ERR_PAYLOAD_TRUNCADO);
    }
    erro_bs = ler_byte(leitor, &bloco.tom_baixo);
    if (erro_bs != BITSTREAM_OK) {
        return mapear_erro_leitura_bitstream(erro_bs, A0_ERR_PAYLOAD_TRUNCADO);
    }
    erro_bs = ler_bits(leitor, 16U, &mapa_lido);
    if (erro_bs != BITSTREAM_OK) {
        return mapear_erro_leitura_bitstream(erro_bs, A0_ERR_PAYLOAD_TRUNCADO);
    }

    bloco.mapa = (uint16_t)mapa_lido;
    erro_validacao = a0_validar_bloco(&bloco, maxval);
    if (erro_validacao != A0_OK) {
        return erro_validacao;
    }

    *bloco_saida = bloco;
    return A0_OK;
}

A0Erro a0_codificar_imagem(const struct pgm *imagem, FILE *saida) {
    EscritorBits escritor;
    CabecalhoA0 cabecalho;
    size_t total_pixels;
    size_t i;
    size_t origem_y;
    size_t origem_x;
    BitstreamErro erro_bs;
    A0Erro erro;

    if (imagem == NULL || imagem->pData == NULL || saida == NULL) {
        return A0_ERR_ARGUMENTO;
    }
    if (!pgm_dimensoes_trabalho(imagem)) {
        return A0_ERR_DIMENSOES;
    }
    if (imagem->mv <= 0 || imagem->mv > (int)A0_MAXVAL_PADRAO) {
        return A0_ERR_MAXVAL;
    }
    if ((size_t)imagem->c > SIZE_MAX / (size_t)imagem->r) {
        return A0_ERR_DIMENSOES;
    }

    total_pixels = (size_t)imagem->c * (size_t)imagem->r;
    for (i = 0U; i < total_pixels; i++) {
        if (imagem->pData[i] > imagem->mv) {
            return A0_ERR_TOM_FORA_FAIXA;
        }
    }

    erro_bs = iniciar_escritor(&escritor, saida);
    if (erro_bs != BITSTREAM_OK) {
        return mapear_erro_escrita_bitstream(erro_bs);
    }

    cabecalho.lado_imagem = (size_t)imagem->c;
    cabecalho.lado_bloco = A0_LADO_BLOCO;
    cabecalho.maxval = (unsigned int)imagem->mv;
    cabecalho.maxval_explicito = (cabecalho.maxval != A0_MAXVAL_PADRAO);

    erro = a0_escrever_cabecalho(&escritor, &cabecalho);
    if (erro != A0_OK) {
        return erro;
    }

    for (origem_y = 0U; origem_y < cabecalho.lado_imagem; origem_y += A0_LADO_BLOCO) {
        for (origem_x = 0U; origem_x < cabecalho.lado_imagem; origem_x += A0_LADO_BLOCO) {
            uint8_t pixels_bloco[AMBTC_PIXELS_BLOCO_4X4];
            BlocoAMBTC4x4 bloco = {0U, 0U, 0U};

            extrair_bloco_4x4(imagem, origem_y, origem_x, pixels_bloco);
            if (ambtc_codificar_bloco_4x4(pixels_bloco, &bloco) != AMBTC_OK) {
                return A0_ERR_ARGUMENTO;
            }

            erro = a0_escrever_bloco(&escritor, &bloco, cabecalho.maxval);
            if (erro != A0_OK) {
                return erro;
            }
        }
    }

    erro_bs = finalizar_escritor(&escritor);
    if (erro_bs != BITSTREAM_OK) {
        return mapear_erro_escrita_bitstream(erro_bs);
    }

    return A0_OK;
}

A0Erro a0_decodificar_imagem(FILE *entrada, struct pgm *imagem_saida) {
    LeitorBits leitor;
    CabecalhoA0 cabecalho = {0U, 0U, 0U, false};
    struct pgm nova = {0};
    size_t total_pixels;
    size_t origem_y;
    size_t origem_x;
    BitstreamErro erro_bs;
    A0Erro erro;

    if (entrada == NULL || imagem_saida == NULL) {
        return A0_ERR_ARGUMENTO;
    }

    erro_bs = iniciar_leitor(&leitor, entrada);
    if (erro_bs != BITSTREAM_OK) {
        return mapear_erro_leitura_bitstream(erro_bs, A0_ERR_CABECALHO_TRUNCADO);
    }

    erro = a0_ler_cabecalho(&leitor, &cabecalho);
    if (erro != A0_OK) {
        return erro;
    }

    if (cabecalho.lado_imagem == 0U ||
        cabecalho.lado_imagem > SIZE_MAX / cabecalho.lado_imagem) {
        return A0_ERR_DIMENSOES;
    }

    total_pixels = cabecalho.lado_imagem * cabecalho.lado_imagem;
    nova.pData = malloc(total_pixels);
    if (nova.pData == NULL) {
        return A0_ERR_MEMORIA;
    }
    nova.tipo = PGM_FORMATO_P5;
    nova.c = (int)cabecalho.lado_imagem;
    nova.r = nova.c;
    nova.mv = (int)cabecalho.maxval;

    for (origem_y = 0U; origem_y < cabecalho.lado_imagem; origem_y += A0_LADO_BLOCO) {
        for (origem_x = 0U; origem_x < cabecalho.lado_imagem; origem_x += A0_LADO_BLOCO) {
            BlocoAMBTC4x4 bloco = {0U, 0U, 0U};
            uint8_t pixels_bloco[AMBTC_PIXELS_BLOCO_4X4];

            erro = a0_ler_bloco(&leitor, cabecalho.maxval, &bloco);
            if (erro != A0_OK) {
                pgm_liberar(&nova);
                return erro;
            }

            if (ambtc_decodificar_bloco_4x4(&bloco, pixels_bloco) != AMBTC_OK) {
                pgm_liberar(&nova);
                return A0_ERR_ARGUMENTO;
            }

            gravar_bloco_4x4(&nova, origem_y, origem_x, pixels_bloco);
        }
    }

    // Exige fim de arquivo imediato apos o ultimo bloco (rejeita qualquer byte extra).
    erro_bs = finalizar_leitor(&leitor, true);
    if (erro_bs != BITSTREAM_OK) {
        pgm_liberar(&nova);
        return mapear_erro_leitura_bitstream(erro_bs, A0_ERR_PAYLOAD_TRUNCADO);
    }

    *imagem_saida = nova;
    return A0_OK;
}

bool a0_caminhos_textualmente_iguais(const char *caminho_a, const char *caminho_b) {
    if (caminho_a == NULL || caminho_b == NULL) {
        return false;
    }
    return strcmp(caminho_a, caminho_b) == 0;
}

A0Erro a0_abrir_temporario(const char *caminho_destino,
                          const char *sufixo,
                          char **caminho_temp_saida,
                          FILE **arquivo_saida) {
    size_t tam_destino;
    size_t tam_sufixo;
    size_t capacidade;
    char *candidato;
    unsigned int tentativa;

    if (caminho_temp_saida != NULL) {
        *caminho_temp_saida = NULL;
    }
    if (arquivo_saida != NULL) {
        *arquivo_saida = NULL;
    }
    if (caminho_destino == NULL || sufixo == NULL ||
        caminho_temp_saida == NULL || arquivo_saida == NULL ||
        caminho_destino[0] == '\0' || sufixo[0] == '\0') {
        return A0_ERR_ARGUMENTO;
    }

    tam_destino = strlen(caminho_destino);
    tam_sufixo = strlen(sufixo);
    if (tam_sufixo > SIZE_MAX - 16U ||
        tam_destino > SIZE_MAX - tam_sufixo - 16U) {
        return A0_ERR_MEMORIA;
    }

    capacidade = tam_destino + tam_sufixo + 16U;
    candidato = malloc(capacidade);
    if (candidato == NULL) {
        return A0_ERR_MEMORIA;
    }

    // Cria e abre em uma unica operacao. O chamador escreve pelo mesmo FILE.
    for (tentativa = 0U; tentativa < A0_MAX_TENTATIVAS_TEMP; tentativa++) {
        int escritos = snprintf(candidato, capacidade, "%s.%s_%u",
                                caminho_destino, sufixo, tentativa);
        if (escritos < 0 || (size_t)escritos >= capacidade) {
            break;
        }

        *arquivo_saida = fopen(candidato, "wbx");
        if (*arquivo_saida != NULL) {
            *caminho_temp_saida = candidato;
            return A0_OK;
        }
    }

    free(candidato);
    return A0_ERR_IO;
}

A0Erro a0_publicar_temporario(const char *caminho_temp, const char *caminho_destino) {
    FILE *reserva;

    if (caminho_temp == NULL || caminho_destino == NULL) {
        return A0_ERR_ARGUMENTO;
    }

    // Reserva somente um destino novo. Um alias de entrada ja existe.
    reserva = fopen(caminho_destino, "wbx");
    if (reserva == NULL) {
        remove(caminho_temp);
        return A0_ERR_IO;
    }
    // Em Windows, rename nao substitui o arquivo vazio reservado. Removemos
    // somente a reserva que acabamos de criar antes de publicar o temporario.
    if (fclose(reserva) != 0 || remove(caminho_destino) != 0 ||
        rename(caminho_temp, caminho_destino) != 0) {
        remove(caminho_destino);
        remove(caminho_temp);
        return A0_ERR_IO;
    }

    return A0_OK;
}

const char *a0_mensagem_erro(A0Erro erro) {
    switch (erro) {
        case A0_OK:
            return "sem erro";
        case A0_ERR_ARGUMENTO:
            return "argumento nulo ou invalido";
        case A0_ERR_ASSINATURA:
            return "assinatura invalida (esperado 0xAB)";
        case A0_ERR_VERSAO:
            return "versao de formato desconhecida ou nao suportada";
        case A0_ERR_BLOCO_NAO_SUPORTADO:
            return "codigo de tamanho de bloco nao suportado na referencia A0";
        case A0_ERR_MAXVAL:
            return "maxval invalido ou combinacao ilegal com a flag de maxval";
        case A0_ERR_DIMENSOES:
            return "dimensoes fora do padrao aceito (quadradas 128, 256, 512 ou 1024)";
        case A0_ERR_CABECALHO_TRUNCADO:
            return "cabecalho binario truncado";
        case A0_ERR_PAYLOAD_TRUNCADO:
            return "payload binario truncado antes do fim dos blocos";
        case A0_ERR_TOM_FORA_FAIXA:
            return "tom ou amostra excede o maxval declarado";
        case A0_ERR_ORDEM_TONS:
            return "bloco invalido: tom alto menor que tom baixo (a < b)";
        case A0_ERR_MAPA_NAO_CANONICO:
            return "combinacao nao canonica entre tons e mapa de bits";
        case A0_ERR_BYTES_EXTRAS:
            return "bytes extras encontrados apos o fim do payload";
        case A0_ERR_IO:
            return "falha de entrada/saida ao ler, gravar ou publicar arquivo";
        case A0_ERR_MEMORIA:
            return "falha de alocacao de memoria";
        default:
            return "erro desconhecido no formato A0";
    }
}
