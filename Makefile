CC = gcc
CFLAGS = -Wall -Wextra -pedantic -std=c11
SRC_DIR = src
TEST_DIR = tests
COMMON_RUNTIME = src/runtime/comum/inteiros.c
ENC_RUNTIME = src/runtime/codificador/main.c src/runtime/codificador/estado.c src/runtime/codificador/seletor.c src/runtime/codificador/bit_writer.c src/runtime/codificador/uleb128_writer.c src/runtime/codificador/codificador.c src/runtime/codificador/modos/raw_encode.c src/runtime/codificador/modos/const_encode.c src/runtime/codificador/modos/ap_encode.c src/runtime/codificador/modos/delta_encode.c
DEC_RUNTIME = src/runtime/decodificador/main.c src/runtime/decodificador/estado.c src/runtime/decodificador/bit_reader.c src/runtime/decodificador/uleb128_reader.c src/runtime/decodificador/decodificador.c src/runtime/decodificador/modos/raw_decode.c src/runtime/decodificador/modos/const_decode.c src/runtime/decodificador/modos/ap_decode.c src/runtime/decodificador/modos/delta_decode.c

all: simulador testes testes-adicionais

simulador: $(SRC_DIR)/main.c $(SRC_DIR)/custos.c
	$(CC) $(CFLAGS) $(SRC_DIR)/main.c $(SRC_DIR)/custos.c -o simulador

testes: $(TEST_DIR)/testes.c $(SRC_DIR)/custos.c
	$(CC) $(CFLAGS) $(TEST_DIR)/testes.c $(SRC_DIR)/custos.c -o rodar_testes

testes-adicionais: $(TEST_DIR)/testes_adicionais.c $(SRC_DIR)/custos.c
	$(CC) $(CFLAGS) $(TEST_DIR)/testes_adicionais.c $(SRC_DIR)/custos.c -o rodar_testes_adicionais

check: all testes-codec08 rb-check
	./rodar_testes
	./rodar_testes_adicionais
	printf 'abc\n' | ./simulador >/dev/null; test $$? -ne 0
	./testes_codec08

clean:
	rm -f simulador rodar_testes rodar_testes_adicionais fase074rb testes_fase074rb codificador decodificador testes_codec08 comprimido.bin codec-bit-test.bin

benchmark: src/benchmark.c src/custos.c
	gcc -std=c11 -Wall -Wextra -pedantic src/benchmark.c src/custos.c -o benchmark

testes_benchmark: tests/testes_benchmark.c src/custos.c src/benchmark.c
	gcc -std=c11 -Wall -Wextra -pedantic tests/testes_benchmark.c src/custos.c -o testes_benchmark

benchmark-check: benchmark testes_benchmark
	./testes_benchmark

fase074rb: src/fase074rb.c src/custos.c
	$(CC) $(CFLAGS) src/fase074rb.c src/custos.c -o fase074rb

testes-fase074rb: tests/testes_fase074rb.c src/fase074rb.c src/custos.c
	$(CC) $(CFLAGS) -Isrc tests/testes_fase074rb.c src/custos.c -o testes_fase074rb

rb-check: fase074rb testes-fase074rb
	./testes_fase074rb
	./fase074rb >/dev/null

check-all: check benchmark-check

codificador: $(ENC_RUNTIME) $(COMMON_RUNTIME)
	$(CC) $(CFLAGS) -Iinclude $(ENC_RUNTIME) $(COMMON_RUNTIME) -o codificador

decodificador: $(DEC_RUNTIME) $(COMMON_RUNTIME)
	$(CC) $(CFLAGS) -Iinclude $(DEC_RUNTIME) $(COMMON_RUNTIME) -o decodificador

codec: codificador decodificador

testes-codec08: tests/testes_codec08.c src/codec08.c src/codec08.h
	$(CC) $(CFLAGS) -Isrc tests/testes_codec08.c src/codec08.c -o testes_codec08
