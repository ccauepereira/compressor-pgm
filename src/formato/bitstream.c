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

#include "formato/bitstream.h"

static bool valor_cabe_nos_bits(uint32_t valor, unsigned int quantidade_bits) {
    if (quantidade_bits == 0U) {
        return valor == 0U;
    }
    if (quantidade_bits == BITSTREAM_MAX_BITS) {
        return true;
    }

    // Cauê: para 1..31 bits, o maior valor representavel e (2^quantidade_bits) - 1.
    return valor < (UINT32_C(1) << quantidade_bits);
}

static BitstreamErro gravar_byte_acumulado(EscritorBits *escritor) {
    if (fputc((int)escritor->byte_atual, escritor->arquivo) == EOF) {
        escritor->ultimo_erro = BITSTREAM_ERR_IO;
        return BITSTREAM_ERR_IO;
    }

    escritor->bytes_escritos++;
    escritor->byte_atual = 0U;
    escritor->bits_usados = 0U;
    return BITSTREAM_OK;
}

static BitstreamErro carregar_proximo_byte(LeitorBits *leitor) {
    int byte_lido = fgetc(leitor->arquivo);

    if (byte_lido == EOF) {
        // Cauê: diferencia erro real de E/S de leitura truncada por fim de arquivo.
        if (ferror(leitor->arquivo) != 0) {
            leitor->ultimo_erro = BITSTREAM_ERR_IO;
            return BITSTREAM_ERR_IO;
        }
        leitor->ultimo_erro = BITSTREAM_ERR_EOF;
        return BITSTREAM_ERR_EOF;
    }

    leitor->byte_atual = (uint8_t)byte_lido;
    leitor->bits_restantes = 8U;
    leitor->bytes_lidos++;
    return BITSTREAM_OK;
}

BitstreamErro iniciar_escritor(EscritorBits *escritor, FILE *arquivo) {
    if (escritor == NULL) {
        return BITSTREAM_ERR_ARGUMENTO;
    }

    escritor->arquivo = arquivo;
    escritor->byte_atual = 0U;
    escritor->bits_usados = 0U;
    escritor->bits_escritos = 0U;
    escritor->bytes_escritos = 0U;
    escritor->bits_padding = 0U;
    escritor->finalizado = false;
    escritor->ultimo_erro = BITSTREAM_OK;

    if (arquivo == NULL) {
        escritor->ultimo_erro = BITSTREAM_ERR_ARGUMENTO;
        return BITSTREAM_ERR_ARGUMENTO;
    }

    return BITSTREAM_OK;
}

BitstreamErro escrever_bits(EscritorBits *escritor,
                            uint32_t valor,
                            unsigned int quantidade_bits) {
    unsigned int indice;

    if (escritor == NULL) {
        return BITSTREAM_ERR_ARGUMENTO;
    }
    if (escritor->ultimo_erro != BITSTREAM_OK) {
        return escritor->ultimo_erro;
    }
    if (escritor->finalizado || escritor->arquivo == NULL) {
        escritor->ultimo_erro = BITSTREAM_ERR_ESTADO;
        return BITSTREAM_ERR_ESTADO;
    }
    if (quantidade_bits > BITSTREAM_MAX_BITS) {
        escritor->ultimo_erro = BITSTREAM_ERR_LARGURA_INVALIDA;
        return BITSTREAM_ERR_LARGURA_INVALIDA;
    }
    if (!valor_cabe_nos_bits(valor, quantidade_bits)) {
        escritor->ultimo_erro = BITSTREAM_ERR_VALOR_INVALIDO;
        return BITSTREAM_ERR_VALOR_INVALIDO;
    }

    // Cauê: grava do bit mais significativo para o menos significativo (MSB-first).
    for (indice = quantidade_bits; indice > 0U; indice--) {
        uint8_t bit = (uint8_t)((valor >> (indice - 1U)) & 1U);

        // Cauê: junta os bits recebidos no acumulador ate formar um byte.
        escritor->byte_atual = (uint8_t)((escritor->byte_atual << 1U) | bit);
        escritor->bits_usados++;
        escritor->bits_escritos++;

        if (escritor->bits_usados == 8U) {
            BitstreamErro erro = gravar_byte_acumulado(escritor);
            if (erro != BITSTREAM_OK) {
                return erro;
            }
        }
    }

    return BITSTREAM_OK;
}

BitstreamErro escrever_byte(EscritorBits *escritor, uint8_t byte) {
    return escrever_bits(escritor, (uint32_t)byte, 8U);
}

BitstreamErro alinhar_escritor_byte(EscritorBits *escritor) {
    unsigned int bits_faltantes;
    BitstreamErro erro;

    if (escritor == NULL) {
        return BITSTREAM_ERR_ARGUMENTO;
    }
    if (escritor->ultimo_erro != BITSTREAM_OK) {
        return escritor->ultimo_erro;
    }
    if (escritor->finalizado || escritor->arquivo == NULL) {
        escritor->ultimo_erro = BITSTREAM_ERR_ESTADO;
        return BITSTREAM_ERR_ESTADO;
    }
    if (escritor->bits_usados == 0U) {
        return BITSTREAM_OK;
    }

    // Cauê: desloca o byte parcial a esquerda para preencher os bits baixos com zero.
    bits_faltantes = 8U - escritor->bits_usados;
    escritor->byte_atual = (uint8_t)(escritor->byte_atual << bits_faltantes);

    erro = gravar_byte_acumulado(escritor);
    if (erro != BITSTREAM_OK) {
        return erro;
    }

    escritor->bits_padding += bits_faltantes;
    return BITSTREAM_OK;
}

BitstreamErro finalizar_escritor(EscritorBits *escritor) {
    BitstreamErro erro;

    if (escritor == NULL) {
        return BITSTREAM_ERR_ARGUMENTO;
    }
    if (escritor->ultimo_erro != BITSTREAM_OK) {
        return escritor->ultimo_erro;
    }
    if (escritor->finalizado || escritor->arquivo == NULL) {
        escritor->ultimo_erro = BITSTREAM_ERR_ESTADO;
        return BITSTREAM_ERR_ESTADO;
    }

    erro = alinhar_escritor_byte(escritor);
    if (erro != BITSTREAM_OK) {
        escritor->finalizado = true;
        return erro;
    }

    // Cauê: descarrega o buffer de saida para detectar falhas de E/S antes do fclose.
    if (fflush(escritor->arquivo) == EOF || ferror(escritor->arquivo) != 0) {
        escritor->ultimo_erro = BITSTREAM_ERR_IO;
        escritor->finalizado = true;
        return BITSTREAM_ERR_IO;
    }

    escritor->finalizado = true;
    return BITSTREAM_OK;
}

BitstreamErro iniciar_leitor(LeitorBits *leitor, FILE *arquivo) {
    if (leitor == NULL) {
        return BITSTREAM_ERR_ARGUMENTO;
    }

    leitor->arquivo = arquivo;
    leitor->byte_atual = 0U;
    leitor->bits_restantes = 0U;
    leitor->bits_lidos = 0U;
    leitor->bytes_lidos = 0U;
    leitor->bits_padding_lidos = 0U;
    leitor->finalizado = false;
    leitor->ultimo_erro = BITSTREAM_OK;

    if (arquivo == NULL) {
        leitor->ultimo_erro = BITSTREAM_ERR_ARGUMENTO;
        return BITSTREAM_ERR_ARGUMENTO;
    }

    return BITSTREAM_OK;
}

BitstreamErro ler_bits(LeitorBits *leitor,
                       unsigned int quantidade_bits,
                       uint32_t *valor_saida) {
    uint32_t resultado = 0U;
    unsigned int faltantes = quantidade_bits;

    if (valor_saida != NULL) {
        *valor_saida = 0U;
    }
    if (leitor == NULL || valor_saida == NULL) {
        return BITSTREAM_ERR_ARGUMENTO;
    }
    if (leitor->ultimo_erro != BITSTREAM_OK) {
        return leitor->ultimo_erro;
    }
    if (leitor->finalizado || leitor->arquivo == NULL) {
        leitor->ultimo_erro = BITSTREAM_ERR_ESTADO;
        return BITSTREAM_ERR_ESTADO;
    }
    if (quantidade_bits > BITSTREAM_MAX_BITS) {
        leitor->ultimo_erro = BITSTREAM_ERR_LARGURA_INVALIDA;
        return BITSTREAM_ERR_LARGURA_INVALIDA;
    }

    while (faltantes > 0U) {
        uint32_t bit;

        if (leitor->bits_restantes == 0U) {
            BitstreamErro erro = carregar_proximo_byte(leitor);
            if (erro != BITSTREAM_OK) {
                return erro;
            }
        }

        // Cauê: retira o bit mais significativo disponivel e monta o campo lido.
        bit = ((uint32_t)leitor->byte_atual >> (leitor->bits_restantes - 1U)) & 1U;
        leitor->bits_restantes--;
        leitor->bits_lidos++;
        resultado = (resultado << 1U) | bit;
        faltantes--;
    }

    *valor_saida = resultado;
    return BITSTREAM_OK;
}

BitstreamErro ler_byte(LeitorBits *leitor, uint8_t *byte_saida) {
    uint32_t valor = 0U;
    BitstreamErro erro;

    if (byte_saida != NULL) {
        *byte_saida = 0U;
    }
    if (leitor == NULL || byte_saida == NULL) {
        return BITSTREAM_ERR_ARGUMENTO;
    }

    erro = ler_bits(leitor, 8U, &valor);
    if (erro != BITSTREAM_OK) {
        return erro;
    }

    *byte_saida = (uint8_t)valor;
    return BITSTREAM_OK;
}

BitstreamErro alinhar_leitor_byte(LeitorBits *leitor) {
    if (leitor == NULL) {
        return BITSTREAM_ERR_ARGUMENTO;
    }
    if (leitor->ultimo_erro != BITSTREAM_OK) {
        return leitor->ultimo_erro;
    }
    if (leitor->finalizado || leitor->arquivo == NULL) {
        leitor->ultimo_erro = BITSTREAM_ERR_ESTADO;
        return BITSTREAM_ERR_ESTADO;
    }

    // Cauê: todos os bits restantes de preenchimento ate o fim do byte devem ser zero.
    while (leitor->bits_restantes > 0U) {
        uint8_t bit = (uint8_t)(((unsigned int)leitor->byte_atual >> (leitor->bits_restantes - 1U)) & 1U);
        leitor->bits_restantes--;
        leitor->bits_padding_lidos++;

        if (bit != 0U) {
            leitor->ultimo_erro = BITSTREAM_ERR_PADDING;
            return BITSTREAM_ERR_PADDING;
        }
    }

    return BITSTREAM_OK;
}

BitstreamErro finalizar_leitor(LeitorBits *leitor, bool exigir_fim_arquivo) {
    BitstreamErro erro;

    if (leitor == NULL) {
        return BITSTREAM_ERR_ARGUMENTO;
    }
    if (leitor->ultimo_erro != BITSTREAM_OK) {
        return leitor->ultimo_erro;
    }
    if (leitor->finalizado || leitor->arquivo == NULL) {
        leitor->ultimo_erro = BITSTREAM_ERR_ESTADO;
        return BITSTREAM_ERR_ESTADO;
    }

    // Cauê: confere padding antes de procurar sobra para nao sobrescrever erro de padding.
    erro = alinhar_leitor_byte(leitor);
    if (erro != BITSTREAM_OK) {
        leitor->finalizado = true;
        return erro;
    }

    if (exigir_fim_arquivo) {
        int byte_extra = fgetc(leitor->arquivo);

        if (byte_extra != EOF) {
            leitor->ultimo_erro = BITSTREAM_ERR_BYTES_EXTRAS;
            leitor->finalizado = true;
            return BITSTREAM_ERR_BYTES_EXTRAS;
        }
        if (ferror(leitor->arquivo) != 0) {
            leitor->ultimo_erro = BITSTREAM_ERR_IO;
            leitor->finalizado = true;
            return BITSTREAM_ERR_IO;
        }
    }

    leitor->finalizado = true;
    return BITSTREAM_OK;
}

const char *bitstream_mensagem_erro(BitstreamErro erro) {
    switch (erro) {
        case BITSTREAM_OK:
            return "sem erro";
        case BITSTREAM_ERR_ARGUMENTO:
            return "argumento nulo ou invalido";
        case BITSTREAM_ERR_ESTADO:
            return "contexto nao inicializado ou ja finalizado";
        case BITSTREAM_ERR_LARGURA_INVALIDA:
            return "quantidade de bits fora do limite permitido (0 a 32)";
        case BITSTREAM_ERR_VALOR_INVALIDO:
            return "valor nao cabe na quantidade de bits solicitada";
        case BITSTREAM_ERR_IO:
            return "falha de entrada/saida no arquivo";
        case BITSTREAM_ERR_EOF:
            return "fim prematuro do arquivo (leitura truncada)";
        case BITSTREAM_ERR_PADDING:
            return "bits de preenchimento invalidos no ultimo byte";
        case BITSTREAM_ERR_BYTES_EXTRAS:
            return "bytes extras encontrados apos o fim esperado do fluxo";
        default:
            return "erro desconhecido de bitstream";
    }
}
