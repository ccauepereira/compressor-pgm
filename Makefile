CC = gcc
CFLAGS = -Wall -Wextra -pedantic -std=c11
LDFLAGS = -lm
.DEFAULT_GOAL := help

# ============================================================================
# Trabalho Final — Compressor de imagens PGM baseado em AMBTC
# ============================================================================
# Modulos ativos: bitstream, pgm e ambtc.
# Demais modulos (metricas e apps) serao adicionados conforme avancarem.
BUILD_DIR = build
INC_DIR = include

.PHONY: all check check-bitstream check-pgm check-ambtc clean help

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/bitstream.o: src/bitstream.c include/bitstream.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c src/bitstream.c -o $@

$(BUILD_DIR)/test_bitstream.o: tests/test_bitstream.c include/bitstream.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c tests/test_bitstream.c -o $@

$(BUILD_DIR)/test_bitstream: $(BUILD_DIR)/bitstream.o $(BUILD_DIR)/test_bitstream.o
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/pgm.o: src/pgm.c include/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c src/pgm.c -o $@

$(BUILD_DIR)/test_pgm.o: tests/test_pgm.c include/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c tests/test_pgm.c -o $@

$(BUILD_DIR)/test_pgm: $(BUILD_DIR)/pgm.o $(BUILD_DIR)/test_pgm.o
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/ambtc.o: src/ambtc.c include/ambtc.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c src/ambtc.c -o $@

$(BUILD_DIR)/test_ambtc.o: tests/test_ambtc.c include/ambtc.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c tests/test_ambtc.c -o $@

$(BUILD_DIR)/test_ambtc: $(BUILD_DIR)/ambtc.o $(BUILD_DIR)/test_ambtc.o
	$(CC) $(CFLAGS) $^ -o $@

all: $(BUILD_DIR)/test_bitstream $(BUILD_DIR)/test_pgm $(BUILD_DIR)/test_ambtc

check-bitstream: $(BUILD_DIR)/test_bitstream
	./$(BUILD_DIR)/test_bitstream

check-pgm: $(BUILD_DIR)/test_pgm
	./$(BUILD_DIR)/test_pgm

check-ambtc: $(BUILD_DIR)/test_ambtc
	./$(BUILD_DIR)/test_ambtc

check: check-bitstream check-pgm check-ambtc

help:
	@echo "all             - compila os testes de bitstream, PGM e AMBTC"
	@echo "check-bitstream - compila e executa os testes de bits"
	@echo "check-pgm       - compila e executa os testes PGM"
	@echo "check-ambtc     - compila e executa os testes do bloco AMBTC 4x4"
	@echo "check           - executa todos os testes disponiveis"
	@echo "clean           - remove os objetos, binarios e temporarios de build/"

clean:
	rm -f $(BUILD_DIR)/bitstream.o $(BUILD_DIR)/test_bitstream.o $(BUILD_DIR)/test_bitstream \
		$(BUILD_DIR)/pgm.o $(BUILD_DIR)/test_pgm.o $(BUILD_DIR)/test_pgm \
		$(BUILD_DIR)/ambtc.o $(BUILD_DIR)/test_ambtc.o $(BUILD_DIR)/test_ambtc \
		$(BUILD_DIR)/pgm_fixture.tmp $(BUILD_DIR)/pgm_saida.tmp
