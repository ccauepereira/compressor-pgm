CC = gcc
CFLAGS = -Wall -Wextra -pedantic -std=c11
LDFLAGS = -lm
.DEFAULT_GOAL := help

# ============================================================================
# Trabalho Final — Compressor de imagens PGM baseado em AMBTC
# ============================================================================
# Modulos ativos: bitstream, pgm, ambtc, formato_a0, formato_a1, metricas, encoder, decoder e avaliador.
BUILD_DIR = build
INC_DIR = include

.PHONY: all check check-bitstream check-pgm check-ambtc check-a0 check-a1 check-a2 check-metricas clean help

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

$(BUILD_DIR)/formato_a0.o: src/formato_a0.c include/formato_a0.h include/ambtc.h include/bitstream.h include/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c src/formato_a0.c -o $@

$(BUILD_DIR)/formato_a1.o: src/formato_a1.c include/formato_a1.h include/formato_a0.h include/ambtc.h include/bitstream.h include/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c src/formato_a1.c -o $@

$(BUILD_DIR)/encoder.o: apps/encoder.c include/formato_a0.h include/formato_a1.h include/ambtc.h include/bitstream.h include/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c apps/encoder.c -o $@

$(BUILD_DIR)/decoder.o: apps/decoder.c include/formato_a0.h include/formato_a1.h include/ambtc.h include/bitstream.h include/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c apps/decoder.c -o $@

encoder: $(BUILD_DIR)/encoder.o $(BUILD_DIR)/formato_a0.o $(BUILD_DIR)/formato_a1.o $(BUILD_DIR)/ambtc.o $(BUILD_DIR)/bitstream.o $(BUILD_DIR)/pgm.o
	$(CC) $(CFLAGS) $^ -o $@

decoder: $(BUILD_DIR)/decoder.o $(BUILD_DIR)/formato_a0.o $(BUILD_DIR)/formato_a1.o $(BUILD_DIR)/ambtc.o $(BUILD_DIR)/bitstream.o $(BUILD_DIR)/pgm.o
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/test_a0.o: tests/test_a0.c include/formato_a0.h include/ambtc.h include/bitstream.h include/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c tests/test_a0.c -o $@

$(BUILD_DIR)/test_a0: $(BUILD_DIR)/test_a0.o $(BUILD_DIR)/formato_a0.o $(BUILD_DIR)/ambtc.o $(BUILD_DIR)/bitstream.o $(BUILD_DIR)/pgm.o
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/test_a1.o: tests/test_a1.c include/formato_a1.h include/formato_a0.h include/ambtc.h include/bitstream.h include/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c tests/test_a1.c -o $@

$(BUILD_DIR)/test_a1: $(BUILD_DIR)/test_a1.o $(BUILD_DIR)/formato_a1.o $(BUILD_DIR)/formato_a0.o $(BUILD_DIR)/ambtc.o $(BUILD_DIR)/bitstream.o $(BUILD_DIR)/pgm.o
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/test_a2.o: tests/test_a2.c include/formato_a1.h include/formato_a0.h include/ambtc.h include/bitstream.h include/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c tests/test_a2.c -o $@

$(BUILD_DIR)/test_a2: $(BUILD_DIR)/test_a2.o $(BUILD_DIR)/formato_a1.o $(BUILD_DIR)/formato_a0.o $(BUILD_DIR)/ambtc.o $(BUILD_DIR)/bitstream.o $(BUILD_DIR)/pgm.o
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/metricas.o: src/metricas.c include/metricas.h include/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c src/metricas.c -o $@

$(BUILD_DIR)/avaliador.o: apps/avaliador.c include/metricas.h include/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c apps/avaliador.c -o $@

avaliador: $(BUILD_DIR)/avaliador.o $(BUILD_DIR)/metricas.o $(BUILD_DIR)/pgm.o
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

$(BUILD_DIR)/test_metricas.o: tests/test_metricas.c include/metricas.h include/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c tests/test_metricas.c -o $@

$(BUILD_DIR)/test_metricas: $(BUILD_DIR)/test_metricas.o $(BUILD_DIR)/metricas.o $(BUILD_DIR)/pgm.o
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

all: encoder decoder avaliador $(BUILD_DIR)/test_bitstream $(BUILD_DIR)/test_pgm $(BUILD_DIR)/test_ambtc $(BUILD_DIR)/test_a0 $(BUILD_DIR)/test_a1 $(BUILD_DIR)/test_a2 $(BUILD_DIR)/test_metricas

check-bitstream: $(BUILD_DIR)/test_bitstream
	./$(BUILD_DIR)/test_bitstream

check-pgm: $(BUILD_DIR)/test_pgm
	./$(BUILD_DIR)/test_pgm

check-ambtc: $(BUILD_DIR)/test_ambtc
	./$(BUILD_DIR)/test_ambtc

check-a0: encoder decoder $(BUILD_DIR)/test_a0
	./$(BUILD_DIR)/test_a0

check-a1: encoder decoder $(BUILD_DIR)/test_a1
	./$(BUILD_DIR)/test_a1

check-a2: encoder decoder avaliador $(BUILD_DIR)/test_a2
	./$(BUILD_DIR)/test_a2

check-metricas: encoder decoder avaliador $(BUILD_DIR)/test_metricas
	./$(BUILD_DIR)/test_metricas

check: check-bitstream check-pgm check-ambtc check-a0 check-a1 check-a2 check-metricas

help:
	@echo "all             - compila encoder, decoder, avaliador e todas as suites de teste"
	@echo "encoder         - compila o codificador A0/A1/A2 (./encoder)"
	@echo "decoder         - compila o decodificador A0/A1 (./decoder)"
	@echo "avaliador       - compila o avaliador de metricas (./avaliador)"
	@echo "check-bitstream - compila e executa os testes de bits"
	@echo "check-pgm       - compila e executa os testes PGM"
	@echo "check-ambtc     - compila e executa os testes do bloco AMBTC 4x4"
	@echo "check-a0        - compila e executa os testes do formato A0, encoder e decoder"
	@echo "check-a1        - compila e executa os testes do formato A1, despacho A0/A1 e imagem sintetica"
	@echo "check-a2        - compila e executa os testes da estrategia A2 (corte otimo, oraculo e sinteticas)"
	@echo "check-metricas  - compila e executa os testes de metricas, CSV e ponta a ponta"
	@echo "check           - executa todos os testes disponiveis"
	@echo "clean           - remove executaveis, objetos e temporarios de build/"

clean:
	rm -f encoder decoder avaliador \
		$(BUILD_DIR)/bitstream.o $(BUILD_DIR)/test_bitstream.o $(BUILD_DIR)/test_bitstream \
		$(BUILD_DIR)/pgm.o $(BUILD_DIR)/test_pgm.o $(BUILD_DIR)/test_pgm \
		$(BUILD_DIR)/ambtc.o $(BUILD_DIR)/test_ambtc.o $(BUILD_DIR)/test_ambtc \
		$(BUILD_DIR)/formato_a0.o $(BUILD_DIR)/formato_a1.o $(BUILD_DIR)/encoder.o $(BUILD_DIR)/decoder.o \
		$(BUILD_DIR)/test_a0.o $(BUILD_DIR)/test_a0 $(BUILD_DIR)/test_a1.o $(BUILD_DIR)/test_a1 \
		$(BUILD_DIR)/test_a2.o $(BUILD_DIR)/test_a2 \
		$(BUILD_DIR)/metricas.o $(BUILD_DIR)/avaliador.o $(BUILD_DIR)/test_metricas.o $(BUILD_DIR)/test_metricas \
		$(BUILD_DIR)/tmp_bitstream_io.bin $(BUILD_DIR)/pgm_fixture.tmp $(BUILD_DIR)/pgm_saida.tmp "$(BUILD_DIR)/pgm professor entrada.pgm" "$(BUILD_DIR)/pgm professor saida.pgm" $(BUILD_DIR)/a0_test_* $(BUILD_DIR)/a1_test_* $(BUILD_DIR)/a2_test_* $(BUILD_DIR)/met_test_*
