CC = gcc
CFLAGS = -Wall -Wextra -pedantic -std=c11
LDFLAGS = -lm
.DEFAULT_GOAL := help

# ============================================================================
# Trabalho Final — Compressor de imagens PGM baseado em AMBTC
# ============================================================================
# Modulo de bitstream ativo; demais modulos (pgm, ambtc, metricas, apps)
# serao adicionados conforme forem implementados.
BUILD_DIR = build
INC_DIR = include

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/bitstream.o: src/bitstream.c include/bitstream.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c src/bitstream.c -o $@

$(BUILD_DIR)/test_bitstream.o: tests/test_bitstream.c include/bitstream.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c tests/test_bitstream.c -o $@

$(BUILD_DIR)/test_bitstream: $(BUILD_DIR)/bitstream.o $(BUILD_DIR)/test_bitstream.o
	$(CC) $(CFLAGS) $^ -o $@

check-bitstream: $(BUILD_DIR)/test_bitstream
	./$(BUILD_DIR)/test_bitstream

.PHONY: all check check-bitstream clean help

all: $(BUILD_DIR)/test_bitstream

check: check-bitstream

help:
	@echo "all             - compila o teste de bitstream"
	@echo "check-bitstream - compila e executa os testes de bits"
	@echo "check           - executa os testes disponíveis"
	@echo "clean           - remove os arquivos gerados de bitstream"

clean:
	rm -f $(BUILD_DIR)/bitstream.o $(BUILD_DIR)/test_bitstream.o $(BUILD_DIR)/test_bitstream
