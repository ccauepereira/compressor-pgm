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

#ifndef BITSTREAM_H
#define BITSTREAM_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* Largura maxima suportada em uma unica operacao de leitura ou escrita. */
#define BITSTREAM_MAX_BITS 32U

/*
 * Convencao do modulo:
 * - Ordem dos bits: MSB-first (bit mais significativo primeiro), tanto dentro
 *   de cada campo quanto na montagem de cada byte no arquivo.
 * - Preenchimento (padding): quando o ultimo byte fica incompleto, os bits
 *   menos significativos restantes sao preenchidos com zero.
 * - Propriedade do FILE *: quem abre e fecha o arquivo e sempre o chamador.
 * - Erro persistente: o primeiro erro registrado no contexto e preservado e
 *   bloqueia operacoes seguintes ate uma nova inicializacao.
 */

typedef enum {
    BITSTREAM_OK = 0,
    BITSTREAM_ERR_ARGUMENTO,
    BITSTREAM_ERR_ESTADO,
    BITSTREAM_ERR_LARGURA_INVALIDA,
    BITSTREAM_ERR_VALOR_INVALIDO,
    BITSTREAM_ERR_IO,
    BITSTREAM_ERR_EOF,
    BITSTREAM_ERR_PADDING,
    BITSTREAM_ERR_BYTES_EXTRAS
} BitstreamErro;

typedef struct {
    FILE *arquivo;
    uint8_t byte_atual;
    unsigned int bits_usados;
    uint64_t bits_escritos;
    uint64_t bytes_escritos;
    uint64_t bits_padding;
    bool finalizado;
    BitstreamErro ultimo_erro;
} EscritorBits;

typedef struct {
    FILE *arquivo;
    uint8_t byte_atual;
    unsigned int bits_restantes;
    uint64_t bits_lidos;
    uint64_t bytes_lidos;
    uint64_t bits_padding_lidos;
    bool finalizado;
    BitstreamErro ultimo_erro;
} LeitorBits;

BitstreamErro iniciar_escritor(EscritorBits *escritor, FILE *arquivo);
BitstreamErro escrever_bits(EscritorBits *escritor,uint32_t valor,unsigned int quantidade_bits);
BitstreamErro escrever_byte(EscritorBits *escritor, uint8_t byte);
BitstreamErro alinhar_escritor_byte(EscritorBits *escritor);
BitstreamErro finalizar_escritor(EscritorBits *escritor);

BitstreamErro iniciar_leitor(LeitorBits *leitor, FILE *arquivo);
BitstreamErro ler_bits(LeitorBits *leitor,unsigned int quantidade_bits,uint32_t *valor_saida);
BitstreamErro ler_byte(LeitorBits *leitor, uint8_t *byte_saida);
BitstreamErro alinhar_leitor_byte(LeitorBits *leitor);
BitstreamErro finalizar_leitor(LeitorBits *leitor, bool exigir_fim_arquivo);

const char *bitstream_mensagem_erro(BitstreamErro erro);

#endif
