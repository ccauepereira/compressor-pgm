CC = gcc
CFLAGS = -Wall -Wextra -pedantic -std=c11
SRC_DIR = src
TEST_DIR = tests

all: simulador testes testes-adicionais

simulador: $(SRC_DIR)/main.c $(SRC_DIR)/custos.c
	$(CC) $(CFLAGS) $(SRC_DIR)/main.c $(SRC_DIR)/custos.c -o simulador

testes: $(TEST_DIR)/testes.c $(SRC_DIR)/custos.c
	$(CC) $(CFLAGS) $(TEST_DIR)/testes.c $(SRC_DIR)/custos.c -o rodar_testes

testes-adicionais: $(TEST_DIR)/testes_adicionais.c $(SRC_DIR)/custos.c
	$(CC) $(CFLAGS) $(TEST_DIR)/testes_adicionais.c $(SRC_DIR)/custos.c -o rodar_testes_adicionais

check: all
	./rodar_testes
	./rodar_testes_adicionais
	printf 'abc\n' | ./simulador >/dev/null; test $$? -ne 0

clean:
	rm -f simulador rodar_testes rodar_testes_adicionais benchmark testes_benchmark auditoria_fase_0_7_3

benchmark: src/benchmark.c src/custos.c
	gcc -std=c11 -Wall -Wextra -pedantic src/benchmark.c src/custos.c -o benchmark

testes_benchmark: tests/testes_benchmark.c src/custos.c src/benchmark.c
	gcc -std=c11 -Wall -Wextra -pedantic tests/testes_benchmark.c src/custos.c -o testes_benchmark

auditoria-fase-0.7.3: tests/auditoria_fase_0_7_3.c src/custos.c
	gcc -std=c11 -Wall -Wextra -pedantic tests/auditoria_fase_0_7_3.c src/custos.c -o auditoria_fase_0_7_3

benchmark-check: benchmark testes_benchmark auditoria-fase-0.7.3
	./testes_benchmark
	./auditoria_fase_0_7_3

check-all: check benchmark-check
