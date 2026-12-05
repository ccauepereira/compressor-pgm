CC = gcc
CFLAGS = -Wall -Wextra -pedantic -std=c11
LDFLAGS = -lm

# ============================================================================
# Trabalho Final — Compressor de imagens PGM baseado em AMBTC (pendente)
# ============================================================================
# Os módulos abaixo serão ativados conforme os arquivos reais forem criados:
#   include/{pgm,ambtc,bitstream,metricas}.h
#   src/{pgm,ambtc,bitstream,metricas}.c
#   apps/{encoder,decoder,avaliador}.c
#   tests/
#
# Exemplo de compilação prevista:
#   $(CC) $(CFLAGS) -Iinclude apps/encoder.c src/pgm.c src/ambtc.c src/bitstream.c -o encoder
#   $(CC) $(CFLAGS) -Iinclude apps/decoder.c src/pgm.c src/ambtc.c src/bitstream.c -o decoder
#   $(CC) $(CFLAGS) -Iinclude apps/avaliador.c src/pgm.c src/metricas.c -o avaliador $(LDFLAGS)

# ============================================================================
# Código Legado e Benchmarks (fase-1.0-runtime-hardening em legacy/)
# ============================================================================
LEGACY_SRC = legacy/src
LEGACY_TEST = legacy/tests
LEGACY_INC = legacy/include

COMMON_RUNTIME = $(LEGACY_SRC)/runtime/comum/inteiros.c
ENC_LIB = $(LEGACY_SRC)/runtime/codificador/estado.c \
	$(LEGACY_SRC)/runtime/codificador/seletor.c \
	$(LEGACY_SRC)/runtime/codificador/bit_writer.c \
	$(LEGACY_SRC)/runtime/codificador/uleb128_writer.c \
	$(LEGACY_SRC)/runtime/codificador/codificador.c \
	$(LEGACY_SRC)/runtime/codificador/modos/raw_encode.c \
	$(LEGACY_SRC)/runtime/codificador/modos/const_encode.c \
	$(LEGACY_SRC)/runtime/codificador/modos/ap_encode.c \
	$(LEGACY_SRC)/runtime/codificador/modos/delta_encode.c
DEC_LIB = $(LEGACY_SRC)/runtime/decodificador/estado.c \
	$(LEGACY_SRC)/runtime/decodificador/bit_reader.c \
	$(LEGACY_SRC)/runtime/decodificador/uleb128_reader.c \
	$(LEGACY_SRC)/runtime/decodificador/decodificador.c \
	$(LEGACY_SRC)/runtime/decodificador/modos/raw_decode.c \
	$(LEGACY_SRC)/runtime/decodificador/modos/const_decode.c \
	$(LEGACY_SRC)/runtime/decodificador/modos/ap_decode.c \
	$(LEGACY_SRC)/runtime/decodificador/modos/delta_decode.c
ENC_RUNTIME = $(LEGACY_SRC)/runtime/codificador/main.c $(ENC_LIB)
DEC_RUNTIME = $(LEGACY_SRC)/runtime/decodificador/main.c $(DEC_LIB)

.PHONY: all check clean help \
	testes testes-adicionais benchmark-check rb-check check-all \
	codec testes-codec08 testes-runtime-primitives testes-runtime-conformance \
	testes-runtime-hostile testes-runtime-deep testes-runtime-xdeep \
	check-runtime check-deep check-xdeep

all: simulador testes testes-adicionais

help:
	@echo "Alvos legados disponiveis (codigo anterior em legacy/):"
	@echo "  all            - compila simulador, rodar_testes e rodar_testes_adicionais"
	@echo "  check          - executa testes legados, codec08 e rb-check"
	@echo "  benchmark-check- compila e testa benchmark legado"
	@echo "  check-runtime  - compila e verifica codificador/decodificador runtime 1.0"
	@echo "  check-deep     - executa suite profunda do runtime 1.0"
	@echo "  check-all      - executa check, benchmark-check, check-runtime e check-deep"
	@echo "  clean          - remove binarios e arquivos temporarios"
	@echo ""
	@echo "Alvos do trabalho final (AMBTC/PGM): ainda pendentes de implementacao (ver docs/arquitetura.md)."

simulador: $(LEGACY_SRC)/main.c $(LEGACY_SRC)/custos.c
	$(CC) $(CFLAGS) $(LEGACY_SRC)/main.c $(LEGACY_SRC)/custos.c -o simulador

testes: $(LEGACY_TEST)/testes.c $(LEGACY_SRC)/custos.c
	$(CC) $(CFLAGS) $(LEGACY_TEST)/testes.c $(LEGACY_SRC)/custos.c -o rodar_testes

testes-adicionais: $(LEGACY_TEST)/testes_adicionais.c $(LEGACY_SRC)/custos.c
	$(CC) $(CFLAGS) $(LEGACY_TEST)/testes_adicionais.c $(LEGACY_SRC)/custos.c -o rodar_testes_adicionais

check: all testes-codec08 rb-check
	./rodar_testes
	./rodar_testes_adicionais
	printf 'abc\n' | ./simulador >/dev/null; test $$? -ne 0
	./testes_codec08

clean:
	rm -rf build
	rm -f encoder decoder avaliador
	rm -f simulador rodar_testes rodar_testes_adicionais benchmark testes_benchmark \
		fase074rb testes_fase074rb codificador decodificador testes_codec08 \
		comprimido.bin codec-bit-test.bin runtime-test.bin \
		testes_runtime_primitives testes_runtime_conformance testes_runtime_hostile \
		testes_runtime_deep testes_runtime_xdeep

benchmark: $(LEGACY_SRC)/benchmark.c $(LEGACY_SRC)/custos.c
	$(CC) $(CFLAGS) $(LEGACY_SRC)/benchmark.c $(LEGACY_SRC)/custos.c -o benchmark

testes_benchmark: $(LEGACY_TEST)/testes_benchmark.c $(LEGACY_SRC)/custos.c $(LEGACY_SRC)/benchmark.c
	$(CC) $(CFLAGS) $(LEGACY_TEST)/testes_benchmark.c $(LEGACY_SRC)/custos.c -o testes_benchmark

benchmark-check: benchmark testes_benchmark
	./testes_benchmark

fase074rb: $(LEGACY_SRC)/fase074rb.c $(LEGACY_SRC)/custos.c
	$(CC) $(CFLAGS) $(LEGACY_SRC)/fase074rb.c $(LEGACY_SRC)/custos.c -o fase074rb

testes-fase074rb: $(LEGACY_TEST)/testes_fase074rb.c $(LEGACY_SRC)/fase074rb.c $(LEGACY_SRC)/custos.c
	$(CC) $(CFLAGS) -I$(LEGACY_SRC) $(LEGACY_TEST)/testes_fase074rb.c $(LEGACY_SRC)/custos.c -o testes_fase074rb

rb-check: fase074rb testes-fase074rb
	./testes_fase074rb
	./fase074rb >/dev/null

check-all: check benchmark-check check-runtime check-deep

codificador: $(ENC_RUNTIME) $(COMMON_RUNTIME)
	$(CC) $(CFLAGS) -I$(LEGACY_INC) $(ENC_RUNTIME) $(COMMON_RUNTIME) -o codificador

decodificador: $(DEC_RUNTIME) $(COMMON_RUNTIME)
	$(CC) $(CFLAGS) -I$(LEGACY_INC) $(DEC_RUNTIME) $(COMMON_RUNTIME) -o decodificador

codec: codificador decodificador

testes-codec08: $(LEGACY_TEST)/testes_codec08.c $(LEGACY_SRC)/codec08.c $(LEGACY_SRC)/codec08.h
	$(CC) $(CFLAGS) -I$(LEGACY_SRC) $(LEGACY_TEST)/testes_codec08.c $(LEGACY_SRC)/codec08.c -o testes_codec08

testes-runtime-primitives: $(LEGACY_TEST)/runtime/unit/test_primitives.c $(COMMON_RUNTIME) \
	$(LEGACY_SRC)/runtime/codificador/estado.c $(LEGACY_SRC)/runtime/codificador/bit_writer.c \
	$(LEGACY_SRC)/runtime/codificador/uleb128_writer.c $(LEGACY_SRC)/runtime/decodificador/estado.c \
	$(LEGACY_SRC)/runtime/decodificador/bit_reader.c $(LEGACY_SRC)/runtime/decodificador/uleb128_reader.c
	$(CC) $(CFLAGS) -I$(LEGACY_INC) $^ -o testes_runtime_primitives

testes-runtime-conformance: $(LEGACY_TEST)/runtime/conformance/test_conformance.c \
	$(LEGACY_TEST)/runtime/reference/oracle.c $(ENC_LIB) $(DEC_LIB) $(COMMON_RUNTIME)
	$(CC) $(CFLAGS) -I$(LEGACY_INC) -I$(LEGACY_TEST)/runtime/reference $^ -o testes_runtime_conformance

testes-runtime-hostile: $(LEGACY_TEST)/runtime/negative/test_hostile.c $(DEC_LIB) $(COMMON_RUNTIME)
	$(CC) $(CFLAGS) -I$(LEGACY_INC) $^ -o testes_runtime_hostile

testes-runtime-deep: $(LEGACY_TEST)/runtime/deep/test_deep.c \
	$(LEGACY_TEST)/runtime/reference/oracle.c $(ENC_LIB) $(DEC_LIB) $(COMMON_RUNTIME)
	$(CC) $(CFLAGS) -I$(LEGACY_INC) -I$(LEGACY_TEST)/runtime/reference $^ -o testes_runtime_deep

testes-runtime-xdeep: $(LEGACY_TEST)/runtime/deep/test_xdeep.c $(LEGACY_TEST)/runtime/deep/test_deep.c \
	$(LEGACY_TEST)/runtime/reference/oracle.c $(ENC_LIB) $(DEC_LIB) $(COMMON_RUNTIME)
	$(CC) $(CFLAGS) -DXDEEP_LIBRARY -I$(LEGACY_INC) -I$(LEGACY_TEST)/runtime/reference $^ -o testes_runtime_xdeep

check-runtime: codec testes-runtime-primitives testes-runtime-conformance testes-runtime-hostile
	./testes_runtime_primitives
	./testes_runtime_conformance
	./testes_runtime_hostile
	printf '4 100 101 102 103\n' | ./codificador >/dev/null
	./decodificador | grep -q '100 101 102 103'
	! printf '0\n' | ./codificador >/dev/null 2>&1
	! printf '5 1 2 3 4 5\n' | ./codificador >/dev/null 2>&1
	! printf '1 -1\n' | ./codificador >/dev/null 2>&1
	! printf '1 256\n' | ./codificador >/dev/null 2>&1
	! printf '4 1 2 3\n' | ./codificador >/dev/null 2>&1
	printf '4\n100\n101\n102\n103\n' | ./codificador >/dev/null

check-deep: testes-runtime-deep
	./testes_runtime_deep

check-xdeep: testes-runtime-xdeep
	./testes_runtime_xdeep
