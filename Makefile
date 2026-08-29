CC = gcc
CFLAGS = -Wall -Wextra -pedantic -std=c11
SRC_DIR = src
TEST_DIR = tests

all: simulador testes

simulador: $(SRC_DIR)/main.c $(SRC_DIR)/custos.c
	$(CC) $(CFLAGS) $(SRC_DIR)/main.c $(SRC_DIR)/custos.c -o simulador

testes: $(TEST_DIR)/testes.c $(SRC_DIR)/custos.c
	$(CC) $(CFLAGS) $(TEST_DIR)/testes.c $(SRC_DIR)/custos.c -o rodar_testes

clean:
	rm -f simulador rodar_testes
